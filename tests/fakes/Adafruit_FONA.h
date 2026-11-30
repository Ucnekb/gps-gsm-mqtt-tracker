#pragma once
#include "Arduino.h"
#include <string>
#include <vector>

class Adafruit_FONA {
 public:
  bool open = false, failRead = false;
  int queries = 0, sends = 0, failSendAt = -1;
  std::string host, incoming, outgoing;
  std::vector<uint16_t> chunks;
  uint16_t port = 0;
  bool TCPconnect(char* name, uint16_t number) {
    host = name; port = number; open = true; return true;
  }
  bool TCPclose() { open = false; return true; }
  bool TCPconnected() { return open; }
  uint16_t TCPavailable() { ++queries; return static_cast<uint16_t>(incoming.size()); }
  bool TCPread(uint8_t* output, uint16_t length) {
    if (failRead || length > incoming.size()) return false;
    memcpy(output, incoming.data(), length);
    incoming.erase(0, length);
    return true;
  }
  bool TCPsend(char* input, uint16_t length) {
    if (++sends == failSendAt) return false;
    chunks.push_back(length);
    outgoing.append(input, length);
    return true;
  }
};
