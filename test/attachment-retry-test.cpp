#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include "../AttachmentRetry.h"

struct FakeFile {};
struct FakeBoard
{
  struct Message
  {
    uint32_t id;
    uint8_t priority;
    char name[33];
    char text[1025];
  };
  std::vector<Message> messages;
  bool failRead = false;
  uint32_t messageCount() const { return static_cast<uint32_t>(messages.size()); }
  bool readAtExclusive(FakeFile&, uint32_t index, Message& result)
  {
    if (failRead) return false;
    result = messages.at(index);
    return true;
  }
};

int main()
{
  FakeBoard board;
  FakeFile file;
  uint32_t id = 0;
  unsigned yields = 0;
  const auto find = [&]() {
    return findAttachmentRetry(board, file, "N0CALL", "hello", 0, id, [&]() { ++yields; });
  };
  assert(find() == AttachmentRetryResult::Missing);
  for (uint32_t i = 1; i <= 33; ++i)
    board.messages.push_back({i, 1, "other", "hello"});
  assert(find() == AttachmentRetryResult::Missing && yields == 1);
  board.messages[4] = {5, 0, "N0CALL", "hello"};
  board.messages[20] = {21, 0, "N0CALL", "hello"};
  assert(find() == AttachmentRetryResult::Found && id == 21);
  board.failRead = true;
  assert(find() == AttachmentRetryResult::Unreadable && id == 0);
  std::puts("Attachment retry tests passed.");
}
