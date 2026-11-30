// GPS + GSM + MQTT tracker. See README.md before wiring or flashing.
#include <Arduino.h>
#include <SoftwareSerial.h>
#include <Adafruit_FONA.h>
#include <PubSubClient.h>
#include <TinyGPS++.h>
#include <math.h>
#include "Config.h"
#include "FonaClient.h"
#include "TrackerCore.h"

#if defined(__AVR_ATmega2560__)
#define GPS_PORT Serial1
#define MODEM_PORT Serial2
#define LOG(message) Serial.println(F(message))
#elif defined(__AVR_ATmega328P__)
// Uno: UART0 is reserved for GPS. Do not send USB/Serial Monitor input.
#define GPS_PORT Serial
SoftwareSerial modemPort(kModemRx, kModemTx);
#define MODEM_PORT modemPort
#define LOG(message) do {} while (0)
#else
#error "Supported boards: Arduino Uno R3 and Mega 2560"
#endif

Adafruit_FONA modem(kModemReset);
FonaClient tcp(modem);
PubSubClient mqtt(tcp);
TinyGPSPlus gps;
tracker::Backoff retry;

enum class State : uint8_t { ConfigError, Modem, Register, Gprs, Mqtt, Online, Retry };
State state = State::Modem;
uint32_t registrationStarted = 0, lastNetworkPoll = 0, lastCommandPoll = 0;
uint32_t lastPublish = 0, lastConfigBlink = 0;
bool needNewFix = true, ledOn = false, ledAckPending = false;
char topicScratch[36];
char clientId[18];
// Keep the payload global: 2 KB Uno SRAM cannot afford large stack buffers.
char payload[176];

const char* topic(const char* suffix) {
  TRACKER_FORMAT(topicScratch, sizeof(topicScratch), "trackers/%lu/%s",
                 static_cast<unsigned long>(TRACKER_DEVICE_ID), suffix);
  return topicScratch;
}

void drainGps() {
  while (GPS_PORT.available()) {
    const char c = static_cast<char>(GPS_PORT.read());
    if (gps.encode(c) && gps.location.isUpdated()) {
      needNewFix = false;
    }
  }
}

void onMessage(char* topic, uint8_t* bytes, unsigned int length) {
  if (strcmp(topic, ::topic("led/set")) != 0) return;
  const tracker::LedCommand command = tracker::parseLed(bytes, length);
  if (command == tracker::LedCommand::Invalid) return;
  ledOn = command == tracker::LedCommand::On;
  digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
  // Do not publish from this callback: PubSubClient shares its packet buffer.
  ledAckPending = true;
}

void retryConnection() {
  // Close the transport directly so the broker emits the offline last will.
  tcp.stop();
  drainGps();
  needNewFix = true;
  retry.fail(millis());
  state = State::Retry;
  LOG("Connection lost; retry scheduled.");
}

