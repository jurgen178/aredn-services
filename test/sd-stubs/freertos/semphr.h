#pragma once

struct FakeMutex
{
  bool available = true;
  bool held = false;
  bool availableAfterWait = false;
};

using SemaphoreHandle_t = FakeMutex*;
inline int xSemaphoreTake(SemaphoreHandle_t mutex, int wait)
{
  if (!mutex->available && wait > 0 && mutex->availableAfterWait)
    mutex->available = true;
  if (!mutex->available || mutex->held) return 0;
  mutex->held = true;
  return 1;
}
inline void xSemaphoreGive(SemaphoreHandle_t mutex) { mutex->held = false; }
