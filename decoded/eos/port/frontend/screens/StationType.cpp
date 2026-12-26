// What a station of modules can be: the five types its modules can make it, and a ship that travels
// between the worlds, with its flight plan.
#include "StationDialogs.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "../../app/GameSession.hpp"
#include "../../game/GameConstants.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../game/queries/Texts.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Stage.hpp"
#include "Exhibit.hpp"
#include "PlaceChoice.hpp"
#include "StationCargo.hpp"
#include "StationGrid.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

// The station as it is built, as large as it goes in the box.
void stationMiniature(
    ImDrawList *draw,
    const game::Game &game,
    const std::vector<q::GridCell> &cells,
    const Box &box) {
  int left = 12, right = -1, top = 12, foot = -1;
  for (std::size_t i = 0; i < cells.size(); ++i) {
    if (!cells[i].module)
      continue;
    const int column = static_cast<int>(i % 12), row = static_cast<int>(i / 12);
    left = std::min(left, column), right = std::max(right, column);
    top = std::min(top, row), foot = std::max(foot, row);
  }
  if (right < left)
    return;
  const float cell = std::floor(std::min(
      {box.w() / static_cast<float>(right - left + 1),
       box.h() / static_cast<float>(foot - top + 1),
       64.0f * std::max(1.0f, windowScale())}));
  const ImVec2 at(
      std::round(box.mid().x - cell * static_cast<float>(left + right + 1) * 0.5f),
      std::round(box.mid().y - cell * static_cast<float>(top + foot + 1) * 0.5f));
  drawModules(draw, game, cells, at, cell);
}

} // namespace

