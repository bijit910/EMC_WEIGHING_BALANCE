/*
 * Smart Scale: ESP8266 NodeMCU + NAU7802 + 20 kg load cell + 16x2 I2C LCD
 *
 * Libraries (Arduino Library Manager):
 *   - SparkFun Qwiic Scale NAU7802 Arduino Library
 *   - LiquidCrystal I2C (by Frank de Brabander)
 * Board: "NodeMCU 1.0 (ESP-12E Module)"
 *
 * Keep web_page.h in the same folder as this file.
 */

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <Wire.h>
#include <EEPROM.h>
#include <LiquidCrystal_I2C.h>
#include <SparkFun_Qwiic_Scale_NAU7802_Arduino_Library.h>
#include "web_page.h"

// ---------------- EDIT THESE ----------------
const char *WIFI_SSID = "YOUR_WIFI_NAME";
const char *WIFI_PASS = "YOUR_WIFI_PASSWORD";

const char *AP_SSID = "SmartScale";   // used if home Wi-Fi is not reachable
const char *AP_PASS = "scale1234";    // at least 8 characters
// --------------------------------------------

const uint8_t I2C_SDA = D2;
const uint8_t I2C_SCL = D1;

const float MAX_GRAMS       = 20000.0f;
const float DEFAULT_FACTOR  = 107.0f;   // rough counts/gram until you calibrate
const long  STABLE_COUNTS   = 3000;     // max noise allowed during tare/calibration
const long  MIN_CAL_COUNTS  = 2000;     // smaller change = no weight on platform
const int   JOB_SAMPLES     = 40;       // about 1 s at 40 samples/s
const int   SETTLE_SAMPLES  = 20;       // ignored before averaging

NAU7802 adc;
LiquidCrystal_I2C *lcd = nullptr;
ESP8266WebServer server(80);

// ---------------- Scale state ----------------
float calFactor  = DEFAULT_FACTOR;
bool  calibrated = false;
long  zeroOffset = 0;
float filtered   = 0;          // filtered raw counts
float grams      = 0;
bool  stable     = false;
bool  sensorOk   = false;
bool  zeroed     = false;      // true after the first successful tare
unsigned long lastSampleMs = 0;

long  med[3];
int   medCount = 0, medIdx = 0;

const int HIST = 16;
float hist[HIST];
int   histCount = 0, histIdx = 0;

// ---------------- Tare / calibration job ----------------
enum Job { JOB_NONE = 0, JOB_TARE = 1, JOB_CAL = 2 };
Job      job = JOB_NONE;
int      jobCount = 0;
int64_t  jobSum = 0;
long     jobMin = 0, jobMax = 0;
float    jobWeight = 0;
uint32_t jobSeq = 0;           // counts finished jobs
bool     jobOk = true;
char     jobMsg[48] = "Starting";
unsigned long msgUntil = 0;    // how long the LCD shows jobMsg

// ---------------- Flash storage ----------------
struct Settings {
  uint32_t magic;
  float    factor;
  uint32_t check;
};
const uint32_t MAGIC = 0x5CA1E001;

uint32_t checksum(const Settings &s) {
  uint32_t bits;
  memcpy(&bits, &s.factor, sizeof(bits));
  return s.magic ^ bits ^ 0xA5A5A5A5;
}

void loadSettings() {
  Settings s;
  EEPROM.get(0, s);
  if (s.magic == MAGIC && s.check == checksum(s) && isfinite(s.factor) && fabsf(s.factor) > 1.0f) {
    calFactor = s.factor;
    calibrated = true;
  }
}

bool saveSettings(float factor) {
  Settings s;
  s.magic = MAGIC;
  s.factor = factor;
  s.check = checksum(s);
  EEPROM.put(0, s);
  return EEPROM.commit();
}

bool clearSettings() {
  Settings s = {0, 0, 0};
  EEPROM.put(0, s);
  return EEPROM.commit();
}

// ---------------- LCD ----------------
bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

uint8_t findLcdAddress() {
  if (i2cPresent(0x27)) return 0x27;
  if (i2cPresent(0x3F)) return 0x3F;
  for (uint8_t a = 0x20; a <= 0x26; a++) if (i2cPresent(a)) return a;
  for (uint8_t a = 0x38; a <= 0x3E; a++) if (i2cPresent(a)) return a;
  return 0x27;
}

