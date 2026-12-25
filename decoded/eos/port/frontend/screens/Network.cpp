// The Network screen and the lobby (P17 3.8). What a button asks goes to ui.netRequests.
#include "Network.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>

#include "../../data/generated/records.hpp"
#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

constexpr std::size_t kMissionCount = 7;

// One game of the list as its button's text. The name comes from the network: without '#',
// which ImGui would read as the start of an id.
std::string lanText(const NetLanGame &game) {
  std::string name = sanitizeName(game.name);
  std::replace(name.begin(), name.end(), '#', ' ');
  std::string text = name + " (" + sanitizeName(game.address) + ")";
  if (game.mission < kMissionCount)
    text += ", " + std::string(eos::data::kGameStates[game.mission].mission.name_text);
  text += ", open seats: " + std::to_string(game.openSeats);
  if (game.running)
    text += ", running";
  std::replace(text.begin(), text.end(), '#', ' ');
  return text;
}

std::string seatText(const NetSeat &seat) {
  if (seat.kind == game::PlayerKind::kComputer)
    return seat.name + " (computer)";
  switch (seat.presence) {
  case NetPresence::Open:
    break;
  case NetPresence::Here:
    return seat.name + " is here";
  case NetPresence::Away:
    return seat.name + " is away";
  }
  return "open";
}

} // namespace

void drawNetwork(UiState &ui) {
  NetView &net = ui.net;
  imgui::beginFullWindow("Network");
  imgui::text("Network Game");
  ImGui::Separator();
  imgui::textField(
      "Your name", net.name, game::constants::kPlayerNameLength, imgui::TextKind::kName);
  net.name = sanitizeName(net.name);
  const bool idle = net.phase == NetPhase::Off;
  const bool named = idle && !net.name.empty();
  if (imgui::button("Host a new game", named))
    openLobbyForm(ui);
  ImGui::SameLine();
  if (imgui::button("Host a saved game", named))
    ui.netRequests.push_back(HostSaved{});

  ImGui::Spacing();
  ImGui::Separator();
  imgui::heading("Join");
  imgui::textField("Code", net.joinCode, kNetCodeLength, imgui::TextKind::kCode);
  net.joinCode = sanitizeCode(net.joinCode);
  const bool coded = named && net.joinCode.size() == kNetCodeLength;
  imgui::text("Games on this network");
  const float height = std::max(ImGui::GetContentRegionAvail().y * 0.4f, 80.0f);
  if (ImGui::BeginChild("##lanGames", ImVec2(0.0f, height), ImGuiChildFlags_Borders)) {
    if (net.lanGames.empty())
      imgui::text("None found.");
    for (std::size_t i = 0; i < net.lanGames.size(); ++i) {
      if (imgui::button(lanText(net.lanGames[i]) + "##lan" + std::to_string(i), coded))
        ui.netRequests.push_back(Join{net.lanGames[i].address, net.joinCode});
    }
  }
  ImGui::EndChild();
  imgui::textField("Address", net.address, kNetAddressMax, imgui::TextKind::kAddress);
  ImGui::SameLine();
  if (imgui::button("Join", coded && !net.address.empty()))
    ui.netRequests.push_back(Join{net.address, net.joinCode});

  ImGui::Spacing();
  imgui::text("Messages and codes are not encrypted.");
  if (net.phase == NetPhase::Connecting)
    imgui::text("Connecting...");
  if (!net.message.empty())
    imgui::wrappedText(net.message);
  if (net.canRejoin) {
    if (imgui::button("Rejoin", idle))
      ui.netRequests.push_back(Rejoin{});
    ImGui::SameLine();
  }
  if (!idle) {
    if (imgui::button("Leave"))
      ui.netRequests.push_back(Leave{});
    ImGui::SameLine();
  }
  if (imgui::button("Back", idle)) {
    ui.netRequests.push_back(Search{false});
    ui.screen = Screen::Title;
  }
  imgui::endPage();
}

void drawLobby(UiState &ui) {
  const NetView &net = ui.net;
  imgui::beginFullWindow("Lobby");
  imgui::text("Lobby");
  ImGui::Separator();
  imgui::text("Code");
  ImGui::SetWindowFontScale(3.0f);
  imgui::text(net.code);
  ImGui::SetWindowFontScale(1.0f);
  for (const auto &line : net.reach)
    imgui::wrappedText(line);
  ImGui::Spacing();
  imgui::heading("Seats");
  bool open = false;
  for (std::size_t s = 0; s < net.seats.size(); ++s) {
    const NetSeat &seat = net.seats[s];
    if (seat.kind == game::PlayerKind::kEmpty)
      continue;
    const bool person = seat.kind == game::PlayerKind::kHuman;
    open = open || (person && seat.presence == NetPresence::Open);
    imgui::text("Slot " + std::to_string(s + 1) + ": " + seatText(seat));
    if (net.host && person && s != net.seat && seat.presence != NetPresence::Open) {
      ImGui::SameLine();
      if (imgui::button("Release seat##" + std::to_string(s + 1)))
        ui.netRequests.push_back(Release{static_cast<std::uint8_t>(s)});
    }
  }
  ImGui::Spacing();
  if (!net.message.empty())
    imgui::wrappedText(net.message);
  if (net.host) {
    if (imgui::button("Start", net.saved || !open))
      ui.netRequests.push_back(StartGame{});
    ImGui::SameLine();
  }
  if (imgui::button("Leave")) {
    ui.netRequests.push_back(Leave{});
    ui.screen = Screen::Title;
  }
  imgui::endPage();
}

} // namespace eos::frontend
