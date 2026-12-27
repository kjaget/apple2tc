// The Network page and the lobby (P17 3.8). Over the Earth hangs the relay that joins the players:
// on the Network page the games that were found shine on the globe below it, in the lobby a beam
// goes from it to the console of each seat that is taken. What a button asks goes to
// ui.netRequests.
#include "Network.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "../../data/generated/records.hpp"
#include "../../game/GameConstants.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Flow.hpp"
#include "../skin/Shell.hpp"
#include "../skin/Stage.hpp"
#include "Missions.hpp"
#include "Parts.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace eos::frontend {

namespace {

using namespace skin;

constexpr ImU32 kHere = kEarnLight, kOpen = kBreakLight, kAway = IM_COL32(255, 104, 84, 255),
                kMachine = kEnhanceLight;

// A point of the picture of the Earth and the Moon on the screen.
ImVec2 earthPoint(const Scene &scene, ImVec2 at) {
  return scene.consoles ? placePoint(scene.view.lo, scene.view.hi, 0.62f, at)
                        : placePoint(ImVec2(0, 0), ImGui::GetIO().DisplaySize, 0.5f, at);
}

// The relay, and where its dishes are: the two umbrellas and the small one between them.
struct Relay {
  ImVec2 left, right, down;
  float wide;
};

Relay relayAt(const Scene &scene) {
  const float wide = std::min(px(430), scene.view.w() * 0.50f),
              bob = still() ? 0.0f : std::sin(static_cast<float>(ImGui::GetTime()) * 0.6f) * px(3);
  const ImVec2 lo(std::round(scene.view.mid().x - wide * 0.5f), scene.view.lo.y + px(26) + bob);
  const float unit = wide / 8.0f;
  return {
      ImVec2(lo.x + unit * 2.38f, lo.y + unit * 3.22f),
      ImVec2(lo.x + unit * 5.62f, lo.y + unit * 3.22f),
      ImVec2(lo.x + unit * 4.0f, lo.y + unit * 3.28f),
      wide};
}

void drawRelay(ImDrawList *draw, const Relay &relay) {
  const float unit = relay.wide / 8.0f;
  const ImVec2 lo(relay.down.x - unit * 4.0f, relay.down.y - unit * 3.28f);
  picture(draw, textures().relay, lo, ImVec2(lo.x + relay.wide, lo.y + unit * 4.2f));
}

// Waves that run out from a dish.
void waves(ImDrawList *draw, ImVec2 from, float reach, ImU32 light, float strength) {
  const float run = still() ? 0.4f : static_cast<float>(std::fmod(ImGui::GetTime() * 0.35, 1.0));
  for (int i = 0; i < 4; ++i) {
    const float t = (static_cast<float>(i) + run) / 4.0f;
    draw->PathArcTo(from, reach * t, 1.05f, 2.09f, 36);
    draw->PathStroke(
        fade(light, strength * (1.0f - t) * std::min(1.0f, t * 5.0f)), 0, std::max(1.0f, px(2)));
  }
}

// The 5 x 7 lamps of a letter, row by row from the top, the last one in the lowest bit.
std::uint64_t lampsOf(char letter) {
  constexpr std::uint64_t kDigits[] = {
      0x3A33AE62E,
      0x11842108E,
      0x3A211111F,
      0x7C441062E,
      0x08CA97C42,
      0x7E1E0862E,
      0x1910F462E,
      0x7C2222108,
      0x3A317462E,
      0x3A317844C};
  constexpr std::uint64_t kLetters[] = {
      0x3A318FE31, 0x7A31F463E, 0x3A308422E, 0x72518C65C, 0x7E10F421F, 0x7E10F4210, 0x3A30BC62F,
      0x4631FC631, 0x38842108E, 0x1C4210A4C, 0x4654C5251, 0x42108421F, 0x4775AC631, 0x4639ACE31,
      0x3A318C62E, 0x7A31F4210, 0x3A318D64D, 0x7A31F5251, 0x3E107043E, 0x7C8421084, 0x46318C62E,
      0x46318C544, 0x4631AD6AA, 0x462A22A31, 0x463151084, 0x7C222221F};
  return letter >= '0' && letter <= '9' ? kDigits[letter - '0']
      : letter >= 'A' && letter <= 'Z'  ? kLetters[letter - 'A']
                                        : 0U;
}

// A letter as a display of 5 x 7 lamps shows it, `high` pixels: on the segments of the other
// displays a K and an X are hard to tell apart, and a code has to be read without a doubt.
void lampLetter(ImDrawList *draw, ImVec2 mid, float high, ImU32 colour, char letter) {
  const float step = high / 7.0f, radius = step * 0.41f;
  const std::uint64_t lit = lampsOf(letter);
  for (int i = 0; i < 35; ++i) {
    const ImVec2 at(
        mid.x + (static_cast<float>(i % 5) - 2.0f) * step,
        mid.y + (static_cast<float>(i / 5) - 3.0f) * step);
    const bool on = (lit >> (34 - i) & 1U) != 0;
    if (on)
      draw->AddCircleFilled(at, radius * 1.9f, fade(colour, 0.16f), 12);
    draw->AddCircleFilled(at, radius, on ? colour : fade(colour, 0.09f), 12);
  }
}

// The letters of a code, each in a window of its own. `cursor`: where the next one goes, or none.
void codeCells(
    ImDrawList *draw,
    const Box &box,
    const std::string &code,
    std::optional<std::size_t> cursor,
    bool marked) {
  const auto &c = colours();
  const float gap = box.w() * 0.018f,
              wide = (box.w() - gap * static_cast<float>(kNetCodeLength - 1)) /
      static_cast<float>(kNetCodeLength);
  for (std::size_t i = 0; i < kNetCodeLength; ++i) {
    const float x = std::round(box.lo.x + static_cast<float>(i) * (wide + gap));
    const Box cell{ImVec2(x, box.lo.y), ImVec2(std::round(x + wide), box.hi.y)};
    piece(draw, Piece::kInset, cell.lo, cell.hi);
    const bool here = cursor && *cursor == i;
    if (marked && i < code.size())
      draw->AddRectFilled(
          ImVec2(cell.lo.x + px(4), cell.lo.y + px(4)),
          ImVec2(cell.hi.x - px(4), cell.hi.y - px(4)),
          fade(c.accent, 0.30f),
          px(3));
    if (here) {
      draw->AddRect(cell.lo, cell.hi, c.accent, px(4), 0, std::max(1.0f, px(2)));
      if (std::fmod(ImGui::GetTime(), 1.0) < 0.6 || still())
        draw->AddRectFilled(
            ImVec2(cell.lo.x + cell.w() * 0.28f, cell.hi.y - cell.h() * 0.20f),
            ImVec2(cell.hi.x - cell.w() * 0.28f, cell.hi.y - cell.h() * 0.20f + px(3)),
            c.accent);
    }
    if (look() == Look::kFlightDeck)
      lampLetter(
          draw,
          cell.mid(),
          std::min(box.h() * 0.64f, wide * 0.98f),
          c.readout,
          i < code.size() ? code[i] : ' ');
    else if (i < code.size())
      text(
          draw,
          Face::kReadout,
          box.h() * 0.56f / scale(),
          cell.mid(),
          c.readout,
          code.substr(i, 1),
          0.5f);
  }
}

// The field of the code: it is typed into an unseen field that lies over the windows.
void codeField(NetView &net, const Box &box) {
  constexpr ImGuiCol kUnseen[] = {
      ImGuiCol_FrameBg,
      ImGuiCol_Border,
      ImGuiCol_Text,
      ImGuiCol_TextSelectedBg,
      ImGuiCol_InputTextCursor,
      ImGuiCol_NavCursor};
  for (const auto part : kUnseen)
    ImGui::PushStyleColor(part, IM_COL32(0, 0, 0, 0));
  ImGui::PushStyleVar(
      ImGuiStyleVar_FramePadding,
      ImVec2(px(8), std::max(0.0f, (box.h() - ImGui::GetFontSize()) * 0.5f)));
  ImGui::SetCursorScreenPos(box.lo);
  imgui::textField("Code", net.joinCode, kNetCodeLength, imgui::TextKind::kCode, box.w());
  const bool active = ImGui::IsItemActive();
  const ImGuiInputTextState *state =
      active ? ImGui::GetInputTextState(ImGui::GetItemID()) : nullptr;
  ImGui::PopStyleVar();
  ImGui::PopStyleColor(static_cast<int>(std::size(kUnseen)));
  net.joinCode = sanitizeCode(net.joinCode);
  std::optional<std::size_t> cursor;
  if (active)
    cursor = std::min(
        state != nullptr ? static_cast<std::size_t>(std::max(0, state->GetCursorPos()))
                         : net.joinCode.size(),
        net.joinCode.size());
  codeCells(
      ImGui::GetWindowDrawList(),
      box,
      net.joinCode,
      cursor,
      state != nullptr && state->HasSelection());
}

// A field of text with its frame, `mid` the height of its middle.
void netField(
    const char *label,
    std::string &value,
    std::size_t most,
    imgui::TextKind kind,
    float left,
    float mid,
    float wide) {
  const FieldRim rim;
  ImGui::SetCursorScreenPos(ImVec2(left, std::round(mid - ImGui::GetFrameHeight() * 0.5f)));
  imgui::textField(label, value, most, kind, wide);
}

// Words over several lines, and how high they are.
float words(
    ImDrawList *draw,
    float size,
    ImVec2 at,
    ImU32 colour,
    const std::string &line,
    float room) {
  const float step = px(size * 1.28f);
  return static_cast<float>(wrapped(draw, Face::kBody, size, at, colour, line, room, step)) * step;
}

constexpr const char *kRelayPlain =
    "Messages, code and key are not encrypted. The relay can read them.";
constexpr const char *kKeyKept = "The key is kept in a file as plain text.";

// A field of the relay with its caption at the left, `top` the height of its upper edge.
void relayField(
    std::string &value,
    const char *caption,
    const char *label,
    std::size_t most,
    bool secret,
    float left,
    float top,
    float wide) {
  const float named = px(108), mid = top + px(20);
  fitText(
      ImGui::GetWindowDrawList(),
      Face::kBody,
      18,
      ImVec2(left + px(2), mid),
      colours().ink,
      caption,
      named - px(8));
  netField(
      label,
      value,
      most,
      secret ? imgui::TextKind::kKey : imgui::TextKind::kAddress,
      left + named,
      mid,
      wide - named);
}

// The console at the left: one's name, and what it takes to host.
void hostConsole(UiState &ui, const Scene &scene, bool named) {
  NetView &net = ui.net;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(18), left = scene.left.lo.x + in, right = scene.left.hi.x - in,
              room = right - left;

  const Box who{scene.left.lo, ImVec2(scene.left.hi.x, scene.left.lo.y + px(48 + 48 + 30))};
  float y = scenePart(scene, who, "Your name", Icon::kCrew);
  netField(
      "Your name",
      net.name,
      game::constants::kPlayerNameLength,
      imgui::TextKind::kName,
      left,
      y + px(20),
      room);
  net.name = sanitizeName(net.name);
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(left + px(2), y + px(54)),
      net.name.empty() ? c.warn : c.dim,
      net.name.empty() ? "The others need a name for you." : "This is how the others see you.",
      room);

