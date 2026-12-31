#pragma once
// Wi-Fi with hotspot fallback, network settings page and IP finder reply.
// Identical in both sketch folders. Include after `server` is declared.
#include <WiFiUdp.h>
#include <stddef.h>
#include "netcheck.h"
#include "network_page.h"

const unsigned long WIFI_WAIT_MS = 120000;   // then switch to hotspot
const uint16_t      FIND_PORT    = 4210;     // used by tool/find_scale.py
const int           NET_ADDR     = 64;       // flash offset, after the calibration

struct NetCfg {
  uint32_t magic;
  char     ssid[33], pass[65], apSsid[33], apPass[65];
  uint8_t  dhcp;
  uint32_t ip, gw, mask, dns, apIp;          // IPAddress as uint32_t
  uint32_t check;
};
const uint32_t NET_MAGIC = 0x5CA1E002;

NetCfg  net;
WiFiUDP finder;
bool    hotspot = false, linked = false;
unsigned long linkedMs = 0, restartAt = 0, netUntil = 0;
String  netTop, netBottom;                   // short LCD notice

uint32_t netSum(const NetCfg &c) {
  const uint8_t *p = (const uint8_t *)&c;
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < offsetof(NetCfg, check); i++) h = (h ^ p[i]) * 16777619u;
  return h;
}

void netDefaults() {
  memset(&net, 0, sizeof(net));
  net.magic = NET_MAGIC;
  strcpy(net.apSsid, "SmartScale");
  strcpy(net.apPass, "scale1234");
  net.dhcp = 1;
  net.apIp = (uint32_t)IPAddress(192, 168, 4, 1);
}

void netNotice(const String &top, const String &bottom) {
  netTop = top;
  netBottom = bottom;
  netUntil = millis() + 8000;
  Serial.println(top + " " + bottom);
}

void startHotspot() {
  hotspot = true;
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  IPAddress ip(net.apIp);
  WiFi.softAPConfig(ip, ip, IPAddress(255, 255, 255, 0));
  WiFi.softAP(net.apSsid, net.apPass);
  netNotice(net.apSsid, WiFi.softAPIP().toString());
}

void netBegin() {
  EEPROM.get(NET_ADDR, net);
  if (net.magic != NET_MAGIC || net.check != netSum(net)) netDefaults();

  WiFi.persistent(false);
  if (!net.ssid[0]) { startHotspot(); return; }   // nothing to look for

  WiFi.mode(WIFI_STA);
  if (!net.dhcp) WiFi.config(IPAddress(net.ip), IPAddress(net.gw), IPAddress(net.mask), IPAddress(net.dns));
  WiFi.begin(net.ssid, net.pass);
  linkedMs = millis();
  netNotice("Finding WiFi", net.ssid);
}

void netLoop() {
  if (restartAt && millis() > restartAt) ESP.restart();

  if (!hotspot) {
    bool up = WiFi.status() == WL_CONNECTED;
    if (up && !linked) netNotice("WiFi connected", WiFi.localIP().toString());
    linked = up;
    if (up) linkedMs = millis();
    else if (millis() - linkedMs > WIFI_WAIT_MS) startHotspot();   // stays until reboot
  }

  if (finder.parsePacket()) {
    char q[16] = {0};
    finder.read(q, sizeof(q) - 1);
    if (strcmp(q, "EMCSCALE?") == 0) {
      String r = "EMC SmartScale " + WiFi.macAddress();
      finder.beginPacket(finder.remoteIP(), finder.remotePort());
      finder.write((const uint8_t *)r.c_str(), r.length());
      finder.endPacket();
    }
  }
}

// ---------------- Settings API ----------------
String jsonText(const char *s) {
  String o = "\"";
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') o += '\\';
    o += *s;
  }
  return o + "\"";
}

String ipText(uint32_t a) { return a ? IPAddress(a).toString() : String(); }

void handleNetGet() {   // never returns passwords
  String o = "{\"ssid\":" + jsonText(net.ssid) + ",\"apSsid\":" + jsonText(net.apSsid) +
             ",\"dhcp\":" + (net.dhcp ? "true" : "false") +
             ",\"ip\":\"" + ipText(net.ip) + "\",\"gw\":\"" + ipText(net.gw) +
             "\",\"mask\":\"" + ipText(net.mask) + "\",\"dns\":\"" + ipText(net.dns) +
             "\",\"apIp\":\"" + ipText(net.apIp) +
             "\",\"mode\":\"" + (hotspot ? "Hotspot" : "Wi-Fi") +
             "\",\"now\":\"" + (hotspot ? WiFi.softAPIP() : WiFi.localIP()).toString() + "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", o);
}

bool textArg(const char *name, char *dst, size_t minLen, size_t maxLen) {
  String v = server.arg(name);
  if (v.length() < minLen || v.length() > maxLen) return false;
  for (unsigned i = 0; i < v.length(); i++)
    if ((uint8_t)v[i] < 32) return false;
  strcpy(dst, v.c_str());
  return true;
}

bool ipArg(const char *name, uint32_t &stored, uint32_t &ordered) {
  IPAddress a;
  if (!a.fromString(server.arg(name))) return false;
  stored = (uint32_t)a;
  ordered = (uint32_t)a[0] << 24 | (uint32_t)a[1] << 16 | (uint32_t)a[2] << 8 | a[3];
  return true;
}

void netReply(int code, const char *msg) {
  server.send(code, "text/plain", msg);
}

void handleNetSave() {
  // Changing the network needs the current hotspot password
  if (server.arg("key") != net.apPass) return netReply(403, "Wrong current hotspot password");

  NetCfg c = net;
  if (!textArg("ssid", c.ssid, 0, 32)) return netReply(400, "Wi-Fi name is too long");
  // Blank password keeps the saved one, unless the network name changed (open network)
  if (server.arg("pass").length()) {
    if (!textArg("pass", c.pass, 8, 64)) return netReply(400, "Wi-Fi password needs 8 to 64 characters");
  } else if (strcmp(c.ssid, net.ssid)) c.pass[0] = 0;

  if (!textArg("apSsid", c.apSsid, 1, 32)) return netReply(400, "Hotspot name needs 1 to 32 characters");
  if (server.arg("apPass").length() && !textArg("apPass", c.apPass, 8, 63))
    return netReply(400, "Hotspot password needs 8 to 63 characters");

  uint32_t ip, gw, mask, dns;
  if (!ipArg("apIp", c.apIp, ip) || !validApIp(ip)) return netReply(400, "Hotspot IP must be a private address");

  c.dhcp = server.arg("dhcp") != "0";
  if (!c.dhcp) {
    if (!ipArg("ip", c.ip, ip) || !ipArg("gw", c.gw, gw) || !ipArg("mask", c.mask, mask) || !validStatic(ip, gw, mask))
      return netReply(400, "Check static IP, gateway and subnet mask");
    if (!server.arg("dns").length()) c.dns = c.gw;
    else if (!ipArg("dns", c.dns, dns)) return netReply(400, "DNS is not an IP address");
  }

  c.check = netSum(c);
  EEPROM.put(NET_ADDR, c);
  if (!EEPROM.commit()) return netReply(500, "Flash save failed");
  net = c;
  netReply(200, "Saved. Restarting...");
  restartAt = millis() + 800;
}

void netRoutes() {
  server.on("/network", HTTP_GET, []() { server.send_P(200, "text/html", NETWORK_HTML); });
  server.on("/api/network", HTTP_GET, handleNetGet);
  server.on("/api/network", HTTP_POST, handleNetSave);
  finder.begin(FIND_PORT);
}