void lcdLine(uint8_t row, const String &text) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16.16s", text.c_str());  // pad, so no clear() flicker
  lcd->setCursor(0, row);
  lcd->print(buf);
}

void updateLcd() {
  static unsigned long last = 0;
  if (millis() - last < 200) return;
  last = millis();

  if (!sensorOk) {
    lcdLine(0, "Sensor error!");
    lcdLine(1, "Check wiring");
    return;
  }
  if (job != JOB_NONE) {
    lcdLine(0, job == JOB_TARE ? "Taring..." : "Calibrating...");
    lcdLine(1, "Please wait");
    return;
  }
  if (millis() < msgUntil) {
    lcdLine(0, jobOk ? "Done" : "Failed");
    lcdLine(1, jobMsg);
    return;
  }

  String top = "Weight";
  if (!calibrated) top += " (no cal)";
  else if (stable) top += "   stable";
  lcdLine(0, top);

  if (grams > MAX_GRAMS)          lcdLine(1, "OVERLOAD!");
  else if (fabsf(grams) >= 1000)  lcdLine(1, String(grams / 1000.0f, 3) + " kg");
  else                            lcdLine(1, String(lroundf(grams)) + " g");
}

// ---------------- Sensor ----------------
bool initSensor() {
  if (!adc.begin(Wire)) return false;
  adc.setLDO(NAU7802_LDO_3V0);        // board is powered from 3.3 V
  adc.setGain(NAU7802_GAIN_128);
  adc.setSampleRate(NAU7802_SPS_40);
  return adc.calibrateAFE();
}

void resetFilter() {
  medCount = medIdx = 0;
  histCount = histIdx = 0;
  stable = false;
}

void startJob(Job j, float weight) {
  job = j;
  jobWeight = weight;
  jobCount = 0;
  jobSum = 0;
}

void finishJob(bool ok, const char *msg) {
  job = JOB_NONE;
  jobOk = ok;
  strlcpy(jobMsg, msg, sizeof(jobMsg));
  jobSeq++;
  msgUntil = millis() + 1500;
}

// Collects samples for tare / calibration without blocking the web server
void feedJob(long raw) {
  jobCount++;
  if (jobCount <= SETTLE_SAMPLES) return;

  int n = jobCount - SETTLE_SAMPLES;
  if (n == 1) jobMin = jobMax = raw;
  jobMin = min(jobMin, raw);
  jobMax = max(jobMax, raw);
  jobSum += raw;
  if (n < JOB_SAMPLES) return;

  if (jobMax - jobMin > STABLE_COUNTS) {
    finishJob(false, "Keep it still");
    return;
  }
  long avg = (long)(jobSum / JOB_SAMPLES);

  if (job == JOB_TARE) {
    zeroOffset = avg;
    zeroed = true;
    resetFilter();
    finishJob(true, "Tare complete");
    return;
  }

  long delta = avg - zeroOffset;
  if (labs(delta) < MIN_CAL_COUNTS) {
    finishJob(false, "No weight found");
    return;
  }
  float f = (float)delta / jobWeight;   // sign handles reversed A+/A- wires
  if (!saveSettings(f)) {
    finishJob(false, "Flash save failed");
    return;
  }
  calFactor = f;
  calibrated = true;
  resetFilter();
  finishJob(true, "Cal saved");
}

void processSample(long raw) {
  med[medIdx] = raw;
  medIdx = (medIdx + 1) % 3;
  if (medCount < 3) medCount++;

  long m = raw;
  if (medCount == 3) {   // median of 3 removes single spikes
    m = max(min(med[0], med[1]), min(max(med[0], med[1]), med[2]));
  }

  // Jump quickly on a big change, smooth heavily on small noise
  if (medCount == 1 || fabsf(m - filtered) > fabsf(calFactor) * 20.0f) filtered = m;
  else filtered += 0.15f * (m - filtered);

  float g = (filtered - zeroOffset) / calFactor;
  if (fabsf(g) < 1.5f) g = 0;
  grams = g;

  hist[histIdx] = g;
  histIdx = (histIdx + 1) % HIST;
  if (histCount < HIST) histCount++;

  float lo = hist[0], hi = hist[0];
  for (int i = 1; i < histCount; i++) {
    lo = min(lo, hist[i]);
    hi = max(hi, hist[i]);
  }
  stable = histCount == HIST && (hi - lo) < 3.0f;
}

