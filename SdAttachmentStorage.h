#pragma once

#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include "AttachmentReferences.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

class SdAttachmentStorage
{
public:
  static constexpr size_t MAX_FILE_SIZE = 6000000;
  static constexpr size_t MAX_PREVIEW_SIZE = 32 * 1024;
  static constexpr size_t MAX_STAGED_PARTS = 64;

  enum class Result { Ok, Unavailable, Busy, Invalid, Exists, Full, IoError };

  bool begin()
  {
    mountedAtStartup_ = false;
    if (!SD.begin(SS, SPI, 4000000, "/sd", 12, false))
    {
      Serial.println("  SD attachment storage unavailable; text messages remain available");
      return false;
    }
    if (SD.cardType() == CARD_NONE)
    {
      SD.end();
      Serial.println("  No SD card found; text messages remain available");
      return false;
    }
    if ((!SD.exists("/board-attachments") && !SD.mkdir("/board-attachments")) ||
        (!SD.exists("/board-attachments/staging") && !SD.mkdir("/board-attachments/staging")) ||
        (!SD.exists("/board-attachments/files") && !SD.mkdir("/board-attachments/files")))
    {
      Serial.println("  SD attachment directories unavailable");
      SD.end();
      return false;
    }
    mountedAtStartup_ = true;
    Serial.println("  SD attachment storage mounted");
    return true;
  }

  bool mountedAtStartup() const { return mountedAtStartup_; }
  bool uploadActive() const { return uploadActive_.load(); }

  struct Stats
  {
    uint64_t cardBytes = 0;
    uint64_t freeBytes = 0;
    uint64_t attachmentBytes = 0;
    uint32_t files = 0;
    uint32_t staged = 0;
  };

  // Not thread-safe against other SD users; the caller serialises it. The first call can take
  // seconds on a large card because FatFs scans the allocation table once.
  bool refreshStats()
  {
    if (!mountedAtStartup_) return false;
    Stats next;
    next.cardBytes = SD.totalBytes();
    const uint64_t used = SD.usedBytes();
    next.freeBytes = used <= next.cardBytes ? next.cardBytes - used : 0;
    File dir = SD.open("/board-attachments/files", FILE_READ);
    if (!dir || !dir.isDirectory()) return false;
    File entry;
    unsigned visited = 0;
    while ((entry = dir.openNextFile()))
    {
      if ((++visited & 31U) == 0) delay(1);
      const char* name = entry.name();
      const char* basename = name == nullptr ? nullptr : std::strrchr(name, '/');
      if (basename != nullptr) ++basename;
      else basename = name;
      if (basename != nullptr && !entry.isDirectory())
      {
        const size_t length = std::strlen(basename);
        const auto endsWith = [&](const char* suffix)
        {
          const size_t suffixLength = std::strlen(suffix);
          return length > suffixLength && std::strcmp(basename + length - suffixLength, suffix) == 0;
        };
        if (endsWith(".data.file"))
        {
          ++next.files;
          next.attachmentBytes += entry.size();
        }
        else if (endsWith(".preview.file"))
        {
          next.attachmentBytes += entry.size();
        }
      }
      entry.close();
    }
    dir.close();
    const size_t staged = stagedCount_.load();
    next.staged = staged >= MAX_STAGED_PARTS ? MAX_STAGED_PARTS : static_cast<uint32_t>(staged);
    stats_ = next;
    return true;
  }

  const Stats& stats() const { return stats_; }

  // Compact decimal size (matching card labels) that fits an OLED value column.
  static void formatBytes(char* output, size_t length, uint64_t bytes)
  {
    if (bytes < 1000ULL) std::snprintf(output, length, "%u B", static_cast<unsigned>(bytes));
    else if (bytes < 1000000ULL)
      std::snprintf(output, length, "%.1f KB", static_cast<double>(bytes) / 1e3);
    else if (bytes < 1000000000ULL)
      std::snprintf(output, length, "%.1f MB", static_cast<double>(bytes) / 1e6);
    else std::snprintf(output, length, "%.1f GB", static_cast<double>(bytes) / 1e9);
  }

  static void formatFreeBytes(char* output, size_t length, uint64_t freeBytes, uint64_t cardBytes)
  {
    if (freeBytes >= cardBytes || freeBytes < 1000ULL)
    {
      formatBytes(output, length, freeBytes);
      return;
    }

    const uint64_t step = freeBytes < 1000000ULL ? 100ULL
        : freeBytes < 1000000000ULL ? 100000ULL : 100000000ULL;
    uint64_t displayedBytes = freeBytes - freeBytes % step;
    char freeText[32];
    char cardText[32];
    formatBytes(freeText, sizeof(freeText), displayedBytes);
    formatBytes(cardText, sizeof(cardText), cardBytes);
    // Keep occupied space visible even when the rounded card size equals the floored free size.
    if (std::strcmp(freeText, cardText) == 0 && displayedBytes >= step)
    {
      displayedBytes -= step;
    }
    formatBytes(output, length, displayedBytes);
  }

