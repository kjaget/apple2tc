#include "TemplateFile.hpp"

#include <optional>
#include <utility>
#include <vector>

#include "KeptFile.hpp"

namespace eos::frontend::host {

namespace {

// More than kTemplates templates of kBlueprintModules modules take.
constexpr std::size_t kMostBytes = 256 * 1024;

std::optional<std::vector<StationTemplate>> readFrom(const std::string &path) {
  const auto text = readKept(path, kMostBytes);
  if (!text)
    return std::nullopt;
  return templatesOf(*text);
}

} // namespace

TemplateFile::TemplateFile(std::string path) : path_(std::move(path)) {}

void TemplateFile::keep(UiState &ui) {
  const auto changes = std::exchange(ui.templateChanges, {});
  const bool open = ui.screen == Screen::Gameplay && ui.tab == Tab::Stations &&
      ui.stationSide == UiState::StationSide::Templates;
  const bool opened = open && !open_;
  open_ = open;
  if (path_.empty() || (changes.empty() && read_ && !opened))
    return;
  read_ = true;
  auto list = readFrom(path_);
  if (list && behind_)
    list = ui.templates; // which has all that the file lacks
  else if (list) {
    for (const auto &change : changes)
      applyChange(*list, change);
  }
  if (changes.empty() && !behind_) {
    if (list)
      ui.templates = std::move(*list);
    return;
  }
  behind_ = !list || !writeKept(path_, templatesText(*list));
  if (behind_)
    ui.status = "The templates cannot be written to " + path_;
  else
    ui.templates = std::move(*list);
}

} // namespace eos::frontend::host