void drawStationTypeModal(const game::Game &game, UiState &ui, Intents &out) {
  Box body;
  if (!beginDialog(
          "##stationtype",
          "Station type",
          Icon::kStation,
          1240,
          672,
          ui.modal == Modal::StationType,
          body))
    return;
  const auto info = q::classInfo(game, ui.station);
  if (!info) {
    ui.modal = Modal::None;
    endDialog();
    return;
  }
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float gap = px(10), keys = px(54), strip = px(132);

  // What it is now.
  const std::string name = app::stationLabel(game, ui.station);
  text(draw, Face::kHead, 27, ImVec2(body.lo.x + px(2), body.lo.y + px(16)), c.ink, name);
  const float after = body.lo.x + px(16) + width(Face::kHead, 27, name);
  fitText(
      draw,
      Face::kBody,
      20,
      ImVec2(after, body.lo.y + px(17)),
      c.dim,
      info->className + ", since " + date(info->startDate) + ". " +
          std::to_string(info->typeNeeded) +
          " modules of a kind that are at work make it a base of that kind.",
      body.hi.x - after);

  constexpr std::uint8_t kCodes[] = {0x21, 0x22, 0x24, 0x28, 0x30};
  const Box tiles{
      ImVec2(body.lo.x, body.lo.y + px(42)),
      ImVec2(body.hi.x, body.hi.y - keys - strip - 2 * px(14))};
  const float wide = (tiles.w() - 4 * gap) / 5;
  for (std::size_t i = 0; i < 5; ++i) {
    const std::string kind = q::stationClassName(kCodes[i]);
    const auto found = std::find_if(info->types.begin(), info->types.end(), [&](const auto &type) {
      return type.name == kind;
    });
    const unsigned have = found != info->types.end() ? found->have : 0U, needed = info->typeNeeded;
    const bool done = needed != 0 && have >= needed;
    const ImVec2 lo(std::round(tiles.lo.x + static_cast<float>(i) * (wide + gap)), tiles.lo.y);
    const Box one{lo, ImVec2(std::round(lo.x + wide), tiles.hi.y)};
    piece(draw, done ? Piece::kCardOn : Piece::kCard, one.lo, one.hi);
    const ImU32 light = done || have != 0 ? typeLight(kCodes[i]) : fade(c.glassDim, 0.75f);
    const float mid = one.mid().x, room = one.w() - px(28),
                ring = std::clamp((one.h() - px(222)) / scale(), 76.0f, 124.0f);
    float y = one.lo.y + px(16) + px(ring) * 0.5f;
    emblem(draw, typeIcon(kCodes[i]), ImVec2(mid, y), ring, light);
    y += px(ring) * 0.5f + px(26);
    wrapped(
        draw,
        Face::kHead,
        21,
        ImVec2(mid, y),
        done ? c.accent : c.glass,
        kind,
        room,
        px(24),
        0.5f,
        2);
    y += px(52);
    // A lamp for each module it takes.
    const float side = std::min(room / static_cast<float>(std::max(1U, needed)), px(27)),
                from = mid - side * static_cast<float>(needed) * 0.5f;
    for (unsigned k = 0; k < needed; ++k) {
      const ImVec2 a(std::round(from + static_cast<float>(k) * side) + px(2), y - px(7)),
          b(std::round(from + static_cast<float>(k + 1) * side) - px(2), y + px(7));
      draw->AddRectFilled(
          a, b, k < have ? light : fade(IM_COL32(150, 180, 210, 255), 0.10f), px(2));
      if (k >= have)
        draw->AddRect(a, b, fade(IM_COL32(150, 180, 210, 255), 0.28f), px(2));
    }
    y += px(27);
    text(
        draw,
        Face::kFigures,
        20,
        ImVec2(mid, y),
        done ? c.goodGlass : c.glassDim,
        std::to_string(have) + " of " + std::to_string(needed),
        0.5f);
    y += px(32);
    const auto entry = q::classLibraryEntry(kCodes[i]);
    const auto library = entry ? q::libraryText("class", *entry) : std::vector<std::string_view>{};
    if (!library.empty())
      wrapped(
          draw,
          Face::kBody,
          18,
          ImVec2(mid, y),
          c.glass,
          std::string(library[0]) + ".",
          room,
          px(23),
          0.5f,
          std::max(1, static_cast<int>((one.hi.y - px(4) - y) / px(23))));
    imgui::record(
        kind + " " + std::to_string(have) + " of " + std::to_string(needed) + "##kind",
        one.lo,
        one.hi,
        false);
    if (library.size() > 1 && ImGui::IsWindowHovered() &&
        ImGui::IsMouseHoveringRect(one.lo, one.hi))
      ImGui::SetTooltip("%s", ("It takes " + std::string(library[1])).c_str());
  }

  // The ship.
  const Box ship{
      ImVec2(body.lo.x, tiles.hi.y + px(14)), ImVec2(body.hi.x, tiles.hi.y + px(14) + strip)};
  piece(draw, Piece::kInset, ship.lo, ship.hi);
  constexpr std::size_t kPropulsion = 38;
  cargo(
      draw,
      kPropulsion,
      ImVec2(ship.lo.x + px(16), ship.lo.y + px(14)),
      ImVec2(ship.lo.x + px(166), ship.hi.y - px(14)),
      px(96));
  const auto choice =
      std::find_if(info->classChoices.begin(), info->classChoices.end(), [&](const auto &one) {
        return one.code == kCargolinerClass;
      });
  const bool can = choice != info->classChoices.end() && choice->allowed;
  const float x = ship.lo.x + px(186), key = px(300), room = ship.hi.x - px(18) - key - px(20) - x;
  text(draw, Face::kHead, 23, ImVec2(x, ship.lo.y + px(26)), c.glass, "Cargoliner");
  wrapped(
      draw,
      Face::kBody,
      19,
      ImVec2(x, ship.lo.y + px(55)),
      c.glassDim,
      "With a Propulsion Unit at work the whole station travels: it explores other worlds, and takes cargo to them.",
      room,
      px(24),
      0,
      2);
  const float line = ship.hi.y - px(23);
  icon(
      draw,
      can ? Icon::kCheck : Icon::kLock,
      ImVec2(x + px(9), line),
      19,
      can ? c.goodGlass : c.money);
  const std::string reason = can           ? "It has all that it takes."
      : choice != info->classChoices.end() ? choice->reason + "."
                                           : std::string();
  fitText(
      draw,
      Face::kBody,
      19,
      ImVec2(x + px(28), line),
      can ? c.goodGlass : c.money,
      reason,
      room - px(28));
  if (button(
          "Make it a Cargoliner",
          ImVec2(ship.hi.x - px(18) - key, ship.mid().y - px(27)),
          ImVec2(ship.hi.x - px(18), ship.mid().y + px(27)),
          can,
          Icon::kShuttle,
          21)) {
    out.list.push_back(chooseClass(ui.player, ui.station, kCargolinerClass));
    ui.modal = Modal::None;
  }
  if (button(
          "Close", ImVec2(body.hi.x - px(200), body.hi.y - keys), body.hi, true, Icon::kCross, 21))
    ui.modal = Modal::None;
  endDialog();
}

