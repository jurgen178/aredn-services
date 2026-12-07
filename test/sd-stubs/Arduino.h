#pragma once

#include <cstdint>

struct FakeSerial
{
  void println(const char*) {}
};

extern FakeSerial Serial;
inline void delay(unsigned long) {}
