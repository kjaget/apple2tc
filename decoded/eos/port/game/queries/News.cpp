#include "News.hpp"

#include <algorithm>
#include <string_view>

#include "../../data/generated/news_texts.hpp"
#include "Calendar.hpp"

namespace eos::game::queries {
namespace {

constexpr std::size_t kList6Items = 104;
constexpr std::size_t kTypes = 11;
constexpr std::size_t kTechnologies = 16;
constexpr std::size_t kTechnologySentences = 4;
constexpr std::size_t kMarketSentences = 5;
constexpr std::size_t kShuttleSentences = 15;
constexpr std::size_t kMissionSentences = 85;

// List 6 items the sentence uses (news.md 3.1-3.3; rows list6:N of news-texts.tsv).
constexpr std::size_t kFromLabel = 6; // "From: "
constexpr std::size_t kTopicLabel = 11; // "Topic : "
constexpr std::size_t kFirstTopic = 12; // type + 12
constexpr std::size_t kSpaceShuttle = 0x18; // "Space Shuttle "
constexpr std::size_t kSpaceStation = 0x19; // "Space Station "
constexpr std::size_t kComma = 0x1B; // ", "
constexpr std::size_t kPeriod = 0x1C; // "."
constexpr std::size_t kProbe = 0x1D; // "'s probe"
constexpr std::size_t kHasReported = 0x1E; // " has reported."
constexpr std::size_t kTwoSpaces = 0x1F; // "  "
constexpr std::size_t kWho = 0x20; // + d
constexpr std::size_t kVerb = 0x40; // + e
constexpr std::size_t kWhen = 0x48; // + last
constexpr std::size_t kSponsorVerb = 0x50; // + c
constexpr std::size_t kOpCostRise = 0x54; // + c
constexpr std::size_t kCostRise = 0x58; // + c
constexpr std::size_t kLoanSentence = 0x5C; // + c
constexpr std::size_t kOpenPoints = 0x65; // "("
constexpr std::size_t kMissionPoints = 0x66; // " mission points)"
constexpr std::size_t kModuleTo = 0x67; // " module to "

// The port's sentences for a fall of upkeep (type 5) and of price (type 6), c = 4..7: the
// original has only rises (deliberate difference, user decision, 2026-12-23).
constexpr std::size_t kFirstFall = 4;
constexpr std::array<std::string_view, 4> kOpCostFall{
    "EOS Central lowered the operating cost for the ",
    "better logistics have lowered the operating cost for the ",
    "lower supply charges brought down the operating cost for the ",
    "simpler maintenance reduced the cost of the "};
constexpr std::array<std::string_view, 4> kCostFall{
    "EOS Central announced a price cut for the ",
    "TMasters Inc, builders of station modules, lowered the price for the ",
    "lower raw material costs from Clipper Mill Alloys reduced the price for the ",
    "Hopkins Construction announced a price cut for the "};

constexpr std::uint8_t kEmptyQueueType = 0x20; // news.md 4.4
constexpr std::uint8_t kUnusedItem = 0xFF; // news.md 2.1: byte 0 of an unused item
constexpr std::size_t kNameRoom = 10; // planet location names, +$40 + 10L
constexpr int kFirstYear = 1996;

struct Tables {
  std::array<std::string_view, kList6Items> list6{};
  std::array<std::size_t, kTypes> from{};
  std::array<std::array<std::string_view, kTechnologySentences>, kTechnologies> technology{};
  std::array<std::array<std::string_view, kMarketSentences>, kTechnologies> market{};
  std::array<std::string_view, kTechnologies> company{};
  std::array<std::string_view, kShuttleSentences> shuttle{};
  std::array<std::string_view, kMissionSentences> mission{};
};

// The number after `prefix` in `key` (and after the next ':' when `second` is given).
bool parseKey(
    std::string_view key,
    std::string_view prefix,
    std::size_t &first,
    std::size_t *second = nullptr) {
  if (key.substr(0, prefix.size()) != prefix)
    return false;
  key.remove_prefix(prefix.size());
  const auto number = [](std::string_view digits, std::size_t &value) {
    if (digits.empty())
      return false;
    value = 0;
    for (const char c : digits) {
      if (c < '0' || c > '9')
        return false;
      value = value * 10 + static_cast<std::size_t>(c - '0');
    }
    return true;
  };
  if (second == nullptr)
    return number(key, first);
  const auto colon = key.find(':');
  return colon != std::string_view::npos && number(key.substr(0, colon), first) &&
      number(key.substr(colon + 1), *second);
}

Tables buildTables() {
  Tables tables;
  for (const auto &row : eos::data::kNewsTexts) {
    std::size_t i = 0;
    std::size_t j = 0;
    if (parseKey(row.key, "list6:", i) && i < kList6Items) {
      tables.list6[i] = row.text;
    } else if (parseKey(row.key, "from-by-type:", i) && i < kTypes) {
      std::size_t item = 0;
      if (parseKey(row.text, "list6:", item))
        tables.from[i] = item;
    } else if (
        parseKey(row.key, "technology:", i, &j) && i < kTechnologies && j < kTechnologySentences) {
      tables.technology[i][j] = row.text;
    } else if (parseKey(row.key, "market:", i, &j) && i < kTechnologies && j < kMarketSentences) {
      tables.market[i][j] = row.text;
    } else if (parseKey(row.key, "company:", i) && i < kTechnologies) {
      tables.company[i] = row.text;
    } else if (parseKey(row.key, "shuttle:", i) && i < kShuttleSentences) {
      tables.shuttle[i] = row.text;
    } else if (parseKey(row.key, "mission:", i) && i < kMissionSentences) {
      tables.mission[i] = row.text;
    }
  }
  return tables;
}

const Tables &tables() {
  static const Tables built = buildTables();
  return built;
}

// List 6 item i; an index past the table (a damaged item) prints nothing.
std::string_view l6(std::size_t i) {
  return i < kList6Items ? tables().list6[i] : std::string_view{};
}

// A Pascal string (length byte, then the text) printed as one unit (op 3C): the stored
// length, not trimmed.
template <std::size_t N>
std::string
pascal(const std::array<std::uint8_t, N> &bytes, std::size_t offset = 0, std::size_t room = N) {
  if (offset >= N)
    return {};
  room = std::min(room, N - offset);
  const std::size_t length = std::min<std::size_t>(bytes[offset], room - 1);
  return std::string(reinterpret_cast<const char *>(bytes.data() + offset + 1), length);
}

// op 3D: a number in tenths with one decimal and a space: 821 -> "82.1 ", 5 -> "0.5 ".
std::string tenths(std::uint32_t value) {
  std::string digits = std::to_string(value);
  if (digits.size() < 2)
    digits.insert(0, 1, '0');
  digits.insert(digits.size() - 1, 1, '.');
  return digits + ' ';
}

std::string playerName(const Game &game, std::size_t p) {
  const auto &setups = game.playerSetups();
  return p < setups.size() ? setups[p].name : std::string{};
}

// Kind-7 record d: the station with that id. A station with no name shows the label the
// rest of the port shows for it (app/GameSession.cpp stationLabel).
std::string stationName(const Game &game, std::size_t d) {
  for (const auto &station : game.state().stations) {
    if (station.id.value() != d)
      continue;
    const auto &name = station.name;
    return name.empty() ? "E " + std::to_string(100 + station.id.value() % 32) : name;
  }
  return {};
}

std::string moduleName(const Game &game, std::size_t m) {
  const auto &modules = game.state().module_definitions;
  return m < modules.size() ? pascal(modules[m].name.bytes) : std::string{};
}

// location(b): the 10-byte Pascal name at +$40 + 10L of planet record P + 1, which is the
// port's planets[P] (news.md 3.3).
std::string locationName(const Game &game, std::uint8_t b) {
  const auto &planets = game.state().planets;
  const std::size_t planet = b >> 4U;
  const std::size_t location = b & 0x0FU;
  if (planet >= planets.size())
    return {};
  return pascal(planets[planet].locations, kNameRoom * location, kNameRoom);
}

// The body of each type (news.md 3.3). Types 7 and 10 have none (their handler is RTS).
std::string body(const Game &game, const std::array<std::uint8_t, 7> &item) {
  const auto &t = tables();
  const std::uint8_t type = item[1];
  const std::uint8_t b = item[2];
  const std::uint8_t c = item[3];
  const std::uint8_t d = item[4];
  const std::uint8_t e = item[5];
  const auto pick = [](const auto &list, std::size_t i) {
    return i < list.size() ? std::string(list[i]) : std::string{};
  };
  std::string text;
  switch (type) {
  case 0: {
    const auto &vehicles = game.state().vehicle_definitions;
    text += l6(kSpaceShuttle);
    if (b < vehicles.size())
      text += pascal(vehicles[b].name.bytes);
    text += l6(kTwoSpaces);
    text += pick(t.shuttle, c);
    break;
  }
  case 1:
    text += pick(t.technology[b & 15U], c);
    break;
  case 2:
    text += pick(t.company, b & 15U);
    text += l6(kTwoSpaces);
    text += l6(kSponsorVerb + c);
    text += playerName(game, b >> 4U);
    break;
  case 3:
  case 4:
    if (type == 3) {
      text += l6(kSpaceStation);
      text += stationName(game, d);
      text += l6(kTwoSpaces);
    } else {
      text += playerName(game, d);
      text += l6(kProbe);
    }
    text += l6(kHasReported);
    text += '\n'; // op 69 moves to (14, 91)
    text += pick(t.mission, c);
    text += locationName(game, b);
    text += l6(kTwoSpaces);
    text += l6(kOpenPoints);
    text += tenths(static_cast<std::uint32_t>(e) * 10U);
    text += l6(kMissionPoints);
    break;
  case 5:
  case 6: {
    const auto &modules = game.state().module_definitions;
    if (c >= kFirstFall && c - kFirstFall < kCostFall.size())
      text += (type == 5 ? kOpCostFall : kCostFall)[c - kFirstFall];
    else
      text += l6((type == 5 ? kOpCostRise : kCostRise) + c);
    text += moduleName(game, b);
    text += l6(kModuleTo);
    if (b < modules.size()) {
      const auto price = type == 5 ? modules[b].operating_cost : modules[b].purchase_price;
      text += tenths(price.ticks());
    }
    break;
  }
  case 8:
    text += pick(t.market[b & 15U], c);
    break;
  case 9:
    text += playerName(game, b);
    text += l6(kTwoSpaces);
    text += l6(kLoanSentence + c);
    break;
  default:
    break;
  }
  return text;
}

NewsSubject subjectOf(const Game &game, const std::array<std::uint8_t, 7> &item) {
  using Kind = NewsSubject::Kind;
  using Shuttle = NewsSubject::Shuttle;
  const auto &state = game.state();
  const std::uint8_t b = item[2], c = item[3], d = item[4], e = item[5];
  NewsSubject subject;
  switch (item[1]) {
  case 0:
    subject.kind = Kind::kShuttle;
    if (b < state.vehicle_definitions.size())
      subject.name = tidyNewsLine(pascal(state.vehicle_definitions[b].name.bytes));
    // The sentences in their order: three landings in California, three in Florida, two missions,
    // two with modules, and the new shuttles.
    subject.shuttle = c < 3 ? Shuttle::kDesert
        : c < 6             ? Shuttle::kFlorida
        : c < 8             ? Shuttle::kMission
        : c < 10            ? Shuttle::kDeployed
                            : Shuttle::kNew;
    break;
  case 1:
    subject.kind = Kind::kTechnology;
    subject.activity = b & 15U;
    break;
  case 2:
    subject.kind = Kind::kSponsor;
    subject.activity = b & 15U;
    subject.player = b >> 4U;
    subject.name = std::string(tables().company[b & 15U]);
    break;
  case 3:
    subject.kind = Kind::kStation;
    for (const auto &station : state.stations) {
      if (station.id.value() != d)
        continue;
      subject.player = station.owner;
      subject.stationClass = station.station_class;
    }
    subject.name = stationName(game, d);
    break;
  case 4:
    subject.kind = Kind::kProbe;
    subject.player = d;
    break;
  case 5:
  case 6:
    subject.kind = item[1] == 5 ? Kind::kUpkeep : Kind::kPrice;
    subject.module = b;
    subject.name = moduleName(game, b);
    subject.trend = c >= kFirstFall ? -1 : 1;
    if (b < state.module_definitions.size())
      subject.price = item[1] == 5 ? state.module_definitions[b].operating_cost
                                   : state.module_definitions[b].purchase_price;
    break;
  case 8:
    subject.kind = Kind::kMarket;
    subject.activity = b & 15U;
    subject.trend = std::min<int>(c, 4) - 2;
    break;
  case 9:
    subject.kind = Kind::kLoan;
    subject.player = b;
    break;
  default:
    break;
  }
  if (subject.kind == Kind::kStation || subject.kind == Kind::kProbe) {
    subject.planet = b >> 4U;
    subject.body = b & 15U;
    subject.points = e;
  }
  return subject;
}

std::string seasonYear(std::uint8_t quarter) {
  // print_quarter: list 0 item $50 + (q AND 3) and 1996 + (q >> 2). dateOf(q) gives the same
  // season name (season:1..4 are list 0 items $51-$53 and $50).
  const auto date = dateOf(quarter == 0 ? 4 : quarter);
  return std::string(date.season) + " " + std::to_string(kFirstYear + (quarter >> 2U));
}

} // namespace

NewsLabels newsLabels() {
  return {
      std::string(l6(1)),
      std::string(l6(2)),
      std::string(l6(3)),
      std::string(l6(4)),
      std::string(l6(5))};
}

std::string tidyNewsLine(std::string_view line) {
  std::string out;
  bool space = false;
  for (const char ch : line) {
    if (ch == ' ') {
      space = !out.empty();
      continue;
    }
    if (space && ch != '.' && ch != ')')
      out += ' ';
    space = false;
    out += ch;
  }
  return out;
}

std::vector<std::string> newsSentence(const Game &game, const std::array<std::uint8_t, 7> &item) {
  const std::uint8_t form = item[0];
  const std::uint8_t d = item[4];
  const std::uint8_t e = item[5];
  const std::uint8_t last = item[6];
  std::string text;
  if (form >= 4) {
    text += l6(kWhen + last);
    text += l6(kComma);
  }
  if (form >= 2) {
    text += l6(kWho + d);
    text += l6(kTwoSpaces);
    text += l6(kVerb + e);
    text += l6(kTwoSpaces);
  }
  text += body(game, item);
  text += l6(kPeriod);

  std::vector<std::string> lines(1);
  for (const char ch : text) {
    if (ch == '\n')
      lines.emplace_back();
    else if (ch != '\t')
      lines.back() += ch;
  }
  // On the finished lines, so that what is between two parts is covered.
  for (auto &line : lines)
    line = tidyNewsLine(line);
  return lines;
}

std::vector<Discovery> discoveries(const Game &game, std::size_t player) {
  std::vector<Discovery> found;
  if (player >= 4)
    return found;
  // The player's bits of a claimed byte (mission-points.md M2).
  const unsigned own = 0x03U << (2U * player);
  const auto &planets = game.state().planets;
  for (std::size_t p = 0; p < planets.size(); ++p) {
    for (std::size_t b = 0; b < planets[p].sites.size(); ++b) {
      const auto place = locationName(game, static_cast<std::uint8_t>((p << 4U) | b));
      // A place without a name has no entries: other text lies there (mission-points.md M7).
      if (tidyNewsLine(place).empty())
        continue;
      const auto &site = planets[p].sites[b];
      const auto add =
          [&](std::uint8_t type, std::uint8_t points, std::uint8_t claimed, bool probe) {
            if (type == 0 || (claimed & own) == 0)
              return;
            const auto sentence = type < tables().mission.size()
                ? std::string(tables().mission[type])
                : std::string{};
            // Some sentences end in a tab, which has no glyph (news.md 3.3).
            std::string text;
            for (const char ch : sentence + place + ".")
              text += ch == '\t' ? ' ' : ch;
            found.push_back({p, b, probe, tidyNewsLine(text), points});
          };
      add(site.probe_type, site.probe_points, site.probe_claimed, true);
      for (const auto &entry : site.stations)
        add(entry.type, entry.points, entry.claimed, false);
    }
  }
  return found;
}

std::vector<NewsPage> newsPages(const Game &game) {
  std::vector<NewsPage> pages;
  const auto &state = game.state();
  for (const auto &item : state.news) {
    if (item.opaque.size() < 7)
      break;
    std::array<std::uint8_t, 7> bytes{};
    std::copy(item.opaque.begin(), item.opaque.begin() + 7, bytes.begin());
    if (pages.empty() ? bytes[1] >= kEmptyQueueType : bytes[0] == kUnusedItem)
      break;
    NewsPage page;
    page.number = pages.size() + 1;
    page.bytes = bytes;
    page.quarter = seasonYear(state.quarter) + " - " + std::to_string(page.number);
    const std::uint8_t type = bytes[1];
    page.from = std::string(l6(kFromLabel)) +
        std::string(type < kTypes ? l6(tables().from[type]) : std::string_view{});
    page.topic = std::string(l6(kTopicLabel)) + std::string(l6(kFirstTopic + type));
    page.lines = newsSentence(game, bytes);
    page.subject = subjectOf(game, bytes);
    pages.push_back(std::move(page));
  }
  return pages;
}

std::size_t nextNewsItem(std::size_t index, std::size_t count) noexcept {
  if (count == 0)
    return 0;
  return index + 1 >= count ? count - 1 : index + 1;
}

std::size_t previousNewsItem(std::size_t index, std::size_t count) noexcept {
  if (count == 0)
    return 0;
  return index == 0 ? 0 : std::min(index, count) - 1;
}

} // namespace eos::game::queries