tracker::Fix currentFix() {
  tracker::Fix fix = {};
  fix.ageMs = gps.location.age();
  fix.valid = gps.location.isValid();
  if (fix.valid) {
    const double lat = gps.location.lat(), lon = gps.location.lng();
    fix.valid = isfinite(lat) && isfinite(lon) && lat >= -90 && lat <= 90 &&
                lon >= -180 && lon <= 180;
    if (fix.valid) {
      fix.latitudeE6 = static_cast<int32_t>(lround(lat * 1000000.0));
      fix.longitudeE6 = static_cast<int32_t>(lround(lon * 1000000.0));
    }
  }
  fix.altitudeValid = gps.altitude.isValid() &&
                     gps.altitude.age() <= TRACKER_MAX_FIX_AGE_MS;
  if (fix.altitudeValid) fix.altitudeCm = gps.altitude.value();
  fix.speedValid = gps.speed.isValid() && gps.speed.age() <= TRACKER_MAX_FIX_AGE_MS;
  if (fix.speedValid) {
    const double speed = gps.speed.kmph();
    fix.speedValid = isfinite(speed) && speed >= 0 && speed < 10000;
    if (fix.speedValid) fix.speedCentiKmh = static_cast<int32_t>(lround(speed * 100));
  }
  return fix;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
#if defined(__AVR_ATmega2560__)
  Serial.begin(115200);
#endif
  GPS_PORT.begin(TRACKER_GPS_BAUD);
  MODEM_PORT.begin(TRACKER_MODEM_BAUD);
  TRACKER_FORMAT(clientId, sizeof(clientId), "tracker-%lu",
                 static_cast<unsigned long>(TRACKER_DEVICE_ID));
  mqtt.setServer(TRACKER_MQTT_HOST, TRACKER_MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setKeepAlive(60);
  mqtt.setSocketTimeout(5);
  if (!mqtt.setBufferSize(kMqttPacketBytes) ||
      strcmp(TRACKER_MQTT_HOST, "mqtt.example.invalid") == 0 ||
      strlen(TRACKER_MQTT_HOST) == 0 || strlen(TRACKER_APN) == 0 ||
      (strlen(TRACKER_MQTT_USER) == 0 && strlen(TRACKER_MQTT_PASSWORD) != 0)) {
    state = State::ConfigError;
    LOG("Configure Config.local.h (or MQTT buffer allocation failed).");
    return;
  }
  LOG("GPS/GSM tracker starting.");
}

void loop() {
  drainGps();
  const uint32_t now = millis();
  switch (state) {
    case State::ConfigError:
      if (tracker::elapsed(now, lastConfigBlink, 250)) {
        lastConfigBlink = now;
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
      }
      break;
    case State::Modem:
      LOG("Initializing modem.");
      if (!modem.begin(MODEM_PORT)) { retryConnection(); break; }
      modem.setGPRSNetworkSettings(F(TRACKER_APN), F(TRACKER_APN_USER),
                                   F(TRACKER_APN_PASSWORD));
      registrationStarted = millis();
      lastNetworkPoll = registrationStarted - kNetworkPollMs;
      state = State::Register;
      break;
    case State::Register:
      if (tracker::elapsed(now, registrationStarted, kRegistrationTimeoutMs)) {
        retryConnection(); break;
      }
      if (tracker::elapsed(now, lastNetworkPoll, kNetworkPollMs)) {
        lastNetworkPoll = now;
        const uint8_t registration = modem.getNetworkStatus();
        // Home and roaming registrations are both valid.
        if (registration == 1 || registration == 5) state = State::Gprs;
      }
      break;
    case State::Gprs:
      LOG("Enabling GPRS.");
      modem.enableGPRS(false);
      drainGps();
      if (!modem.enableGPRS(true)) { retryConnection(); break; }
      state = State::Mqtt;
      break;
    case State::Mqtt: {
      LOG("Connecting MQTT.");
      const char* user = strlen(TRACKER_MQTT_USER) ? TRACKER_MQTT_USER : nullptr;
      const char* password = user ? TRACKER_MQTT_PASSWORD : nullptr;
      if (!mqtt.connect(clientId, user, password, topic("status"), 1, true, "offline") ||
          !mqtt.subscribe(topic("led/set"), 1) ||
          !mqtt.publish(topic("status"), "online", true) ||
          !mqtt.publish(topic("led/state"), ledOn ? "on" : "off", true)) {
        retryConnection(); break;
      }
      drainGps();
      // Discard all fixes consumed during synchronous connect operations.
      gps.location.lat();  // clear TinyGPS++ isUpdated flag
      needNewFix = true;
      lastPublish = millis() - TRACKER_PUBLISH_MS;
      lastCommandPoll = millis();
      retry.reset();
      state = State::Online;
      LOG("MQTT online; waiting for a fresh GPS fix.");
      break;
    }
    case State::Online:
      if (tracker::elapsed(now, lastCommandPoll, kCommandPollMs)) {
        lastCommandPoll = now;
        if (!mqtt.loop()) { retryConnection(); break; }
        drainGps();
      }
      if (ledAckPending) {
        ledAckPending = false;
        if (!mqtt.publish(topic("led/state"), ledOn ? "on" : "off", true)) {
          retryConnection(); break;
        }
        drainGps();
      }
      if (tracker::elapsed(millis(), lastPublish, TRACKER_PUBLISH_MS)) {
        lastPublish = millis();
        const tracker::Fix fix = currentFix();
        if (needNewFix || !tracker::locationJson(payload, sizeof(payload),
                TRACKER_DEVICE_ID, fix, TRACKER_MAX_FIX_AGE_MS)) break;
        // QoS 0 and non-retained: offline clients never receive an old fix as new.
        if (!mqtt.publish(topic("location"), payload, false)) retryConnection();
      }
      break;
    case State::Retry:
      if (retry.ready(now)) state = State::Modem;
      break;
  }
  drainGps();
}
