#include "Templates.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <sstream>
#include <utility>

#include "../game/construction/Construction.hpp"
#include "../model/RecordTypes.hpp"

namespace eos::frontend {

namespace {

using game::construction::Rotation;
using game::construction::UseState;
using game::queries::Blueprint;
using game::queries::BlueprintModule;

constexpr std::size_t kModules = 39; // the types below this can stand on a station

auto find(std::vector<StationTemplate> &list, const std::string &name) {
  return std::find_if(list.begin(), list.end(), [&](const auto &one) { return one.name == name; });
}

// A number of at most three digits that ends with a blank or the end of the line; `at` goes on
// behind it.
std::optional<unsigned> number(const std::string &line, std::size_t &at) {
  const std::size_t end = std::min(line.find(' ', at), line.size());
  if (at >= end || end - at > 3)
    return std::nullopt;
  unsigned value = 0;
  for (; at < end; ++at) {
    if (line[at] < '0' || line[at] > '9')
      return std::nullopt;
    value = value * 10 + static_cast<unsigned>(line[at] - '0');
  }
  ++at;
  return value;
}

std::optional<BlueprintModule> moduleOf(const std::string &line) {
  std::array<unsigned, 4> values{};
  std::size_t at = 0;
  for (auto &value : values) {
    const auto read = number(line, at);
    if (!read)
      return std::nullopt;
    value = *read;
  }
  const auto [module, cell, turns, use] = values;
  if (at <= line.size() || module >= kModules || cell >= model::Station::kCellCount || turns > 3 ||
      use > 2 || !game::construction::use_allowed(module, static_cast<UseState>(use)))
    return std::nullopt;
  return BlueprintModule{
      static_cast<std::uint8_t>(module),
      static_cast<std::uint8_t>(cell),
      static_cast<Rotation>(turns),
      static_cast<UseState>(use)};
}

} // namespace

void applyChange(std::vector<StationTemplate> &list, const TemplateChange &change) {
  if (const auto *keep = std::get_if<KeepTemplate>(&change)) {
    const auto old = find(list, keep->kept.name);
    if (old != list.end())
      old->blueprint = keep->kept.blueprint;
    else if (list.size() < kTemplates)
      list.push_back(keep->kept);
  } else if (const auto *rename = std::get_if<RenameTemplate>(&change)) {
    const auto old = find(list, rename->from);
    if (old != list.end() && find(list, rename->to) == list.end())
      old->name = rename->to;
  } else if (const auto *gone = std::get_if<DeleteTemplate>(&change)) {
    const auto old = find(list, gone->name);
    if (old != list.end())
      list.erase(old);
  }
}

const StationTemplate *templateNamed(
    const std::vector<StationTemplate> &list,
    const std::string &name) {
  const auto found =
      std::find_if(list.begin(), list.end(), [&](const auto &one) { return one.name == name; });
  return found != list.end() ? &*found : nullptr;
}

std::string templateName(const std::string &typed) {
  std::string name;
  for (const char c : typed) {
    if (c >= ' ' && c <= '~' && (c != ' ' || !name.empty()) && name.size() < kTemplateName)
      name.push_back(c);
  }
  while (!name.empty() && name.back() == ' ')
    name.pop_back();
  return name;
}

std::string templatesText(const std::vector<StationTemplate> &list) {
  std::ostringstream text;
  for (const auto &one : list) {
    text << "template " << one.blueprint.size() << ' ' << one.name << '\n';
    for (const auto &module : one.blueprint)
      text << static_cast<unsigned>(module.module) << ' ' << static_cast<unsigned>(module.cell)
           << ' ' << static_cast<unsigned>(module.rotation) << ' '
           << static_cast<unsigned>(module.use) << '\n';
  }
  return text.str();
}

std::vector<StationTemplate> templatesOf(const std::string &text) {
  constexpr const char kWord[] = "template ";
  std::vector<StationTemplate> list;
  StationTemplate one;
  std::size_t wanted = 0; // how many modules of it are still to come
  std::istringstream lines(text);
  for (std::string line; std::getline(lines, line);) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    if (line.rfind(kWord, 0) == 0) {
      std::size_t at = sizeof kWord - 1;
      const auto count = number(line, at);
      one = {templateName(at < line.size() ? line.substr(at) : std::string()), {}};
      wanted =
          count && *count <= game::queries::kBlueprintModules && !one.name.empty() ? *count : 0;
      continue;
    }
    if (wanted == 0)
      continue;
    const auto module = moduleOf(line);
    if (!module) {
      wanted = 0;
      continue;
    }
    one.blueprint.push_back(*module);
    if (--wanted == 0)
      applyChange(list, KeepTemplate{one});
  }
  return list;
}

} // namespace eos::frontend
