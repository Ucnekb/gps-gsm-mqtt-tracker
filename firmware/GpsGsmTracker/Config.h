#pragma once

// Copy Config.example.h to Config.local.h. The latter is ignored by Git.
#if defined(__has_include)
#if __has_include("Config.local.h")
#include "Config.local.h"
#endif
#endif

#ifndef TRACKER_DEVICE_ID
#define TRACKER_DEVICE_ID 741UL
#endif
#ifndef TRACKER_APN
#define TRACKER_APN "internet"
#endif
#ifndef TRACKER_APN_USER
#define TRACKER_APN_USER ""
#endif
#ifndef TRACKER_APN_PASSWORD
#define TRACKER_APN_PASSWORD ""
#endif
#ifndef TRACKER_MQTT_HOST
#define TRACKER_MQTT_HOST "mqtt.example.invalid"
#endif
#ifndef TRACKER_MQTT_PORT
#define TRACKER_MQTT_PORT 1883
#endif
#ifndef TRACKER_MQTT_USER
#define TRACKER_MQTT_USER ""
#endif
#ifndef TRACKER_MQTT_PASSWORD
#define TRACKER_MQTT_PASSWORD ""
#endif
#ifndef TRACKER_PUBLISH_MS
#define TRACKER_PUBLISH_MS 10000UL
#endif
#ifndef TRACKER_MAX_FIX_AGE_MS
#define TRACKER_MAX_FIX_AGE_MS 5000UL
#endif
#ifndef TRACKER_GPS_BAUD
#define TRACKER_GPS_BAUD 9600UL
#endif
#ifndef TRACKER_MODEM_BAUD
#define TRACKER_MODEM_BAUD 4800UL
#endif

constexpr uint8_t kModemReset = 4;
constexpr uint8_t kModemRx = 10;  // MCU RX <- modem TX (Uno only)
constexpr uint8_t kModemTx = 11;  // MCU TX -> modem RX (Uno only)
constexpr uint16_t kMqttPacketBytes = 256;
constexpr uint32_t kRegistrationTimeoutMs = 90000UL;
constexpr uint32_t kNetworkPollMs = 3000UL;
constexpr uint32_t kCommandPollMs = 250UL;

static_assert(TRACKER_DEVICE_ID > 0 && TRACKER_DEVICE_ID <= 999999999UL,
              "Device ID must be between 1 and 999999999");
static_assert(sizeof(TRACKER_MQTT_HOST) <= 40, "FONA host limit: 39 characters");
static_assert(TRACKER_PUBLISH_MS >= 1000 && TRACKER_PUBLISH_MS < 0x80000000UL,
              "Publish interval must be 1000..2147483647 ms");
static_assert(TRACKER_MAX_FIX_AGE_MS > 0 && TRACKER_MAX_FIX_AGE_MS <= 60000,
              "Fix age must be 1..60000 ms");
static_assert(TRACKER_MQTT_PORT > 0 && TRACKER_MQTT_PORT <= 65535,
              "Invalid MQTT port");
// Includes MQTT CONNECT header, client ID, will topic/payload and credentials.
static_assert(sizeof(TRACKER_MQTT_USER) + sizeof(TRACKER_MQTT_PASSWORD) + 100
                  <= kMqttPacketBytes,
              "MQTT credentials exceed the packet buffer");