  const float relayHigh = net.viaRelay ? px(48 + 46 + 46 + 72) : px(48);
  const Box host{
      ImVec2(who.lo.x, who.hi.y + scene.gap),
      ImVec2(who.hi.x, who.hi.y + scene.gap + px(48 + 60 + 62 + 54 + 62 + 6) + relayHigh)};
  y = scenePart(scene, host, "Host", Icon::kDish);
  if (primary("Host a new game", ImVec2(left, y), ImVec2(right, y + px(60)), named, Icon::kPlus))
    openLobbyForm(ui);
  words(
      draw,
      18,
      ImVec2(left + px(2), y + px(60 + 17)),
      c.dim,
      "Choose the mission, the seats and the rules. You get a code for the others.",
      room);
  y += px(60 + 62);
  if (button("Host a saved game", ImVec2(left, y), ImVec2(right, y + px(54)), named, Icon::kFolder))
    ui.netRequests.push_back(HostSaved{});
  words(
      draw,
      18,
      ImVec2(left + px(2), y + px(54 + 17)),
      c.dim,
      "Goes on with a network game that was saved.",
      room);
  y += px(54 + 62);
  toggle(
      "Also through a relay",
      "Also through a relay",
      {},
      ImVec2(left, y),
      ImVec2(right, y + px(40)),
      net.viaRelay);
  if (net.viaRelay) {
    y += px(48);
    relayField(net.relay, "Relay", "Relay##host", kNetAddressMax, false, left, y, room);
    y += px(46);
    relayField(net.relayKey, "Relay key", "Relay key##host", kNetKeyMax, true, left, y, room);
    float under = y + px(40 + 14);
    under += words(draw, 17, ImVec2(left + px(2), under), c.dim, kRelayPlain, room);
    words(draw, 17, ImVec2(left + px(2), under), c.dim, kKeyKept, room);
  }

