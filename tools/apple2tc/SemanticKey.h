/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace semantic_body {

struct KeySignature {
  size_t body;
  std::map<uint16_t, std::optional<uint8_t>> bytes;
};

enum class KeyStatus { SingleBody, Found, Incomplete, SearchLimit, NoKeyWithinBound };

struct KeyResult {
  KeyStatus status;
  std::vector<uint16_t> addresses;
  std::map<size_t, size_t> validationSizes;
};

inline KeyResult findCompactKey(const std::vector<KeySignature> &signatures) {
  KeyResult result{KeyStatus::Incomplete, {}, {}};
  if (signatures.empty())
    return result;

  std::map<size_t, std::set<uint16_t>> validationAddresses;
  std::set<uint16_t> commonAddresses;
  bool first = true;
  bool incomplete = false;
  for (const auto &signature : signatures) {
    std::set<uint16_t> addresses;
    for (const auto &[address, value] : signature.bytes) {
      validationAddresses[signature.body].insert(address);
      if (!value)
        incomplete = true;
      else
        addresses.insert(address);
    }
    if (signature.bytes.empty())
      incomplete = true;
    if (first) {
      commonAddresses = std::move(addresses);
      first = false;
    } else {
      for (auto it = commonAddresses.begin(); it != commonAddresses.end();) {
        if (!addresses.count(*it))
          it = commonAddresses.erase(it);
        else
          ++it;
      }
    }
  }
  for (const auto &[body, addresses] : validationAddresses)
    result.validationSizes.emplace(body, addresses.size());
  if (incomplete)
    return result;
  if (validationAddresses.size() == 1) {
    result.status = KeyStatus::SingleBody;
    return result;
  }
  if (validationAddresses.size() > 64 || commonAddresses.size() > 128) {
    result.status = KeyStatus::SearchLimit;
    return result;
  }

  auto separates = [&](uint16_t firstAddress, std::optional<uint16_t> secondAddress) {
    std::map<std::pair<uint8_t, uint8_t>, size_t> owners;
    for (const auto &signature : signatures) {
      const auto key = std::make_pair(*signature.bytes.at(firstAddress),
                                      secondAddress ? *signature.bytes.at(*secondAddress) : 0);
      auto [it, inserted] = owners.emplace(key, signature.body);
      if (!inserted && it->second != signature.body)
        return false;
    }
    return true;
  };
  for (uint16_t address : commonAddresses)
    if (separates(address, std::nullopt)) {
      result.status = KeyStatus::Found;
      result.addresses = {address};
      return result;
    }
  for (auto a = commonAddresses.begin(); a != commonAddresses.end(); ++a)
    for (auto b = std::next(a); b != commonAddresses.end(); ++b)
      if (separates(*a, *b)) {
        result.status = KeyStatus::Found;
        result.addresses = {*a, *b};
        return result;
      }
  result.status = KeyStatus::NoKeyWithinBound;
  return result;
}

} // namespace semantic_body
