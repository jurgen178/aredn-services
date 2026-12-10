#pragma once

#include <ESPAsyncWebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "SdAttachmentStorage.h"

class SdAttachmentResponse : public AsyncAbstractResponse
{
public:
  SdAttachmentResponse(const char* contentType, size_t size, const char* filename,
                       SemaphoreHandle_t mutex)
    : filename_(filename), mutex_(mutex)
  {
    _code = 200;
    _contentType = contentType;
    _contentLength = size;
  }

  // The webserver closes a failed source on its next callback, outside _fillBuffer.
  bool _sourceValid() const override { return !failed_; }

  size_t _fillBuffer(uint8_t* buffer, size_t length) override
  {
    if (length == 0) return 0;
    // Let brief SD operations finish without restarting a large transfer.
    if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(50)) != pdTRUE)
    {
      // Some webserver versions cannot safely retry before sending the headers.
      failed_ = true;
      return RESPONSE_TRY_AGAIN;
    }
    size_t bytesRead = 0;
    const bool read = SdAttachmentStorage::readBlock(
        filename_.c_str(), buffer, length, offset_, bytesRead);
    xSemaphoreGive(mutex_);
    if (!read)
    {
      Serial.println("Could not read SD attachment during transfer");
      failed_ = true;
      return RESPONSE_TRY_AGAIN;
    }
    offset_ += bytesRead;
    return bytesRead;
  }

private:
  String filename_;
  SemaphoreHandle_t mutex_;
  size_t offset_ = 0;
  bool failed_ = false;
};
