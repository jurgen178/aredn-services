#include <cassert>
#include <cstdio>
#include <Arduino.h>
#include <SD.h>

FakeSerial Serial;
SPIClass SPI;
FakeSD SD;

#include "../SdAttachmentStorage.h"
#include "../AttachmentPromotion.h"

int main()
{
  SdAttachmentStorage storage;
  assert(!storage.mountedAtStartup());
  assert(!storage.begin());
  assert(!storage.mountedAtStartup());
  assert(!SD.formatRequested);
  assert(SD.cs == SS && SD.frequency == 4000000 && SD.pathCorrect);

  SD.mountResult = true;
  assert(!storage.begin());
  assert(SD.ended && !storage.mountedAtStartup());

  SD.ended = false;
  SD.type = CARD_SDHC;
  assert(storage.begin());
  assert(storage.mountedAtStartup() && !SD.ended);
  assert(!SD.formatRequested);

  using Result = SdAttachmentStorage::Result;
  constexpr char id[] = "0123456789abcdef0123456789abcdef";
  const uint8_t bytes[] = {1, 2, 3};
  assert(storage.beginUpload("invalid", false, 3) == Result::Invalid);
  assert(storage.beginUpload(id, true, 0) == Result::Invalid);
  assert(storage.beginUpload(id, false, SdAttachmentStorage::MAX_FILE_SIZE + 1) == Result::Invalid);
  assert(storage.beginUpload(id, true, SdAttachmentStorage::MAX_PREVIEW_SIZE + 1) == Result::Invalid);
  assert(storage.beginUpload(id, false, 3) == Result::Ok);
  assert(storage.beginUpload(id, true, 3) == Result::Busy);
  assert(storage.appendUpload(bytes, 2, 1) == Result::Invalid);
  assert(storage.appendUpload(bytes, 2, 0) == Result::Ok);
  assert(storage.appendUpload(bytes + 2, 1, 2) == Result::Ok);
  assert(storage.finishUpload() == Result::Ok);
  assert(storage.staged(id, false) && !storage.committed(id, false));
  size_t stagedSize = 0;
  assert(storage.stagedSize(id, false, stagedSize) && stagedSize == 3);
  assert(storage.beginUpload(id, false, 3) == Result::Exists);
  assert(storage.promote(id, false) && storage.committed(id, false));
  assert(storage.rollback(id, false) && storage.staged(id, false));

  assert(storage.beginUpload(id, true, 3) == Result::Ok);
  assert(storage.appendUpload(bytes, 2, 0) == Result::Ok);
  storage.abortUpload();
  assert(!storage.staged(id, true));
  assert(storage.beginUpload(id, true, 3) == Result::Ok);
  assert(storage.appendUpload(bytes, 2, 0) == Result::Ok);
  assert(storage.finishUpload() == Result::IoError);
  assert(!storage.staged(id, true));
  SD.failWrite = true;
  assert(storage.beginUpload(id, true, 3) == Result::Ok);
  assert(storage.appendUpload(bytes, 3, 0) == Result::IoError);
  storage.abortUpload();
  SD.failWrite = false;
  SD.failRename = true;
  assert(storage.beginUpload(id, true, 3) == Result::Ok);
  assert(storage.appendUpload(bytes, 3, 0) == Result::Ok);
  assert(storage.finishUpload() == Result::IoError);
  SD.failRename = false;
  assert(storage.promote(id, false));
  constexpr char other[] = "1123456789abcdef0123456789abcdef";
  assert(storage.beginUpload(other, false, 3) == Result::Ok);
  assert(storage.appendUpload(bytes, 3, 0) == Result::Ok);
  assert(storage.finishUpload() == Result::Ok);
  assert(storage.promote(other, false));
  const auto keep = AttachmentReferences::key(id);
  SD.files["/board-attachments/files/user-file.txt"] = {1};
  assert(storage.cleanup(&keep, 1, false));
  assert(storage.committed(id, false) && !storage.committed(other, false));
  assert(SD.exists("/board-attachments/files/user-file.txt"));
  assert(storage.beginUpload(other, false, 3) == Result::Ok);
  assert(storage.appendUpload(bytes, 3, 0) == Result::Ok);
  assert(storage.finishUpload() == Result::Ok);
  assert(storage.cleanup(nullptr, 0, true));
  assert(!storage.staged(other, false));

  assert(storage.beginUpload(other, false, 3) == Result::Ok);
  assert(storage.appendUpload(bytes, 3, 0) == Result::Ok);
  assert(storage.finishUpload() == Result::Ok);
  assert(storage.beginUpload(other, true, 3) == Result::Ok);
  assert(storage.appendUpload(bytes, 3, 0) == Result::Ok);
  assert(storage.finishUpload() == Result::Ok);
  AttachmentReferences::List refs;
  assert(AttachmentReferences::collect(
      "![image](attachment:1123456789abcdef0123456789abcdef)", refs));
  SD.failRenameContaining = ".preview.stage";
  AttachmentPromotion<SdAttachmentStorage> failed(storage);
  assert(!failed.prepare(refs));
  assert(failed.rollback());
  assert(storage.staged(other, false) && storage.staged(other, true));
  assert(!storage.committed(other, false));
  SD.failRenameContaining.clear();
  AttachmentPromotion<SdAttachmentStorage> promotion(storage);
  assert(promotion.prepare(refs));
  assert(storage.committed(other, false) && storage.committed(other, true));
  assert(promotion.rollback());
  assert(storage.staged(other, false) && storage.staged(other, true));

  SdAttachmentStorage missing;
  assert(missing.beginUpload(id, false, 1) == Result::Unavailable);
  AttachmentPromotion<SdAttachmentStorage> editWithoutCard(missing);
  assert(editWithoutCard.prepare(refs, &refs));
  AttachmentPromotion<SdAttachmentStorage> newWithoutCard(missing);
  assert(!newWithoutCard.prepare(refs));

  SD.files.clear();
  SdAttachmentStorage quota;
  assert(quota.begin());
  assert(quota.beginUpload(nullptr, false, 1) == Result::Invalid);
  assert(quota.beginUpload(id, false, 0) == Result::Ok);
  assert(quota.finishUpload() == Result::Ok);
  assert(quota.stagedSize(id, false, stagedSize) && stagedSize == 0);
  assert(quota.discard(id));
  assert(quota.beginUpload(id, false, SdAttachmentStorage::MAX_FILE_SIZE) == Result::Ok);
  quota.abortUpload();
  assert(quota.beginUpload(id, true, SdAttachmentStorage::MAX_PREVIEW_SIZE) == Result::Ok);
  quota.abortUpload();
  char token[33];
  for (size_t i = 0; i < SdAttachmentStorage::MAX_STAGED_PARTS; ++i)
  {
    std::snprintf(token, sizeof(token), "%032x", static_cast<unsigned>(i));
    assert(quota.beginUpload(token, false, 1) == Result::Ok);
    assert(quota.appendUpload(bytes, 1, 0) == Result::Ok);
    assert(quota.finishUpload() == Result::Ok);
  }
  constexpr char extra[] = "ffffffffffffffffffffffffffffffff";
  assert(quota.beginUpload(extra, false, 1) == Result::Full);
  std::snprintf(token, sizeof(token), "%032x", 0);
  assert(quota.discard(token));
  assert(quota.beginUpload(extra, false, 1) == Result::Ok);
  quota.abortUpload();
  assert(quota.cleanup(nullptr, 0, true));
  assert(quota.beginUpload(extra, false, 1) == Result::Ok);
  assert(quota.appendUpload(bytes, 1, 0) == Result::Ok);
  assert(quota.finishUpload() == Result::Ok);
  SD.failRemoveContaining = extra;
  assert(!quota.discard(extra));
  assert(!quota.cleanup(nullptr, 0, true));
  assert(quota.beginUpload("eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee", false, 1) == Result::Full);
  SD.failRemoveContaining.clear();
  assert(quota.cleanup(nullptr, 0, true));
  assert(quota.beginUpload(extra, false, 1) == Result::Ok);
  quota.abortUpload();
  std::puts("SD attachment storage tests passed.");
}
