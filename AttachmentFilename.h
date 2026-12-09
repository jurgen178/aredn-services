#pragma once

#include <cstddef>
#include <string>

namespace AttachmentFilename
{
// Keep headers bounded even when a client supplies its own name parameter.
constexpr size_t MAX_NAME_BYTES = 320;

inline std::string disposition(const char* requested, const char* fallback, bool inlineImage)
{
  std::string name;
  for (size_t i = 0; requested[i] != '\0' && name.size() < MAX_NAME_BYTES;)
  {
    const unsigned char c = static_cast<unsigned char>(requested[i]);
    size_t count = 1;
    if (c >= 0xc2 && c <= 0xdf) count = 2;
    else if (c >= 0xe0 && c <= 0xef) count = 3;
    else if (c >= 0xf0 && c <= 0xf4) count = 4;
    else if (c >= 0x80) { name += '_'; ++i; continue; }

    bool valid = true;
    for (size_t j = 1; j < count; ++j)
    {
      const unsigned char next = static_cast<unsigned char>(requested[i + j]);
      if (next < 0x80 || next > 0xbf) { valid = false; break; }
      if (j == 1 && ((c == 0xe0 && next < 0xa0) || (c == 0xed && next > 0x9f) ||
                     (c == 0xf0 && next < 0x90) || (c == 0xf4 && next > 0x8f)))
        valid = false;
    }
    if (!valid) { name += '_'; ++i; continue; }
    if (name.size() + count > MAX_NAME_BYTES) break;
    if (count == 1 && (c < 0x20 || c == 0x7f || c == '/' || c == '\\' || c == '"'))
      name += '_';
    else
      name.append(requested + i, count);
    i += count;
  }
  if (name.empty() || name == "." || name == "..") name = fallback;

  std::string ascii;
  std::string encoded;
  static const char hex[] = "0123456789ABCDEF";
  for (unsigned char c : name)
  {
    const bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
    ascii += (safe || c == ' ') ? static_cast<char>(c) : '_';
    if (safe) encoded += static_cast<char>(c);
    else
    {
      encoded += '%';
      encoded += hex[c >> 4];
      encoded += hex[c & 15];
    }
  }
  return std::string(inlineImage ? "inline" : "attachment") +
         "; filename=\"" + ascii + "\"; filename*=UTF-8''" + encoded;
}
}
