#pragma once
#include <esp_wifi_types.h>

#include "link_msg.h"

// ESP-NOW transport for LinkFrame, used by both boards. WiFi must already be
// started on channel LINK_CHANNEL (ESP-LEDs: soft AP, ESP-MOTOR: station).
// ifidx: WIFI_IF_AP on ESP-LEDs, WIFI_IF_STA on ESP-motor.
bool radio_begin(wifi_interface_t ifidx);
// Broadcasts one frame; returns false if ESP-NOW refused it.
bool radio_send(const uint8_t* data, size_t len);
// Latest valid frame received since the last call (older ones are dropped).
bool radio_take(LinkFrame& out);
// Counters for the serial log.
uint32_t radio_rx_count();
uint32_t radio_rx_bad();
uint32_t radio_tx_fail();  // esp_now_send calls that returned an error
