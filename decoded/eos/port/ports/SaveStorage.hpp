#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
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

// Where a host keeps saves unless it chooses otherwise: EOS_SAVE_DIR, then
// XDG_DATA_HOME/eos, then HOME/.local/share/eos, then the temporary directory.
[[nodiscard]] std::filesystem::path defaultSaveDirectory();

class FileSaveStorage final : public SaveStorage {
 public:
  FileSaveStorage(std::filesystem::path directory, unsigned slot = 1);

  [[nodiscard]] SaveResult write(const StateBlob &blob) override;
  [[nodiscard]] SaveResult read(StateBlob &blob) const override;
  [[nodiscard]] const std::filesystem::path &path() const noexcept {
    return path_;
  }

 private:
  std::filesystem::path directory_;
  std::filesystem::path path_;
};

}  // namespace eos::ports
