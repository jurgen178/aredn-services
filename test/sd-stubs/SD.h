#pragma once

#include "SPI.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

constexpr int CARD_NONE = 0;
constexpr int CARD_SDHC = 3;
constexpr const char* FILE_WRITE = "w";
constexpr const char* FILE_READ = "r";

struct File
{
  std::vector<uint8_t>* data = nullptr;
  bool failWrites = false;
  bool* failReads = nullptr;
  size_t maxWriteLength = SIZE_MAX;
  bool directory = false;
  std::string filename;
  std::vector<std::string> entries;
  size_t next = 0;
  size_t position = 0;
  explicit operator bool() const { return data != nullptr || directory; }
  size_t write(const uint8_t* source, size_t length)
  {
    if (!data || failWrites || length > maxWriteLength) return 0;
    data->insert(data->end(), source, source + length);
    return length;
  }
  void flush() {}
  size_t size() const { return data ? data->size() : 0; }
  bool seek(size_t offset)
  {
    if (!data || offset > data->size()) return false;
    position = offset;
    return true;
  }
  size_t read(uint8_t* output, size_t length)
  {
    if (!data || (failReads && *failReads)) return 0;
    const size_t count = std::min(length, data->size() - position);
    std::memcpy(output, data->data() + position, count);
    position += count;
    return count;
  }
  void close() { data = nullptr; directory = false; }
  bool isDirectory() const { return directory; }
  const char* name() const { return filename.c_str(); }
  File openNextFile();
};

struct FakeSD
{
  bool mountResult = false;
  int type = CARD_NONE;
  bool ended = false;
  bool formatRequested = true;
  int cs = -1;
  uint32_t frequency = 0;
  bool pathCorrect = false;
  bool failOpen = false;
  bool failRead = false;
  size_t openCount = 0;
  bool failWrite = false;
  size_t maxWriteLength = SIZE_MAX;
  bool failRename = false;
  std::string failRenameContaining;
  std::string failRemoveContaining;
  std::map<std::string, std::vector<uint8_t>> files;
  uint64_t total = 32ULL * 1000 * 1000 * 1000;
  uint64_t used = 0;

  uint64_t totalBytes() const { return total; }
  uint64_t usedBytes() const { return used; }
  bool begin(int pin, SPIClass&, uint32_t speed, const char* path,
             uint8_t, bool format)
  {
    cs = pin;
    frequency = speed;
    pathCorrect = std::strcmp(path, "/sd") == 0;
    formatRequested = format;
    return mountResult;
  }
  int cardType() const { return type; }
  void end() { ended = true; }
  bool exists(const char* path) const { return files.count(path) != 0; }
  bool mkdir(const char* path) { files[path] = {}; return true; }
  File open(const char* path, const char* mode)
  {
    ++openCount;
    if (failOpen) return {};
    if (std::strcmp(mode, FILE_WRITE) == 0) files[path] = {};
    if (!exists(path)) return {};
    File result;
    result.data = &files[path];
    result.failWrites = failWrite;
    result.failReads = &failRead;
    result.maxWriteLength = maxWriteLength;
    result.filename = path;
    if (std::strcmp(path, "/board-attachments/staging") == 0 ||
        std::strcmp(path, "/board-attachments/files") == 0)
    {
      result.directory = true;
      const std::string prefix = std::string(path) + "/";
      for (const auto& entry : files)
        if (entry.first.compare(0, prefix.size(), prefix) == 0)
          result.entries.push_back(entry.first);
    }
    return result;
  }
  bool rename(const char* from, const char* to)
  {
    if (failRename || (!failRenameContaining.empty() &&
        std::string(from).find(failRenameContaining) != std::string::npos) ||
        !exists(from) || exists(to)) return false;
    files[to] = files[from];
    files.erase(from);
    return true;
  }
  bool remove(const char* path)
  {
    if (!failRemoveContaining.empty() &&
        std::string(path).find(failRemoveContaining) != std::string::npos) return false;
    return files.erase(path) != 0;
  }
};

extern FakeSD SD;

inline File File::openNextFile()
{
  while (directory && next < entries.size())
  {
    const std::string current = entries[next++];
    if (SD.exists(current.c_str())) return SD.open(current.c_str(), FILE_READ);
  }
  return {};
}