  // What will happen, in three steps, as far as there is room for them.
  const Box how{ImVec2(host.lo.x, host.hi.y + scene.gap), scene.left.hi};
  if (how.h() < px(100))
    return; // no room: the relay's fields say themselves what is not encrypted
  y = scenePart(scene, how, "How it works", Icon::kBook) + px(6);
  constexpr const char *kSteps[] = {
      "The host opens a lobby and gives the others its code.",
      "The others type the code, then pick the game or type its address.",
      "All play at the same time. The quarter ends when everybody has ended it."};
  const float floor = how.hi.y - (net.viaRelay ? px(8) : px(46));
  for (int i = 0; i < 3; ++i) {
    const float high = static_cast<float>(wrapped(
                           nullptr, Face::kBody, 19, ImVec2(), 0, kSteps[i], room - px(44), 0)) *
        px(24);
    if (y + high > floor)
      break;
    draw->AddCircleFilled(ImVec2(left + px(15), y + px(12)), px(14), fade(c.accent, 0.16f), 32);
    draw->AddCircle(
        ImVec2(left + px(15), y + px(12)),
        px(14),
        fade(c.accent, 0.75f),
        32,
        std::max(1.0f, px(1.6f)));
    text(
        draw,
        Face::kFigures,
        19,
        ImVec2(left + px(15), y + px(12)),
        c.ink,
        std::to_string(i + 1),
        0.5f);
    wrapped(
        draw,
        Face::kBody,
        19,
        ImVec2(left + px(44), y + px(12)),
        c.ink,
        kSteps[i],
        room - px(44),
        px(24));
    y += std::max(high, px(30)) + px(14);
  }
  if (net.viaRelay)
    return; // the relay's fields say what is not encrypted
  icon(draw, Icon::kAlert, ImVec2(left + px(12), how.hi.y - px(26)), 20, c.dim);
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(left + px(32), how.hi.y - px(26)),
      c.dim,
      "Messages and codes are not encrypted.",
      room - px(32));
}