void drawFlightModal(const game::Game &game, UiState &ui, Intents &out) {
  Box body;
  if (!beginDialog(
          "##flight", "Flight plan", Icon::kOrbit, 1240, 806, ui.modal == Modal::Flight, body))
    return;
  const auto info = q::classInfo(game, ui.station);
  if (!info || !info->cargoliner) {
    ui.modal = Modal::None;
    endDialog();
    return;
  }
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &ship = *info->cargoliner;
  const bool flying = ship.state == q::LinerState::kInFlight,
             explorer = info->classCode == kExplorerClass;
  const auto planets = q::planetNames(game);
  const unsigned quarter = q::topBar(game, ui.player).quarter;
  const auto here = [&](std::size_t planet, std::size_t body_) {
    return planet == info->location.planet && body_ == info->location.body;
  };

  const float keys = px(54), figures = px(62), gap = px(8),
              places = flying ? 0.0f : px(placesHigh(false));
  const float third = body.hi.y - keys - px(14), second = third - figures - px(10),
              first = second - places - (flying ? 0.0f : px(10));
  // The places first: what is chosen there is shown in the view.
  if (!flying) {
    std::vector<PlaceOption> options;
    for (const auto &one : ship.destinations)
      options.push_back(
          {one.planet,
           one.body,
           one.name,
           one.allowed && !here(one.planet, one.body),
           here(one.planet, one.body) ? "It is here" : one.reason});
    placeChoice(
        options,
        planets,
        ui.cargoPlanet,
        ui.cargoBody,
        {ImVec2(body.lo.x, second - places), ImVec2(body.hi.x, second)},
        [&](std::size_t planet) {
          std::optional<std::uint8_t> eta;
          for (const auto &one : ship.destinations) {
            if (one.planet == planet && one.eta && !here(one.planet, one.body) &&
                (!eta || *one.eta < *eta))
              eta = one.eta;
          }
          return eta ? std::to_string(*eta) + "Q" : std::string();
        });
  }
  const std::size_t planet = flying ? info->location.planet : ui.cargoPlanet,
                    spot = flying ? info->location.body : ui.cargoBody;
  const auto chosen =
      std::find_if(ship.destinations.begin(), ship.destinations.end(), [&](const auto &one) {
        return one.planet == planet && one.body == spot;
      });
  const bool picked = chosen != ship.destinations.end() && (flying || !here(planet, spot));
  const std::optional<std::uint8_t> eta = flying ? ship.arrival
      : picked                                   ? chosen->eta
                                                 : std::nullopt;

  const Box view{body.lo, ImVec2(body.hi.x, first)}, shown = pane(view);
  draw->PushClipRect(shown.lo, shown.hi, true);
  drawPlace(draw, placeOf(planet, spot), shown.lo, shown.hi, 0.64f);
  draw->AddRectFilledMultiColor(
      shown.lo,
      ImVec2(view.lo.x + view.w() * 0.60f, shown.hi.y),
      IM_COL32(3, 8, 18, 214),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 0),
      IM_COL32(3, 8, 18, 214));
  const float edge = px(look() == Look::kFlightDeck ? 28 : 24), left = view.lo.x + edge;
  const Box stage{
      ImVec2(view.lo.x + view.w() * 0.50f, view.lo.y + edge),
      ImVec2(view.hi.x - edge, view.hi.y - edge)};
  if (explorer)
    typePicture(draw, info->classCode, stage);
  else
    stationMiniature(draw, game, q::grid(game, ui.station), stage);
  screenLines(draw, shown);
  draw->PopClipRect();
  float y = view.lo.y + edge + px(10);
  viewText(
      draw,
      Face::kBold,
      18,
      ImVec2(left, y),
      c.accent,
      upper(app::stationLabel(game, ui.station)) + (flying ? " IS ON ITS WAY TO" : " GOES TO"),
      0,
      2.0f);
  y += px(35);
  const std::string to = picked ? chosen->name : std::string("Choose a place");
  viewText(draw, Face::kHead, 38, ImVec2(left, y), IM_COL32_WHITE, to);
  y += px(36);
  const float words = view.w() * 0.46f - edge;
  const auto own = picked ? q::libraryText("location:" + std::to_string(planet), spot)
                          : std::vector<std::string_view>{};
  const auto orbit = picked ? q::libraryText("orbit", planet) : std::vector<std::string_view>{};
  const std::string about = !own.empty() ? std::string(own.front())
      : !orbit.empty()                   ? std::string(orbit.front())
                                         : std::string();
  wrapped(draw, Face::kBody, 20, ImVec2(left, y), c.glass, about, words, px(26), 0, 3);
  if (!explorer && !flying) {
    const float low = view.hi.y - edge - px(10);
    icon(draw, Icon::kPower, ImVec2(left + px(9), low), 19, c.glass);
    viewText(
        draw,
        Face::kBody,
        19,
        ImVec2(left + px(28), low),
        c.glass,
        "It takes on fuel in Low Earth orbit and at your Fuel Depots.");
  }
  piece(draw, Piece::kWindow, view.lo, view.hi);

  // What it takes.
  struct Fact {
    const char *caption;
    std::string value;
    ImU32 light;
  };
  std::vector<Fact> facts;
  if (!flying)
    facts.push_back(
        {"IT IS AT",
         info->location.name.empty() ? std::string("--") : info->location.name,
         c.glass});
  if (info->fuel && !flying) {
    const int cost = info->fuelCost ? *info->fuelCost : 0,
              rest = static_cast<int>(*info->fuel) - cost;
    facts.push_back({"FUEL", std::to_string(*info->fuel), c.glass});
    facts.push_back({"TO LEAVE", std::to_string(cost), c.money});
    facts.push_back(
        {"FUEL AFTER IT",
         rest >= 0 ? std::to_string(rest) : "Not enough",
         rest >= 0 ? c.goodGlass : c.badGlass});
  }
  facts.push_back(
      {"FLIGHT",
       eta ? std::to_string(*eta) + (*eta == 1 ? " quarter" : " quarters") : "--",
       c.glass});
  facts.push_back(
      {"ARRIVES",
       eta ? date(q::dateOf(static_cast<std::uint8_t>(quarter + *eta))) : "--",
       c.readout});
  const float wide =
      (body.w() - static_cast<float>(facts.size() - 1) * gap) / static_cast<float>(facts.size());
  for (std::size_t i = 0; i < facts.size(); ++i) {
    const float x = body.lo.x + static_cast<float>(i) * (wide + gap);
    figure(
        draw,
        {ImVec2(x, second + px(10)), ImVec2(x + wide, third)},
        facts[i].caption,
        facts[i].value,
        facts[i].light);
  }

  const auto check = picked ? game.checkLaunchCargoliner({ui.player, ui.station, planet, spot})
                            : game::CommandCheck{false, "Choose a place"};
  const Box yes{ImVec2(body.hi.x - px(260), body.hi.y - keys), body.hi};
  if (flying) {
    if (button("Close", yes.lo, yes.hi, true, Icon::kCross, 21))
      ui.modal = Modal::None;
    endDialog();
    return;
  }
  if (button(
          "Cancel",
          ImVec2(yes.lo.x - gap - px(150), yes.lo.y),
          ImVec2(yes.lo.x - gap, yes.hi.y),
          true,
          Icon::kCross,
          21))
    ui.modal = Modal::None;
  float x = body.lo.x;
  if (!explorer) {
    const bool back =
        std::any_of(info->classChoices.begin(), info->classChoices.end(), [](const auto &one) {
          return one.code == game::constants::kModularClassFlag && one.allowed;
        });
    if (button(
            "Stop being a Cargoliner",
            ImVec2(x, yes.lo.y),
            ImVec2(x + px(290), yes.hi.y),
            back,
            Icon::kStation,
            20)) {
      out.list.push_back(chooseClass(ui.player, ui.station, game::constants::kModularClassFlag));
      ui.modal = Modal::None;
    }
    x += px(290 + 18);
  }
  if (!check.allowed) {
    icon(draw, Icon::kAlert, ImVec2(x + px(10), yes.mid().y), 21, c.warn);
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(x + px(30), yes.mid().y),
        c.ink,
        check.reason,
        yes.lo.x - gap - px(150 + 16 + 30) - x);
  }
  if (primary("Launch##flight", yes.lo, yes.hi, check.allowed, Icon::kShuttle)) {
    out.list.push_back(launchCargoliner(ui.player, ui.station, planet, spot));
    ui.modal = Modal::None;
  }
  endDialog();
}

void openFlight(UiState &ui, const q::ClassInfo &info) {
  ui.modal = Modal::Flight;
  const auto here = [&](const q::FlightDestination &one) {
    return one.planet == info.location.planet && one.body == info.location.body;
  };
  const auto &all = info.cargoliner->destinations;
  const auto chosen = std::find_if(all.begin(), all.end(), [&](const auto &one) {
    return one.planet == ui.cargoPlanet && one.body == ui.cargoBody;
  });
  if (chosen != all.end() && !here(*chosen) &&
      (ui.cargoPlanet != 0 || ui.cargoBody != 0)) // Mercury is where the choice begins
    return;
  const q::FlightDestination *nearest = nullptr;
  for (const auto &one : all) {
    if (!here(one) && one.eta && (nearest == nullptr || *one.eta < *nearest->eta))
      nearest = &one;
  }
  if (nearest != nullptr) {
    ui.cargoPlanet = nearest->planet;
    ui.cargoBody = nearest->body;
  }
}

} // namespace eos::frontend
