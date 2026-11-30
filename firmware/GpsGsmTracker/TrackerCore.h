#pragma once

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(__AVR__)
#include <avr/pgmspace.h>
#define TRACKER_FORMAT(output, size, format, ...) \
  snprintf_P(output, size, PSTR(format), __VA_ARGS__)
#else
#define TRACKER_FORMAT(output, size, format, ...) \
  snprintf(output, size, format, __VA_ARGS__)
#endif

// This file is independent of Arduino so the same logic runs in host tests.
namespace tracker {

inline bool elapsed(uint32_t now, uint32_t since, uint32_t interval) {
  return static_cast<uint32_t>(now - since) >= interval;
}

class Backoff {
 public:
  Backoff(uint32_t initial = 2000, uint32_t maximum = 60000)
      : initial_(initial), maximum_(maximum), next_(initial), wait_(0), since_(0) {}
  void fail(uint32_t now) {
    since_ = now;
    wait_ = next_;
    next_ = next_ >= maximum_ / 2 ? maximum_ : next_ * 2;
  }
  bool ready(uint32_t now) const { return elapsed(now, since_, wait_); }
  uint32_t waitMs() const { return wait_; }
  void reset() { next_ = initial_; wait_ = 0; }

 private:
  uint32_t initial_, maximum_, next_, wait_, since_;
};

enum class LedCommand { Invalid, On, Off };

inline LedCommand parseLed(const uint8_t* data, unsigned int length) {
  if (data && length == 2 && memcmp(data, "on", 2) == 0) return LedCommand::On;
  if (data && length == 3 && memcmp(data, "off", 3) == 0) return LedCommand::Off;
  return LedCommand::Invalid;
}

struct Fix {
  bool valid;
  int32_t latitudeE6;
  int32_t longitudeE6;
  uint32_t ageMs;
  bool altitudeValid;
  int32_t altitudeCm;
  bool speedValid;
  int32_t speedCentiKmh;
};

inline bool fresh(const Fix& fix, uint32_t maxAge) {
  return fix.valid && fix.ageMs != UINT32_MAX && fix.ageMs <= maxAge &&
         fix.latitudeE6 >= -90000000L && fix.latitudeE6 <= 90000000L &&
         fix.longitudeE6 >= -180000000L && fix.longitudeE6 <= 180000000L;
}

// No floating-point printf support, heap allocation or locale dependency.
inline bool fixed(char* output, size_t size, int32_t value, uint8_t decimals) {
  if (!output || size == 0 || decimals > 6) return false;
  uint32_t scale = 1;
  for (uint8_t i = 0; i < decimals; ++i) scale *= 10;
  const uint32_t magnitude = value < 0
      ? static_cast<uint32_t>(-(value + 1)) + 1U
      : static_cast<uint32_t>(value);
  const int count = decimals == 0
      ? TRACKER_FORMAT(output, size, "%s%lu", value < 0 ? "-" : "",
                 static_cast<unsigned long>(magnitude))
      : TRACKER_FORMAT(output, size, "%s%lu.%0*lu", value < 0 ? "-" : "",
                 static_cast<unsigned long>(magnitude / scale), decimals,
                 static_cast<unsigned long>(magnitude % scale));
  return count >= 0 && static_cast<size_t>(count) < size;
}

inline bool locationJson(char* output, size_t size, uint32_t deviceId,
                         const Fix& fix, uint32_t maxAge) {
  if (!output || size == 0) return false;
  output[0] = '\0';
  if (!fresh(fix, maxAge)) return false;
  char lat[16], lon[16], altitude[20] = "null", speed[20] = "null";
  if (!fixed(lat, sizeof(lat), fix.latitudeE6, 6) ||
      !fixed(lon, sizeof(lon), fix.longitudeE6, 6)) return false;
  if (fix.altitudeValid && !fixed(altitude, sizeof(altitude), fix.altitudeCm, 2))
    return false;
  if (fix.speedValid && fix.speedCentiKmh >= 0 &&
      !fixed(speed, sizeof(speed), fix.speedCentiKmh, 2)) return false;
  const int count = TRACKER_FORMAT(output, size,
      "{\"deviceID\":%lu,\"latitude\":%s,\"longitude\":%s,"
      "\"altitude\":%s,\"speed\":%s,\"fixAgeMs\":%lu}",
      static_cast<unsigned long>(deviceId), lat, lon, altitude, speed,
      static_cast<unsigned long>(fix.ageMs));
  if (count < 0 || static_cast<size_t>(count) >= size) {
    output[0] = '\0';
    return false;
  }
  return true;
}
}  // namespace tracker
