// Compile-time checks: it passes if it compiles.
//   g++ -std=c++17 -fsyntax-only tool/test_netcheck.cpp
// Without g++, use the ESP8266 compiler from the Arduino core:
//   ~/.arduino15/packages/esp8266/tools/xtensa-lx106-elf-gcc/*/bin/xtensa-lx106-elf-g++ -std=c++17 -fsyntax-only tool/test_netcheck.cpp
#include "../SmartScale/netcheck.h"

constexpr uint32_t ip = 0xC0A80132, gw = 0xC0A80101, mask = 0xFFFFFF00;
static_assert(validStatic(ip, gw, mask), "good config");
static_assert(!validStatic(ip, ip, mask), "same as gateway");
static_assert(!validStatic(ip, 0xC0A80201, mask), "gateway in another subnet");
static_assert(!validStatic(0xC0A801FF, gw, mask), "broadcast address");
static_assert(!validStatic(0xC0A80100, gw, mask), "network address");
static_assert(!validStatic(ip, gw, 0xFF00FF00), "mask with a hole");
static_assert(!validStatic(ip, gw, 0), "empty mask");
static_assert(validApIp(0xC0A80401) && validApIp(0x0A000001) && validApIp(0xAC100001), "private");
static_assert(!validApIp(0x08080808) && !validApIp(0xC0A804FF), "public or broadcast");
