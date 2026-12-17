#include "net.h"

#include <DNSServer.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WiFi.h>

#include "config.h"
#include "protocol.h"

static AsyncWebServer server(80);
static AsyncWebSocket ws("/ws");
static DNSServer dns;
static QueueHandle_t cmd_queue = nullptr;
static volatile bool new_client = false;

// Redirects every request whose Host is not the board itself to the page.
// Phones probe connectivity with foreign hosts (generate_204, hotspot-detect);
// the redirect makes them show the captive-portal sign-in popup.
class PortalRedirect : public AsyncWebHandler {
 public:
  bool canHandle(AsyncWebServerRequest* r) const override {
    String h = r->host();
    return !(h == "192.168.4.1" || h == MDNS_NAME ".local");
  }
  void handleRequest(AsyncWebServerRequest* r) override {
    r->redirect("http://192.168.4.1/");
  }
};

static void on_ws(AsyncWebSocket*, AsyncWebSocketClient* c, AwsEventType type, void* arg,
                  uint8_t* data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    Serial.printf("ws: client %u connected\n", c->id());
    new_client = true;
  } else if (type == WS_EVT_DISCONNECT) {
    Serial.printf("ws: client %u disconnected\n", c->id());
  } else if (type == WS_EVT_DATA) {
    AwsFrameInfo* info = (AwsFrameInfo*)arg;
    if (!info->final || info->index != 0 || info->len != len || info->opcode != WS_TEXT) return;
    Command cmd;
    if (parse_command((const char*)data, len, cmd)) {
      xQueueSend(cmd_queue, &cmd, 0);
    }
  }
}

void net_begin(QueueHandle_t q) {
  cmd_queue = q;
  if (!LittleFS.begin(true)) Serial.println("LittleFS mount FAILED");
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(WIFI_SSID, WIFI_PASS, LINK_CHANNEL);
  WiFi.setSleep(false);  // power bank needs a steady load; ESP-NOW needs the radio on
  Serial.printf("AP %s %s %s\n", WIFI_SSID, WiFi.softAPIP().toString().c_str(),
                ok ? "up" : "FAILED");
  if (MDNS.begin(MDNS_NAME)) Serial.println("mDNS: http://" MDNS_NAME ".local");
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());

  ws.onEvent(on_ws);
  server.addHandler(new PortalRedirect());
  server.addHandler(&ws);
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");
  server.onNotFound([](AsyncWebServerRequest* r) { r->redirect("http://192.168.4.1/"); });
  server.begin();
  Serial.println("HTTP + WebSocket ready");
}

void net_poll() {
  dns.processNextRequest();
  static uint32_t t = 0;
  if (millis() - t >= 1000) {
    t = millis();
    ws.cleanupClients();
  }
}

void net_broadcast(const char* msg, size_t len) {
  if (ws.count() > 0) ws.textAll(msg, len);
}

uint8_t net_clients() { return (uint8_t)ws.count(); }

bool net_take_new_client() {
  bool v = new_client;
  new_client = false;
  return v;
}