// A game that was found. Returns true while the mouse is over it.
bool lanCard(UiState &ui, std::size_t i, bool coded, const Box &box) {
  const NetLanGame &game = ui.net.lanGames[i];
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const std::string open =
      game.openSeats == 1 ? "1 seat open" : std::to_string(game.openSeats) + " seats open";
  // A running game without an open seat can still have one's own.
  using Update = NetLanGame::Update;
  const std::string seats = game.update == Update::Ours ? "your game needs an update"
      : game.update == Update::Theirs                   ? "the host needs an update"
      : !game.running                                   ? open
      : game.openSeats != 0                             ? "running, " + open
                                                        : "running";
  std::string label = sanitizeName(game.name) + ", " + seats; // the name comes from the network
  std::replace(label.begin(), label.end(), '#', ' '); // for ImGui it would begin an id
  const auto state = hit(label + "##lan" + std::to_string(i), box.lo, box.hi, coded);
  const bool over = ImGui::IsMouseHoveringRect(box.lo, box.hi) && ImGui::IsWindowHovered();
  piece(draw, state.hovered ? Piece::kCardOn : Piece::kCard, box.lo, box.hi);
  const float patch = box.h() - px(16), mid = box.mid().y, x = box.lo.x + px(12) + patch + px(14),
              right = box.hi.x - px(14);
  if (game.mission < kMissions)
    missionPatch(
        draw, game.mission, ImVec2(box.lo.x + px(12) + patch * 0.5f, mid), patch / scale());
  else
    icon(draw, Icon::kGlobe, ImVec2(box.lo.x + px(12) + patch * 0.5f, mid), 34, c.glassDim);
  const ImU32 light = game.update != Update::None ? kAway
      : game.running                              ? kOpen
      : game.openSeats != 0                       ? kHere
                                                  : c.glassDim;
  const float wide = width(Face::kBold, 18, seats);
  text(draw, Face::kBold, 18, ImVec2(right, mid + px(14)), light, seats, 1);
  fitText(
      draw, Face::kHead, 22, ImVec2(x, mid - px(13)), c.glass, sanitizeName(game.name), right - x);
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(x, mid + px(14)),
      c.glassDim,
      game.mission < kMissions ? std::string(eos::data::kGameStates[game.mission].mission.name_text)
                               : "",
      right - x - wide - px(12));
  if (state.pressed)
    ui.netRequests.push_back(Join{game.address, ui.net.joinCode});
  if (over)
    ImGui::SetTooltip(
        "%s",
        (sanitizeName(game.address) +
         (game.update == Update::Ours         ? "\nIt is of a newer version than yours"
              : game.update == Update::Theirs ? "\nIt is of an older version than yours"
                                              : "") +
         (coded ? "" : "\nType its code first"))
            .c_str());
  return over;
}

// The console at the right: the code, the games that were found, and an address. Returns the game
// the mouse is over.
std::optional<std::size_t> joinConsole(UiState &ui, const Scene &scene, bool named, bool &coded) {
  NetView &net = ui.net;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(18), left = scene.right.lo.x + in, right = scene.right.hi.x - in,
              room = right - left;

  const Box code{scene.right.lo, ImVec2(scene.right.hi.x, scene.right.lo.y + px(48 + 76 + 40))};
  float y = scenePart(scene, code, "Join", Icon::kGlobe);
  codeField(net, {ImVec2(left, y), ImVec2(right, y + px(76))});
  coded = named && net.joinCode.size() == kNetCodeLength;
  text(
      draw,
      Face::kBody,
      18,
      ImVec2(left + px(2), y + px(76 + 18)),
      c.dim,
      "The host has it in the lobby and under Players.");

  const Box address{ImVec2(code.lo.x, scene.right.hi.y - px(48 + 44 + 48 + 50)), scene.right.hi};
  const Box games{
      ImVec2(code.lo.x, code.hi.y + scene.gap), ImVec2(code.hi.x, address.lo.y - scene.gap)};
  y = scenePart(scene, games, "Games on this network", Icon::kOrbit);
  std::optional<std::size_t> over;
  const Box list{ImVec2(left - px(4), y), ImVec2(right + px(4), games.hi.y - px(12))};
  if (net.lanGames.empty()) {
    piece(draw, Piece::kInset, list.lo, list.hi);
    const ImVec2 mid = list.mid();
    if (list.h() > px(120)) { // a dish that listens
      icon(
          draw,
          Icon::kDish,
          ImVec2(mid.x, mid.y - px(26)),
          44,
          fade(
              c.glassDim,
              still() ? 0.8f
                      : 0.55f + 0.35f * std::sin(static_cast<float>(ImGui::GetTime()) * 2.4f)));
      text(
          draw,
          Face::kBody,
          18,
          ImVec2(mid.x, mid.y + px(46)),
          c.glassDim,
          "Still listening.",
          0.5f);
    }
    text(
        draw,
        Face::kBold,
        21,
        ImVec2(mid.x, mid.y + px(list.h() > px(120) ? 20 : 0)),
        c.glass,
        "None found.",
        0.5f);
  } else {
    const float card = px(72), gap = px(8),
                all = static_cast<float>(net.lanGames.size()) * (card + gap) - gap;
    beginRegion("##lanGames", list);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float wide = list.w() - px(all > list.h() ? 16 : 0);
    for (std::size_t i = 0; i < net.lanGames.size(); ++i) {
      const float at = start.y + static_cast<float>(i) * (card + gap);
      if (lanCard(ui, i, coded, {ImVec2(start.x, at), ImVec2(start.x + wide, at + card)}))
        over = i;
    }
    ImGui::EndChild();
  }

  y = scenePart(
      scene,
      address,
      net.joinRelay ? "Relay" : "Address",
      net.joinRelay ? Icon::kDish : Icon::kFind);
  const float half = std::round(room * 0.5f);
  if (segment(
          "Address##way",
          ImVec2(left, y),
          ImVec2(left + half, y + px(36)),
          !net.joinRelay,
          c.accent))
    net.joinRelay = false;
  if (segment(
          "Relay##way", ImVec2(left + half, y), ImVec2(right, y + px(36)), net.joinRelay, c.accent))
    net.joinRelay = true;
  y += px(44);
  const float key = px(112);
  std::string &target = net.joinRelay ? net.relay : net.address;
  netField(
      net.joinRelay ? "Relay##join" : "Address",
      target,
      kNetAddressMax,
      imgui::TextKind::kAddress,
      left,
      y + px(20),
      room - key - px(10));
  if (button(
          "Join",
          ImVec2(right - key, y),
          ImVec2(right, y + px(40)),
          coded && !target.empty(),
          Icon::kNext,
          19))
    ui.netRequests.push_back(Join{target, net.joinCode, net.joinRelay});
  words(
      draw,
      net.joinRelay ? 17 : 18,
      ImVec2(left + px(2), y + px(54)),
      c.dim,
      net.joinRelay ? kRelayPlain : "For a game that is not in the list.",
      room);
  return over;
}

