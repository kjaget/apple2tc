#pragma once

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <system_error>

// The small text files that the program keeps for the player from one run to the next, in the
// folder for its settings. Paths are UTF-8. No SDL.
namespace eos::frontend::host {

// The text, as far as `most` bytes: empty when there is no such file, none when there is one that
// cannot be read.
inline std::optional<std::string> readKept(const std::string &path, std::size_t most) {
  const auto at = std::filesystem::u8path(path);
  std::ifstream file(at, std::ios::binary);
  if (!file) {
    std::error_code error;
    const bool there = std::filesystem::exists(at, error);
    return there ? std::nullopt : std::optional<std::string>(std::string());
  }
  std::string text(most, '\0');
  file.read(text.data(), static_cast<std::streamsize>(text.size()));
  text.resize(static_cast<std::size_t>(file.gcount()));
  return text;
}

// Writes the whole file, or leaves the old one as it is and returns false.
inline bool writeKept(const std::string &path, const std::string &text) {
  const auto at = std::filesystem::u8path(path);
  auto temporary = at;
  temporary += ".tmp";
  std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
  file << text;
  file.close();
  std::error_code error;
  if (file)
    std::filesystem::rename(temporary, at, error);
  if (!file || error) {
    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    return false;
  }
  return true;
}

} // namespace eos::frontend::host
