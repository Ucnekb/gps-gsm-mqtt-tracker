// Exercise the actual pinned TinyGPSPlus parser with synthetic NMEA input.
#include <TinyGPS++.h>
#include "TrackerCore.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string>

static uint32_t clockMs = 0;
unsigned long millis() { return clockMs; }

static void sentence(TinyGPSPlus& gps, const char* body, bool corrupt = false) {
  uint8_t checksum = 0;
  for (const char* p = body; *p; ++p) checksum ^= static_cast<uint8_t>(*p);
  if (corrupt) checksum ^= 1;
  char ending[8];
  snprintf(ending, sizeof(ending), "*%02X\r\n", checksum);
  const std::string wire = std::string("$") + body + ending;
  for (char byte : wire) gps.encode(byte);
}

int main() {
  TinyGPSPlus gps;
  assert(!gps.location.isValid() && gps.location.age() == UINT32_MAX);
  clockMs = 100;
  sentence(gps, "GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W");
  assert(gps.location.isValid() && gps.location.isUpdated());
  assert(fabs(gps.location.lat() - 48.1173) < 0.000001);
  assert(fabs(gps.location.lng() - 11.516666667) < 0.000001);
  assert(!gps.location.isUpdated());
  assert(fabs(gps.speed.kmph() - 41.4848) < 0.001);
  clockMs = 200;
  sentence(gps, "GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,");
  assert(gps.location.isUpdated() && gps.altitude.isValid());
  assert(gps.altitude.value() == 54540);
  gps.location.lat();  // Firmware clears this flag after reconnecting.
  clockMs = 1200;
  sentence(gps, "GPRMC,123520,V,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W");
  assert(!gps.location.isUpdated() && gps.location.age() == 1000);
  sentence(gps, "GPRMC,123521,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W", true);
  assert(!gps.location.isUpdated() && gps.location.age() == 1000);
  clockMs = 6201;
  tracker::Fix fix = {true, 48117300, 11516667, gps.location.age(), false, 0, false, 0};
  assert(!tracker::fresh(fix, 5000));
  sentence(gps, "GNRMC,123526,A,4807.038,S,01131.000,W,022.4,084.4,230394,003.1,W");
  assert(gps.location.isUpdated() && gps.location.age() == 0);
  assert(gps.location.lat() < 0 && gps.location.lng() < 0);
  puts("PASS: real NMEA parser, RMC/GGA/GN, checksum rejection, no-fix and aging semantics");
}
