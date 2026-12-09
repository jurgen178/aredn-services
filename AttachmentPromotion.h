#pragma once

#include "AttachmentReferences.h"

template <typename Storage>
class AttachmentPromotion
{
public:
  explicit AttachmentPromotion(Storage& storage) : storage_(storage) {}

  bool prepare(const AttachmentReferences::List& references,
               const AttachmentReferences::List* previous = nullptr)
  {
    references_ = references;
    for (size_t i = 0; i < references_.count; ++i)
    {
      bool alreadyReferenced = false;
      if (previous != nullptr)
      {
        for (size_t j = 0; j < previous->count; ++j)
          alreadyReferenced |= std::strcmp(references_.ids[i], previous->ids[j]) == 0;
      }
      if (alreadyReferenced) continue;
      if (!storage_.mountedAtStartup()) return false;
      const char* id = references_.ids[i];
      if (!storage_.committed(id, false))
      {
        data_[i] = storage_.promote(id, false);
        if (!data_[i]) return false;
      }
      if (storage_.staged(id, true))
      {
        previews_[i] = storage_.promote(id, true);
        if (!previews_[i]) return false;
      }
    }
    return true;
  }

  bool rollback()
  {
    bool success = true;
    for (size_t i = 0; i < references_.count; ++i)
    {
      if (previews_[i] && !storage_.rollback(references_.ids[i], true)) success = false;
      if (data_[i] && !storage_.rollback(references_.ids[i], false)) success = false;
      previews_[i] = false;
      data_[i] = false;
    }
    return success;
  }

private:
  Storage& storage_;
  AttachmentReferences::List references_;
  bool data_[AttachmentReferences::MAX_ATTACHMENTS]{};
  bool previews_[AttachmentReferences::MAX_ATTACHMENTS]{};
};
