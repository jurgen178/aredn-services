#pragma once

#include <ESPAsyncWebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <atomic>
#include <new>
#include "SdAttachmentStorage.h"

class SdAttachmentResponse : public AsyncAbstractResponse
{
public:
  // The caller holds the SD mutex and passes a file positioned at the start.
  SdAttachmentResponse(const char* contentType, size_t size, File file,
                       SemaphoreHandle_t mutex)
    : reader_(new (std::nothrow) Reader{file, mutex})
  {
    _code = 200;
    _contentType = contentType;
    _contentLength = size;
    if (reader_ != nullptr) activeReaders().fetch_add(1);
  }

  bool ready() const { return reader_ != nullptr; }
  static size_t activeTransfers() { return activeReaders().load(); }

  ~SdAttachmentResponse() override
  {
    if (reader_ == nullptr) return;
    if (xSemaphoreTake(reader_->mutex, 0) == pdTRUE)
    {
      closeReader(reader_);
      return;
    }
    if (xTaskCreatePinnedToCore(closeReaderTask, "sdReaderClose", 4096, reader_,
                                1, nullptr, 1) == pdPASS) return;
    Serial.println("Could not start SD reader cleanup task");
    if (xSemaphoreTake(reader_->mutex, portMAX_DELAY) == pdTRUE)
      closeReader(reader_);
    else
      Serial.println("Could not close SD attachment reader");
  }

  // The webserver closes a failed source on its next callback, outside _fillBuffer.
  bool _sourceValid() const override
  {
    return !failed_ && (reader_ != nullptr || offset_ == _contentLength);
  }

  size_t _fillBuffer(uint8_t* buffer, size_t length) override
  {
    if (length == 0 || offset_ == _contentLength) return 0;
    if (length > _contentLength - offset_) length = _contentLength - offset_;
    // Let brief SD operations finish without restarting a large transfer.
    if (xSemaphoreTake(reader_->mutex, pdMS_TO_TICKS(50)) != pdTRUE)
    {
      // RESPONSE_TRY_AGAIN leaves the response open for the next async callback.
      return RESPONSE_TRY_AGAIN;
    }
    const size_t bytesRead = reader_->file.read(buffer, length);
    if (bytesRead == 0)
    {
      xSemaphoreGive(reader_->mutex);
      if (++readFailures_ <= MAX_READ_RETRIES) return RESPONSE_TRY_AGAIN;
      Serial.println("Could not read SD attachment during transfer");
      failed_ = true;
      return RESPONSE_TRY_AGAIN;
    }
    readFailures_ = 0;
    offset_ += bytesRead;
    if (offset_ == _contentLength)
    {
      closeReader(reader_);
      reader_ = nullptr;
    }
    else xSemaphoreGive(reader_->mutex);
    return bytesRead;
  }

private:
  static constexpr uint8_t MAX_READ_RETRIES = 3;

  struct Reader
  {
    File file;
    SemaphoreHandle_t mutex;
  };

  static std::atomic<size_t>& activeReaders()
  {
    static std::atomic<size_t> count{0};
    return count;
  }

  // The caller holds the mutex; close the file before allowing cleanup to run.
  static void closeReader(Reader* reader)
  {
    const SemaphoreHandle_t mutex = reader->mutex;
    reader->file.close();
    activeReaders().fetch_sub(1);
    xSemaphoreGive(mutex);
    delete reader;
  }

  static void closeReaderTask(void* argument)
  {
    Reader* reader = static_cast<Reader*>(argument);
    if (xSemaphoreTake(reader->mutex, portMAX_DELAY) == pdTRUE)
      closeReader(reader);
    else
      Serial.println("Could not close SD attachment reader");
    vTaskDelete(nullptr);
  }

  Reader* reader_;
  size_t offset_ = 0;
  uint8_t readFailures_ = 0;
  bool failed_ = false;
};
