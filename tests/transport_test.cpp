#include "FonaClient.h"
#include <assert.h>
#include <stdio.h>
#include <string>

int main() {
  Adafruit_FONA modem;
  FonaClient client(modem);
  assert(!client.connect(nullptr, 1883));
  assert(!client.connect(std::string(40, 'a').c_str(), 1883));
  assert(client.connect(std::string(39, 'a').c_str(), 1883));
  assert(modem.host.size() == 39);
  assert(client.connect(IPAddress(192, 0, 2, 1), 1883));
  assert(modem.host == "192.0.2.1" && modem.port == 1883);
  modem.incoming = "abc";
  assert(client.available() == 3);
  const int queries = modem.queries;
  assert(client.peek() == 'a' && client.peek() == 'a');
  assert(client.read() == 'a');
  assert(modem.queries == queries);
  uint8_t data[8];
  assert(client.read(data, sizeof(data)) == 2 && data[0] == 'b' && data[1] == 'c');
  assert(client.read() == -1);
  assert(client.read(nullptr, 4) == 0);
  modem.incoming = std::string(40, 'x');
  assert(client.available() == 32);
  assert(client.read(data, sizeof(data)) == 8);
  client.flush();
  assert(client.available() == 24);
  client.stop();
  assert(!client.connected());
  modem.incoming = "q";
  modem.failRead = true;
  assert(client.available() == 0);
  modem.failRead = false;
  assert(client.available() == 1 && client.read() == 'q');
  std::string large(300, 'z');
  assert(client.write(reinterpret_cast<const uint8_t*>(large.data()), large.size()) == 300);
  assert(modem.chunks.size() == 3 && modem.chunks[0] == 128 && modem.chunks[2] == 44);
  assert(modem.outgoing == large);
  modem.failSendAt = modem.sends + 2;
  assert(client.write(reinterpret_cast<const uint8_t*>(large.data()), large.size()) == 128);
  assert(client.write(nullptr, 3) == 0);
  puts("PASS: FONA host bounds, IPv4, caching, peek/read/flush/stop and failed/partial writes");
}
