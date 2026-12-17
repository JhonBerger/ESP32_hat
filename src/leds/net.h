#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

// Starts the access point, captive portal, static page and WebSocket /ws.
// Parsed commands (struct Command) are pushed into q from the network task.
void net_begin(QueueHandle_t q);
// Must be called from loop(): serves DNS and cleans up dead WebSocket clients.
void net_poll();
void net_broadcast(const char* msg, size_t len);
uint8_t net_clients();
// True once after a client connected; loop() then sends a full snapshot.
bool net_take_new_client();
