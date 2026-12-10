#pragma once

#include "FreeRTOS.h"

struct FakeDeferredTask
{
  void (*function)(void*) = nullptr;
  void* argument = nullptr;
};

inline FakeDeferredTask& deferredTask()
{
  static FakeDeferredTask task;
  return task;
}

inline int xTaskCreatePinnedToCore(void (*function)(void*), const char*, unsigned,
                                   void* argument, unsigned, void*, int)
{
  deferredTask() = {function, argument};
  return pdPASS;
}

inline void vTaskDelete(void*) {}

inline void runDeferredTask()
{
  const FakeDeferredTask task = deferredTask();
  deferredTask() = {};
  if (task.function) task.function(task.argument);
}
