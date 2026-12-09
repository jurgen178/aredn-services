#pragma once

#include <cstddef>
#include <cstring>

namespace AttachmentReferences
{
constexpr size_t MAX_ATTACHMENTS = 4;
constexpr size_t ID_LENGTH = 32;

struct List
{
  size_t count = 0;
  char ids[MAX_ATTACHMENTS][ID_LENGTH + 1]{};
};

struct Key
{
  unsigned char bytes[ID_LENGTH / 2];
};

inline bool validId(const char* id)
{
  if (id == nullptr || std::strlen(id) != ID_LENGTH) return false;
  for (size_t i = 0; i < ID_LENGTH; ++i)
  {
    if (!((id[i] >= '0' && id[i] <= '9') || (id[i] >= 'a' && id[i] <= 'f')))
      return false;
  }
  return true;
}

inline bool collect(const char* text, List& list)
{
  list = List{};
  if (text == nullptr) return false;
  const char* cursor = text;
  constexpr char PREFIX[] = "(attachment:";
  while ((cursor = std::strstr(cursor, PREFIX)) != nullptr)
  {
    cursor += sizeof(PREFIX) - 1;
    bool valid = true;
    for (size_t i = 0; i < ID_LENGTH; ++i)
    {
      if (cursor[i] == '\0' ||
          !((cursor[i] >= '0' && cursor[i] <= '9') ||
            (cursor[i] >= 'a' && cursor[i] <= 'f')))
      {
        valid = false;
        break;
      }
    }
    if (!valid || cursor[ID_LENGTH] != ')') continue;
    bool found = false;
    for (size_t i = 0; i < list.count; ++i)
    {
      if (std::strncmp(cursor, list.ids[i], ID_LENGTH) == 0) found = true;
    }
    if (!found)
    {
      if (list.count == MAX_ATTACHMENTS) return false;
      std::memcpy(list.ids[list.count], cursor, ID_LENGTH);
      list.ids[list.count][ID_LENGTH] = '\0';
      ++list.count;
    }
    cursor += ID_LENGTH + 1;
  }
  return true;
}

inline Key key(const char* id)
{
  Key result{};
  for (size_t i = 0; i < ID_LENGTH / 2; ++i)
  {
    const auto digit = [](char value) -> unsigned char
    {
      return static_cast<unsigned char>(value <= '9' ? value - '0' : value - 'a' + 10);
    };
    result.bytes[i] = static_cast<unsigned char>((digit(id[i * 2]) << 4) |
                                                 digit(id[i * 2 + 1]));
  }
  return result;
}

inline int compareKeys(const void* left, const void* right)
{
  return std::memcmp(static_cast<const Key*>(left)->bytes,
                     static_cast<const Key*>(right)->bytes, sizeof(Key));
}
}
