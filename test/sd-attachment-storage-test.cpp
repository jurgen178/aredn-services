#include <cassert>
#include <cstdio>
#include <Arduino.h>
#include <SD.h>

FakeSerial Serial;
SPIClass SPI;
FakeSD SD;

#include "../SdAttachmentStorage.h"
#include "../SdAttachmentResponse.h"
#include "../AttachmentPromotion.h"
#include "../AttachmentFilename.h"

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
  assert(SdAttachmentStorage::MAX_FILE_SIZE == 6 * 1000 * 1000);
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
  const char* dataPath = "/board-attachments/files/0123456789abcdef0123456789abcdef.data.file";
  uint8_t block[2]{};
  FakeMutex mutex;
  {
    SdAttachmentResponse response("application/octet-stream", 3, SD.open(dataPath, FILE_READ), &mutex);
    assert(response.ready() && SdAttachmentResponse::activeTransfers() == 1);
    assert(response._fillBuffer(block, sizeof(block)) == 2);
    assert(!mutex.held && block[0] == 1 && block[1] == 2);
    assert(response._fillBuffer(block, sizeof(block)) == 1 && block[0] == 3);
    assert(SdAttachmentResponse::activeTransfers() == 0);
    assert(response._fillBuffer(block, sizeof(block)) == 0);
  }
  {
    SdAttachmentResponse brieflyBusy("application/octet-stream", 3, SD.open(dataPath, FILE_READ), &mutex);
    mutex.available = false;
    assert(brieflyBusy._fillBuffer(block, sizeof(block)) == RESPONSE_TRY_AGAIN);
    assert(brieflyBusy._sourceValid() && !mutex.held);
    mutex.available = true;
    assert(brieflyBusy._fillBuffer(block, sizeof(block)) == 3);
    assert(block[0] == 1 && block[1] == 2 && block[2] == 3);
  }
  assert(SdAttachmentResponse::activeTransfers() == 0);
  {
    SdAttachmentResponse interrupted("application/octet-stream", 3, SD.open(dataPath, FILE_READ), &mutex);
    assert(interrupted._fillBuffer(block, 1) == 1);
    SD.failRead = true;
    assert(interrupted._fillBuffer(block, sizeof(block)) == RESPONSE_TRY_AGAIN);
    assert(interrupted._sourceValid() && !mutex.held);
    SD.failRead = false;
    assert(interrupted._fillBuffer(block, sizeof(block)) == 2);
    assert(block[0] == 2 && block[1] == 3);
    assert(SdAttachmentResponse::activeTransfers() == 0);
  }
  {
    SdAttachmentResponse unreadable("application/octet-stream", 3, SD.open(dataPath, FILE_READ), &mutex);
    SD.failRead = true;
    for (unsigned attempt = 0; attempt < 4; ++attempt)
    {
      assert(unreadable._fillBuffer(block, sizeof(block)) == RESPONSE_TRY_AGAIN);
      assert(unreadable._sourceValid() == (attempt < 3));
      assert(!mutex.held);
    }
    SD.failRead = false;
  }
  assert(SdAttachmentResponse::activeTransfers() == 0);
  {
    SdAttachmentResponse busy("application/octet-stream", 3, SD.open(dataPath, FILE_READ), &mutex);
    assert(busy._fillBuffer(block, 1) == 1);
    mutex.available = false;
    assert(busy._fillBuffer(block, sizeof(block)) == RESPONSE_TRY_AGAIN);
    assert(busy._sourceValid() && !mutex.held);
  }
  assert(SdAttachmentResponse::activeTransfers() == 1);
  assert(deferredTask().function != nullptr);
  mutex.available = true;
  runDeferredTask();
  assert(SdAttachmentResponse::activeTransfers() == 0 && !mutex.held);
  {
    SdAttachmentResponse first("application/octet-stream", 3, SD.open(dataPath, FILE_READ), &mutex);
    SdAttachmentResponse second("application/octet-stream", 3, SD.open(dataPath, FILE_READ), &mutex);
    assert(SdAttachmentResponse::activeTransfers() == 2);
    assert(first._fillBuffer(block, sizeof(block)) == 2);
    assert(first._fillBuffer(block, sizeof(block)) == 1);
    assert(SdAttachmentResponse::activeTransfers() == 1);
  }
  assert(SdAttachmentResponse::activeTransfers() == 0);

  const char* bigPath = "/board-attachments/files/2123456789abcdef0123456789abcdef.data.file";
  std::vector<uint8_t> downloadBytes(4468352);
  for (size_t i = 0; i < downloadBytes.size(); ++i)
    downloadBytes[i] = static_cast<uint8_t>(i);
  SD.files[bigPath] = downloadBytes;
  SD.openCount = 0;
  {
    File file = SD.open(bigPath, FILE_READ);
    SdAttachmentResponse largeResponse("application/octet-stream", downloadBytes.size(), file, &mutex);
    uint8_t networkBlock[1436];
    size_t downloaded = 0;
    while (downloaded < downloadBytes.size())
    {
      const size_t count = largeResponse._fillBuffer(networkBlock, sizeof(networkBlock));
      assert(count > 0 && count <= sizeof(networkBlock));
      assert(std::memcmp(networkBlock, downloadBytes.data() + downloaded, count) == 0);
      downloaded += count;
      assert(!mutex.held);
    }
    assert(SD.openCount == 1);
    assert(SdAttachmentResponse::activeTransfers() == 0);
  }
  SD.files.erase(bigPath);
  assert(storage.rollback(id, false) && storage.staged(id, false));

  constexpr char largeId[] = "2123456789abcdef0123456789abcdef";
  std::vector<uint8_t> largeBytes(1027);
  for (size_t i = 0; i < largeBytes.size(); ++i)
    largeBytes[i] = static_cast<uint8_t>(i);
  SD.maxWriteLength = 256;
  assert(storage.beginUpload(largeId, false, largeBytes.size()) == Result::Ok);
  assert(storage.appendUpload(largeBytes.data(), largeBytes.size(), 0) == Result::Ok);
  assert(storage.finishUpload() == Result::Ok);
  assert(SD.files["/board-attachments/staging/2123456789abcdef0123456789abcdef.data.stage"] == largeBytes);
  assert(storage.discard(largeId));
  SD.maxWriteLength = SIZE_MAX;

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
  size_t committedSize = 0;
  assert(storage.committedSize(other, false, committedSize) && committedSize == 3);
  assert(storage.committedSize(other, true, committedSize) && committedSize == 3);
  assert(!storage.committedSize("invalid", false, committedSize));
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
  SD.files.clear();
  SdAttachmentStorage stats;
  assert(!stats.refreshStats());
  assert(stats.begin());
  SD.used = 1000ULL * 1000 * 1000;
  SD.files["/board-attachments/files/" + std::string(id) + ".data.file"] = {1, 2, 3};
  SD.files["/board-attachments/files/" + std::string(id) + ".preview.file"] = {1, 2};
  SD.files["/board-attachments/files/" + std::string(other) + ".data.file"] = {};
  SD.files["/board-attachments/files/user-file.txt"] = {1};
  assert(stats.beginUpload(extra, false, 1) == Result::Ok);
  assert(stats.uploadActive());
  stats.abortUpload();
  assert(stats.refreshStats());
  assert(stats.stats().files == 2 && stats.stats().attachmentBytes == 5);
  assert(stats.stats().cardBytes == SD.total && stats.stats().freeBytes == SD.total - SD.used);
  assert(stats.stats().staged == 0);
  SD.used = SD.total + 1;
  assert(stats.refreshStats() && stats.stats().freeBytes == 0);
  char text[16];
  SdAttachmentStorage::formatBytes(text, sizeof(text), 999);
  assert(std::strcmp(text, "999 B") == 0);
  SdAttachmentStorage::formatBytes(text, sizeof(text), 1500000);
  assert(std::strcmp(text, "1.5 MB") == 0);
  SdAttachmentStorage::formatBytes(text, sizeof(text), 31900000000ULL);
  assert(std::strcmp(text, "31.9 GB") == 0);
  SdAttachmentStorage::formatFreeBytes(text, sizeof(text), 31890000000ULL, 31900000000ULL);
  assert(std::strcmp(text, "31.8 GB") == 0);
  SdAttachmentStorage::formatFreeBytes(text, sizeof(text), 31830000000ULL, 31840000000ULL);
  assert(std::strcmp(text, "31.7 GB") == 0);
  SdAttachmentStorage::formatFreeBytes(text, sizeof(text), 31900000000ULL, 31900000000ULL);
  assert(std::strcmp(text, "31.9 GB") == 0);
  SdAttachmentStorage::formatFreeBytes(text, sizeof(text), 0, 31900000000ULL);
  assert(std::strcmp(text, "0 B") == 0);
  assert(AttachmentFilename::disposition("test.txt", "fallback", false) ==
         "attachment; filename=\"test.txt\"; filename*=UTF-8''test.txt");
  assert(AttachmentFilename::disposition("M\xc3\xbcnchen & See.png", "fallback", true) ==
         "inline; filename=\"M__nchen _ See.png\"; "
         "filename*=UTF-8''M%C3%BCnchen%20%26%20See.png");
  assert(AttachmentFilename::disposition("a/\\\"\r\nb.txt", "fallback", false) ==
         "attachment; filename=\"a_____b.txt\"; filename*=UTF-8''a_____b.txt");
  assert(AttachmentFilename::disposition("", "attachment-01234567", true) ==
         "inline; filename=\"attachment-01234567\"; filename*=UTF-8''attachment-01234567");
  const std::string longName(319, 'a');
  const std::string bounded = AttachmentFilename::disposition((longName + "\xc3\xbc").c_str(),
                                                               "fallback", true);
  assert(bounded.find("%C3") == std::string::npos);
  std::puts("SD attachment storage tests passed.");
}
