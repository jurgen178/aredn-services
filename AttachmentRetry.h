#pragma once

#include <cstdint>
#include <cstring>

enum class AttachmentRetryResult { Found, Missing, Unreadable };

template <typename Board, typename FileType, typename Yield>
AttachmentRetryResult findAttachmentRetry(Board& board, FileType& file,
                                           const char* name, const char* text,
                                           uint8_t priority, uint32_t& id, Yield yield)
{
  id = 0;
  for (uint32_t i = board.messageCount(); i > 0; --i)
  {
    typename Board::Message existing{};
    if (!board.readAtExclusive(file, i - 1, existing))
      return AttachmentRetryResult::Unreadable;
    if (existing.priority == priority && std::strcmp(existing.name, name) == 0 &&
        std::strcmp(existing.text, text) == 0)
    {
      id = existing.id;
      return AttachmentRetryResult::Found;
    }
    if ((i & 31U) == 0) yield();
  }
  return AttachmentRetryResult::Missing;
}