// The Earth with the relay over it, and the games that were found.
void networkView(const UiState &ui, const Scene &scene, bool idle, bool coded, int over) {
  const NetView &net = ui.net;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Relay relay = relayAt(scene);
  constexpr ImVec2 kYou(775, 640),
      kSites[] = {
          ImVec2(1012, 596),
          ImVec2(930, 808),
          ImVec2(884, 546),
          ImVec2(1048, 716),
          ImVec2(842, 716),
          ImVec2(708, 742)};
  waves(draw, relay.down, px(250), c.accent, net.lanGames.empty() ? 0.55f : 0.25f);
  const ImVec2 you = earthPoint(scene, kYou);
  const auto site = [&](ImVec2 at, ImU32 light, std::string name, bool lit) {
    if (!lit && width(Face::kBold, 19, name) > px(150)) { // the whole name is in the list
      while (name.size() > 2 && width(Face::kBold, 19, name + ".") > px(150))
        name.pop_back();
      name += '.';
    }
    draw->AddCircleFilled(at, px(20), fade(light, 0.18f), 32);
    lamp(draw, at, lit ? 21 : 16, light);
    viewText(draw, Face::kBold, 19, ImVec2(at.x, at.y + px(26)), IM_COL32_WHITE, name, 0.5f);
  };
  for (std::size_t i = 0; i < std::min(net.lanGames.size(), std::size(kSites)); ++i) {
    const ImVec2 at = earthPoint(scene, kSites[i]);
    const ImU32 light = net.lanGames[i].running ? kOpen
        : net.lanGames[i].openSeats != 0        ? kHere
                                                : c.glassDim;
    const bool lit = over == static_cast<int>(i);
    const Line line = spaced({relay.right, at}, px(6));
    if (coded || lit)
      beam(
          draw,
          line,
          px(lit ? 2.6f : 1.8f),
          light,
          lit ? 1.0f : 0.7f,
          lit ? std::vector<ImU32>{light, light} : std::vector<ImU32>{light});
    else
      dashes(draw, line, std::max(1.0f, px(1.6f)), fade(light, 0.6f));
    site(at, light, sanitizeName(net.lanGames[i].name), lit);
  }
  if (!net.name.empty()) {
    const Line line = spaced({relay.left, you}, px(6));
    if (idle)
      dashes(draw, line, std::max(1.0f, px(1.6f)), fade(c.accent, 0.6f));
    else
      beam(draw, line, px(2.4f), c.accent, 1.0f, {c.accent, c.accent, c.accent});
    site(you, c.accent, net.name, true);
  }
  drawRelay(draw, relay);
}

