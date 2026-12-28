#pragma once

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include "../game/queries/Blueprint.hpp"

// The station templates of the person at this computer: the modules of stations, each under a
// name, to be built again on other ones. They belong to no game: none is saved or sent with one.
// The host layer keeps them from one run to the next (host/TemplateFile.hpp). No ImGui.
namespace eos::frontend {

struct StationTemplate {
  std::string name; // no two have the same
  game::queries::Blueprint blueprint;
};

inline constexpr std::size_t kTemplateName = 18; // characters
inline constexpr std::size_t kTemplates = 50;

// What is done to the list. A change that cannot be made, or not any more, does nothing.
struct KeepTemplate { // in the place of the one with this name, or else at the end
  StationTemplate kept;
};
struct RenameTemplate {
  std::string from, to;
};
struct DeleteTemplate {
  std::string name;
};
using TemplateChange = std::variant<KeepTemplate, RenameTemplate, DeleteTemplate>;
void applyChange(std::vector<StationTemplate> &list, const TemplateChange &change);

// nullptr when there is none.
[[nodiscard]] const StationTemplate *templateNamed(
    const std::vector<StationTemplate> &list,
    const std::string &name);

// A name as it is kept: printable ASCII without blanks at its ends, cut to kTemplateName.
[[nodiscard]] std::string templateName(const std::string &typed);

// The list as the text of its file, and the other way. For each template a line with the number of
// its modules and its name, "template 9 Basic", and a line for each module with its type, the cell
// of its anchor, its quarter turns and its use: "0 61 0 0". A template that is damaged or not
// whole is left out.
[[nodiscard]] std::string templatesText(const std::vector<StationTemplate> &list);
[[nodiscard]] std::vector<StationTemplate> templatesOf(const std::string &text);

} // namespace eos::frontend
