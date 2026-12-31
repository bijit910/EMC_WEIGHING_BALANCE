#pragma once
#include <pgmspace.h>

const char NETWORK_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Network - EMC SmartScale</title>
<style>
*{box-sizing:border-box}
body{font-family:system-ui,sans-serif;background:#070a17;color:#eef2ff;margin:0;padding:18px}
main{max-width:460px;margin:auto}
h1{font-size:1.35rem}
a{color:#22d3ee}
fieldset{border:1px solid rgba(255,255,255,.12);border-radius:18px;padding:14px;margin:0 0 12px;background:rgba(255,255,255,.05)}
label{display:block;font-size:.8rem;color:#94a3b8;margin-bottom:10px}
input,select{display:block;width:100%;font:inherit;color:#eef2ff;background:#0b1024;border:1px solid rgba(255,255,255,.15);border-radius:10px;padding:10px;margin-top:4px}
button{width:100%;font:inherit;font-weight:600;color:#fff;background:linear-gradient(100deg,#0891b2,#7c3aed);border:0;border-radius:14px;padding:13px}
#now,#msg{color:#94a3b8;font-size:.9rem}
[hidden]{display:none}
</style>
</head>
<body>
<main>
  <a href="/">&larr; Back to scale</a>
  <h1>Network settings</h1>
  <p id="now">Loading...</p>
  <form id="f">
    <fieldset>
      <legend>Wi-Fi</legend>
      <label>Network name (blank = hotspot only)<input name="ssid" maxlength="32" autocapitalize="off"></label>
      <label>Password (blank = keep saved)<input name="pass" type="password" maxlength="64"></label>
      <label>IP setting<select name="dhcp"><option value="1">DHCP (automatic)</option><option value="0">Static</option></select></label>
      <div id="static" hidden>
        <label>IP address<input name="ip" placeholder="192.168.1.50"></label>
        <label>Gateway<input name="gw" placeholder="192.168.1.1"></label>
        <label>Subnet mask<input name="mask" placeholder="255.255.255.0"></label>
        <label>DNS (blank = gateway)<input name="dns"></label>
      </div>
    </fieldset>
    <fieldset>
      <legend>Hotspot</legend>
      <label>Hotspot name<input name="apSsid" maxlength="32" required></label>
      <label>New password (blank = keep)<input name="apPass" type="password" minlength="8" maxlength="63"></label>
      <label>Hotspot IP<input name="apIp" required></label>
    </fieldset>
    <fieldset>
      <label>Current hotspot password (needed to save)<input name="key" type="password" required></label>
      <button>Save and restart</button>
      <p id="msg" role="status"></p>
    </fieldset>
  </form>
</main>
<script>
const f = document.getElementById('f'), $ = id => document.getElementById(id);
const toggle = () => $('static').hidden = f.dhcp.value === '1';
f.dhcp.onchange = toggle;
fetch('/api/network').then(r => r.json()).then(d => {
  for (const k of ['ssid', 'apSsid', 'ip', 'gw', 'mask', 'dns', 'apIp']) f[k].value = d[k];
  f.dhcp.value = d.dhcp ? '1' : '0';
  toggle();
  $('now').textContent = 'Now: ' + d.mode + ' at ' + d.now;
}).catch(() => $('now').textContent = 'Could not read settings');
f.onsubmit = async e => {
  e.preventDefault();
  try {
    const r = await fetch('/api/network', { method: 'POST', body: new URLSearchParams(new FormData(f)) });
    $('msg').textContent = await r.text();
  } catch (x) { $('msg').textContent = 'Could not reach the scale'; }
};
</script>
</body>
</html>
)rawliteral";