// What there is to do or to know, on a sheet of glass at the foot of the view.
void networkState(UiState &ui, const Scene &scene, bool idle, bool coded) {
  const NetView &net = ui.net;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const bool connecting = net.phase == NetPhase::Connecting;
  std::string line = !net.message.empty()  ? net.message
      : connecting                         ? std::string()
      : net.name.empty()                   ? "Type your name to begin."
      : !coded                             ? "Host a game, or type the code of one to join it."
      : net.joinRelay && net.relay.empty() ? "Type the relay's name and press Join."
      : net.joinRelay                      ? "Press Join to reach the game through the relay."
      : net.lanGames.empty()               ? "Type the address of the host and press Join."
                                           : "Pick a game in the list, or type its address.";
  const bool alert = !net.message.empty(), leave = !idle, rejoin = net.canRejoin;
  const float keys = (leave ? px(150 + 10) : 0.0f) + (rejoin ? px(170 + 10) : 0.0f), side = px(20),
              in = px(22);
  const float left = scene.view.lo.x + side + in + px(44),
              room = scene.view.hi.x - side - px(12) - keys - left;
  const std::string head = connecting ? "Connecting..." : std::string();
  const float lines = line.empty()
      ? 0.0f
      : static_cast<float>(wrapped(nullptr, Face::kBody, 21, ImVec2(), 0, line, room, 0));
  const float high = std::max(px(74), px(36) + (head.empty() ? 0.0f : px(28)) + lines * px(27));
  const Box plate{
      ImVec2(scene.view.lo.x + side, scene.view.hi.y - side - high),
      ImVec2(scene.view.hi.x - side, scene.view.hi.y - side)};
  glass(draw, plate);
  const float mid = plate.mid().y;
  icon(
      draw,
      alert            ? Icon::kAlert
          : connecting ? Icon::kDish
                       : Icon::kNext,
      ImVec2(plate.lo.x + in + px(12), mid),
      28,
      alert ? c.money : c.accent);
  float y = mid - ((head.empty() ? 0.0f : px(28)) + lines * px(27)) * 0.5f + px(14);
  if (!head.empty()) {
    text(draw, Face::kHead, 22, ImVec2(left, y), c.glass, head);
    y += px(28);
  }
  if (!line.empty())
    wrapped(draw, Face::kBody, 21, ImVec2(left, y), alert ? c.money : c.glass, line, room, px(27));
  float right = plate.hi.x - px(12);
  if (leave) {
    if (button(
            "Leave",
            ImVec2(right - px(150), mid - px(25)),
            ImVec2(right, mid + px(25)),
            true,
            Icon::kCross))
      ui.netRequests.push_back(Leave{});
    right -= px(150 + 10);
  }
  if (rejoin &&
      button(
          "Rejoin",
          ImVec2(right - px(170), mid - px(25)),
          ImVec2(right, mid + px(25)),
          idle,
          Icon::kRotate))
    ui.netRequests.push_back(Rejoin{});
}

} // namespace

void drawNetwork(UiState &ui) {
  NetView &net = ui.net;
  const bool idle = net.phase == NetPhase::Off, narrow = ImGui::GetIO().DisplaySize.x < px(1800);
  const auto bar =
      beginBar("Network Game", "Up to four people play one game together.", "Back", idle);
  endBar();
  const Scene scene =
      beginScene("##network", Place::kLagrange, narrow ? 400 : 440, narrow ? 440 : 480, 0);
  // The consoles first, for what they hold decides what the view shows; the view is drawn below
  // them.
  const bool named = idle && !net.name.empty();
  bool coded = named && net.joinCode.size() == kNetCodeLength;
  int &over = *ImGui::GetStateStorage()->GetIntRef(ImGui::GetID("##over"), -1);
  networkView(ui, scene, idle, coded, over);
  networkState(ui, scene, idle, coded);
  sceneSides(scene);
  hostConsole(ui, scene, named);
  const auto pointed = joinConsole(ui, scene, named, coded);
  over = pointed ? static_cast<int>(*pointed) : -1;
  endScene();
  beginFoot(true);
  endFoot();
  if (bar.back) {
    ui.netRequests.push_back(Search{false});
    ui.screen = Screen::Title;
  }
}

