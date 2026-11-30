#include "TrackerCore.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

int main() {
  using namespace tracker;
  assert(!elapsed(4, UINT32_MAX - 5, 11));
  assert(elapsed(5, UINT32_MAX - 5, 11));
  assert(elapsed(1234, 1234, 0));

  Backoff retry;
  const uint32_t waits[] = {2000, 4000, 8000, 16000, 32000, 60000, 60000};
  for (uint32_t wait : waits) {
    retry.fail(UINT32_MAX - 1000);
    assert(retry.waitMs() == wait);
    assert(!retry.ready(static_cast<uint32_t>(UINT32_MAX - 1000 + wait - 1)));
    assert(retry.ready(static_cast<uint32_t>(UINT32_MAX - 1000 + wait)));
  }
  retry.reset();
  retry.fail(0);
  assert(retry.waitMs() == 2000);
  puts("PASS: rollover-safe scheduling, capped backoff and reset");

  const uint8_t on[] = {'o', 'n'};  // No trailing NUL, as in an MQTT callback.
  const uint8_t off[] = {'o', 'f', 'f', '!'};
  assert(parseLed(on, 2) == LedCommand::On);
  assert(parseLed(off, 3) == LedCommand::Off);
  assert(parseLed(off, 4) == LedCommand::Invalid);
  assert(parseLed(on, 1) == LedCommand::Invalid);
  assert(parseLed(nullptr, 0) == LedCommand::Invalid);
  assert(parseLed(reinterpret_cast<const uint8_t*>("ON"), 2) == LedCommand::Invalid);
  puts("PASS: exact length-checked commands, missing terminator and malformed payloads");

  char number[24];
  assert(fixed(number, sizeof(number), -1, 6) && strcmp(number, "-0.000001") == 0);
  assert(fixed(number, sizeof(number), INT32_MIN, 2) &&
         strcmp(number, "-21474836.48") == 0);
  assert(fixed(number, sizeof(number), 0, 6) && strcmp(number, "0.000000") == 0);
  assert(!fixed(number, 4, 12345, 0));
  assert(!fixed(number, sizeof(number), 1, 7));

  Fix fix = {true, 48117300, 11516667, 20, true, 54540, true, 4148};
  char json[200];
  assert(locationJson(json, sizeof(json), 741, fix, 5000));
  assert(strcmp(json, "{\"deviceID\":741,\"latitude\":48.117300,\"longitude\":11.516667,"
                      "\"altitude\":545.40,\"speed\":41.48,\"fixAgeMs\":20}") == 0);
  const size_t length = strlen(json);
  char boundary[200];
  assert(locationJson(boundary, length + 1, 741, fix, 5000));
  assert(!locationJson(boundary, length, 741, fix, 5000) && boundary[0] == '\0');
  fix.valid = false;
  assert(!locationJson(json, sizeof(json), 741, fix, 5000));
  fix.valid = true;
  fix.ageMs = UINT32_MAX;
  assert(!fresh(fix, 5000));
  fix.ageMs = 5001;
  assert(!fresh(fix, 5000));
  fix.ageMs = 5000;
  assert(fresh(fix, 5000));
  fix.latitudeE6 = 90000001;
  assert(!fresh(fix, 5000));
  fix.latitudeE6 = -90000000;
  fix.longitudeE6 = -180000000;
  fix.altitudeValid = false;
  fix.speedValid = false;
  assert(locationJson(json, sizeof(json), 999999999, fix, 5000));
  assert(strstr(json, "\"altitude\":null,\"speed\":null") != nullptr);
  assert(strstr(json, "-90.000000") != nullptr);
  fix.latitudeE6 = 0;
  fix.longitudeE6 = 0;
  assert(fresh(fix, 5000));  // The equator/prime meridian is a real position.
  fix.speedValid = true;
  fix.speedCentiKmh = -1;
  assert(locationJson(json, sizeof(json), 741, fix, 5000));
  assert(strstr(json, "\"speed\":null") != nullptr);
  puts("PASS: fixed point, JSON bounds, no/stale/invalid fix, null fields and zero coordinates");
  puts("All core tests passed.");
}