void readSensor() {
  static unsigned long lastRetry = 0;

  if (sensorOk && adc.available()) {
    long raw = adc.getReading();
    lastSampleMs = millis();
    if (job != JOB_NONE) feedJob(raw);
    if (zeroed) processSample(raw);
  }

  if (sensorOk && millis() - lastSampleMs > 1500) {
    sensorOk = false;
    if (job != JOB_NONE) finishJob(false, "Sensor lost");
  }

  if (!sensorOk && millis() - lastRetry > 3000) {
    lastRetry = millis();
    if (initSensor()) {
      sensorOk = true;
      lastSampleMs = millis();
      resetFilter();
    }
  }

  // Automatic tare at power-up (repeats until the platform is still)
  if (sensorOk && !zeroed && job == JOB_NONE && millis() > msgUntil) {
    startJob(JOB_TARE, 0);
  }
}

// ---------------- Web server ----------------
void sendResult(int code, bool ok, const char *msg) {
  char out[120];
  snprintf(out, sizeof(out), "{\"ok\":%s,\"msg\":\"%s\",\"id\":%u}",
           ok ? "true" : "false", msg, (unsigned)(jobSeq + 1));
  server.send(code, "application/json", out);
}

bool readyForJob() {
  if (!sensorOk)       { sendResult(503, false, "Sensor not responding"); return false; }
  if (job != JOB_NONE) { sendResult(409, false, "Busy, try again");       return false; }
  return true;
}

void handleData() {
  char out[320];
  snprintf(out, sizeof(out),
           "{\"g\":%.1f,\"stable\":%s,\"cal\":%s,\"factor\":%.3f,\"sensor\":%s,"
           "\"job\":%d,\"seq\":%u,\"ok\":%s,\"msg\":\"%s\",\"max\":%.0f}",
           grams, stable ? "true" : "false", calibrated ? "true" : "false", calFactor,
           sensorOk ? "true" : "false", (int)job, (unsigned)jobSeq,
           jobOk ? "true" : "false", jobMsg, MAX_GRAMS);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", out);
}

void handleTare() {
  if (!readyForJob()) return;
  sendResult(200, true, "Taring");
  startJob(JOB_TARE, 0);
}

void handleCalibrate() {
  if (!readyForJob()) return;
  float w = server.arg("weight").toFloat();
  if (!zeroed)                       { sendResult(409, false, "Tare first"); return; }
  if (!(w >= 50 && w <= MAX_GRAMS))  { sendResult(400, false, "Weight must be 50 to 20000 g"); return; }
  sendResult(200, true, "Calibrating");
  startJob(JOB_CAL, w);
}

void handleReset() {
  if (job != JOB_NONE) { sendResult(409, false, "Busy, try again"); return; }
  if (!clearSettings()) { sendResult(500, false, "Flash erase failed"); return; }
  calFactor = DEFAULT_FACTOR;
  calibrated = false;
  resetFilter();
  sendResult(200, true, "Calibration erased");
}

// ---------------- Wi-Fi ----------------
void startWifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  lcdLine(0, "Connecting WiFi");

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) delay(250);

  String ip;
  if (WiFi.status() == WL_CONNECTED) {
    ip = WiFi.localIP().toString();
    lcdLine(0, "Open in browser:");
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    ip = WiFi.softAPIP().toString();
    lcdLine(0, String("AP: ") + AP_SSID);
  }
  lcdLine(1, ip);
  Serial.println("Web page: http://" + ip);
  delay(4000);
}

// ---------------- Setup / loop ----------------
void setup() {
  Serial.begin(115200);
  EEPROM.begin(64);
  loadSettings();

  Wire.begin(I2C_SDA, I2C_SCL);
  lcd = new LiquidCrystal_I2C(findLcdAddress(), 16, 2);
  lcd->init();
  lcd->backlight();
  lcdLine(0, "  Smart Scale");
  lcdLine(1, calibrated ? "Cal loaded" : "Not calibrated");
  delay(1200);

  startWifi();
  MDNS.begin("scale");   // http://scale.local

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/api/data", HTTP_GET, handleData);
  server.on("/api/tare", HTTP_POST, handleTare);
  server.on("/api/calibrate", HTTP_POST, handleCalibrate);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();

  sensorOk = initSensor();
  lastSampleMs = millis();
  msgUntil = 0;
}

void loop() {
  server.handleClient();
  MDNS.update();
  readSensor();
  updateLcd();
}