namespace {

// One seat of the lobby: a part of a console.
void lobbySeat(UiState &ui, std::size_t s, const Scene &scene, const Box &box) {
  const NetView &net = ui.net;
  const NetSeat &seat = net.seats[s];
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const std::string number = std::to_string(s + 1);
  const float top = scenePart(scene, box, "Seat " + number, Icon::kCrew);
  const float in = px(18), left = box.lo.x + in, right = box.hi.x - in;
  const Box glassy{ImVec2(left, top), ImVec2(right, box.hi.y - px(16))};
  piece(draw, Piece::kInset, glassy.lo, glassy.hi);
  if (seat.kind == game::PlayerKind::kEmpty) {
    text(draw, Face::kBody, 20, glassy.mid(), c.glassDim, "Not in this game", 0.5f);
    return;
  }
  const bool person = seat.kind == game::PlayerKind::kHuman, own = person && s == net.seat,
             open = person && seat.presence == NetPresence::Open,
             away = person && seat.presence == NetPresence::Away;
  const ImU32 light = !person ? kMachine : open ? kOpen : away ? kAway : kHere;
  const bool key = net.host && person && !own && !open;
  const float mid = glassy.mid().x, room = glassy.w() - px(24), low = key ? px(56) : 0.0f,
              rest = glassy.h() - low;
  const float ring = std::clamp((rest - px(96)) / scale(), 60.0f, 150.0f),
              y = glassy.lo.y + (rest - px(ring + 74)) * 0.5f + px(ring * 0.5f);
  if (open && !still()) {
    const float t =
        static_cast<float>(std::fmod(ImGui::GetTime() * 0.5 + static_cast<double>(s) * 0.25, 1.0));
    draw->AddCircle(
        ImVec2(mid, y),
        px(ring * 0.5f) * (1.0f + 0.25f * t),
        fade(light, 0.45f * (1.0f - t)),
        64,
        std::max(1.0f, px(2)));
  }
  emblem(
      draw,
      !person    ? Icon::kChip
          : open ? Icon::kWait
          : away ? Icon::kDish
                 : Icon::kCrew,
      ImVec2(mid, y),
      ring,
      light);
  const std::string name = open ? "Open" : seat.name;
  fitText(
      draw,
      Face::kHead,
      25,
      ImVec2(mid, y + px(ring * 0.5f + 28)),
      open ? c.glassDim : c.glass,
      name,
      room,
      0.5f);
  const std::string state = !person ? "computer"
      : open                        ? "waits for a player"
      : away                        ? "is away"
      : own                         ? "that is you"
                                    : "is here";
  fitText(draw, Face::kBody, 20, ImVec2(mid, y + px(ring * 0.5f + 58)), light, state, room, 0.5f);
  imgui::record(
      "Seat " + number + ": " + name + ", " + state,
      glassy.lo,
      ImVec2(glassy.hi.x, glassy.hi.y - low),
      false);
  if (key &&
      button(
          "Release seat##" + number,
          ImVec2(glassy.lo.x + px(12), glassy.hi.y - px(52)),
          ImVec2(glassy.hi.x - px(12), glassy.hi.y - px(12)),
          true,
          Icon::kExit,
          18))
    ui.netRequests.push_back(Release{static_cast<std::uint8_t>(s)});
}

// The relay with its beams to the seats, the code under it, and how the host can be reached.
void lobbyView(UiState &ui, const Scene &scene, const std::array<Box, 4> &seats, std::size_t open) {
  const NetView &net = ui.net;
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Relay relay = relayAt(scene);
  for (std::size_t s = 0; s < seats.size(); ++s) {
    const NetSeat &seat = net.seats[s];
    if (seat.kind == game::PlayerKind::kEmpty)
      continue;
    const bool left = s < 2, person = seat.kind == game::PlayerKind::kHuman;
    const ImVec2 from(left ? seats[s].hi.x : seats[s].lo.x, seats[s].mid().y + px(12)),
        dish = left ? relay.left : relay.right;
    const ImU32 light = !person              ? kMachine
        : seat.presence == NetPresence::Here ? kHere
        : seat.presence == NetPresence::Away ? kAway
                                             : kOpen;
    const Line line = spaced(fall(from, dish), px(6));
    if (person && seat.presence != NetPresence::Here)
      dashes(draw, line, std::max(1.0f, px(1.8f)), fade(light, 0.75f));
    else
      beam(draw, line, px(2.4f), light, 1.0f, {light, light});
    socket(draw, from, light, person && seat.presence != NetPresence::Here ? 0.0f : 1.0f);
  }
  drawRelay(draw, relay);

  // How to come here, at the foot, and what is played, which only its host knows.
  const bool known = net.host && !net.saved && ui.setup.mission < kMissions;
  const std::string mission = known
      ? std::string(eos::data::kGameStates[ui.setup.mission].mission.name_text)
      : std::string();
  const std::string timer =
      net.timerMinutes > 0 ? std::to_string(net.timerMinutes) + " min a quarter" : "No turn timer";
  const float patch = px(92),
              named = known
      ? std::max(width(Face::kHead, 21, mission), width(Face::kBody, 18, timer))
      : 0.0f;
  const float side = px(20), in = px(22),
              shown = known ? patch + px(14) + named + px(8 + 22) : 0.0f,
              room = scene.view.w() - 2 * (side + in) - px(34) - shown;
  std::string state = net.host
      ? (net.saved       ? (open == 0 ? "Everybody is here."
                                      : "A saved game can start without the others: they can come later.")
             : open == 0 ? "Everybody is here. Start when you are ready."
             : open == 1 ? "One seat is still open."
                         : std::to_string(open) + " seats are still open.")
      : "The host starts the game when everybody is here.";
  if (!net.message.empty())
    state = net.message;
  float high = px(34);
  for (const auto &line : net.reach)
    high +=
        static_cast<float>(wrapped(nullptr, Face::kBody, 20, ImVec2(), 0, line, room, 0)) * px(26);
  const float said =
      static_cast<float>(wrapped(nullptr, Face::kBold, 21, ImVec2(), 0, state, room, 0)) * px(27);
  high += said + (net.reach.empty() ? 0.0f : px(12));
  if (known)
    high = std::max(high, patch + px(20));
  const Box plate{
      ImVec2(scene.view.lo.x + side, scene.view.hi.y - side - high),
      ImVec2(scene.view.hi.x - side, scene.view.hi.y - side)};
  glass(draw, plate);
  if (known) {
    const float left = plate.hi.x - shown, mid = plate.mid().y;
    draw->AddLine(
        ImVec2(left - px(8), plate.lo.y + px(14)),
        ImVec2(left - px(8), plate.hi.y - px(14)),
        fade(c.glassDim, 0.35f));
    missionPatch(draw, ui.setup.mission, ImVec2(left + px(8) + patch * 0.5f, mid), patch / scale());
    text(draw, Face::kHead, 21, ImVec2(left + px(8 + 14) + patch, mid - px(14)), c.glass, mission);
    text(draw, Face::kBody, 18, ImVec2(left + px(8 + 14) + patch, mid + px(14)), c.glassDim, timer);
  }
  const float x = plate.lo.x + in;
  float y = plate.lo.y + px(17 + 13);
  icon(
      draw,
      !net.message.empty()         ? Icon::kAlert
          : open == 0 || !net.host ? Icon::kNext
                                   : Icon::kWait,
      ImVec2(x + px(10), y),
      22,
      !net.message.empty() || (net.host && open != 0) ? c.money : c.goodGlass);
  wrapped(
      draw,
      Face::kBold,
      21,
      ImVec2(x + px(34), y),
      !net.message.empty() ? c.money : c.glass,
      state,
      room,
      px(27));
  y += said + px(12);
  for (const auto &line : net.reach) {
    icon(draw, Icon::kGlobe, ImVec2(x + px(10), y), 20, c.glassDim);
    const float tall =
        static_cast<float>(
            wrapped(draw, Face::kBody, 20, ImVec2(x + px(34), y), c.glassDim, line, room, px(26))) *
        px(26);
    y += tall;
  }

  // The code, as large as there is room for between the relay and that.
  const float upper = relay.down.y + relay.wide * 0.115f + px(18), lower = plate.lo.y - px(18),
              wide = std::min(scene.view.w() - px(150), px(620));
  const float cell = std::clamp(lower - upper - px(46 + 56), px(64), px(118));
  const float head = std::max(upper, upper + (lower - upper - cell - px(46 + 56)) * 0.42f);
  const Box code{
      ImVec2(scene.view.mid().x - wide * 0.5f, head),
      ImVec2(scene.view.mid().x + wide * 0.5f, head + px(46) + cell + px(56))};
  glass(
      draw, {ImVec2(code.lo.x - px(18), code.lo.y), ImVec2(code.hi.x + px(18), code.hi.y)}, 0.92f);
  text(
      draw,
      Face::kBold,
      19,
      ImVec2(code.mid().x, code.lo.y + px(25)),
      c.glassDim,
      "CODE OF THIS GAME",
      0.5f,
      3.0f);
  const Box cells{
      ImVec2(code.lo.x, code.lo.y + px(46)), ImVec2(code.hi.x, code.lo.y + px(46) + cell)};
  codeCells(draw, cells, net.code, std::nullopt, false);
  imgui::record(net.code, cells.lo, cells.hi, false);
  float &copied = *ImGui::GetStateStorage()->GetFloatRef(ImGui::GetID("##copied"), -10.0f);
  const bool fresh = static_cast<float>(ImGui::GetTime()) - copied < 2.0f;
  if (button(
          fresh ? "Copied##code" : "Copy##code",
          ImVec2(code.mid().x - px(70), code.hi.y - px(46)),
          ImVec2(code.mid().x + px(70), code.hi.y - px(10)),
          true,
          fresh ? Icon::kCheck : Icon::kNone,
          18)) {
    ImGui::SetClipboardText(net.code.c_str());
    copied = static_cast<float>(ImGui::GetTime());
  }
}

} // namespace

