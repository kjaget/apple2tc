/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "SemanticBody.h"
#include "SemanticKey.h"

#include <cstdlib>
#include <iostream>

using namespace semantic_body;

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static uint64_t constantHash(const BodyDescriptor &) {
  return 0;
}

static std::vector<uint16_t> referenceKey(const std::vector<KeySignature> &signatures) {
  const std::vector<std::vector<uint16_t>> options{
      {0x100}, {0x101}, {0x102}, {0x100, 0x101}, {0x100, 0x102}, {0x101, 0x102}};
  for (const auto &option : options) {
    bool valid = true;
    for (size_t i = 0; i < signatures.size(); ++i)
      for (size_t j = i + 1; j < signatures.size(); ++j) {
        if (signatures[i].body == signatures[j].body)
          continue;
        bool different = false;
        for (uint16_t address : option)
          different |= signatures[i].bytes.at(address) != signatures[j].bytes.at(address);
        valid &= different;
      }
    if (valid)
      return option;
  }
  return {};
}

int main() {
  const BodyDescriptor body{
      {{{0x0300, 0xa9, CPUInstKind::LDA, CPUAddrMode::Imm, 2},
        {0x0302, 0x60, CPUInstKind::RTS, CPUAddrMode::Implied, 1}}},
      {{0x0300, 1, OperandKind::Constant, 0x11}},
      {0x0300, 0x0300, EntryKind::Block, 8, true, false, false,
       {{EdgeKind::Return, std::nullopt}}},
      {false, {{0x0300, MemoryKind::Writable}, {0x0301, MemoryKind::Writable}}}};
  BodyDescriptor other = body;
  check(body == other, "identical descriptors compare equal");

  other.operands[0].value = 0x22;
  check(body.opcodes == other.opcodes && !(body == other),
        "different static bindings share a template but not a specialization");
  other.operands[0].kind = OperandKind::Dynamic;
  BodyDescriptor dynamic = body;
  dynamic.operands[0].kind = OperandKind::Dynamic;
  check(dynamic == other && !(body == dynamic), "dynamic bindings omit operand values");
  other.operands[0].kind = OperandKind::Unknown;
  check(!(dynamic == other), "unknown evidence is not a dynamic operand");

  other = body;
  other.opcodes.instructions[0].size = 3;
  check(!(body.opcodes == other.opcodes), "instruction length affects template identity");
  other = body;
  other.opcodes.instructions[0].pc = 0x0400;
  check(!(body.opcodes == other.opcodes), "absolute instruction PCs affect template identity");
  other = body;
  other.opcodes.instructions[0].opcode = 0xa2;
  other.opcodes.instructions[0].kind = CPUInstKind::LDX;
  check(!(body.opcodes == other.opcodes), "opcode alternatives remain distinct");

  other = body;
  other.entry.kind = EntryKind::Continuation;
  other.entry.chargesBlockEntry = false;
  check(!(body == other), "block and continuation entry contracts remain distinct");
  other = body;
  other.entry.baseCycles++;
  check(!(body == other), "cycle charges are part of the body contract");
  other = body;
  other.entry.chargesBlockEntry = false;
  check(!(body == other), "probe entry behavior is part of the body contract");
  other = body;
  other.entry.edges = {{EdgeKind::Branch, 0x0400}};
  dynamic = other;
  dynamic.entry.edges[0].target = 0x0500;
  check(!(other == dynamic), "different static outgoing targets remain distinct");
  other = body;
  other.context.bytes[0].kind = MemoryKind::ReadOnly;
  check(body.opcodes == other.opcodes && !(body == other),
        "mapping context does not split a template but distinguishes body contracts");

  Interner<BodyDescriptor> bodies(constantHash);
  const size_t original = bodies.intern(body);
  check(bodies.intern(body) == original, "equal bodies reuse their ID");
  check(bodies.intern(other) != original && bodies.values().size() == 2,
        "unequal bodies remain distinct despite a hash collision");
  Interner<BodyDescriptor> hashedBodies(hashBodyDescriptor);
  dynamic = body;
  dynamic.operands[0].kind = OperandKind::Dynamic;
  const size_t dynamicId = hashedBodies.intern(dynamic);
  other = dynamic;
  other.operands[0].value ^= 0xff;
  check(hashedBodies.intern(other) == dynamicId,
        "dynamic operand values do not change the body hash or identity");
  const uint64_t templateHash = hashOpcodeTemplate(body.opcodes);
  check(hashBodyDescriptorWithTemplateHash(body, templateHash) == hashBodyDescriptor(body),
        "precomputed template hash preserves the body descriptor hash");
  Interner<BodyDescriptor> prehashedBodies(constantHash);
  const size_t prehashedId = prehashedBodies.intern(body, 0);
  check(prehashedBodies.intern(body, 0) == prehashedId &&
            prehashedBodies.intern(other, 0) != prehashedId,
        "prehashed interning still uses full descriptor equality after a collision");
  Interner<OpcodeTemplate> templates(hashOpcodeTemplate);
  check(templates.intern(body.opcodes) == templates.intern(other.opcodes),
        "body specializations reuse the same opcode template");

  std::vector<KeySignature> keys{
      {0, {{0x100, 0}, {0x101, 0}, {0x102, 0}}},
      {1, {{0x100, 1}, {0x101, 1}, {0x102, 0}}},
      {0, {{0x100, 0}, {0x101, 0}, {0x102, 0}}}};
  KeyResult key = findCompactKey(keys);
  check(key.status == KeyStatus::Found && key.addresses == std::vector<uint16_t>{0x100},
        "one address distinguishes multiple changed bytes and duplicate bodies");
  check(key.validationSizes.at(0) == 3 && key.validationSizes.at(1) == 3,
        "validation retains all dependencies instead of only the selection key");
  keys = {{0, {{0x100, 0}, {0x101, 0}}},
          {1, {{0x100, 0}, {0x101, 1}}},
          {2, {{0x100, 1}, {0x101, 0}}},
          {3, {{0x100, 1}, {0x101, 1}}}};
  key = findCompactKey(keys);
  check(key.status == KeyStatus::Found &&
            key.addresses == std::vector<uint16_t>({0x100, 0x101}),
        "two addresses distinguish bodies when neither does alone");
  keys[1].bytes[0x101] = std::nullopt;
  check(findCompactKey(keys).status == KeyStatus::Incomplete,
        "unknown validation evidence is not treated as a key");
  keys = {{0, {{0x100, 0}}}, {1, {{0x100, 0}}}};
  check(findCompactKey(keys).status == KeyStatus::NoKeyWithinBound,
        "identical signatures for different bodies cannot be distinguished");
  keys = {{0, {{0x100, 0}}}, {0, {{0x100, 1}}}};
  check(findCompactKey(keys).status == KeyStatus::SingleBody,
        "several signatures for one body require no choice key");
  keys.clear();
  for (size_t i = 0; i < 65; ++i)
    keys.push_back({i, {{0x100, (uint8_t)i}}});
  check(findCompactKey(keys).status == KeyStatus::SearchLimit, "body limit is explicit");
  keys = {{0, {}}, {1, {}}};
  for (unsigned i = 0; i < 129; ++i) {
    keys[0].bytes[i] = 0;
    keys[1].bytes[i] = 1;
  }
  check(findCompactKey(keys).status == KeyStatus::SearchLimit, "address limit is explicit");

  for (unsigned bits = 0; bits < (1u << 12); ++bits) {
    std::vector<KeySignature> cases;
    for (unsigned i = 0; i < 4; ++i) {
      KeySignature signature{i == 3 ? 0u : i, {}};
      for (unsigned j = 0; j < 3; ++j)
        signature.bytes[0x100 + j] = (uint8_t)((bits >> (i * 3 + j)) & 1);
      cases.push_back(std::move(signature));
    }
    const auto expected = referenceKey(cases);
    const auto actual = findCompactKey(cases);
    check(actual.addresses == expected &&
              actual.status == (expected.empty() ? KeyStatus::NoKeyWithinBound : KeyStatus::Found),
          "bounded key search agrees with exhaustive small-case reference");
  }

  std::cout << "Semantic body descriptor checks passed\n";
}
