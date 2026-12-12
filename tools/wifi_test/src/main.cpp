// WiFi test for the controller Seeed XIAO ESP32S3.
// Opens the access point "ESP-NM" and serves one test page at
// http://192.168.4.1 . The page toggles the on-board user LED, shows uptime,
// free heap, chip temperature, connected phones and the round-trip time, and
// echoes a slider and a colour back so the phone-to-board path can be checked.
// Every request is logged on the USB serial port (115200 baud).

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <DNSServer.h>

// Captive portal: every DNS name resolves to the board, so the phone shows
// "sign in to network" and opens the page by itself after joining the WiFi.
DNSServer dns;

static const char* AP_SSID = "ESP-NM";
static const char* AP_PASS = "NiklasPhD2026";
static const int USER_LED = LED_BUILTIN;  // GPIO21 on the XIAO ESP32S3, active low

WebServer server(80);
static bool led_on = false;
static bool blink_mode = false;
static int last_speed = 0;
static String last_color = "#ff8c00";
static uint32_t requests = 0;

static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Hat WiFi test</title>
<style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:16px;max-width:480px}
h1{font-size:1.3em;margin:0 0 4px}
.card{background:#1e1e1e;border-radius:12px;padding:14px;margin:12px 0}
.row{display:flex;justify-content:space-between;margin:4px 0}
button{width:100%;padding:16px;font-size:1.1em;border:0;border-radius:10px;margin:6px 0;color:#fff;background:#2e7d32}
button.off{background:#555}
input[type=range]{width:100%}
input[type=color]{width:100%;height:48px;border:0;background:none}
.ok{color:#66bb6a}.bad{color:#ef5350}
small{color:#999}
</style></head><body>
<h1>Niklas hat: WiFi test</h1>
<small>controller Seeed XIAO ESP32S3</small>
<div class="card">
 <div class="row"><span>Link</span><span id="link" class="bad">connecting...</span></div>
 <div class="row"><span>Round trip</span><span id="rtt">-</span></div>
 <div class="row"><span>Uptime</span><span id="up">-</span></div>
 <div class="row"><span>Phones on WiFi</span><span id="cl">-</span></div>
 <div class="row"><span>Free heap</span><span id="heap">-</span></div>
 <div class="row"><span>Chip temperature</span><span id="temp">-</span></div>
 <div class="row"><span>Requests served</span><span id="req">-</span></div>
</div>
<div class="card">
 <b>On-board LED (orange, next to USB-C)</b>
 <button id="led" class="off" onclick="api('/api/led?on='+(ledOn?0:1))">LED off</button>
 <button id="blink" class="off" onclick="api('/api/blink?on='+(blinkOn?0:1))">Blink off</button>
</div>
<div class="card">
 <b>Echo test</b> <small>(the board sends the value back)</small>
 <div class="row"><span>Slider</span><span id="sp">0</span></div>
 <input type="range" min="-100" max="100" value="0" id="speed" oninput="send()">
 <input type="color" id="color" value="#ff8c00" oninput="send()">
 <div class="row"><span>Board received</span><span id="echo">-</span></div>
</div>
<script>
let ledOn=false, blinkOn=false, pending=false;
function show(s){
 ledOn=s.led; blinkOn=s.blink;
 const l=document.getElementById('led'); l.textContent='LED '+(s.led?'on':'off'); l.className=s.led?'':'off';
 const b=document.getElementById('blink'); b.textContent='Blink '+(s.blink?'on':'off'); b.className=s.blink?'':'off';
 document.getElementById('up').textContent=s.uptime_s+' s';
 document.getElementById('cl').textContent=s.clients;
 document.getElementById('heap').textContent=(s.heap/1024).toFixed(0)+' kB';
 document.getElementById('temp').textContent=s.temp_c.toFixed(1)+' Â°C';
 document.getElementById('req').textContent=s.requests;
 document.getElementById('echo').textContent=s.speed+'  '+s.color;
}
async function api(path){
 const t0=performance.now();
 try{
  const r=await fetch(path,{cache:'no-store'}); const s=await r.json();
  document.getElementById('rtt').textContent=(performance.now()-t0).toFixed(0)+' ms';
  const k=document.getElementById('link'); k.textContent='connected'; k.className='ok';
  show(s);
 }catch(e){const k=document.getElementById('link'); k.textContent='no answer'; k.className='bad';}
}
let timer=null;
function send(){
 const v=document.getElementById('speed').value; document.getElementById('sp').textContent=v;
 if(timer) return;
 timer=setTimeout(()=>{timer=null;
  const c=encodeURIComponent(document.getElementById('color').value);
  api('/api/echo?speed='+document.getElementById('speed').value+'&color='+c);},100);
}
setInterval(()=>api('/api/status'),1000); api('/api/status');
</script></body></html>)HTML";

static void set_led(bool on) {
  led_on = on;
  digitalWrite(USER_LED, on ? LOW : HIGH);  // active low
}

static void send_status() {
  requests++;
  char buf[256];
  snprintf(buf, sizeof(buf),
           "{\"led\":%s,\"blink\":%s,\"uptime_s\":%lu,\"clients\":%u,\"heap\":%u,"
           "\"temp_c\":%.1f,\"requests\":%lu,\"speed\":%d,\"color\":\"%s\"}",
           led_on ? "true" : "false", blink_mode ? "true" : "false",
           (unsigned long)(millis() / 1000), (unsigned)WiFi.softAPgetStationNum(),
           (unsigned)ESP.getFreeHeap(), temperatureRead(), (unsigned long)requests,
           last_speed, last_color.c_str());
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

static void log_request() {
  Serial.printf("[%8lu ms] %s %s", millis(), server.method() == HTTP_GET ? "GET" : "OTHER",
                server.uri().c_str());
  for (int i = 0; i < server.args(); i++) {
    Serial.printf(" %s=%s", server.argName(i).c_str(), server.arg(i).c_str());
  }
  Serial.printf("  host=%s from %s ua=%.60s\n", server.hostHeader().c_str(),
                server.client().remoteIP().toString().c_str(), server.header("User-Agent").c_str());
}

// Any request for another host (connectivity checks of Android/iOS, or a
// page the phone tries to open) is redirected to our page.
static bool redirect_to_portal() {
  String host = server.hostHeader();
  if (host == "192.168.4.1" || host == "hat.local") return false;
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(USER_LED, OUTPUT);
  set_led(false);
  delay(1500);  // give the USB serial port time to appear
  Serial.println("\n=== Niklas hat WiFi test ===");

  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(AP_SSID, AP_PASS);
  Serial.printf("AP %s (%s): %s, IP %s\n", AP_SSID, AP_PASS, ok ? "up" : "FAILED",
                WiFi.softAPIP().toString().c_str());
  if (MDNS.begin("hat")) Serial.println("mDNS: http://hat.local");
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  Serial.println("DNS: all names -> 192.168.4.1 (captive portal)");

  const char* hdrs[] = {"User-Agent"};
  server.collectHeaders(hdrs, 1);
  server.on("/", HTTP_GET, [] {
    log_request();
    if (redirect_to_portal()) return;
    server.send_P(200, "text/html", PAGE);
  });
  server.on("/api/status", HTTP_GET, [] { send_status(); });
  server.on("/api/led", HTTP_GET, [] {
    log_request();
    blink_mode = false;
    set_led(server.arg("on") == "1");
    send_status();
  });
  server.on("/api/blink", HTTP_GET, [] {
    log_request();
    blink_mode = server.arg("on") == "1";
    if (!blink_mode) set_led(false);
    send_status();
  });
  server.on("/api/echo", HTTP_GET, [] {
    log_request();
    last_speed = constrain(server.arg("speed").toInt(), -100, 100);
    String c = server.arg("color");
    if (c.length() == 7 && c[0] == '#') last_color = c;
    send_status();
  });
  server.onNotFound([] {
    log_request();
    if (redirect_to_portal()) return;
    server.sendHeader("Location", "http://192.168.4.1/", true);
    server.send(302, "text/plain", "");
  });
  server.begin();
  Serial.println("HTTP server ready");
}

void loop() {
  dns.processNextRequest();
  server.handleClient();
  static uint32_t t_blink = 0, t_info = 0;
  static uint8_t last_clients = 0;
  uint32_t now = millis();
  if (blink_mode && now - t_blink >= 250) {
    t_blink = now;
    set_led(!led_on);
  }
  uint8_t c = WiFi.softAPgetStationNum();
  if (c != last_clients) {
    Serial.printf("[%8lu ms] phones on WiFi: %u\n", now, c);
    last_clients = c;
  }
  if (now - t_info >= 10000) {
    t_info = now;
    Serial.printf("[%8lu ms] alive, heap %u B, temp %.1f C\n", now, ESP.getFreeHeap(), temperatureRead());
  }
}