void drawLobby(UiState &ui) {
  const NetView &net = ui.net;
  const bool narrow = ImGui::GetIO().DisplaySize.x < px(1800);
  std::size_t open = 0;
  for (const auto &seat : net.seats)
    open += seat.kind == game::PlayerKind::kHuman && seat.presence == NetPresence::Open ? 1U : 0U;
  const auto bar = beginBar(
      "Lobby",
      net.host ? "Give the others the code and an address."
               : "You are in. The code lets others in too.",
      "Leave");
  bool start = false;
  if (net.host) {
    const float wide = px(narrow ? 214 : 240);
    start = primary(
        "Start",
        ImVec2(bar.free.hi.x - wide, bar.free.lo.y),
        bar.free.hi,
        net.saved || open == 0,
        Icon::kShuttle);
  }
  endBar();
  const Scene scene =
      beginScene("##lobby", Place::kLagrange, narrow ? 330 : 380, narrow ? 330 : 380, 0);
  std::array<Box, 4> seats;
  for (std::size_t s = 0; s < seats.size(); ++s) {
    const Box &side = s < 2 ? scene.left : scene.right;
    const float half = std::round((side.h() - scene.gap) * 0.5f);
    seats[s] = s % 2 == 0 ? Box{side.lo, ImVec2(side.hi.x, side.lo.y + half)}
                          : Box{ImVec2(side.lo.x, side.hi.y - half), side.hi};
  }
  lobbyView(ui, scene, seats, open);
  sceneSides(scene);
  for (std::size_t s = 0; s < seats.size(); ++s)
    lobbySeat(ui, s, scene, seats[s]);
  endScene();
  beginFoot(true);
  endFoot();
  if (start)
    ui.netRequests.push_back(StartGame{});
  if (bar.back) {
    ui.netRequests.push_back(Leave{});
    ui.screen = Screen::Title;
  }
}

} // namespace eos::frontend
