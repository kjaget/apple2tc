#pragma once

// Little-endian integers, bool, text and blob (P17 3.2). Every reader is hostile-input safe:
// a short, long or badly formed field sets a sticky error and reads as zero.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace eos::net {

using Bytes = std::vector<std::uint8_t>;

class Writer {
public:
  void u8(std::uint8_t value) {
    out_.push_back(value);
  }
  void u16(std::uint16_t value) {
    u8(static_cast<std::uint8_t>(value));
    u8(static_cast<std::uint8_t>(value >> 8U));
  }
  void u32(std::uint32_t value) {
    u16(static_cast<std::uint16_t>(value));
    u16(static_cast<std::uint16_t>(value >> 16U));
  }
  void boolean(bool value) {
    u8(value ? 1 : 0);
  }
  // A u8 length, then the bytes. The caller keeps the text printable and at most 255 long.
  void text(const std::string &value) {
    u8(static_cast<std::uint8_t>(value.size()));
    for (char c : value)
      u8(static_cast<std::uint8_t>(c));
  }
  // A u32 length, then the bytes.
  void blob(const Bytes &value) {
    u32(static_cast<std::uint32_t>(value.size()));
    out_.insert(out_.end(), value.begin(), value.end());
  }
  template <std::size_t N>
  void raw(const std::array<std::uint8_t, N> &value) {
    out_.insert(out_.end(), value.begin(), value.end());
  }
  [[nodiscard]] const Bytes &bytes() const noexcept {
    return out_;
  }
  [[nodiscard]] Bytes take() noexcept {
    return std::move(out_);
  }

private:
  Bytes out_;
};

class Reader {
public:
  explicit Reader(const Bytes &data) : data_(data) {}

  [[nodiscard]] bool ok() const noexcept {
    return !error_;
  }
  // Every byte was read and nothing failed: the message has no bytes left over.
  [[nodiscard]] bool complete() const noexcept {
    return !error_ && pos_ == data_.size();
  }
  [[nodiscard]] std::size_t remaining() const noexcept {
    return data_.size() - pos_;
  }
  void fail() noexcept {
    error_ = true;
  }

  std::uint8_t u8() {
    if (!need(1))
      return 0;
    return data_[pos_++];
  }
  std::uint16_t u16() {
    const std::uint16_t low = u8();
    const std::uint16_t high = u8();
    return static_cast<std::uint16_t>(low | (high << 8U));
  }
  std::uint32_t u32() {
    const std::uint32_t low = u16();
    const std::uint32_t high = u16();
    return low | (high << 16U);
  }
  // A byte 0 or 1; any other byte is an error.
  bool boolean() {
    const std::uint8_t value = u8();
    if (value > 1) {
      fail();
      return false;
    }
    return value == 1;
  }
  // A text of min to max printable ASCII characters ($20-$7E).
  std::string text(std::size_t min, std::size_t max) {
    const std::size_t length = u8();
    if (error_ || length < min || length > max || !need(length)) {
      fail();
      return {};
    }
    std::string value;
    value.reserve(length);
    for (std::size_t i = 0; i < length; ++i) {
      const std::uint8_t c = data_[pos_++];
      if (c < 0x20 || c > 0x7E) {
        fail();
        return {};
      }
      value.push_back(static_cast<char>(c));
    }
    return value;
  }
  // A u32 length of at most max bytes, then the bytes.
  Bytes blob(std::size_t max) {
    const std::uint32_t length = u32();
    if (error_ || length > max || !need(length)) {
      fail();
      return {};
    }
    Bytes value(
        data_.begin() + static_cast<std::ptrdiff_t>(pos_),
        data_.begin() + static_cast<std::ptrdiff_t>(pos_ + length));
    pos_ += length;
    return value;
  }
  template <std::size_t N>
  std::array<std::uint8_t, N> raw() {
    std::array<std::uint8_t, N> value{};
    if (!need(N))
      return value;
    for (std::size_t i = 0; i < N; ++i)
      value[i] = data_[pos_++];
    return value;
  }

private:
  bool need(std::size_t count) {
    if (error_ || count > data_.size() - pos_) {
      error_ = true;
      return false;
    }
    return true;
  }

  const Bytes &data_;
  std::size_t pos_{};
  bool error_{};
};

} // namespace eos::net