  Result beginUpload(const char* id, bool preview, size_t total)
  {
    if (!mountedAtStartup_) return Result::Unavailable;
    if (!AttachmentReferences::validId(id) || (preview && total == 0) ||
        total > (preview ? MAX_PREVIEW_SIZE : MAX_FILE_SIZE)) return Result::Invalid;
    bool expected = false;
    if (!uploadActive_.compare_exchange_strong(expected, true)) return Result::Busy;
    if (stagedCount_.load() >= MAX_STAGED_PARTS)
    {
      uploadActive_.store(false);
      return Result::Full;
    }
    char temporary[96], staged[96], final[96];
    path(temporary, sizeof(temporary), id, preview, "tmp");
    path(staged, sizeof(staged), id, preview, "stage");
    path(final, sizeof(final), id, preview, "file");
    if (SD.exists(temporary) || SD.exists(staged) || SD.exists(final))
    {
      uploadActive_.store(false);
      return Result::Exists;
    }
    uploadFile_ = SD.open(temporary, FILE_WRITE);
    if (!uploadFile_)
    {
      uploadActive_.store(false);
      return Result::IoError;
    }
    std::memcpy(uploadId_, id, sizeof(uploadId_));
    uploadPreview_ = preview;
    uploadExpected_ = total;
    uploadReceived_ = 0;
    return Result::Ok;
  }

  Result appendUpload(const uint8_t* data, size_t length, size_t offset)
  {
    if (!uploadActive_.load() || !uploadFile_ || data == nullptr || length == 0 ||
        offset != uploadReceived_ || length > uploadExpected_ - uploadReceived_)
      return Result::Invalid;
    // Work around intermittent multi-sector write failures observed with Arduino Nano ESP32
    // core 2.0.18-arduino.5. Sub-sector writes keep FatFs on the single-sector path.
    // The current upstream SD driver waits after the stop token before checking card status:
    // https://github.com/espressif/arduino-esp32/blob/master/libraries/SD/src/sd_diskio.cpp
    // Re-evaluate this workaround when the Nano core includes that change.
    constexpr size_t MAX_WRITE_PIECE = 256;
    size_t written = 0;
    while (written < length)
    {
      const size_t piece = length - written < MAX_WRITE_PIECE ? length - written : MAX_WRITE_PIECE;
      if (uploadFile_.write(data + written, piece) != piece) break;
      written += piece;
    }
    if (written != length) return Result::IoError;
    uploadReceived_ += length;
    return Result::Ok;
  }

  Result finishUpload()
  {
    if (!uploadActive_.load()) return Result::Invalid;
    const bool complete = uploadFile_ && uploadReceived_ == uploadExpected_;
    if (uploadFile_) uploadFile_.flush();
    uploadFile_.close();
    char temporary[96], staged[96];
    path(temporary, sizeof(temporary), uploadId_, uploadPreview_, "tmp");
    path(staged, sizeof(staged), uploadId_, uploadPreview_, "stage");
    const bool installed = complete && SD.rename(temporary, staged);
    if (installed) stagedCount_.fetch_add(1);
    if (!installed && SD.exists(temporary) && !SD.remove(temporary))
      Serial.println("Could not remove incomplete SD upload");
    uploadActive_.store(false);
    return installed ? Result::Ok : Result::IoError;
  }

  void abortUpload()
  {
    if (!uploadActive_.load()) return;
    uploadFile_.close();
    char temporary[96];
    path(temporary, sizeof(temporary), uploadId_, uploadPreview_, "tmp");
    if (SD.exists(temporary) && !SD.remove(temporary))
      Serial.println("Could not remove interrupted SD upload");
    uploadActive_.store(false);
  }

  bool staged(const char* id, bool preview) const
  {
    if (!mountedAtStartup_ || !AttachmentReferences::validId(id)) return false;
    char filename[96];
    path(filename, sizeof(filename), id, preview, "stage");
    return SD.exists(filename);
  }

  bool stagedSize(const char* id, bool preview, size_t& size) const
  {
    if (!staged(id, preview)) return false;
    char filename[96];
    path(filename, sizeof(filename), id, preview, "stage");
    File file = SD.open(filename, FILE_READ);
    if (!file) return false;
    size = file.size();
    file.close();
    return true;
  }

  bool committed(const char* id, bool preview) const
  {
    if (!mountedAtStartup_ || !AttachmentReferences::validId(id)) return false;
    char filename[96];
    path(filename, sizeof(filename), id, preview, "file");
    return SD.exists(filename);
  }

  bool committedSize(const char* id, bool preview, size_t& size) const
  {
    if (!mountedAtStartup_ || !AttachmentReferences::validId(id)) return false;
    char filename[96];
    path(filename, sizeof(filename), id, preview, "file");
    File file = SD.open(filename, FILE_READ);
    if (!file) return false;
    size = file.size();
    file.close();
    return true;
  }

  // The caller holds the SD mutex for this complete open/read/close operation.
  static bool readBlock(const char* filename, uint8_t* buffer, size_t length,
                        size_t offset, size_t& bytesRead)
  {
    bytesRead = 0;
    File file = SD.open(filename, FILE_READ);
    if (!file) return false;
    const bool positioned = file.seek(offset);
    bytesRead = positioned ? file.read(buffer, length) : 0;
    file.close();
    return positioned && bytesRead != 0;
  }

