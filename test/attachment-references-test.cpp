#include <cassert>
#include <cstdio>
#include "../AttachmentReferences.h"

int main()
{
  using namespace AttachmentReferences;
  constexpr char a[] = "0123456789abcdef0123456789abcdef";
  constexpr char b[] = "1123456789abcdef0123456789abcdef";
  assert(validId(a));
  assert(!validId("abc"));
  assert(!validId("0123456789ABCDEF0123456789abcdef"));
  List list;
  assert(collect("Text without attachments", list) && list.count == 0);
  assert(collect("![one](attachment:0123456789abcdef0123456789abcdef)\n"
                 "[again](attachment:0123456789abcdef0123456789abcdef)\n"
                 "[two](attachment:1123456789abcdef0123456789abcdef)", list));
  assert(list.count == 2 && std::strcmp(list.ids[0], a) == 0 &&
         std::strcmp(list.ids[1], b) == 0);
  assert(collect("[bad](attachment:0123)", list) && list.count == 0);
  assert(collect("[bad](attachment:0123456789abcdef0123456789abcdef0)", list) && list.count == 0);
  assert(!collect("(attachment:00000000000000000000000000000000)"
                  "(attachment:10000000000000000000000000000000)"
                  "(attachment:20000000000000000000000000000000)"
                  "(attachment:30000000000000000000000000000000)"
                  "(attachment:40000000000000000000000000000000)", list));
  const Key first = key(a);
  const Key second = key(b);
  assert(compareKeys(&first, &first) == 0);
  assert(compareKeys(&first, &second) < 0);
  std::puts("Attachment reference tests passed.");
}
