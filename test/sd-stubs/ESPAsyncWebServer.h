#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

using String = std::string;
constexpr size_t RESPONSE_TRY_AGAIN = 0xFFFFFFFF;

class AsyncAbstractResponse
{
protected:
  int _code = 0;
  String _contentType;
  size_t _contentLength = 0;

public:
  virtual ~AsyncAbstractResponse() = default;
  virtual bool _sourceValid() const = 0;
  virtual size_t _fillBuffer(uint8_t*, size_t) = 0;
};
