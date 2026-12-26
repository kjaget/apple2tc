#include "SavedGames.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include <utility>

#include "../../app/GameSession.hpp"
#include "../../game/queries/Texts.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../../net/NetSave.hpp"
#include "../Format.hpp"

namespace eos::frontend::host {

namespace {

namespace fs = std::filesystem;
constexpr Uint64 kLargest = 8U << 20U; // a saved game is some 10 to 100 KB
constexpr std::size_t kMostRead = 200; // of the newest; the others are only named

std::string timeText(SDL_Time when) {
  SDL_DateTime at{};
  if (when == 0 || !SDL_TimeToDateTime(when, &at, true))
    return {};
  constexpr const char *kMonths[] = {
      "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  const auto two = [](int value) { return (value < 10 ? "0" : "") + std::to_string(value); };
  return std::to_string(at.day) + " " + kMonths[std::clamp(at.month, 1, 12) - 1] + " " +
      std::to_string(at.year) + ", " + two(at.hour) + ":" + two(at.minute);
}

SavedGame describe(const fs::path &path) {
  SavedGame saved;
  std::ifstream file(path, std::ios::binary);
  state::Blob blob((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  if (blob.size() >= net::kMagic.size() &&
      std::equal(net::kMagic.begin(), net::kMagic.end(), blob.begin())) {
    const auto save = net::readNetSave(blob);
    if (!save)
      return saved;
    saved.network = true;
    blob = save->start;
  }
  app::GameSession session;
  if (!session.load(blob).accepted)
    return saved;
  const game::Game &game = session.game();
  const auto bar = game::queries::topBar(game, 0);
  saved.readable = true;
  saved.mission = game.mission();
  saved.missionName =
      game::queries::missionFacts(saved.mission, game::MissionDifficulty::kNormal, true, false)
          .name;
  saved.ended = bar.phase == game::Phase::kMissionEnd;
  saved.quarter =
      saved.ended && bar.quarter > 0 ? bar.quarter - 1U : bar.quarter; // the last one played
  saved.limit = bar.quarterLimit;
  saved.date = date(game::queries::dateOf(static_cast<std::uint8_t>(saved.quarter)));
  for (const auto &player : game.playerSetups()) {
    if (player.kind != game::PlayerKind::kEmpty)
      saved.players.push_back(
          {player.name, player.color, player.kind == game::PlayerKind::kComputer});
  }
  return saved;
}

} // namespace

SavedGames savedGames(const std::string &folder) {
  struct Found {
    fs::path path;
    SDL_PathInfo info{};
  };
  std::vector<Found> found;
  std::error_code error;
  for (fs::directory_iterator it(fs::u8path(folder), error), end; !error && it != end;
       it.increment(error)) {
    Found one{it->path(), {}};
    if (one.path.extension() == ".eos" && SDL_GetPathInfo(one.path.u8string().c_str(), &one.info) &&
        one.info.type == SDL_PATHTYPE_FILE)
      found.push_back(std::move(one));
  }
  std::sort(found.begin(), found.end(), [](const Found &a, const Found &b) {
    return a.info.modify_time != b.info.modify_time ? a.info.modify_time > b.info.modify_time
                                                    : a.path.filename() < b.path.filename();
  });
  SavedGames result;
  for (const auto &one : found) {
    SavedGame game = one.info.size <= kLargest && result.files.size() < kMostRead
        ? describe(one.path)
        : SavedGame{};
    game.written = timeText(one.info.modify_time);
    result.files.push_back(one.path.filename().u8string());
    result.games.push_back(std::move(game));
  }
  return result;
}

} // namespace eos::frontend::host
