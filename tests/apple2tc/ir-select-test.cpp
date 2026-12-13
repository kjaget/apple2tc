/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

// Builds modules by hand with the generation terminators (SelectBody,
// SelectStore, StoreGuard) and checks what IR-C and the IR dump print for them.
// docs/plans/2026-12-13-ir-generation-plan.md, Stage I3.

#include "Disas.h"
#include "PubIR.h"
#include "ir/IR.h"

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>

using namespace ir;

static void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

static std::string capture(const std::function<void(FILE *)> &print) {
  FILE *f = tmpfile();
  check(f != nullptr, "tmpfile");
  print(f);
  fflush(f);
  const long size = ftell(f);
  rewind(f);
  std::string text(static_cast<size_t>(size), '\0');
  check(fread(text.data(), 1, text.size(), f) == text.size(), "read back");
  fclose(f);
  return text;
}

static bool contains(const std::string &text, const char *needle) {
  return text.find(needle) != std::string::npos;
}

static void expect(const std::string &text, const char *needle) {
  if (!contains(text, needle)) {
    std::cerr << "FAIL: output lacks: " << needle << "\n--- output ---\n" << text << '\n';
    std::exit(1);
  }
}

int main() {
  auto ctx = newIRContext(0, false, false, false);
  auto disas = std::make_shared<Disas>(std::string());
  Module *mod = ctx->createModule(disas);
  mod->headerComment() = "// Generation-aware summary: test";

  VariantTable table;
  table.name = "0812";
  table.sites = {0x0815};
  table.rows = {{0xa9}, {0xa2}};
  table.rowBody = {4, 7};
  table.targetBodies = {4, 7};
  table.entry = 0x0812;
  mod->variantTables().push_back(table);
  mod->storeIds() = {0, 3};
  mod->storeNames() = {"rom", "high"};
  const uint8_t noRow = mod->abortReason("Invalid local code at $%04X");

  Function *func = mod->createFunction();
  IRBuilder b(ctx.get());
  auto *entry = func->createBasicBlock();
  auto *body4 = func->createBasicBlock();
  auto *body7 = func->createBasicBlock();
  auto *fail = func->createBasicBlock();
  auto *storeSel = func->createBasicBlock();
  auto *store0 = func->createBasicBlock();
  auto *store3 = func->createBasicBlock();
  auto *storeFail = func->createBasicBlock();
  auto *guard = func->createBasicBlock();
  auto *rest = func->createBasicBlock();
  auto *other = func->createBasicBlock();

  b.setInsertionBlock(entry);
  b.setAddress(0x0812);
  auto *select = b.createSelectBody(b.getLiteralU32(0), fail);
  select->pushOperand(body4);
  select->pushOperand(body7);
  b.setInsertionBlock(body4);
  b.createJmp(storeSel);
  b.setInsertionBlock(body7);
  b.createJmp(storeSel);
  b.setInsertionBlock(fail);
  b.createAbort(b.getLiteralU16(0x0812), b.getLiteralU16(0x0812), b.getLiteralU8(noRow));

  b.setInsertionBlock(storeSel);
  b.setAddress(0xe600);
  auto *selectStore = b.createSelectStore(b.getLiteralU16(0xe600), b.getLiteralU8(0), storeFail);
  selectStore->pushOperand(store0);
  selectStore->pushOperand(store3);
  b.setInsertionBlock(store0);
  b.createJmp(guard);
  b.setInsertionBlock(store3);
  b.createJmp(guard);
  b.setInsertionBlock(storeFail);
  b.createAbort(b.getLiteralU16(0xe600), b.getLiteralU16(0xe600), b.getLiteralU8(1));

  b.setInsertionBlock(guard);
  b.setAddress(0xe605);
  auto *storeGuard =
      b.createStoreGuard(b.getLiteralU16(0xe605), b.getLiteralU8(3), b.getLiteralU32(4));
  storeGuard->pushOperand(rest);
  storeGuard->pushOperand(other);
  b.setInsertionBlock(rest);
  b.createJmp(other);
  b.setInsertionBlock(other);
  func->createExitBlock();
  b.createJmp(func->getExitBlock());

  check(storeGuard->readsMemory() && select->readsMemory() && selectStore->readsMemory(),
        "the new terminators read memory");
  size_t selectSuccessors = 0;
  for (auto &succ : successors(*entry)) {
    (void)succ;
    ++selectSuccessors;
  }
  check(selectSuccessors == 3, "SelectBody lists fail and both targets as successors");

  const std::string c1 = capture([&](FILE *f) { printIRC1(mod, f, false); });
  expect(c1, "// Generation-aware summary: test");
  expect(c1, "static const uint16_t s_sites_0812[] = {0x0815,};");
  expect(c1, "static const uint8_t s_values_0812[] = {0xa9,0xa2,};");
  expect(c1, "static const int s_bodies_0812[] = {4,7,};");
  expect(c1, "switch (select_variant(s_sites_0812, 1, s_values_0812, s_bodies_0812, 2)) {");
  expect(c1, "case 4: goto bb_");
  expect(c1, "case 7: goto bb_");
  expect(c1, "default: goto bb_");
  expect(c1, "fprintf(stderr, \"Invalid local code at $%04X\\n\", 0x0812); error_handler(0x0812)");
  expect(c1, "s_upper_dispatches++;");
  expect(c1, "switch (upper_read_store(0xe600)) {");
  expect(c1, "case 0: goto bb_");
  expect(c1, "case 3: goto bb_");
  expect(c1, "if (upper_read_store(0xe605) != 3) {");
  expect(c1, "s_cycles -= 4;");
  expect(c1, "s_remaining_cycles += 4;");
  expect(c1, "void lc_counters(uint64_t out[6])");

  std::cout << "PASS: ir-select-test\n";
  return 0;
}