  bool promote(const char* id, bool preview)
  {
    if (!staged(id, preview) || committed(id, preview)) return false;
    char source[96], destination[96];
    path(source, sizeof(source), id, preview, "stage");
    path(destination, sizeof(destination), id, preview, "file");
    if (!SD.rename(source, destination)) return false;
    stagedCount_.fetch_sub(1);
    return true;
  }

  bool rollback(const char* id, bool preview)
  {
    if (!committed(id, preview) || staged(id, preview)) return false;
    char source[96], destination[96];
    path(source, sizeof(source), id, preview, "file");
    path(destination, sizeof(destination), id, preview, "stage");
    if (!SD.rename(source, destination)) return false;
    stagedCount_.fetch_add(1);
    return true;
  }

  bool discard(const char* id)
  {
    if (!mountedAtStartup_ || !AttachmentReferences::validId(id)) return false;
    bool success = true;
    for (unsigned part = 0; part < 2; ++part)
    {
      char filename[96];
      path(filename, sizeof(filename), id, part != 0, "stage");
      if (SD.exists(filename))
      {
        if (!SD.remove(filename)) success = false;
        else stagedCount_.fetch_sub(1);
      }
    }
    return success;
  }

  bool cleanup(const AttachmentReferences::Key* keys, size_t count, bool staging)
  {
    if (!mountedAtStartup_ || (count != 0 && keys == nullptr)) return false;
    const char* directory = staging ? "/board-attachments/staging" : "/board-attachments/files";
    bool success = true;
    bool removed;
    do
    {
      removed = false;
      File dir = SD.open(directory, FILE_READ);
      if (!dir || !dir.isDirectory())
      {
        if (staging) stagedCount_.store(MAX_STAGED_PARTS);
        return false;
      }
      File entry;
      unsigned visited = 0;
      while ((entry = dir.openNextFile()))
      {
        if ((++visited & 31U) == 0) delay(1);
        const char* fullName = entry.name();
        if (fullName == nullptr)
        {
          entry.close();
          success = false;
          Serial.println("Could not read SD attachment filename");
          continue;
        }
        const char* basename = std::strrchr(fullName, '/');
        basename = basename == nullptr ? fullName : basename + 1;
        char id[AttachmentReferences::ID_LENGTH + 1]{};
        const size_t nameLength = std::strlen(basename);
        const bool candidate = !entry.isDirectory() && nameLength > AttachmentReferences::ID_LENGTH;
        if (candidate) std::memcpy(id, basename, AttachmentReferences::ID_LENGTH);
        char suffix[20]{};
        if (candidate)
          std::snprintf(suffix, sizeof(suffix), "%s", basename + AttachmentReferences::ID_LENGTH);
        const bool knownSuffix = staging
            ? std::strcmp(suffix, ".data.tmp") == 0 ||
              std::strcmp(suffix, ".preview.tmp") == 0 ||
              std::strcmp(suffix, ".data.stage") == 0 ||
              std::strcmp(suffix, ".preview.stage") == 0
            : std::strcmp(suffix, ".data.file") == 0 ||
              std::strcmp(suffix, ".preview.file") == 0;
        entry.close();
        if (!candidate || !knownSuffix || !AttachmentReferences::validId(id)) continue;
        const AttachmentReferences::Key current = AttachmentReferences::key(id);
        if (!staging && count != 0 &&
            std::bsearch(&current, keys, count, sizeof(AttachmentReferences::Key),
                         AttachmentReferences::compareKeys) != nullptr) continue;
        char filename[96];
        const int length = std::snprintf(filename, sizeof(filename), "%s/%s%s", directory, id, suffix);
        if (length <= 0 || static_cast<size_t>(length) >= sizeof(filename) || !SD.remove(filename))
        {
          Serial.println("Could not remove unused SD attachment");
          success = false;
        }
        else
        {
          removed = true;
        }
      }
      dir.close();
    } while (removed);
    if (staging) stagedCount_.store(success ? 0 : MAX_STAGED_PARTS);
    return success;
  }

  static bool path(char* output, size_t length, const char* id, bool preview, const char* kind)
  {
    if (!AttachmentReferences::validId(id)) return false;
    const char* directory = std::strcmp(kind, "file") == 0 ? "files" : "staging";
    const int written = std::snprintf(output, length, "/board-attachments/%s/%s.%s.%s",
        directory, id, preview ? "preview" : "data", kind);
    return written > 0 && static_cast<size_t>(written) < length;
  }

private:
  bool mountedAtStartup_ = false;
  Stats stats_;
  std::atomic<bool> uploadActive_{false};
  std::atomic<size_t> stagedCount_{0};
  File uploadFile_;
  char uploadId_[AttachmentReferences::ID_LENGTH + 1]{};
  size_t uploadExpected_ = 0;
  size_t uploadReceived_ = 0;
  bool uploadPreview_ = false;
};
