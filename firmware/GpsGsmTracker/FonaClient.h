#pragma once

#include <Arduino.h>
#include <Client.h>
#include <Adafruit_FONA.h>
#include "TrackerCore.h"

// Arduino Client adapter: FONA owns TCP, PubSubClient owns MQTT.
// Incoming bytes are cached to avoid an AT query for every MQTT byte.
class FonaClient : public Client {
 public:
  explicit FonaClient(Adafruit_FONA& modem) : modem_(modem) {}
  using Print::write;

  int connect(const char* host, uint16_t port) override {
    if (!host || strlen(host) > 39) return 0;
    char hostname[40];
    memcpy(hostname, host, strlen(host) + 1);
    offset_ = count_ = 0;
    return modem_.TCPconnect(hostname, port) ? 1 : 0;
  }
  int connect(IPAddress address, uint16_t port) override {
    char host[16];
    TRACKER_FORMAT(host, sizeof(host), "%u.%u.%u.%u", address[0], address[1],
             address[2], address[3]);
    return connect(host, port);
  }
  size_t write(uint8_t value) override { return write(&value, 1); }
  size_t write(const uint8_t* data, size_t length) override {
    if (!data) return 0;
    size_t sent = 0;
    while (sent < length) {
      const uint16_t chunk = static_cast<uint16_t>(
          length - sent > 128 ? 128 : length - sent);
      if (!modem_.TCPsend(reinterpret_cast<char*>(
              const_cast<uint8_t*>(data + sent)), chunk)) break;
      sent += chunk;
    }
    return sent;
  }
  int available() override {
    if (offset_ < count_) return count_ - offset_;
    offset_ = count_ = 0;
    uint16_t length = modem_.TCPavailable();
    if (length > sizeof(input_)) length = sizeof(input_);
    if (length && modem_.TCPread(input_, length)) count_ = length;
    return count_;
  }
  int read() override { return available() ? input_[offset_++] : -1; }
  int read(uint8_t* output, size_t length) override {
    if (!output || length == 0) return 0;
    const int waiting = available();
    if (waiting == 0) return -1;
    if (length > static_cast<size_t>(waiting)) length = waiting;
    memcpy(output, input_ + offset_, length);
    offset_ += static_cast<uint16_t>(length);
    return static_cast<int>(length);
  }
  int peek() override { return available() ? input_[offset_] : -1; }
  void flush() override {}  // Writes are synchronous; do not discard input.
  void stop() override {
    modem_.TCPclose();
    offset_ = count_ = 0;
  }
  uint8_t connected() override {
    return offset_ < count_ || modem_.TCPconnected();
  }
  operator bool() override { return connected(); }

 private:
  Adafruit_FONA& modem_;
  uint8_t input_[32];
  uint16_t offset_ = 0;
  uint16_t count_ = 0;
};
