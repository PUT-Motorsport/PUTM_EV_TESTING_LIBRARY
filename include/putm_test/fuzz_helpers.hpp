#pragma once

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace putm_test {

/*
Sequential little-endian reader over fuzzer input. No alignment, packing or
host endianness assumptions. read_* return false when input is exhausted.
*/
class ByteReader {
public:
  ByteReader(const uint8_t *data, size_t size) : data{data}, size{size} {}

  bool read_u8(uint8_t &out) {
    if (remaining() < 1)
      return false;
    out = data[pos++];
    return true;
  }

  bool read_u16(uint16_t &out) {
    if (remaining() < 2)
      return false;
    out = static_cast<uint16_t>(static_cast<uint16_t>(data[pos]) |
                                (static_cast<uint16_t>(data[pos + 1]) << 8));
    pos += 2;
    return true;
  }

  bool read_u32(uint32_t &out) {
    if (remaining() < 4)
      return false;
    out = static_cast<uint32_t>(data[pos]) |
          (static_cast<uint32_t>(data[pos + 1]) << 8) |
          (static_cast<uint32_t>(data[pos + 2]) << 16) |
          (static_cast<uint32_t>(data[pos + 3]) << 24);
    pos += 4;
    return true;
  }

  size_t remaining() const { return size - pos; }

private:
  const uint8_t *data;
  size_t size;
  size_t pos{};
};

/*
Reports invariant violation and aborts, so libFuzzer saves the input as crash.
*/
[[noreturn]] [[gnu::format(printf, 1, 2)]] inline void
fuzz_fail(const char *fmt, ...) {
  std::fputs("Invariant violated: ", stderr);
  va_list args;
  va_start(args, fmt);
  std::vfprintf(stderr, fmt, args);
  va_end(args);
  std::fputc('\n', stderr);
  __builtin_trap();
}

} // namespace putm_test

// Checks invariant in a fuzz harness, message uses printf format
#define PUTM_FUZZ_CHECK(cond, ...)                                             \
  do {                                                                         \
    if (!(cond))                                                               \
      ::putm_test::fuzz_fail(__VA_ARGS__);                                     \
  } while (0)
