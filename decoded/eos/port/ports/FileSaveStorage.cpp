#include "SaveStorage.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <system_error>

namespace eos::ports {
namespace {

constexpr std::array<std::uint8_t, 4> kMagic{'E', 'O', 'S', 'S'};
constexpr std::uint32_t kVersion = 1;

void appendLittle32(StateBlob &out, std::uint32_t value) {
  for (unsigned shift = 0; shift < 32; shift += 8) {
    out.push_back(static_cast<std::uint8_t>(value >> shift));
  }
}

std::uint32_t little32(const StateBlob &blob, std::size_t offset) {
  if (offset > blob.size() || blob.size() - offset < 4) {
    return 0;
  }
  return static_cast<std::uint32_t>(blob[offset]) |
         (static_cast<std::uint32_t>(blob[offset + 1]) << 8) |
         (static_cast<std::uint32_t>(blob[offset + 2]) << 16) |
         (static_cast<std::uint32_t>(blob[offset + 3]) << 24);
}

}  // namespace

std::filesystem::path defaultSaveDirectory() {
  if (const char *override = std::getenv("EOS_SAVE_DIR")) {
    return override;
  }
  if (const char *data = std::getenv("XDG_DATA_HOME")) {
    return std::filesystem::path(data) / "eos";
  }
  if (const char *home = std::getenv("HOME")) {
    return std::filesystem::path(home) / ".local" / "share" / "eos";
  }
  return std::filesystem::temp_directory_path() / "eos";
}

FileSaveStorage::FileSaveStorage(std::filesystem::path directory, unsigned slot)
    : directory_(std::move(directory)),
      path_(directory_ / ("slot-" + std::to_string(slot) + ".eos-save")) {}

SaveResult FileSaveStorage::write(const StateBlob &blob) {
  if (blob.size() > std::numeric_limits<std::uint32_t>::max()) {
    return {false, "save is too large"};
  }
  std::error_code error;
  std::filesystem::create_directories(directory_, error);
  if (error) {
    return {false, "cannot create save directory"};
  }

  const auto temporary = path_.string() + ".tmp";
  {
    std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
    if (!stream) {
      return {false, "cannot create save file"};
    }
    StateBlob header(kMagic.begin(), kMagic.end());
    appendLittle32(header, kVersion);
    appendLittle32(header, static_cast<std::uint32_t>(blob.size()));
    stream.write(reinterpret_cast<const char *>(header.data()),
                 static_cast<std::streamsize>(header.size()));
    stream.write(reinterpret_cast<const char *>(blob.data()),
                 static_cast<std::streamsize>(blob.size()));
    stream.flush();
    if (!stream) {
      std::filesystem::remove(temporary, error);
      return {false, "cannot write save file"};
    }
  }
  std::filesystem::rename(temporary, path_, error);
  if (error) {
    const auto message = "cannot commit save file: " + error.message();
    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    return {false, message};
  }
  return {true, {}};
}

SaveResult FileSaveStorage::read(StateBlob &blob) const {
  std::ifstream stream(path_, std::ios::binary | std::ios::ate);
  if (!stream) {
    return {false, "no saved state"};
  }
  const auto size = stream.tellg();
  if (size < 12) {
    return {false, "invalid save file"};
  }
  stream.seekg(0);
  StateBlob stored(static_cast<std::size_t>(size));
  stream.read(reinterpret_cast<char *>(stored.data()),
              static_cast<std::streamsize>(stored.size()));
  if (!stream || !std::equal(kMagic.begin(), kMagic.end(), stored.begin()) ||
      little32(stored, 4) != kVersion) {
    return {false, "invalid or incompatible save file"};
  }
  const auto length = static_cast<std::size_t>(little32(stored, 8));
  if (length != stored.size() - 12) {
    return {false, "invalid save file length"};
  }
  blob.assign(stored.begin() + 12, stored.end());
  return {true, {}};
}

}  // namespace eos::ports
