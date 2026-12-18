#include "radio.h"

#include <Arduino.h>
#include <esp_now.h>
#include <string.h>

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static LinkFrame rx_frame;
static bool rx_new = false;
static volatile uint32_t rx_count = 0, rx_bad = 0, tx_fail = 0;
static const uint8_t kBroadcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Runs in the WiFi task: copy only.
static void on_recv(const esp_now_recv_info_t*, const uint8_t* data, int len) {
  LinkFrame f;
  if (len <= 0 || !link_decode(data, size_t(len), f)) {
    rx_bad = rx_bad + 1;
    return;
  }
  portENTER_CRITICAL(&mux);
  rx_frame = f;
  rx_new = true;
  portEXIT_CRITICAL(&mux);
  rx_count = rx_count + 1;
}

bool radio_begin(wifi_interface_t ifidx) {
  if (esp_now_init() != ESP_OK) return false;
  esp_now_register_recv_cb(on_recv);
  esp_now_peer_info_t peer;
  memset(&peer, 0, sizeof(peer));
  memcpy(peer.peer_addr, kBroadcast, 6);
  peer.channel = 0;  // current channel = LINK_CHANNEL
  peer.ifidx = ifidx;
  peer.encrypt = false;
  return esp_now_add_peer(&peer) == ESP_OK;
}

bool radio_send(const uint8_t* data, size_t len) {
  bool ok = esp_now_send(kBroadcast, data, len) == ESP_OK;
  if (!ok) tx_fail = tx_fail + 1;
  return ok;
}

bool radio_take(LinkFrame& out) {
  bool got = false;
  portENTER_CRITICAL(&mux);
  if (rx_new) {
    out = rx_frame;
    rx_new = false;
    got = true;
  }
  portEXIT_CRITICAL(&mux);
  return got;
}

uint32_t radio_rx_count() { return rx_count; }
uint32_t radio_rx_bad() { return rx_bad; }
uint32_t radio_tx_fail() { return tx_fail; }
