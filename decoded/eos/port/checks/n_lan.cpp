// The LAN list over 127.0.0.1 (P17 T6): question and answer, short, foreign and random packets
// (std::mt19937, fixed seed) at both ends, the answer rate and the drop after 6 s.
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "../net/socket/LanList.hpp"
#include "Require.hpp"

namespace {

using eos::net::Bytes;
using eos::net::LanHost;
using eos::net::LanInfo;
using eos::net::LanSearch;
namespace sock = eos::net::sock;

constexpr std::uint32_t kLoopback = 0x7F000001U;

void rest() {
  std::this_thread::sleep_for(std::chrono::milliseconds(2));
}

LanInfo sample() {
  LanInfo info;
  info.protocol = 1;
  info.fingerprint = {1, 2, 3, 4, 5, 6, 7, 8};
  info.tcpPort = 24642;
  info.mission = 6;
  info.openSeats = 3;
  info.phase = 1;
  info.name = "Eighteen letters!!";
  return info;
}

// The datagrams that arrive at socket while the host is polled, for a short while.
std::vector<Bytes> answers(const sock::Socket &socket, LanHost &host, std::uint64_t nowMs) {
  std::vector<Bytes> found;
  for (int i = 0; i < 25; ++i) {
    host.poll(nowMs);
    std::uint8_t buffer[512];
    std::size_t count = 0;
    sock::Address from;
    while (sock::receiveFrom(socket, buffer, sizeof(buffer), count, from) == sock::Io::kOk)
      found.emplace_back(buffer, buffer + count);
    rest();
  }
  return found;
}

Bytes randomPacket(std::mt19937 &rng, const Bytes &base) {
  Bytes data = base;
  if (rng() % 2 == 0)
    data.resize(rng() % 600, static_cast<std::uint8_t>(rng()));
  const std::uint32_t changes = 1 + rng() % 8;
  for (std::uint32_t i = 0; i < changes && !data.empty(); ++i)
    data[rng() % data.size()] = static_cast<std::uint8_t>(rng());
  return data;
}

void testFormats() {
  const LanInfo info = sample();
  const Bytes answer = eos::net::encodeLanAnswer(77, info);
  EOS_REQUIRE(answer.size() <= eos::net::encodeLanQuestion(77).size());
  const auto read = eos::net::readLanAnswer(answer, 77);
  EOS_REQUIRE(read && eos::net::encodeLanAnswer(77, *read) == answer);
  EOS_REQUIRE(!eos::net::readLanAnswer(answer, 78));
  for (std::size_t size = 0; size < answer.size(); ++size) {
    EOS_REQUIRE(!eos::net::readLanAnswer(
        Bytes(answer.begin(), answer.begin() + static_cast<std::ptrdiff_t>(size)), 77));
  }
  Bytes longer = answer;
  longer.push_back(0);
  EOS_REQUIRE(!eos::net::readLanAnswer(longer, 77));
  LanInfo bad = info;
  bad.mission = 7;
  EOS_REQUIRE(!eos::net::readLanAnswer(eos::net::encodeLanAnswer(77, bad), 77));
  bad = info;
  bad.openSeats = 5;
  EOS_REQUIRE(!eos::net::readLanAnswer(eos::net::encodeLanAnswer(77, bad), 77));
  bad = info;
  bad.phase = 3;
  EOS_REQUIRE(!eos::net::readLanAnswer(eos::net::encodeLanAnswer(77, bad), 77));

  const Bytes question = eos::net::encodeLanQuestion(77, 0);
  EOS_REQUIRE(question.size() == 9 && eos::net::readLanQuestion(question) == 77U);
  EOS_REQUIRE(!eos::net::readLanQuestion(Bytes(question.begin(), question.end() - 1)));
  EOS_REQUIRE(!eos::net::readLanQuestion(eos::net::encodeLanQuestion(77, 129)));

  std::mt19937 rng(20261224);
  std::size_t accepted = 0;
  for (int i = 0; i < 100000; ++i) {
    const Bytes data = randomPacket(rng, answer);
    const auto got = eos::net::readLanAnswer(data, 77);
    if (got) {
      EOS_REQUIRE(eos::net::encodeLanAnswer(77, *got) == data);
      ++accepted;
    }
    (void)eos::net::readLanQuestion(data);
  }
  std::printf("formats: 100000 changed answers, %zu accepted\n", accepted);
}

void testHost() {
  LanHost host(0);
  EOS_REQUIRE(host.ok() && host.port() != 0);
  std::string error;
  const sock::Socket asker = sock::openUdp(0, error);
  EOS_REQUIRE(asker.valid());
  const sock::Address to = sock::ipv4Address(kLoopback, host.port());
  const Bytes question = eos::net::encodeLanQuestion(5);

  EOS_REQUIRE(sock::sendTo(asker, to, question));
  EOS_REQUIRE(answers(asker, host, 0).empty()); // nothing to say yet
  host.setInfo(sample());

  EOS_REQUIRE(sock::sendTo(asker, to, question));
  std::vector<Bytes> got = answers(asker, host, 1000);
  EOS_REQUIRE(got.size() == 1 && got[0] == eos::net::encodeLanAnswer(5, sample()));
  EOS_REQUIRE(got[0].size() <= question.size());

  // Short, too long, foreign, and a question shorter than its answer would be.
  Bytes foreign = question;
  foreign[0] = 'X';
  Bytes reply = question;
  reply[4] = 2;
  for (const Bytes &data :
       {Bytes{},
        Bytes(question.begin(), question.begin() + 8),
        eos::net::encodeLanQuestion(5, 129),
        Bytes(1000, 0),
        foreign,
        reply,
        eos::net::encodeLanQuestion(5, 0)})
    EOS_REQUIRE(sock::sendTo(asker, to, data));
  EOS_REQUIRE(answers(asker, host, 2000).empty());

  std::mt19937 rng(17);
  for (int i = 0; i < 400; ++i) {
    sock::sendTo(asker, to, randomPacket(rng, question));
    if (i % 32 == 31)
      host.poll(3000);
  }
  for (const Bytes &answer : answers(asker, host, 3000))
    EOS_REQUIRE(answer.size() <= eos::net::encodeLanQuestion(0).size());

  for (int i = 0; i < 60; ++i)
    EOS_REQUIRE(sock::sendTo(asker, to, question));
  got = answers(asker, host, 10000);
  EOS_REQUIRE(got.size() == eos::net::kLanAnswersPerSecond);
  std::printf("host: answers, ignores, %zu of 60 questions at once answered\n", got.size());
}

void testSearch() {
  LanHost host(0);
  LanInfo info = sample();
  info.name += " and more\x01";
  host.setInfo(info);
  LanSearch search(host.port(), true);
  EOS_REQUIRE(search.ok());
  for (int i = 0; i < 500 && search.games().empty(); ++i) {
    search.poll(100);
    host.poll(100);
    rest();
  }
  EOS_REQUIRE(search.games().size() == 1);
  EOS_REQUIRE(search.games()[0].address == "127.0.0.1");
  EOS_REQUIRE(search.games()[0].info.name == sample().name);
  EOS_REQUIRE(search.games()[0].info.tcpPort == 24642);
  search.poll(6099);
  EOS_REQUIRE(search.games().size() == 1);
  search.poll(6100);
  EOS_REQUIRE(search.games().empty());
  std::printf("search: found at 127.0.0.1, dropped after 6 s without an answer\n");
}

// A false host: wrong nonce, random bytes, then the answer. Only the answer is listed.
void testFalseHost() {
  std::string error;
  const sock::Socket fake = sock::openUdp(0, error);
  EOS_REQUIRE(fake.valid());
  LanSearch search(sock::localPort(fake), true);
  search.poll(0);
  std::uint8_t buffer[512];
  std::size_t count = 0;
  sock::Address from;
  bool asked = false;
  for (int i = 0; i < 500 && !asked; ++i) {
    asked = sock::receiveFrom(fake, buffer, sizeof(buffer), count, from) == sock::Io::kOk;
    rest();
  }
  EOS_REQUIRE(asked && count == 9 + eos::net::kLanFilling);
  const auto nonce = eos::net::readLanQuestion(Bytes(buffer, buffer + count));
  EOS_REQUIRE(nonce);
  EOS_REQUIRE(sock::sendTo(fake, from, eos::net::encodeLanAnswer(*nonce + 1, sample())));
  EOS_REQUIRE(sock::sendTo(fake, from, Bytes(2000, 0xAB)));
  std::mt19937 rng(19);
  for (int i = 0; i < 40; ++i)
    sock::sendTo(fake, from, randomPacket(rng, eos::net::encodeLanAnswer(*nonce + 1, sample())));
  for (int i = 0; i < 25; ++i) {
    search.poll(1);
    rest();
  }
  EOS_REQUIRE(search.games().empty());
  EOS_REQUIRE(sock::sendTo(fake, from, eos::net::encodeLanAnswer(*nonce, sample())));
  for (int i = 0; i < 500 && search.games().empty(); ++i) {
    search.poll(1);
    rest();
  }
  EOS_REQUIRE(search.games().size() == 1);
  std::printf("false host: only the right answer is listed\n");
}

} // namespace

int main() {
  testFormats();
  testHost();
  testSearch();
  testFalseHost();
  std::printf("n_lan: ok\n");
  return 0;
}
