#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace eos::ports {

using StateBlob = std::vector<std::uint8_t>;

struct SaveResult {
  bool ok{};
  std::string error;
};

class SaveStorage {
 public:
  virtual ~SaveStorage() = default;
  [[nodiscard]] virtual SaveResult write(const StateBlob &blob) = 0;
  [[nodiscard]] virtual SaveResult read(StateBlob &blob) const = 0;
};

class MemorySaveStorage final : public SaveStorage {
 public:
  [[nodiscard]] SaveResult write(const StateBlob &blob) override {
    blob_ = blob;
    return {true, {}};
  }
  [[nodiscard]] SaveResult read(StateBlob &blob) const override {
    if (blob_.empty()) {
      return {false, "no saved state"};
    }
    blob = blob_;
    return {true, {}};
  }

 private:
  StateBlob blob_;
};

}  // namespace eos::ports
