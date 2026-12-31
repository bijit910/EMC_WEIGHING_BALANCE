#pragma once
#include <stdint.h>

// Address rules, free of Arduino types so tool/test_netcheck.cpp can run them on a PC.
// Addresses are numbers in reading order: 192.168.1.5 = 0xC0A80105
constexpr bool hostIn(uint32_t ip, uint32_t mask) {
  uint32_t h = ip & ~mask, first = ip >> 24;
  return h != 0 && h != ~mask && first != 0 && first != 127 && first < 224;
}
constexpr bool validStatic(uint32_t ip, uint32_t gw, uint32_t mask) {
  uint32_t inv = ~mask;
  if (mask == 0 || (inv & (inv + 1)) != 0 || inv < 3) return false;
  return hostIn(ip, mask) && hostIn(gw, mask) && ip != gw && (ip & mask) == (gw & mask);
}
constexpr bool validApIp(uint32_t ip) {   // private range, used with a /24 mask
  bool priv = (ip >> 24) == 10 || (ip >> 20) == 0xAC1 || (ip >> 16) == 0xC0A8;
  return priv && hostIn(ip, 0xFFFFFF00);
}
