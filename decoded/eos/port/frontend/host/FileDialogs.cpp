#include "FileDialogs.hpp"

#include <SDL3/SDL.h>

namespace eos::frontend::host {

namespace {

const SDL_DialogFileFilter kFilters[] = {
    {"Earth Orbit Stations saved game (*.eos)", "eos"},
};

void onSave(void *userdata, const char *const *filelist, int) {
  // SDL_dialog.h: a null list is an error, an empty one means the user cancelled.
  if (filelist == nullptr)
    static_cast<FileDialogs *>(userdata)->push(ChosenFile::Kind::SaveFailed, SDL_GetError());
  else if (filelist[0] != nullptr)
    static_cast<FileDialogs *>(userdata)->push(ChosenFile::Kind::Save, filelist[0]);
  else
    static_cast<FileDialogs *>(userdata)->push(ChosenFile::Kind::SaveCancelled, "");
}

void onLoad(void *userdata, const char *const *filelist, int) {
  if (filelist == nullptr)
    static_cast<FileDialogs *>(userdata)->push(ChosenFile::Kind::LoadFailed, SDL_GetError());
  else if (filelist[0] != nullptr)
    static_cast<FileDialogs *>(userdata)->push(ChosenFile::Kind::Load, filelist[0]);
}

} // namespace

std::string withEosSuffix(const std::string &path) {
  const auto slash = path.find_last_of("/\\");
  const auto dot = path.find_last_of('.');
  const bool hasSuffix =
      dot != std::string::npos && (slash == std::string::npos || dot > slash + 1);
  return hasSuffix ? path : path + ".eos";
}

void FileDialogs::requestSave(SDL_Window *window) {
  SDL_ShowSaveFileDialog(onSave, this, window, kFilters, 1, nullptr);
}

void FileDialogs::requestLoad(SDL_Window *window) {
  SDL_ShowOpenFileDialog(onLoad, this, window, kFilters, 1, nullptr, false);
}

void FileDialogs::push(ChosenFile::Kind kind, const std::string &path) {
  std::lock_guard<std::mutex> lock(mutex_);
  queue_.push_back({kind, kind == ChosenFile::Kind::Save ? withEosSuffix(path) : path});
}

std::optional<ChosenFile> FileDialogs::poll() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (queue_.empty())
    return std::nullopt;
  auto first = queue_.front();
  queue_.erase(queue_.begin());
  return first;
}

} // namespace eos::frontend::host
