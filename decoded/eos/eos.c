// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 632 new runtime blocks added
// code labels: 2272
// data labels: 633
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 634 new runtime blocks added
// code labels: 2227
// data labels: 640
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 634 new runtime blocks added
// code labels: 2217
// data labels: 646
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 634 new runtime blocks added
// code labels: 2217
// data labels: 646
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 646 new runtime blocks added
// code labels: 2196
// data labels: 631
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 654 new runtime blocks added
// code labels: 2196
// data labels: 628
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 654 new runtime blocks added
// code labels: 2196
// data labels: 628
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 649 new runtime blocks added
// code labels: 2202
// data labels: 631
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 649 new runtime blocks added
// code labels: 2214
// data labels: 642
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 649 new runtime blocks added
// code labels: 2214
// data labels: 642
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 649 new runtime blocks added
// code labels: 2214
// data labels: 642
// Loaded binary at [$0000..$0001]
// --code-at: 2 asserted edges applied
// 649 new runtime blocks added
// code labels: 2214
// data labels: 642
// Generation-aware summary: sources=1 generations=13 representatives=12 variable_sites=361 bodies=2465 keyed_entries=50 unsupported_entries=2 replacement_regions=1 region_versions=2 lc_stores=4

#include "apple2tc/system-inc.h"

static const uint8_t s_mem_c600[0x0100];
static const uint8_t s_mem_d000[0x3000];

void init_emulated(void) {
  memcpy(s_ram + 0xc600, s_mem_c600, 0x0100);
  memcpy(s_ram + 0xd000, s_mem_d000, 0x3000);
  io_load_rom(s_ram + 0xd000, 0x3000);
  io_set_disk2_rom_present(1);
  s_pc = 0xfa62;
  s_a = 0x00;
  s_x = 0x00;
  s_y = 0x00;
  s_status = 0x20;
  s_sp = 0xff;
}
static const uint16_t s_sites_0902[] = {0x0902,};
static const uint8_t s_values_0902[] = {0x29,0xa9,};
static const int s_bodies_0902[] = {1357,136,};
static const uint16_t s_sites_090c[] = {0x090c,};
static const uint8_t s_values_090c[] = {0x38,0xa2,};
static const int s_bodies_090c[] = {1272,1359,};
static const uint16_t s_sites_0911[] = {0x0911,};
static const uint8_t s_values_0911[] = {0x60,0x88,};
static const int s_bodies_0911[] = {1360,140,};
static const uint16_t s_sites_a806[] = {0xa806,};
static const uint8_t s_values_a806[] = {0xa0,0xad,};
static const int s_bodies_a806[] = {830,1328,};
static const uint16_t s_sites_a80e[] = {0xa80e,};
static const uint8_t s_values_a80e[] = {0x85,0xa9,};
static const int s_bodies_a80e[] = {1329,833,};
static const uint16_t s_sites_a810[] = {0xa810,};
static const uint8_t s_values_a810[] = {0x91,0xa0,};
static const int s_bodies_a810[] = {834,1330,};
static const uint16_t s_sites_a81e[] = {0xa81e,};
static const uint8_t s_values_a81e[] = {0xe6,0xe8,};
static const int s_bodies_a81e[] = {1333,841,};
static const uint16_t s_sites_a829[] = {0xa829,};
static const uint8_t s_values_a829[] = {0xd0,0xe0,};
static const int s_bodies_a829[] = {1335,847,};
static const uint16_t s_sites_a82b[] = {0xa82b,};
static const uint8_t s_values_a82b[] = {0xa0,0xd0,};
static const int s_bodies_a82b[] = {1337,848,};
static const uint16_t s_sites_a82d[] = {0xa82d,};
static const uint8_t s_values_a82d[] = {0x60,0xee,};
static const int s_bodies_a82d[] = {1338,850,};
static const uint16_t s_sites_a898[] = {0xa898,};
static const uint8_t s_values_a898[] = {0x85,0xa9,};
static const int s_bodies_a898[] = {1361,860,};
static const uint16_t s_sites_a8a0[] = {0xa8a0,};
static const uint8_t s_values_a8a0[] = {0x38,0xa0,};
static const int s_bodies_a8a0[] = {1339,864,};
static const uint16_t s_sites_a8a7[] = {0xa8a7,};
static const uint8_t s_values_a8a7[] = {0xa5,0xd0,};
static const int s_bodies_a8a7[] = {1343,871,};
static const uint16_t s_sites_a8a9[] = {0xa8a9,};
static const uint8_t s_values_a8a9[] = {0xe5,0xe6,};
static const int s_bodies_a8a9[] = {1344,873,};
static const uint16_t s_sites_a8b1[] = {0xa8b1,};
static const uint8_t s_values_a8b1[] = {0x60,0x85,};
static const int s_bodies_a8b1[] = {875,1346,};
static const uint16_t s_sites_a970[] = {0xa970,};
static const uint8_t s_values_a970[] = {0xa9,0xee,};
static const int s_bodies_a970[] = {1347,1321,};
static const uint16_t s_sites_a971[] = {0xa971,};
static const uint8_t s_values_a971[] = {0x60,0xb1,};
static const int s_bodies_a971[] = {1322,1350,};
static const uint16_t s_sites_a972[] = {0xa972,};
static const uint8_t s_values_a972[] = {0x00,0xc0,};
static const int s_bodies_a972[] = {898,1348,};
static const uint16_t s_sites_a973[] = {0xa973,};
static const uint8_t s_values_a973[] = {0x95,0xad,};
static const int s_bodies_a973[] = {1351,899,};
static const uint16_t s_sites_a979[] = {0xa979,};
static const uint8_t s_values_a979[] = {0xa0,0xf0,};
static const int s_bodies_a979[] = {1353,900,};
static const uint16_t s_sites_a97c[] = {0xa97c,};
static const uint8_t s_values_a97c[] = {0xa2,0xa9,};
static const int s_bodies_a97c[] = {1354,903,};
static const uint16_t s_sites_aab1[] = {0xaab1,};
static const uint8_t s_values_aab1[] = {0x98,0xa0,};
static const int s_bodies_aab1[] = {940,1367,};
static const uint16_t s_sites_aab9[] = {0xaab9,};
static const uint8_t s_values_aab9[] = {0x48,0x8e,};
static const int s_bodies_aab9[] = {1294,1372,};
static const uint16_t s_sites_aaba[] = {0xaaba,};
static const uint8_t s_values_aaba[] = {0x68,0xc8,};
static const int s_bodies_aaba[] = {1292,1369,};
static const uint16_t s_sites_aabb[] = {0xaabb,};
static const uint8_t s_values_aabb[] = {0xa8,0xaa,};
static const int s_bodies_aabb[] = {1293,1370,};
static const uint16_t s_sites_aabc[] = {0xaabc,};
static const uint8_t s_values_aabc[] = {0x4c,0x8c,};
static const int s_bodies_aabc[] = {945,1371,};
static const uint16_t s_sites_aabf[] = {0xaabf,};
static const uint8_t s_values_aabf[] = {0x00,0x20,};
static const int s_bodies_aabf[] = {1373,947,};
static const uint16_t s_sites_aacb[] = {0xaacb,};
static const uint8_t s_values_aacb[] = {0xa2,0xa9,};
static const int s_bodies_aacb[] = {1375,1295,};
static const uint16_t s_sites_aacc[] = {0xaacc,};
static const uint8_t s_values_aacc[] = {0x36,0x4c,};
static const int s_bodies_aacc[] = {1376,1297,};
static const uint16_t s_sites_aacd[] = {0xaacd,};
static const uint8_t s_values_aacd[] = {0x45,0x8e,};
static const int s_bodies_aacd[] = {1296,1379,};
static const uint16_t s_sites_aace[] = {0xaace,};
static const uint8_t s_values_aace[] = {0x00,0xd5,};
static const int s_bodies_aace[] = {954,1377,};
static const uint16_t s_sites_aacf[] = {0xaacf,};
static const uint8_t s_values_aacf[] = {0xaa,0xb1,};
static const int s_bodies_aacf[] = {1380,1298,};
static const uint16_t s_sites_aae0[] = {0xaae4,};
static const uint8_t s_values_aae0[] = {0x85,0xec,};
static const int s_bodies_aae0[] = {963,1381,};
static const uint16_t s_sites_aae9[] = {0xaae9,};
static const uint8_t s_values_aae9[] = {0x20,0xa5,};
static const int s_bodies_aae9[] = {967,1383,};
static const uint16_t s_sites_aaec[] = {0xaaec,};
static const uint8_t s_values_aaec[] = {0xa5,0xf0,};
static const int s_bodies_aaec[] = {1303,1384,};
static const uint16_t s_sites_aaee[] = {0xaaee,};
static const uint8_t s_values_aaee[] = {0x18,0x40,};
static const int s_bodies_aaee[] = {1304,1385,};
static const uint16_t s_sites_aaf1[] = {0xaaf1,};
static const uint8_t s_values_aaf1[] = {0x00,0x85,};
static const int s_bodies_aaf1[] = {1386,1305,};
static const uint16_t s_sites_aafd[] = {0xaafd,};
static const uint8_t s_values_aafd[] = {0x4c,0x98,};
static const int s_bodies_aafd[] = {1387,1309,};
static const uint16_t s_sites_ab03[] = {0xab03,};
static const uint8_t s_values_ab03[] = {0x90,0xbd,};
static const int s_bodies_ab03[] = {973,1391,};
static const uint16_t s_sites_ab09[] = {0xab09,};
static const uint8_t s_values_ab09[] = {0x00,0x48,};
static const int s_bodies_ab09[] = {1392,976,};
static const uint16_t s_sites_ab1c[] = {0xab1c,};
static const uint8_t s_values_ab1c[] = {0x18,0xaa,};
static const int s_bodies_ab1c[] = {1394,1311,};
static const uint16_t s_sites_ab1d[] = {0xab1d,};
static const uint8_t s_values_ab1d[] = {0x20,0xad,};
static const int s_bodies_ab1d[] = {981,1395,};
static const uint16_t s_sites_ab20[] = {0xab20,};
static const uint8_t s_values_ab20[] = {0x6d,0xa5,};
static const int s_bodies_ab20[] = {1396,1312,};
static const uint16_t s_sites_ab26[] = {0xab26,};
static const uint8_t s_values_ab26[] = {0x4c,0x6d,};
static const int s_bodies_ab26[] = {984,1397,};
static const uint16_t s_sites_ab35[] = {0xab35,};
static const uint8_t s_values_ab35[] = {0x49,0xae,};
static const int s_bodies_ab35[] = {1317,1399,};
static const uint16_t s_sites_ab3c[] = {0xab3c,};
static const uint8_t s_values_ab3c[] = {0xae,0xe5,};
static const int s_bodies_ab3c[] = {1400,1318,};
static const uint16_t s_sites_ab7e[] = {0xab7e,};
static const uint8_t s_values_ab7e[] = {0xa2,0xa9,};
static const int s_bodies_ab7e[] = {1001,1402,};
static const uint16_t s_sites_aba8[] = {0xaba8,};
static const uint8_t s_values_aba8[] = {0x45,0xe8,};
static const int s_bodies_aba8[] = {1324,1406,};
static const uint16_t s_sites_abac[] = {0xabac,};
static const uint8_t s_values_abac[] = {0x8a,0xa1,};
static const int s_bodies_abac[] = {1409,1326,};
static const uint16_t s_sites_abb2[] = {0xabb2,};
static const uint8_t s_values_abb2[] = {0x00,0xd0,};
static const int s_bodies_abb2[] = {1412,1019,};

/* Replacement region $0912-$0BF8 (2 versions)
 *   version 0: installed
 *     from the start of eos.json
 *   version 1: installed
 *     generation 5 of eos.json, writer PC $0924, 261 changed bytes, 8 folded
 */
static const uint16_t s_region_0912_sites[] = {0x0912,0x0a22,};
static const uint8_t s_region_0912_values[] = {0x38,0xc0,
0xa0,0x38,};
static const int s_region_0912_versions[] = {0,1,};

static bool region_0912_v0(void) {
  bool branchTarget = true;
  bool recheck = false;
  (void)branchTarget;
  while (s_remaining_cycles > 0) {
    uint16_t tmp16;
    uint8_t tmp;
    (void)tmp16;
    (void)tmp;
    if (recheck) {
      recheck = false;
      if (select_variant(s_region_0912_sites, 2, s_region_0912_values, s_region_0912_versions, 2) != 0)
        return true; /* contents changed: re-dispatch */
    }
    switch (s_pc) {
    case 0x0912: {
      CYCLES(0x0912, 2);
      /* $0912 SEC */ s_status |= STATUS_C;
      s_pc = 0x0913;
      break;
    }
    case 0x0913: {
      CYCLES(0x0913, 12);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 8; /* $0913 STA */ poke(peek16(0x0914), s_a);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 4; /* $0916 STY */ poke(peek16(0x0917), s_y);
      // WARNING: operand self modification.
      /* $0919 SBC */ tmp = peek(0x091a), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      // WARNING: operand self modification.
      /* $091B BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x091d + (int8_t)peek(0x091c))) : 0x091d;
      branchTarget = true;
      break;
    }
    case 0x091d: {
      CYCLES(0x091d, 7);
      // WARNING: operand self modification.
      /* $091D BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x091d);
                      push16(0x091f);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x091e: {
      CYCLES(0x091e, 4);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $091E STA */ poke(0x0961, s_a);
      s_pc = 0x0921;
      break;
    }
    case 0x091f: {
      CYCLES(0x091f, 6);
      s_io_owed = 0; /* $091F ADC */ tmp = peek(peek16_zpg(0x09 + s_x)), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0x0921;
      break;
    }
    case 0x0921: {
      CYCLES(0x0921, 6);
      // WARNING: performs self modification.
      s_io_owed = 2; /* $0921 STY */ poke(0x0962, s_y);
      // WARNING: operand self modification.
      /* $0924 LDY */ s_y = update_nz(peek(0x0925));
      s_pc = 0x0926;
      break;
    }
    case 0x0925: {
      CYCLES(0x0925, 6);
      /* $0925 JSR */ push16(0x0927), s_pc = 0xf088;
      branchTarget = true;
      break;
    }
    case 0x0926: {
      CYCLES(0x0926, 4);
      /* $0926 DEY */ s_y = update_nz(s_y - 1);
      // WARNING: operand self modification.
      /* $0927 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0929 + (int8_t)peek(0x0928))) : 0x0929;
      branchTarget = true;
      break;
    }
    case 0x0928: {
      CYCLES(0x0928, 0);
      /* $0928 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0928);
                      error_handler(s_pc);
      break;
    }
    case 0x0929: {
      CYCLES(0x0929, 4);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $0929 LDA */ s_a = update_nz(peek(peek16(0x092a)));
      s_pc = 0x092c;
      break;
    }
    case 0x092c: {
      CYCLES(0x092c, 2);
      // WARNING: operand self modification.
      /* $092C BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x092e + (int8_t)peek(0x092d))) : 0x092e;
      branchTarget = true;
      break;
    }
    case 0x092e: {
      CYCLES(0x092e, 2);
      /* $092E EOR */ s_a = update_nz(s_a ^ 0xd5);
      s_pc = 0x0930;
      break;
    }
    case 0x0930: {
      CYCLES(0x0930, 2);
      /* $0930 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0926) : 0x0932;
      branchTarget = true;
      break;
    }
    case 0x0932: {
      CYCLES(0x0932, 2);
      /* $0932 NOP */ (void)0;
      s_pc = 0x0933;
      break;
    }
    case 0x0933: {
      CYCLES(0x0933, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $0933 LDA */ s_a = update_nz(peek(peek16(0x0934)));
      // WARNING: operand self modification.
      /* $0936 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0938 + (int8_t)peek(0x0937))) : 0x0938;
      branchTarget = true;
      break;
    }
    case 0x0938: {
      CYCLES(0x0938, 4);
      // WARNING: operand self modification.
      /* $0938 CMP */ update_nz_inv_c(s_a - peek(0x0939));
      /* $093A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x092e) : 0x093c;
      branchTarget = true;
      break;
    }
    case 0x093c: {
      CYCLES(0x093c, 2);
      /* $093C NOP */ (void)0;
      s_pc = 0x093d;
      break;
    }
    case 0x093d: {
      CYCLES(0x093d, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $093D LDA */ s_a = update_nz(peek(peek16(0x093e)));
      // WARNING: operand self modification.
      /* $0940 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0942 + (int8_t)peek(0x0941))) : 0x0942;
      branchTarget = true;
      break;
    }
    case 0x093e: {
      CYCLES(0x093e, 4);
      s_io_owed = 0; /* $093E CPX */ update_nz_inv_c(s_x - peek(0x10c0));
      /* $0941 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0941);
                      error_handler(s_pc);
      break;
    }
    case 0x0942: {
      CYCLES(0x0942, 4);
      // WARNING: operand self modification.
      /* $0942 CMP */ update_nz_inv_c(s_a - peek(0x0943));
      // WARNING: operand self modification.
      /* $0944 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0946 + (int8_t)peek(0x0945))) : 0x0946;
      branchTarget = true;
      break;
    }
    case 0x0946: {
      CYCLES(0x0946, 4);
      // WARNING: operand self modification.
      /* $0946 LDY */ s_y = update_nz(peek(0x0947));
      // WARNING: operand self modification.
      /* $0948 LDA */ s_a = update_nz(peek(0x0949));
      s_pc = 0x094a;
      break;
    }
    case 0x094a: {
      CYCLES(0x094a, 3);
      /* $094A STA */ poke_zpg(0x26, s_a);
      s_pc = 0x094c;
      break;
    }
    case 0x094c: {
      CYCLES(0x094c, 6);
      s_io_owed = 2; /* $094C LDX */ s_x = update_nz(peek(0xc0ec));
      /* $094F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x094c) : 0x0951;
      branchTarget = true;
      break;
    }
    case 0x0951: {
      CYCLES(0x0951, 16);
      s_io_owed = 12; /* $0951 LDA */ s_a = update_nz(peek(0x0a00 + s_x));
      s_io_owed = 7; /* $0954 STA */ poke(0x0200 + s_y, s_a);
      /* $0957 EOR */ s_a = update_nz(s_a ^ peek_zpg(0x26));
      /* $0959 INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      /* $095A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x095c + (int8_t)peek(0x095b))) : 0x095c;
      branchTarget = true;
      break;
    }
    case 0x095c: {
      CYCLES(0x095c, 4);
      // WARNING: operand self modification.
      /* $095C LDY */ s_y = update_nz(peek(0x095d));
      /* $095E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0963) : 0x0960;
      branchTarget = true;
      break;
    }
    case 0x0960: {
      CYCLES(0x0960, 5);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 0; /* $0960 STA */ poke(peek16(0x0961) + s_y, s_a);
      s_pc = 0x0963;
      break;
    }
    case 0x0963: {
      CYCLES(0x0963, 6);
      s_io_owed = 2; /* $0963 LDX */ s_x = update_nz(peek(0xc0ec));
      // WARNING: operand self modification.
      /* $0966 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0968 + (int8_t)peek(0x0967))) : 0x0968;
      branchTarget = true;
      break;
    }
    case 0x0968: {
      CYCLES(0x0968, 16);
      s_io_owed = 12; /* $0968 EOR */ s_a = update_nz(s_a ^ peek(0x0a00 + s_x));
      s_io_owed = 8; /* $096B LDX */ s_x = update_nz(peek(0x0200 + s_y));
      s_io_owed = 4; /* $096E EOR */ s_a = update_nz(s_a ^ peek(0x0b00 + s_x));
      /* $0971 INY */ s_y = update_nz(s_y + 1);
      /* $0972 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0960) : 0x0974;
      branchTarget = true;
      break;
    }
    case 0x0974: {
      CYCLES(0x0974, 7);
      /* $0974 PHA */ push8(s_a);
      /* $0975 AND */ s_a = update_nz(s_a & 0xfc);
      /* $0977 LDY */ s_y = update_nz(0xaa);
      s_pc = 0x0979;
      break;
    }
    case 0x0979: {
      CYCLES(0x0979, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $0979 LDX */ s_x = update_nz(peek(peek16(0x097a)));
      /* $097C BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0979) : 0x097e;
      branchTarget = true;
      break;
    }
    case 0x097e: {
      CYCLES(0x097e, 8);
      s_io_owed = 4; /* $097E EOR */ s_a = update_nz(s_a ^ peek(0x0a00 + s_x));
      s_io_owed = 0; /* $0981 LDX */ s_x = update_nz(peek(0x0200 + s_y));
      s_pc = 0x0984;
      break;
    }
    case 0x0984: {
      CYCLES(0x0984, 9);
      // WARNING: operand self modification.
      s_io_owed = 5; /* $0984 EOR */ s_a = update_nz(s_a ^ peek(peek16(0x0985) + s_x));
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 0; /* $0987 STA */ poke(peek16(0x0988) + s_y, s_a);
      s_pc = 0x098a;
      break;
    }
    case 0x0989: {
      CYCLES(0x0989, 7);
      /* $0989 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x0989);
                      push16(0x098b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x098a: {
      CYCLES(0x098a, 2);
      /* $098A INY */ s_y = update_nz(s_y + 1);
      s_pc = 0x098b;
      break;
    }
    case 0x098b: {
      CYCLES(0x098b, 2);
      // WARNING: operand self modification.
      /* $098B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x098d + (int8_t)peek(0x098c))) : 0x098d;
      branchTarget = true;
      break;
    }
    case 0x098d: {
      CYCLES(0x098d, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $098D LDX */ s_x = update_nz(peek(peek16(0x098e)));
      /* $0990 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x098d) : 0x0992;
      branchTarget = true;
      break;
    }
    case 0x0992: {
      CYCLES(0x0992, 2);
      /* $0992 AND */ s_a = update_nz(s_a & 0xfc);
      s_pc = 0x0994;
      break;
    }
    case 0x0994: {
      CYCLES(0x0994, 2);
      // WARNING: operand self modification.
      /* $0994 LDY */ s_y = update_nz(peek(0x0995));
      s_pc = 0x0996;
      break;
    }
    case 0x0996: {
      CYCLES(0x0996, 12);
      // WARNING: operand self modification.
      s_io_owed = 8; /* $0996 EOR */ s_a = update_nz(s_a ^ peek(peek16(0x0997) + s_x));
      s_io_owed = 4; /* $0999 LDX */ s_x = update_nz(peek(0x01fe + s_y));
      s_io_owed = 0; /* $099C EOR */ s_a = update_nz(s_a ^ peek(0x0b02 + s_x));
      s_pc = 0x099f;
      break;
    }
    case 0x099f: {
      CYCLES(0x099f, 5);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $099F STA */ poke(peek16(0x09a0) + s_y, s_a);
      s_pc = 0x09a2;
      break;
    }
    case 0x09a2: {
      CYCLES(0x09a2, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $09A2 LDX */ s_x = update_nz(peek(peek16(0x09a3)));
      /* $09A5 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x09a2) : 0x09a7;
      branchTarget = true;
      break;
    }
    case 0x09a7: {
      CYCLES(0x09a7, 4);
      /* $09A7 INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      /* $09A8 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09aa + (int8_t)peek(0x09a9))) : 0x09aa;
      branchTarget = true;
      break;
    }
    case 0x09a9: {
      CYCLES(0x09a9, 15);
      s_io_owed = 11; /* $09A9 CPX */ update_nz_inv_c(s_x - peek(0xfc29));
      // WARNING: operand self modification.
      s_io_owed = 7; /* $09AC EOR */ s_a = update_nz(s_a ^ peek(peek16(0x09ad) + s_x));
      // WARNING: operand self modification.
      /* $09AF LDX */ s_x = update_nz(peek_zpg(peek(0x09b0)));
      /* $09B1 TAY */ s_y = update_nz(s_a);
      // WARNING: operand self modification.
      /* $09B2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09b4 + (int8_t)peek(0x09b3))) : 0x09b4;
      branchTarget = true;
      break;
    }
    case 0x09aa: {
      CYCLES(0x09aa, 13);
      // WARNING: operand self modification.
      /* $09AA AND */ s_a = update_nz(s_a & peek(0x09ab));
      // WARNING: operand self modification.
      s_io_owed = 7; /* $09AC EOR */ s_a = update_nz(s_a ^ peek(peek16(0x09ad) + s_x));
      // WARNING: operand self modification.
      /* $09AF LDX */ s_x = update_nz(peek_zpg(peek(0x09b0)));
      /* $09B1 TAY */ s_y = update_nz(s_a);
      // WARNING: operand self modification.
      /* $09B2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09b4 + (int8_t)peek(0x09b3))) : 0x09b4;
      branchTarget = true;
      break;
    }
    case 0x09b4: {
      CYCLES(0x09b4, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $09B4 LDA */ s_a = update_nz(peek(peek16(0x09b5)));
      // WARNING: operand self modification.
      /* $09B7 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09b9 + (int8_t)peek(0x09b8))) : 0x09b9;
      branchTarget = true;
      break;
    }
    case 0x09b9: {
      CYCLES(0x09b9, 4);
      // WARNING: operand self modification.
      /* $09B9 CMP */ update_nz_inv_c(s_a - peek(0x09ba));
      // WARNING: operand self modification.
      /* $09BB BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09bd + (int8_t)peek(0x09bc))) : 0x09bd;
      branchTarget = true;
      break;
    }
    case 0x09bd: {
      CYCLES(0x09bd, 0);
      /* $09BD ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x09bd);
                      error_handler(s_pc);
      break;
    }
    case 0x09bf: {
      CYCLES(0x09bf, 20);
      /* $09BF CLC */ s_status &= ~STATUS_C;
      /* $09C0 PLA */ s_a = update_nz(pop8());
      // WARNING: operand self modification.
      /* $09C1 LDY */ s_y = update_nz(peek(0x09c2));
      s_io_owed = 6; /* $09C3 STA */ poke(peek16_zpg(0x44) + s_y, s_a);
      recheck = true;
      /* $09C5 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x09c8: {
      CYCLES(0x09c8, 5);
      /* $09C8 ASL */ s_a = update_nzc(s_a << 1);
      // WARNING: operand self modification.
      /* $09C9 STA */ poke_zpg(peek(0x09ca), s_a);
      s_pc = 0x09cb;
      break;
    }
    case 0x09ca: {
      CYCLES(0x09ca, 17);
      /* $09CA ROL */ tmp16 = 0xad, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      // WARNING: performs self modification.
      /* $09CC DEC */ tmp16 = 0x00, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $09CE BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x09ce);
                      push16(0x09d0);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x09cb: {
      CYCLES(0x09cb, 7);
      // WARNING: operand self modification.
      s_io_owed = 3; /* $09CB LDA */ s_a = update_nz(peek(peek16(0x09cc)));
      /* $09CE STA */ poke_zpg(0x27, s_a);
      s_pc = 0x09d0;
      break;
    }
    case 0x09d0: {
      CYCLES(0x09d0, 7);
      /* $09D0 SEC */ s_status |= STATUS_C;
      // WARNING: operand self modification.
      /* $09D1 SBC */ tmp = peek_zpg(peek(0x09d2)), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $09D3 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0a04) : 0x09d5;
      branchTarget = true;
      break;
    }
    case 0x09d5: {
      CYCLES(0x09d5, 2);
      // WARNING: operand self modification.
      /* $09D5 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09d7 + (int8_t)peek(0x09d6))) : 0x09d7;
      branchTarget = true;
      break;
    }
    case 0x09d7: {
      CYCLES(0x09d7, 8);
      s_io_owed = 2; /* $09D7 INC */ tmp16 = 0x09c6, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $09DA BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x09df) : 0x09dc;
      branchTarget = true;
      break;
    }
    case 0x09dc: {
      CYCLES(0x09dc, 6);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $09DC DEC */ tmp16 = peek16(0x09dd), poke(tmp16, update_nz(peek(tmp16) - 1));
      s_pc = 0x09df;
      break;
    }
    case 0x09dd: {
      CYCLES(0x09dd, 5);
      /* $09DD DEC */ tmp16 = 0x09, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      s_pc = 0x09df;
      break;
    }
    case 0x09df: {
      CYCLES(0x09df, 6);
      // WARNING: operand self modification.
      /* $09DF JSR */ push16(0x09e1), s_pc = peek16(0x09e0);
      branchTarget = true;
      break;
    }
    case 0x09e2: {
      CYCLES(0x09e2, 6);
      /* $09E2 JSR */ push16(0x09e4), s_pc = 0x0a05;
      branchTarget = true;
      break;
    }
    case 0x09e4: {
      CYCLES(0x09e4, 7);
      /* $09E4 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x09e4);
                      push16(0x09e6);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x09e5: {
      CYCLES(0x09e5, 21);
      /* $09E5 LDA */ s_a = update_nz(peek_zpg(0x27));
      // WARNING: operand self modification.
      /* $09E7 AND */ s_a = update_nz(s_a & peek(0x09e8));
      /* $09E9 ASL */ s_a = update_nzc(s_a << 1);
      /* $09EA ORA */ s_a = update_nz(s_a | 0x60);
      /* $09EC TAY */ s_y = update_nz(s_a);
      // WARNING: operand self modification.
      s_io_owed = 6; /* $09ED LDA */ s_a = update_nz(peek(peek16(0x09ee) + s_y));
      /* $09F0 JSR */ push16(0x09f2), s_pc = 0x0a05;
      branchTarget = true;
      break;
    }
    case 0x09e6: {
      CYCLES(0x09e6, 0);
      /* $09E6 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x09e6);
                      error_handler(s_pc);
      break;
    }
    case 0x09f3: {
      CYCLES(0x09f3, 2);
      // WARNING: operand self modification.
      /* $09F3 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09f5 + (int8_t)peek(0x09f4))) : 0x09f5;
      branchTarget = true;
      break;
    }
    case 0x09f5: {
      CYCLES(0x09f5, 8);
      /* $09F5 SEC */ s_status |= STATUS_C;
      /* $09F6 JSR */ push16(0x09f8), s_pc = 0xad0f;
      branchTarget = true;
      break;
    }
    case 0x09f8: {
      CYCLES(0x09f8, 16);
      s_io_owed = 12; /* $09F8 LDA */ s_a = update_nz(peek(0x09c6));
      // WARNING: operand self modification.
      /* $09FB AND */ s_a = update_nz(s_a & peek(0x09fc));
      /* $09FD ASL */ s_a = update_nzc(s_a << 1);
      // WARNING: operand self modification.
      /* $09FE ORA */ s_a = update_nz(s_a | peek(0x09ff));
      /* $0A00 TAY */ s_y = update_nz(s_a);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $0A01 LDA */ s_a = update_nz(peek(peek16(0x0a02) + s_y));
      s_pc = 0x0a04;
      break;
    }
    case 0x09f9: {
      CYCLES(0x09f9, 17);
      /* $09F9 DEC */ tmp16 = 0x09, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      // WARNING: operand self modification.
      /* $09FB AND */ s_a = update_nz(s_a & peek(0x09fc));
      /* $09FD ASL */ s_a = update_nzc(s_a << 1);
      // WARNING: operand self modification.
      /* $09FE ORA */ s_a = update_nz(s_a | peek(0x09ff));
      /* $0A00 TAY */ s_y = update_nz(s_a);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $0A01 LDA */ s_a = update_nz(peek(peek16(0x0a02) + s_y));
      s_pc = 0x0a04;
      break;
    }
    case 0x09fa: {
      CYCLES(0x09fa, 7);
      /* $09FA BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x09fa);
                      push16(0x09fc);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x09fc: {
      CYCLES(0x09fc, 0);
      /* $09FC ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x09fc);
                      error_handler(s_pc);
      break;
    }
    case 0x0a04: {
      CYCLES(0x0a04, 6);
      /* $0A04 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0a05: {
      CYCLES(0x0a05, 4);
      // WARNING: operand self modification.
      /* $0A05 LDA */ s_a = update_nz(peek(0x0a06));
      /* $0A07 SEC */ s_status |= STATUS_C;
      s_pc = 0x0a08;
      break;
    }
    case 0x0a08: {
      CYCLES(0x0a08, 3);
      /* $0A08 PHA */ push8(s_a);
      s_pc = 0x0a09;
      break;
    }
    case 0x0a09: {
      CYCLES(0x0a09, 2);
      // WARNING: operand self modification.
      /* $0A09 SBC */ tmp = peek(0x0a0a), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_pc = 0x0a0b;
      break;
    }
    case 0x0a0b: {
      CYCLES(0x0a0b, 2);
      // WARNING: operand self modification.
      /* $0A0B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0a0d + (int8_t)peek(0x0a0c))) : 0x0a0d;
      branchTarget = true;
      break;
    }
    case 0x0a0d: {
      CYCLES(0x0a0d, 8);
      /* $0A0D PLA */ s_a = update_nz(pop8());
      // WARNING: operand self modification.
      /* $0A0E SBC */ tmp = peek(0x0a0f), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $0A10 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0a08) : 0x0a12;
      branchTarget = true;
      break;
    }
    case 0x0a0f: {
      CYCLES(0x0a0f, 6);
      s_io_owed = 0; /* $0A0F ORA */ s_a = update_nz(s_a | peek(peek16_zpg(0xd0 + s_x)));
      s_pc = 0x0a11;
      break;
    }
    case 0x0a11: {
      CYCLES(0x0a11, 6);
      /* $0A11 INC */ tmp16 = (uint8_t)(0x60 + s_x), poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0x0a13;
      break;
    }
    case 0x0a12: {
      CYCLES(0x0a12, 6);
      /* $0A12 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0a13: {
      CYCLES(0x0a13, 2);
      /* $0A13 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      s_pc = 0x0a14;
      break;
    }
    case 0x0a15: {
      CYCLES(0x0a15, 2);
      /* $0A15 LDY */ s_y = update_nz(0xfc);
      s_pc = 0x0a17;
      break;
    }
    case 0x0a17: {
      CYCLES(0x0a17, 3);
      // WARNING: operand self modification.
      /* $0A17 STY */ poke_zpg(peek(0x0a18), s_y);
      s_pc = 0x0a19;
      break;
    }
    case 0x0a18: {
      CYCLES(0x0a18, 7);
      /* $0A18 ROL */ tmp16 = 0xc8, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      // WARNING: operand self modification.
      /* $0A1A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0a1c + (int8_t)peek(0x0a1b))) : 0x0a1c;
      branchTarget = true;
      break;
    }
    case 0x0a19: {
      CYCLES(0x0a19, 4);
      /* $0A19 INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      /* $0A1A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0a1c + (int8_t)peek(0x0a1b))) : 0x0a1c;
      branchTarget = true;
      break;
    }
    case 0x0a1c: {
      CYCLES(0x0a1c, 7);
      // WARNING: operand self modification.
      /* $0A1C INC */ tmp16 = peek(0x0a1d), poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $0A1E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0a13) : 0x0a20;
      branchTarget = true;
      break;
    }
    case 0x0a1d: {
      CYCLES(0x0a1d, 5);
      /* $0A1D ROL */ tmp16 = 0xf0, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      s_pc = 0x0a1f;
      break;
    }
    case 0x0a20: {
      CYCLES(0x0a20, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $0A20 LDA */ s_a = update_nz(peek(peek16(0x0a21)));
      // WARNING: operand self modification.
      /* $0A23 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0a25 + (int8_t)peek(0x0a24))) : 0x0a25;
      branchTarget = true;
      break;
    }
    case 0x0a21: {
      CYCLES(0x0a21, 4);
      s_io_owed = 0; /* $0A21 CPX */ update_nz_inv_c(s_x - peek(0x1000));
      /* $0A24 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0a24);
                      error_handler(s_pc);
      break;
    }
    case 0x0a25: {
      CYCLES(0x0a25, 4);
      // WARNING: operand self modification.
      /* $0A25 CMP */ update_nz_inv_c(s_a - peek(0x0a26));
      // WARNING: operand self modification.
      /* $0A27 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0a29 + (int8_t)peek(0x0a28))) : 0x0a29;
      branchTarget = true;
      break;
    }
    case 0x0a29: {
      CYCLES(0x0a29, 2);
      /* $0A29 NOP */ (void)0;
      s_pc = 0x0a2a;
      break;
    }
    case 0x0a2a: {
      CYCLES(0x0a2a, 6);
      s_io_owed = 2; /* $0A2A LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0A2D BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0a2a) : 0x0a2f;
      branchTarget = true;
      break;
    }
    case 0x0a2f: {
      CYCLES(0x0a2f, 4);
      /* $0A2F CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $0A31 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0a25) : 0x0a33;
      branchTarget = true;
      break;
    }
    case 0x0a33: {
      CYCLES(0x0a33, 2);
      /* $0A33 LDY */ s_y = update_nz(0x03);
      s_pc = 0x0a35;
      break;
    }
    case 0x0a35: {
      CYCLES(0x0a35, 6);
      s_io_owed = 2; /* $0A35 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0A38 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0a35) : 0x0a3a;
      branchTarget = true;
      break;
    }
    case 0x0a3a: {
      CYCLES(0x0a3a, 4);
      /* $0A3A CMP */ update_nz_inv_c(s_a - 0x96);
      /* $0A3C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0a25) : 0x0a3e;
      branchTarget = true;
      break;
    }
    case 0x0a3e: {
      CYCLES(0x0a3e, 2);
      /* $0A3E LDA */ s_a = update_nz(0x00);
      s_pc = 0x0a40;
      break;
    }
    case 0x0a40: {
      CYCLES(0x0a40, 3);
      /* $0A40 STA */ poke_zpg(0x27, s_a);
      s_pc = 0x0a42;
      break;
    }
    case 0x0a42: {
      CYCLES(0x0a42, 6);
      s_io_owed = 2; /* $0A42 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0A45 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0a42) : 0x0a47;
      branchTarget = true;
      break;
    }
    case 0x0a47: {
      CYCLES(0x0a47, 5);
      /* $0A47 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      /* $0A48 STA */ poke_zpg(0x26, s_a);
      s_pc = 0x0a4a;
      break;
    }
    case 0x0a4a: {
      CYCLES(0x0a4a, 6);
      s_io_owed = 2; /* $0A4A LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0A4D BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0a4a) : 0x0a4f;
      branchTarget = true;
      break;
    }
    case 0x0a4f: {
      CYCLES(0x0a4f, 15);
      /* $0A4F AND */ s_a = update_nz(s_a & peek_zpg(0x26));
      s_io_owed = 7; /* $0A51 STA */ poke(0x002c + s_y, s_a);
      /* $0A54 EOR */ s_a = update_nz(s_a ^ peek_zpg(0x27));
      /* $0A56 DEY */ s_y = update_nz(s_y - 1);
      /* $0A57 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0a40) : 0x0a59;
      branchTarget = true;
      break;
    }
    case 0x0a59: {
      CYCLES(0x0a59, 4);
      /* $0A59 TAY */ s_y = update_nz(s_a);
      /* $0A5A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0a13) : 0x0a5c;
      branchTarget = true;
      break;
    }
    case 0x0a5c: {
      CYCLES(0x0a5c, 6);
      s_io_owed = 2; /* $0A5C LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0A5F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0a5c) : 0x0a61;
      branchTarget = true;
      break;
    }
    case 0x0a61: {
      CYCLES(0x0a61, 4);
      /* $0A61 CMP */ update_nz_inv_c(s_a - 0xde);
      /* $0A63 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0a13) : 0x0a65;
      branchTarget = true;
      break;
    }
    case 0x0a65: {
      CYCLES(0x0a65, 2);
      /* $0A65 NOP */ (void)0;
      s_pc = 0x0a66;
      break;
    }
    case 0x0a66: {
      CYCLES(0x0a66, 6);
      s_io_owed = 2; /* $0A66 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0A69 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0a66) : 0x0a6b;
      branchTarget = true;
      break;
    }
    case 0x0a6b: {
      CYCLES(0x0a6b, 4);
      /* $0A6B CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $0A6D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0a13) : 0x0a6f;
      branchTarget = true;
      break;
    }
    case 0x0a6f: {
      CYCLES(0x0a6f, 8);
      /* $0A6F CLC */ s_status &= ~STATUS_C;
      /* $0A70 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0ae2: {
      CYCLES(0x0ae2, 24);
      /* $0AE2 LDX */ s_x = update_nz(0x60);
      s_io_owed = 18; /* $0AE4 LDA */ s_a = update_nz(peek(0xc08e + s_x));
      s_io_owed = 14; /* $0AE7 LDA */ s_a = update_nz(peek(0xc089 + s_x));
      s_io_owed = 10; /* $0AEA LDY */ s_y = update_nz(peek(0x0b00));
      s_io_owed = 6; /* $0AED LDA */ s_a = update_nz(peek(0xc0e9 + s_y));
      /* $0AF0 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0b04: {
      CYCLES(0x0b04, 12);
      /* $0B04 LDY */ s_y = update_nz(0x04);
      s_io_owed = 6; /* $0B06 STY */ poke(0x0bfc, s_y);
      /* $0B09 JSR */ push16(0x0b0b), s_pc = 0x0ae2;
      branchTarget = true;
      break;
    }
    case 0x0b0c: {
      CYCLES(0x0b0c, 14);
      s_io_owed = 10; /* $0B0C LDA */ s_a = update_nz(peek(0x0b00));
      s_io_owed = 6; /* $0B0F CMP */ update_nz_inv_c(s_a - peek(0x0af1));
      s_io_owed = 2; /* $0B12 STA */ poke(0x0af1, s_a);
      /* $0B15 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b23) : 0x0b17;
      branchTarget = true;
      break;
    }
    case 0x0b17: {
      CYCLES(0x0b17, 24);
      s_io_owed = 20; /* $0B17 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $0B1A PHA */ push8(s_a);
      /* $0B1B PLA */ s_a = update_nz(pop8());
      /* $0B1C PHA */ push8(s_a);
      /* $0B1D PLA */ s_a = update_nz(pop8());
      s_io_owed = 2; /* $0B1E CMP */ update_nz_inv_c(s_a - peek(0xc08c + s_x));
      /* $0B21 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b41) : 0x0b23;
      branchTarget = true;
      break;
    }
    case 0x0b23: {
      CYCLES(0x0b23, 16);
      s_io_owed = 12; /* $0B23 LDX */ s_x = update_nz(peek(0x0b00));
      s_io_owed = 8; /* $0B26 LDA */ s_a = update_nz(peek(0x0b01));
      /* $0B29 SEC */ s_status |= STATUS_C;
      s_io_owed = 2; /* $0B2A SBC */ tmp = peek(0x0bf9 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $0B2D BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0b34) : 0x0b2f;
      branchTarget = true;
      break;
    }
    case 0x0b2f: {
      CYCLES(0x0b2f, 6);
      /* $0B2F EOR */ s_a = update_nz(s_a ^ 0xff);
      /* $0B31 CLC */ s_status &= ~STATUS_C;
      /* $0B32 ADC */ tmp = 0x01, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0x0b34;
      break;
    }
    case 0x0b34: {
      CYCLES(0x0b34, 17);
      /* $0B34 STA */ poke_zpg(0x26, s_a);
      /* $0B36 LDA */ s_a = update_nz(0x24);
      /* $0B38 SEC */ s_status |= STATUS_C;
      /* $0B39 SBC */ tmp = peek_zpg(0x26), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_io_owed = 3; /* $0B3B STA */ poke(0x0bff, s_a);
      /* $0B3E JMP */ s_pc = 0x0b46;
      branchTarget = true;
      break;
    }
    case 0x0b41: {
      CYCLES(0x0b41, 6);
      /* $0B41 LDA */ s_a = update_nz(0x00);
      s_io_owed = 0; /* $0B43 STA */ poke(0x0bff, s_a);
      s_pc = 0x0b46;
      break;
    }
    case 0x0b46: {
      CYCLES(0x0b46, 10);
      s_io_owed = 6; /* $0B46 LDA */ s_a = update_nz(peek(0x0b01));
      /* $0B49 JSR */ push16(0x0b4b), s_pc = 0x0be1;
      branchTarget = true;
      break;
    }
    case 0x0b4c: {
      CYCLES(0x0b4c, 6);
      s_io_owed = 2; /* $0B4C LDY */ s_y = update_nz(peek(0x0bff));
      /* $0B4F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0b61) : 0x0b51;
      branchTarget = true;
      break;
    }
    case 0x0b51: {
      CYCLES(0x0b51, 8);
      /* $0B51 LDA */ s_a = update_nz(0x64);
      /* $0B53 JSR */ push16(0x0b55), s_pc = 0x0a1d;
      branchTarget = true;
      break;
    }
    case 0x0b56: {
      CYCLES(0x0b56, 4);
      /* $0B56 DEY */ s_y = update_nz(s_y - 1);
      /* $0B57 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b51) : 0x0b59;
      branchTarget = true;
      break;
    }
    case 0x0b59: {
      CYCLES(0x0b59, 8);
      /* $0B59 LDA */ s_a = update_nz(0x0a);
      /* $0B5B JSR */ push16(0x0b5d), s_pc = 0x0a1d;
      branchTarget = true;
      break;
    }
    case 0x0b5e: {
      CYCLES(0x0b5e, 4);
      /* $0B5E DEY */ s_y = update_nz(s_y - 1);
      /* $0B5F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b59) : 0x0b61;
      branchTarget = true;
      break;
    }
    case 0x0b61: {
      CYCLES(0x0b61, 8);
      s_io_owed = 4; /* $0B61 LDA */ s_a = update_nz(peek(0x0b03));
      /* $0B64 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $0B66 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b6b) : 0x0b68;
      branchTarget = true;
      break;
    }
    case 0x0b68: {
      CYCLES(0x0b68, 6);
      /* $0B68 JSR */ push16(0x0b6a), s_pc = 0x08ed;
      branchTarget = true;
      break;
    }
    case 0x0b6b: {
      CYCLES(0x0b6b, 6);
      /* $0B6B LDY */ s_y = update_nz(0x7f);
      s_io_owed = 0; /* $0B6D STY */ poke(0x0bfd, s_y);
      s_pc = 0x0b70;
      break;
    }
    case 0x0b70: {
      CYCLES(0x0b70, 8);
      /* $0B70 LDX */ s_x = update_nz(0x60);
      /* $0B72 JSR */ push16(0x0b74), s_pc = 0x0986;
      branchTarget = true;
      break;
    }
    case 0x0b75: {
      CYCLES(0x0b75, 2);
      /* $0B75 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x0b9a) : 0x0b77;
      branchTarget = true;
      break;
    }
    case 0x0b77: {
      CYCLES(0x0b77, 0);
      /* $0B77 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0b77);
                      error_handler(s_pc);
      break;
    }
    case 0x0b79: {
      CYCLES(0x0b79, 8);
      s_io_owed = 2; /* $0B79 DEC */ tmp16 = 0x0bfd, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $0B7C BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0b70) : 0x0b7e;
      branchTarget = true;
      break;
    }
    case 0x0b7e: {
      CYCLES(0x0b7e, 0);
      /* $0B7E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0b7e);
                      error_handler(s_pc);
      break;
    }
    case 0x0b9a: {
      CYCLES(0x0b9a, 8);
      /* $0B9A LDY */ s_y = update_nz(peek_zpg(0x2e));
      /* $0B9C CPY */ update_nz_inv_c(s_y - peek_zpg(0x52));
      /* $0B9E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0bb4) : 0x0ba0;
      branchTarget = true;
      break;
    }
    case 0x0ba0: {
      CYCLES(0x0ba0, 0);
      /* $0BA0 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0ba0);
                      error_handler(s_pc);
      break;
    }
    case 0x0bb4: {
      CYCLES(0x0bb4, 13);
      s_io_owed = 9; /* $0BB4 LDY */ s_y = update_nz(peek(0x0b02));
      s_io_owed = 5; /* $0BB7 LDA */ s_a = update_nz(peek(0x0ad2 + s_y));
      /* $0BBA CMP */ update_nz_inv_c(s_a - peek_zpg(0x2d));
      /* $0BBC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b79) : 0x0bbe;
      branchTarget = true;
      break;
    }
    case 0x0bbe: {
      CYCLES(0x0bbe, 8);
      s_io_owed = 4; /* $0BBE LDA */ s_a = update_nz(peek(0x0b03));
      /* $0BC1 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $0BC3 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0bd8) : 0x0bc5;
      branchTarget = true;
      break;
    }
    case 0x0bc5: {
      CYCLES(0x0bc5, 8);
      /* $0BC5 LDX */ s_x = update_nz(0x60);
      /* $0BC7 JSR */ push16(0x0bc9), s_pc = 0x092a;
      branchTarget = true;
      break;
    }
    case 0x0bca: {
      CYCLES(0x0bca, 4);
      /* $0BCA LDA */ s_a = update_nz(0x03);
      /* $0BCC BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x0b79) : 0x0bce;
      branchTarget = true;
      break;
    }
    case 0x0bce: {
      CYCLES(0x0bce, 6);
      /* $0BCE JSR */ push16(0x0bd0), s_pc = 0x0912;
      branchTarget = true;
      break;
    }
    case 0x0bd1: {
      CYCLES(0x0bd1, 15);
      /* $0BD1 CLC */ s_status &= ~STATUS_C;
      /* $0BD2 BIT */ tmp = peek_zpg(0x38), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      s_io_owed = 6; /* $0BD4 BIT */ tmp = peek(0xc0e8), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $0BD7 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0bd8: {
      CYCLES(0x0bd8, 6);
      /* $0BD8 JSR */ push16(0x0bda), s_pc = 0x0856;
      branchTarget = true;
      break;
    }
    case 0x0bdb: {
      CYCLES(0x0bdb, 2);
      /* $0BDB BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x0bd1) : 0x0bdd;
      branchTarget = true;
      break;
    }
    case 0x0bdd: {
      CYCLES(0x0bdd, 0);
      /* $0BDD ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0bdd);
                      error_handler(s_pc);
      break;
    }
    case 0x0be1: {
      CYCLES(0x0be1, 37);
      /* $0BE1 PHA */ push8(s_a);
      /* $0BE2 ASL */ s_a = update_nzc(s_a << 1);
      s_io_owed = 28; /* $0BE3 STA */ poke(0x0bfe, s_a);
      s_io_owed = 24; /* $0BE6 LDX */ s_x = update_nz(peek(0x0b00));
      s_io_owed = 20; /* $0BE9 LDA */ s_a = update_nz(peek(0x0bf9 + s_x));
      /* $0BEC ASL */ s_a = update_nzc(s_a << 1);
      /* $0BED STA */ poke_zpg(0x52, s_a);
      /* $0BEF PLA */ s_a = update_nz(pop8());
      s_io_owed = 6; /* $0BF0 STA */ poke(0x0bf9 + s_x, s_a);
      /* $0BF3 JSR */ push16(0x0bf5), s_pc = 0x09dc;
      branchTarget = true;
      break;
    }
    case 0x0bf6: {
      CYCLES(0x0bf6, 11);
      /* $0BF6 LSR */ tmp16 = 0x52, tmp = peek_zpg(tmp16), set_c_to_bit0(tmp), poke_zpg(tmp16, update_nz(tmp >> 1));
      /* $0BF8 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    default:
      if ((uint16_t)(s_pc - 0x0912) <= 0x02e6) {
        fprintf(stderr, "Unknown code address in region $0912 version 0: $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      return true; /* left the region */
    }
  }
  return true;
}

static bool region_0912_v1(void) {
  bool branchTarget = true;
  bool recheck = false;
  (void)branchTarget;
  while (s_remaining_cycles > 0) {
    uint16_t tmp16;
    uint8_t tmp;
    (void)tmp16;
    (void)tmp;
    if (recheck) {
      recheck = false;
      if (select_variant(s_region_0912_sites, 2, s_region_0912_values, s_region_0912_versions, 2) != 1)
        return true; /* contents changed: re-dispatch */
    }
    switch (s_pc) {
    case 0x0912: {
      CYCLES(0x0912, 2);
      /* $0912 LDY */ s_y = update_nz(0x00);
      s_pc = 0x0914;
      break;
    }
    case 0x0913: {
      CYCLES(0x0913, 7);
      /* $0913 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x0913);
                      push16(0x0915);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x0914: {
      CYCLES(0x0914, 2);
      /* $0914 LDX */ s_x = update_nz(0x56);
      s_pc = 0x0916;
      break;
    }
    case 0x0915: {
      CYCLES(0x0915, 8);
      /* $0915 LSR */ tmp16 = (uint8_t)(0xca + s_x), tmp = peek_zpg(tmp16), set_c_to_bit0(tmp), poke_zpg(tmp16, update_nz(tmp >> 1));
      /* $0917 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x0914) : 0x0919;
      branchTarget = true;
      break;
    }
    case 0x0916: {
      CYCLES(0x0916, 4);
      // WARNING: operand self modification.
      /* $0916 DEX */ s_x = update_nz(s_x - 1);
      /* $0917 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x0914) : 0x0919;
      branchTarget = true;
      break;
    }
    case 0x0919: {
      CYCLES(0x0919, 32);
      // WARNING: operand self modification.
      s_io_owed = 28; /* $0919 LDA */ s_a = update_nz(peek(peek16(0x091a) + s_y));
      s_io_owed = 21; /* $091C LSR */ tmp16 = 0x0800 + s_x, tmp = peek(tmp16), set_c_to_bit0(tmp), poke(tmp16, update_nz(tmp >> 1));
      /* $091F ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      s_io_owed = 12; /* $0920 LSR */ tmp16 = 0x0800 + s_x, tmp = peek(tmp16), set_c_to_bit0(tmp), poke(tmp16, update_nz(tmp >> 1));
      /* $0923 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      // WARNING: operand self modification.
      s_io_owed = 4; /* $0924 STA */ poke(peek16_zpg(peek(0x0925)) + s_y, s_a);
      recheck = true;
      /* $0926 INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      /* $0927 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0929 + (int8_t)peek(0x0928))) : 0x0929;
      branchTarget = true;
      break;
    }
    case 0x0929: {
      CYCLES(0x0929, 6);
      // WARNING: operand self modification.
      /* $0929 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x092a: {
      CYCLES(0x092a, 2);
      /* $092A LDY */ s_y = update_nz(0x20);
      s_pc = 0x092c;
      break;
    }
    case 0x092c: {
      CYCLES(0x092c, 4);
      // WARNING: operand self modification.
      /* $092C DEY */ s_y = update_nz(s_y - 1);
      /* $092D BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0984) : 0x092f;
      branchTarget = true;
      break;
    }
    case 0x092f: {
      CYCLES(0x092f, 6);
      /* $092F JSR */ push16(0x0931), s_pc = 0x09d6;
      branchTarget = true;
      break;
    }
    case 0x0932: {
      CYCLES(0x0932, 4);
      /* $0932 CMP */ update_nz_inv_c(s_a - 0xd5);
      /* $0934 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x092c) : 0x0936;
      branchTarget = true;
      break;
    }
    case 0x0936: {
      CYCLES(0x0936, 6);
      // WARNING: operand self modification.
      /* $0936 JSR */ push16(0x0938), s_pc = peek16(0x0937);
      branchTarget = true;
      break;
    }
    case 0x0939: {
      CYCLES(0x0939, 4);
      /* $0939 CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $093B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0932) : 0x093d;
      branchTarget = true;
      break;
    }
    case 0x093d: {
      CYCLES(0x093d, 6);
      // WARNING: operand self modification.
      /* $093D JSR */ push16(0x093f), s_pc = peek16(0x093e);
      branchTarget = true;
      break;
    }
    case 0x0940: {
      CYCLES(0x0940, 4);
      // WARNING: operand self modification.
      /* $0940 CMP */ update_nz_inv_c(s_a - peek(0x0941));
      // WARNING: operand self modification.
      /* $0942 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0944 + (int8_t)peek(0x0943))) : 0x0944;
      branchTarget = true;
      break;
    }
    case 0x0944: {
      CYCLES(0x0944, 4);
      // WARNING: operand self modification.
      /* $0944 LDA */ s_a = update_nz(peek(0x0945));
      // WARNING: operand self modification.
      /* $0946 LDY */ s_y = update_nz(peek(0x0947));
      s_pc = 0x0948;
      break;
    }
    case 0x0948: {
      CYCLES(0x0948, 5);
      // WARNING: operand self modification.
      /* $0948 DEY */ s_y = update_nz(s_y - 1);
      /* $0949 STY */ poke_zpg(0x26, s_y);
      s_pc = 0x094b;
      break;
    }
    case 0x094b: {
      CYCLES(0x094b, 6);
      s_io_owed = 2; /* $094B LDY */ s_y = update_nz(peek(0xc08c + s_x));
      /* $094E BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x094b) : 0x0950;
      branchTarget = true;
      break;
    }
    case 0x0950: {
      CYCLES(0x0950, 14);
      s_io_owed = 10; /* $0950 EOR */ s_a = update_nz(s_a ^ peek(0x09d2 + s_y));
      /* $0953 LDY */ s_y = update_nz(peek_zpg(0x26));
      s_io_owed = 2; /* $0955 STA */ poke(0x0800 + s_y, s_a);
      /* $0958 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0948) : 0x095a;
      branchTarget = true;
      break;
    }
    case 0x095a: {
      CYCLES(0x095a, 3);
      // WARNING: operand self modification.
      /* $095A STY */ poke_zpg(peek(0x095b), s_y);
      s_pc = 0x095c;
      break;
    }
    case 0x095c: {
      CYCLES(0x095c, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $095C LDY */ s_y = update_nz(peek(peek16(0x095d) + s_x));
      /* $095F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x095c) : 0x0961;
      branchTarget = true;
      break;
    }
    case 0x0961: {
      CYCLES(0x0961, 16);
      s_io_owed = 12; /* $0961 EOR */ s_a = update_nz(s_a ^ peek(0x09d2 + s_y));
      /* $0964 LDY */ s_y = update_nz(peek_zpg(0x26));
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 4; /* $0966 STA */ poke(peek16(0x0967) + s_y, s_a);
      /* $0969 INY */ s_y = update_nz(s_y + 1);
      /* $096A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x095a) : 0x096c;
      branchTarget = true;
      break;
    }
    case 0x096c: {
      CYCLES(0x096c, 6);
      s_io_owed = 2; /* $096C LDY */ s_y = update_nz(peek(0xc08c + s_x));
      /* $096F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x096c) : 0x0971;
      branchTarget = true;
      break;
    }
    case 0x0971: {
      CYCLES(0x0971, 6);
      s_io_owed = 2; /* $0971 CMP */ update_nz_inv_c(s_a - peek(0x09d2 + s_y));
      /* $0974 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0984) : 0x0976;
      branchTarget = true;
      break;
    }
    case 0x0976: {
      CYCLES(0x0976, 6);
      /* $0976 JSR */ push16(0x0978), s_pc = 0x09d6;
      branchTarget = true;
      break;
    }
    case 0x0979: {
      CYCLES(0x0979, 4);
      // WARNING: operand self modification.
      /* $0979 CMP */ update_nz_inv_c(s_a - peek(0x097a));
      /* $097B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0984) : 0x097d;
      branchTarget = true;
      break;
    }
    case 0x097d: {
      CYCLES(0x097d, 6);
      /* $097D JSR */ push16(0x097f), s_pc = 0x09d6;
      branchTarget = true;
      break;
    }
    case 0x0980: {
      CYCLES(0x0980, 4);
      /* $0980 CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $0982 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x09d4) : 0x0984;
      branchTarget = true;
      break;
    }
    case 0x0986: {
      CYCLES(0x0986, 5);
      /* $0986 LDY */ s_y = update_nz(0xfc);
      /* $0988 STY */ poke_zpg(0x26, s_y);
      s_pc = 0x098a;
      break;
    }
    case 0x098a: {
      CYCLES(0x098a, 4);
      /* $098A INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      /* $098B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x098d + (int8_t)peek(0x098c))) : 0x098d;
      branchTarget = true;
      break;
    }
    case 0x098d: {
      CYCLES(0x098d, 7);
      // WARNING: operand self modification.
      /* $098D INC */ tmp16 = peek(0x098e), poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $098F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0984) : 0x0991;
      branchTarget = true;
      break;
    }
    case 0x0991: {
      CYCLES(0x0991, 6);
      /* $0991 JSR */ push16(0x0993), s_pc = 0x09d6;
      branchTarget = true;
      break;
    }
    case 0x0994: {
      CYCLES(0x0994, 4);
      // WARNING: operand self modification.
      /* $0994 CMP */ update_nz_inv_c(s_a - peek(0x0995));
      // WARNING: operand self modification.
      /* $0996 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0998 + (int8_t)peek(0x0997))) : 0x0998;
      branchTarget = true;
      break;
    }
    case 0x0998: {
      CYCLES(0x0998, 6);
      /* $0998 JSR */ push16(0x099a), s_pc = 0x09d6;
      branchTarget = true;
      break;
    }
    case 0x099b: {
      CYCLES(0x099b, 4);
      /* $099B CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $099D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0994) : 0x099f;
      branchTarget = true;
      break;
    }
    case 0x099f: {
      CYCLES(0x099f, 6);
      // WARNING: operand self modification.
      /* $099F JSR */ push16(0x09a1), s_pc = peek16(0x09a0);
      branchTarget = true;
      break;
    }
    case 0x09a2: {
      CYCLES(0x09a2, 4);
      // WARNING: operand self modification.
      /* $09A2 CMP */ update_nz_inv_c(s_a - peek(0x09a3));
      /* $09A4 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0994) : 0x09a6;
      branchTarget = true;
      break;
    }
    case 0x09a6: {
      CYCLES(0x09a6, 4);
      /* $09A6 LDA */ s_a = update_nz(0x00);
      // WARNING: operand self modification.
      /* $09A8 LDY */ s_y = update_nz(peek(0x09a9));
      s_pc = 0x09aa;
      break;
    }
    case 0x09aa: {
      CYCLES(0x09aa, 3);
      // WARNING: operand self modification.
      /* $09AA STA */ poke_zpg(peek(0x09ab), s_a);
      s_pc = 0x09ac;
      break;
    }
    case 0x09ac: {
      CYCLES(0x09ac, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $09AC LDA */ s_a = update_nz(peek(peek16(0x09ad) + s_x));
      // WARNING: operand self modification.
      /* $09AF BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09b1 + (int8_t)peek(0x09b0))) : 0x09b1;
      branchTarget = true;
      break;
    }
    case 0x09b1: {
      CYCLES(0x09b1, 11);
      /* $09B1 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      // WARNING: operand self modification.
      /* $09B2 STA */ poke_zpg(peek(0x09b3), s_a);
      // WARNING: operand self modification.
      /* $09B4 JSR */ push16(0x09b6), s_pc = peek16(0x09b5);
      branchTarget = true;
      break;
    }
    case 0x09b7: {
      CYCLES(0x09b7, 15);
      // WARNING: operand self modification.
      /* $09B7 AND */ s_a = update_nz(s_a & peek_zpg(peek(0x09b8)));
      // WARNING: operand self modification.
      s_io_owed = 7; /* $09B9 STA */ poke(peek16(0x09ba) + s_y, s_a);
      /* $09BC EOR */ s_a = update_nz(s_a ^ peek_zpg(0x27));
      /* $09BE DEY */ s_y = update_nz(s_y - 1);
      /* $09BF BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x09aa) : 0x09c1;
      branchTarget = true;
      break;
    }
    case 0x09c1: {
      CYCLES(0x09c1, 4);
      // WARNING: operand self modification.
      /* $09C1 TAY */ s_y = update_nz(s_a);
      /* $09C2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0984) : 0x09c4;
      branchTarget = true;
      break;
    }
    case 0x09c4: {
      CYCLES(0x09c4, 6);
      s_io_owed = 2; /* $09C4 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      // WARNING: opcode self modification.
      /* $09C7 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x09c4) : 0x09c9;
      branchTarget = true;
      break;
    }
    case 0x09c9: {
      CYCLES(0x09c9, 4);
      // WARNING: operand self modification.
      /* $09C9 CMP */ update_nz_inv_c(s_a - peek(0x09ca));
      // WARNING: operand self modification.
      /* $09CB BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09cd + (int8_t)peek(0x09cc))) : 0x09cd;
      branchTarget = true;
      break;
    }
    case 0x09cd: {
      CYCLES(0x09cd, 6);
      /* $09CD JSR */ push16(0x09cf), s_pc = 0x09d6;
      branchTarget = true;
      break;
    }
    case 0x09d0: {
      CYCLES(0x09d0, 4);
      /* $09D0 CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $09D2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0984) : 0x09d4;
      branchTarget = true;
      break;
    }
    case 0x09d4: {
      CYCLES(0x09d4, 8);
      /* $09D4 CLC */ s_status &= ~STATUS_C;
      // WARNING: operand self modification.
      /* $09D5 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x09d6: {
      CYCLES(0x09d6, 6);
      s_io_owed = 2; /* $09D6 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $09D9 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x09d6) : 0x09db;
      branchTarget = true;
      break;
    }
    case 0x09db: {
      CYCLES(0x09db, 6);
      /* $09DB RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x09dc: {
      CYCLES(0x09dc, 9);
      // WARNING: operand self modification.
      s_io_owed = 5; /* $09DC LDA */ s_a = update_nz(peek(peek16(0x09dd)));
      // WARNING: operand self modification.
      /* $09DF CMP */ update_nz_inv_c(s_a - peek_zpg(peek(0x09e0)));
      /* $09E1 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0a1c) : 0x09e3;
      branchTarget = true;
      break;
    }
    case 0x09e3: {
      CYCLES(0x09e3, 14);
      /* $09E3 LDA */ s_a = update_nz(peek_zpg(0x52));
      /* $09E5 STA */ poke_zpg(0x27, s_a);
      // WARNING: operand self modification.
      /* $09E7 SEC */ s_status |= STATUS_C;
      s_io_owed = 2; /* $09E8 SBC */ tmp = peek(0x0bfe), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $09EB BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0a0b) : 0x09ed;
      branchTarget = true;
      break;
    }
    case 0x09ed: {
      CYCLES(0x09ed, 2);
      // WARNING: operand self modification.
      /* $09ED BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x09ef + (int8_t)peek(0x09ee))) : 0x09ef;
      branchTarget = true;
      break;
    }
    case 0x09ef: {
      CYCLES(0x09ef, 7);
      /* $09EF INC */ tmp16 = 0x52, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $09F1 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x09f5) : 0x09f3;
      branchTarget = true;
      break;
    }
    case 0x09f3: {
      CYCLES(0x09f3, 5);
      // WARNING: operand self modification.
      /* $09F3 DEC */ tmp16 = peek(0x09f4), poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      s_pc = 0x09f5;
      break;
    }
    case 0x09f5: {
      CYCLES(0x09f5, 8);
      /* $09F5 SEC */ s_status |= STATUS_C;
      /* $09F6 JSR */ push16(0x09f8), s_pc = 0x0a0f;
      branchTarget = true;
      break;
    }
    case 0x09f9: {
      CYCLES(0x09f9, 8);
      /* $09F9 LDA */ s_a = update_nz(0x30);
      // WARNING: operand self modification.
      /* $09FB JSR */ push16(0x09fd), s_pc = peek16(0x09fc);
      branchTarget = true;
      break;
    }
    case 0x09fe: {
      CYCLES(0x09fe, 11);
      // WARNING: operand self modification.
      /* $09FE LDA */ s_a = update_nz(peek_zpg(peek(0x09ff)));
      /* $0A00 CLC */ s_status &= ~STATUS_C;
      // WARNING: operand self modification.
      /* $0A01 JSR */ push16(0x0a03), s_pc = peek16(0x0a02);
      branchTarget = true;
      break;
    }
    case 0x0a04: {
      CYCLES(0x0a04, 8);
      /* $0A04 LDA */ s_a = update_nz(0x40);
      /* $0A06 JSR */ push16(0x0a08), s_pc = 0x0a1d;
      branchTarget = true;
      break;
    }
    case 0x0a05: {
      CYCLES(0x0a05, 6);
      /* $0A05 RTI */ s_status = pop8() & ~STATUS_B, s_pc = pop16();
      branchTarget = true;
      break;
    }
    case 0x0a09: {
      CYCLES(0x0a09, 2);
      // WARNING: operand self modification.
      /* $0A09 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0a0b + (int8_t)peek(0x0a0a))) : 0x0a0b;
      branchTarget = true;
      break;
    }
    case 0x0a0b: {
      CYCLES(0x0a0b, 6);
      // WARNING: operand self modification.
      /* $0A0B JSR */ push16(0x0a0d), s_pc = peek16(0x0a0c);
      branchTarget = true;
      break;
    }
    case 0x0a0e: {
      CYCLES(0x0a0e, 2);
      // WARNING: operand self modification.
      /* $0A0E CLC */ s_status &= ~STATUS_C;
      s_pc = 0x0a0f;
      break;
    }
    case 0x0a0f: {
      CYCLES(0x0a0f, 3);
      /* $0A0F LDA */ s_a = update_nz(peek_zpg(0x52));
      s_pc = 0x0a11;
      break;
    }
    case 0x0a11: {
      CYCLES(0x0a11, 14);
      /* $0A11 AND */ s_a = update_nz(s_a & 0x03);
      /* $0A13 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      /* $0A14 ORA */ s_a = update_nz(s_a | 0x60);
      /* $0A16 TAX */ s_x = update_nz(s_a);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $0A17 LDA */ s_a = update_nz(peek(peek16(0x0a18) + s_x));
      // WARNING: operand self modification.
      /* $0A1A LDX */ s_x = update_nz(peek(0x0a1b));
      s_pc = 0x0a1c;
      break;
    }
    case 0x0a15: {
      CYCLES(0x0a15, 6);
      /* $0A15 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0a19: {
      CYCLES(0x0a19, 8);
      /* $0A19 CPY */ update_nz_inv_c(s_y - 0xa2);
      /* $0A1B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0a1c: {
      CYCLES(0x0a1c, 6);
      // WARNING: operand self modification.
      /* $0A1C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0a1d: {
      CYCLES(0x0a1d, 2);
      /* $0A1D LDX */ s_x = update_nz(0x13);
      s_pc = 0x0a1f;
      break;
    }
    case 0x0a1f: {
      CYCLES(0x0a1f, 4);
      /* $0A1F DEX */ s_x = update_nz(s_x - 1);
      // WARNING: operand self modification.
      /* $0A20 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0a22 + (int8_t)peek(0x0a21))) : 0x0a22;
      branchTarget = true;
      break;
    }
    case 0x0a22: {
      CYCLES(0x0a22, 6);
      /* $0A22 SEC */ s_status |= STATUS_C;
      // WARNING: operand self modification.
      /* $0A23 SBC */ tmp = peek(0x0a24), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      // WARNING: operand self modification.
      /* $0A25 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0a27 + (int8_t)peek(0x0a26))) : 0x0a27;
      branchTarget = true;
      break;
    }
    case 0x0a27: {
      CYCLES(0x0a27, 6);
      // WARNING: operand self modification.
      /* $0A27 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0ae2: {
      CYCLES(0x0ae2, 24);
      /* $0AE2 LDX */ s_x = update_nz(0x60);
      s_io_owed = 18; /* $0AE4 LDA */ s_a = update_nz(peek(0xc08e + s_x));
      s_io_owed = 14; /* $0AE7 LDA */ s_a = update_nz(peek(0xc089 + s_x));
      s_io_owed = 10; /* $0AEA LDY */ s_y = update_nz(peek(0x0b00));
      s_io_owed = 6; /* $0AED LDA */ s_a = update_nz(peek(0xc0e9 + s_y));
      /* $0AF0 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0b04: {
      CYCLES(0x0b04, 12);
      /* $0B04 LDY */ s_y = update_nz(0x04);
      s_io_owed = 6; /* $0B06 STY */ poke(0x0bfc, s_y);
      /* $0B09 JSR */ push16(0x0b0b), s_pc = 0x0ae2;
      branchTarget = true;
      break;
    }
    case 0x0b0c: {
      CYCLES(0x0b0c, 14);
      s_io_owed = 10; /* $0B0C LDA */ s_a = update_nz(peek(0x0b00));
      s_io_owed = 6; /* $0B0F CMP */ update_nz_inv_c(s_a - peek(0x0af1));
      s_io_owed = 2; /* $0B12 STA */ poke(0x0af1, s_a);
      /* $0B15 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b23) : 0x0b17;
      branchTarget = true;
      break;
    }
    case 0x0b17: {
      CYCLES(0x0b17, 24);
      s_io_owed = 20; /* $0B17 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $0B1A PHA */ push8(s_a);
      /* $0B1B PLA */ s_a = update_nz(pop8());
      /* $0B1C PHA */ push8(s_a);
      /* $0B1D PLA */ s_a = update_nz(pop8());
      s_io_owed = 2; /* $0B1E CMP */ update_nz_inv_c(s_a - peek(0xc08c + s_x));
      /* $0B21 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b41) : 0x0b23;
      branchTarget = true;
      break;
    }
    case 0x0b23: {
      CYCLES(0x0b23, 16);
      s_io_owed = 12; /* $0B23 LDX */ s_x = update_nz(peek(0x0b00));
      s_io_owed = 8; /* $0B26 LDA */ s_a = update_nz(peek(0x0b01));
      /* $0B29 SEC */ s_status |= STATUS_C;
      s_io_owed = 2; /* $0B2A SBC */ tmp = peek(0x0bf9 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $0B2D BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0b34) : 0x0b2f;
      branchTarget = true;
      break;
    }
    case 0x0b2f: {
      CYCLES(0x0b2f, 6);
      /* $0B2F EOR */ s_a = update_nz(s_a ^ 0xff);
      /* $0B31 CLC */ s_status &= ~STATUS_C;
      /* $0B32 ADC */ tmp = 0x01, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0x0b34;
      break;
    }
    case 0x0b34: {
      CYCLES(0x0b34, 17);
      /* $0B34 STA */ poke_zpg(0x26, s_a);
      /* $0B36 LDA */ s_a = update_nz(0x24);
      /* $0B38 SEC */ s_status |= STATUS_C;
      /* $0B39 SBC */ tmp = peek_zpg(0x26), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_io_owed = 3; /* $0B3B STA */ poke(0x0bff, s_a);
      /* $0B3E JMP */ s_pc = 0x0b46;
      branchTarget = true;
      break;
    }
    case 0x0b41: {
      CYCLES(0x0b41, 6);
      /* $0B41 LDA */ s_a = update_nz(0x00);
      s_io_owed = 0; /* $0B43 STA */ poke(0x0bff, s_a);
      s_pc = 0x0b46;
      break;
    }
    case 0x0b46: {
      CYCLES(0x0b46, 10);
      s_io_owed = 6; /* $0B46 LDA */ s_a = update_nz(peek(0x0b01));
      /* $0B49 JSR */ push16(0x0b4b), s_pc = 0x0be1;
      branchTarget = true;
      break;
    }
    case 0x0b4c: {
      CYCLES(0x0b4c, 6);
      s_io_owed = 2; /* $0B4C LDY */ s_y = update_nz(peek(0x0bff));
      /* $0B4F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0b61) : 0x0b51;
      branchTarget = true;
      break;
    }
    case 0x0b51: {
      CYCLES(0x0b51, 8);
      /* $0B51 LDA */ s_a = update_nz(0x64);
      /* $0B53 JSR */ push16(0x0b55), s_pc = 0x0a1d;
      branchTarget = true;
      break;
    }
    case 0x0b56: {
      CYCLES(0x0b56, 4);
      /* $0B56 DEY */ s_y = update_nz(s_y - 1);
      /* $0B57 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b51) : 0x0b59;
      branchTarget = true;
      break;
    }
    case 0x0b59: {
      CYCLES(0x0b59, 8);
      /* $0B59 LDA */ s_a = update_nz(0x0a);
      /* $0B5B JSR */ push16(0x0b5d), s_pc = 0x0a1d;
      branchTarget = true;
      break;
    }
    case 0x0b5e: {
      CYCLES(0x0b5e, 4);
      /* $0B5E DEY */ s_y = update_nz(s_y - 1);
      /* $0B5F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b59) : 0x0b61;
      branchTarget = true;
      break;
    }
    case 0x0b61: {
      CYCLES(0x0b61, 8);
      s_io_owed = 4; /* $0B61 LDA */ s_a = update_nz(peek(0x0b03));
      /* $0B64 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $0B66 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b6b) : 0x0b68;
      branchTarget = true;
      break;
    }
    case 0x0b68: {
      CYCLES(0x0b68, 6);
      /* $0B68 JSR */ push16(0x0b6a), s_pc = 0x08ed;
      branchTarget = true;
      break;
    }
    case 0x0b6b: {
      CYCLES(0x0b6b, 6);
      /* $0B6B LDY */ s_y = update_nz(0x7f);
      s_io_owed = 0; /* $0B6D STY */ poke(0x0bfd, s_y);
      s_pc = 0x0b70;
      break;
    }
    case 0x0b70: {
      CYCLES(0x0b70, 8);
      /* $0B70 LDX */ s_x = update_nz(0x60);
      /* $0B72 JSR */ push16(0x0b74), s_pc = 0x0986;
      branchTarget = true;
      break;
    }
    case 0x0b75: {
      CYCLES(0x0b75, 2);
      /* $0B75 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x0b9a) : 0x0b77;
      branchTarget = true;
      break;
    }
    case 0x0b77: {
      CYCLES(0x0b77, 0);
      /* $0B77 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0b77);
                      error_handler(s_pc);
      break;
    }
    case 0x0b79: {
      CYCLES(0x0b79, 8);
      s_io_owed = 2; /* $0B79 DEC */ tmp16 = 0x0bfd, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $0B7C BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0b70) : 0x0b7e;
      branchTarget = true;
      break;
    }
    case 0x0b7e: {
      CYCLES(0x0b7e, 0);
      /* $0B7E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0b7e);
                      error_handler(s_pc);
      break;
    }
    case 0x0b9a: {
      CYCLES(0x0b9a, 8);
      /* $0B9A LDY */ s_y = update_nz(peek_zpg(0x2e));
      /* $0B9C CPY */ update_nz_inv_c(s_y - peek_zpg(0x52));
      /* $0B9E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0bb4) : 0x0ba0;
      branchTarget = true;
      break;
    }
    case 0x0ba0: {
      CYCLES(0x0ba0, 0);
      /* $0BA0 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0ba0);
                      error_handler(s_pc);
      break;
    }
    case 0x0bb4: {
      CYCLES(0x0bb4, 13);
      s_io_owed = 9; /* $0BB4 LDY */ s_y = update_nz(peek(0x0b02));
      s_io_owed = 5; /* $0BB7 LDA */ s_a = update_nz(peek(0x0ad2 + s_y));
      /* $0BBA CMP */ update_nz_inv_c(s_a - peek_zpg(0x2d));
      /* $0BBC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0b79) : 0x0bbe;
      branchTarget = true;
      break;
    }
    case 0x0bbe: {
      CYCLES(0x0bbe, 8);
      s_io_owed = 4; /* $0BBE LDA */ s_a = update_nz(peek(0x0b03));
      /* $0BC1 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $0BC3 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0bd8) : 0x0bc5;
      branchTarget = true;
      break;
    }
    case 0x0bc5: {
      CYCLES(0x0bc5, 8);
      /* $0BC5 LDX */ s_x = update_nz(0x60);
      /* $0BC7 JSR */ push16(0x0bc9), s_pc = 0x092a;
      branchTarget = true;
      break;
    }
    case 0x0bca: {
      CYCLES(0x0bca, 4);
      /* $0BCA LDA */ s_a = update_nz(0x03);
      /* $0BCC BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x0b79) : 0x0bce;
      branchTarget = true;
      break;
    }
    case 0x0bce: {
      CYCLES(0x0bce, 6);
      /* $0BCE JSR */ push16(0x0bd0), s_pc = 0x0912;
      branchTarget = true;
      break;
    }
    case 0x0bd1: {
      CYCLES(0x0bd1, 15);
      /* $0BD1 CLC */ s_status &= ~STATUS_C;
      /* $0BD2 BIT */ tmp = peek_zpg(0x38), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      s_io_owed = 6; /* $0BD4 BIT */ tmp = peek(0xc0e8), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $0BD7 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0bd8: {
      CYCLES(0x0bd8, 6);
      /* $0BD8 JSR */ push16(0x0bda), s_pc = 0x0856;
      branchTarget = true;
      break;
    }
    case 0x0bdb: {
      CYCLES(0x0bdb, 2);
      /* $0BDB BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x0bd1) : 0x0bdd;
      branchTarget = true;
      break;
    }
    case 0x0bdd: {
      CYCLES(0x0bdd, 0);
      /* $0BDD ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0bdd);
                      error_handler(s_pc);
      break;
    }
    case 0x0be1: {
      CYCLES(0x0be1, 37);
      /* $0BE1 PHA */ push8(s_a);
      /* $0BE2 ASL */ s_a = update_nzc(s_a << 1);
      s_io_owed = 28; /* $0BE3 STA */ poke(0x0bfe, s_a);
      s_io_owed = 24; /* $0BE6 LDX */ s_x = update_nz(peek(0x0b00));
      s_io_owed = 20; /* $0BE9 LDA */ s_a = update_nz(peek(0x0bf9 + s_x));
      /* $0BEC ASL */ s_a = update_nzc(s_a << 1);
      /* $0BED STA */ poke_zpg(0x52, s_a);
      /* $0BEF PLA */ s_a = update_nz(pop8());
      s_io_owed = 6; /* $0BF0 STA */ poke(0x0bf9 + s_x, s_a);
      /* $0BF3 JSR */ push16(0x0bf5), s_pc = 0x09dc;
      branchTarget = true;
      break;
    }
    case 0x0bf6: {
      CYCLES(0x0bf6, 11);
      /* $0BF6 LSR */ tmp16 = 0x52, tmp = peek_zpg(tmp16), set_c_to_bit0(tmp), poke_zpg(tmp16, update_nz(tmp >> 1));
      /* $0BF8 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    default:
      if ((uint16_t)(s_pc - 0x0912) <= 0x02e6) {
        fprintf(stderr, "Unknown code address in region $0912 version 1: $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      return true; /* left the region */
    }
  }
  return true;
}

static bool region_0912(void) {
  switch (select_variant(s_region_0912_sites, 2, s_region_0912_values, s_region_0912_versions, 2)) {
  case 0:
    return region_0912_v0();
  case 1:
    return region_0912_v1();
  default:
    fprintf(stderr, "Unknown replacement region contents at $%04X\n", s_pc);
    error_handler(s_pc);
    return false;
  }
}

static uint64_t s_upper_dispatches, s_upper_rechecks;
static uint64_t s_upper_recheck_exits, s_upper_cycles;
void lc_counters(uint64_t out[6]) {
  out[0] = s_upper_dispatches;
  out[1] = s_upper_rechecks;
  out[2] = s_upper_recheck_exits;
  out[3] = s_upper_cycles;
  io_lc_counters(out + 4);
}

static bool store_rom(void) {
  bool branchTarget = true;
  (void)branchTarget;
  /* upper_dispatch() selected this store for s_pc. */
  while (s_remaining_cycles > 0) {
    uint16_t tmp16;
    uint8_t tmp;
    (void)tmp16;
    (void)tmp;
    switch (s_pc) {
    case 0xfa62: {
      CYCLES(0xfa62, 8);
      /* $FA62 CLD */ s_status &= ~STATUS_D;
      /* $FA63 JSR */ push16(0xfa65), s_pc = 0xfe84;
      branchTarget = true;
      break;
    }
    case 0xfa66: {
      CYCLES(0xfa66, 6);
      /* $FA66 JSR */ push16(0xfa68), s_pc = 0xfb2f;
      branchTarget = true;
      break;
    }
    case 0xfa69: {
      CYCLES(0xfa69, 6);
      /* $FA69 JSR */ push16(0xfa6b), s_pc = 0xfe93;
      branchTarget = true;
      break;
    }
    case 0xfa6c: {
      CYCLES(0xfa6c, 6);
      /* $FA6C JSR */ push16(0xfa6e), s_pc = 0xfe89;
      branchTarget = true;
      break;
    }
    case 0xfa6f: {
      CYCLES(0xfa6f, 32);
      s_io_owed = 28; /* $FA6F LDA */ s_a = update_nz(peek(0xc058));
      s_io_owed = 24; /* $FA72 LDA */ s_a = update_nz(peek(0xc05a));
      s_io_owed = 20; /* $FA75 LDA */ s_a = update_nz(peek(0xc05d));
      s_io_owed = 16; /* $FA78 LDA */ s_a = update_nz(peek(0xc05f));
      s_io_owed = 12; /* $FA7B LDA */ s_a = update_nz(peek(0xcfff));
      s_io_owed = 8; /* $FA7E BIT */ tmp = peek(0xc010), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $FA81 CLD */ s_status &= ~STATUS_D;
      /* $FA82 JSR */ push16(0xfa84), s_pc = 0xff3a;
      branchTarget = true;
      break;
    }
    case 0xfa85: {
      CYCLES(0xfa85, 12);
      s_io_owed = 8; /* $FA85 LDA */ s_a = update_nz(peek(0x03f3));
      /* $FA88 EOR */ s_a = update_nz(s_a ^ 0xa5);
      s_io_owed = 2; /* $FA8A CMP */ update_nz_inv_c(s_a - peek(0x03f4));
      /* $FA8D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfaa6) : 0xfa8f;
      branchTarget = true;
      break;
    }
    case 0xfaa6: {
      CYCLES(0xfaa6, 6);
      /* $FAA6 JSR */ push16(0xfaa8), s_pc = 0xfb60;
      branchTarget = true;
      break;
    }
    case 0xfaa9: {
      CYCLES(0xfaa9, 2);
      /* $FAA9 LDX */ s_x = update_nz(0x05);
      s_pc = 0xfaab;
      break;
    }
    case 0xfaab: {
      CYCLES(0xfaab, 13);
      s_io_owed = 9; /* $FAAB LDA */ s_a = update_nz(peek(0xfafc + s_x));
      s_io_owed = 4; /* $FAAE STA */ poke(0x03ef + s_x, s_a);
      /* $FAB1 DEX */ s_x = update_nz(s_x - 1);
      /* $FAB2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfaab) : 0xfab4;
      branchTarget = true;
      break;
    }
    case 0xfab4: {
      CYCLES(0xfab4, 8);
      /* $FAB4 LDA */ s_a = update_nz(0xc8);
      // WARNING: performs self modification.
      /* $FAB6 STX */ poke_zpg(0x00, s_x);
      // WARNING: performs self modification.
      /* $FAB8 STA */ poke_zpg(0x01, s_a);
      s_pc = 0xfaba;
      break;
    }
    case 0xfaba: {
      CYCLES(0xfaba, 14);
      /* $FABA LDY */ s_y = update_nz(0x07);
      // WARNING: performs self modification.
      /* $FABC DEC */ tmp16 = 0x01, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $FABE LDA */ s_a = update_nz(peek_zpg(0x01));
      /* $FAC0 CMP */ update_nz_inv_c(s_a - 0xc0);
      /* $FAC2 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xfa9b) : 0xfac4;
      branchTarget = true;
      break;
    }
    case 0xfac4: {
      CYCLES(0xfac4, 4);
      s_io_owed = 0; /* $FAC4 STA */ poke(0x07f8, s_a);
      s_pc = 0xfac7;
      break;
    }
    case 0xfac7: {
      CYCLES(0xfac7, 11);
      s_io_owed = 6; /* $FAC7 LDA */ s_a = update_nz(peek(peek16_zpg(0x00) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xfac9) != 0) {
        s_upper_recheck_exits++;
        s_cycles -= 6;
        s_remaining_cycles += 6;
        s_pc = 0xfac9;
        return true;
      }
      s_io_owed = 2; /* $FAC9 CMP */ update_nz_inv_c(s_a - peek(0xfb01 + s_y));
      /* $FACC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfaba) : 0xface;
      branchTarget = true;
      break;
    }
    case 0xface: {
      CYCLES(0xface, 6);
      /* $FACE DEY */ s_y = update_nz(s_y - 1);
      /* $FACF DEY */ s_y = update_nz(s_y - 1);
      /* $FAD0 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xfac7) : 0xfad2;
      branchTarget = true;
      break;
    }
    case 0xfad2: {
      CYCLES(0xfad2, 5);
      /* $FAD2 JMP */ s_pc = peek16(0x0000);
      branchTarget = true;
      break;
    }
    case 0xfb2f: {
      CYCLES(0xfb2f, 21);
      /* $FB2F LDA */ s_a = update_nz(0x00);
      /* $FB31 STA */ poke_zpg(0x48, s_a);
      s_io_owed = 12; /* $FB33 LDA */ s_a = update_nz(peek(0xc056));
      s_io_owed = 8; /* $FB36 LDA */ s_a = update_nz(peek(0xc054));
      s_io_owed = 4; /* $FB39 LDA */ s_a = update_nz(peek(0xc051));
      /* $FB3C LDA */ s_a = update_nz(0x00);
      /* $FB3E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xfb4b) : 0xfb40;
      branchTarget = true;
      break;
    }
    case 0xfb4b: {
      CYCLES(0xfb4b, 26);
      /* $FB4B STA */ poke_zpg(0x22, s_a);
      /* $FB4D LDA */ s_a = update_nz(0x00);
      /* $FB4F STA */ poke_zpg(0x20, s_a);
      /* $FB51 LDA */ s_a = update_nz(0x28);
      /* $FB53 STA */ poke_zpg(0x21, s_a);
      /* $FB55 LDA */ s_a = update_nz(0x18);
      /* $FB57 STA */ poke_zpg(0x23, s_a);
      /* $FB59 LDA */ s_a = update_nz(0x17);
      /* $FB5B STA */ poke_zpg(0x25, s_a);
      /* $FB5D JMP */ s_pc = 0xfc22;
      branchTarget = true;
      break;
    }
    case 0xfb60: {
      CYCLES(0xfb60, 6);
      /* $FB60 JSR */ push16(0xfb62), s_pc = 0xfc58;
      branchTarget = true;
      break;
    }
    case 0xfb63: {
      CYCLES(0xfb63, 2);
      /* $FB63 LDY */ s_y = update_nz(0x08);
      s_pc = 0xfb65;
      break;
    }
    case 0xfb65: {
      CYCLES(0xfb65, 13);
      s_io_owed = 9; /* $FB65 LDA */ s_a = update_nz(peek(0xfb08 + s_y));
      s_io_owed = 4; /* $FB68 STA */ poke(0x040e + s_y, s_a);
      /* $FB6B DEY */ s_y = update_nz(s_y - 1);
      /* $FB6C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfb65) : 0xfb6e;
      branchTarget = true;
      break;
    }
    case 0xfb6e: {
      CYCLES(0xfb6e, 6);
      /* $FB6E RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xfb78: {
      CYCLES(0xfb78, 4);
      /* $FB78 CMP */ update_nz_inv_c(s_a - 0x8d);
      /* $FB7A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfb94) : 0xfb7c;
      branchTarget = true;
      break;
    }
    case 0xfb94: {
      CYCLES(0xfb94, 3);
      /* $FB94 JMP */ s_pc = 0xfbfd;
      branchTarget = true;
      break;
    }
    case 0xfbc1: {
      CYCLES(0xfbc1, 20);
      /* $FBC1 PHA */ push8(s_a);
      /* $FBC2 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $FBC3 AND */ s_a = update_nz(s_a & 0x03);
      /* $FBC5 ORA */ s_a = update_nz(s_a | 0x04);
      /* $FBC7 STA */ poke_zpg(0x29, s_a);
      /* $FBC9 PLA */ s_a = update_nz(pop8());
      /* $FBCA AND */ s_a = update_nz(s_a & 0x18);
      /* $FBCC BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xfbd0) : 0xfbce;
      branchTarget = true;
      break;
    }
    case 0xfbce: {
      CYCLES(0xfbce, 2);
      /* $FBCE ADC */ tmp = 0x7f, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0xfbd0;
      break;
    }
    case 0xfbd0: {
      CYCLES(0xfbd0, 19);
      /* $FBD0 STA */ poke_zpg(0x28, s_a);
      /* $FBD2 ASL */ s_a = update_nzc(s_a << 1);
      /* $FBD3 ASL */ s_a = update_nzc(s_a << 1);
      /* $FBD4 ORA */ s_a = update_nz(s_a | peek_zpg(0x28));
      /* $FBD6 STA */ poke_zpg(0x28, s_a);
      /* $FBD8 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xfbd9: {
      CYCLES(0xfbd9, 4);
      /* $FBD9 CMP */ update_nz_inv_c(s_a - 0x87);
      /* $FBDB BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfbef) : 0xfbdd;
      branchTarget = true;
      break;
    }
    case 0xfbdd: {
      CYCLES(0xfbdd, 8);
      /* $FBDD LDA */ s_a = update_nz(0x40);
      /* $FBDF JSR */ push16(0xfbe1), s_pc = 0xfca8;
      branchTarget = true;
      break;
    }
    case 0xfbe2: {
      CYCLES(0xfbe2, 2);
      /* $FBE2 LDY */ s_y = update_nz(0xc0);
      s_pc = 0xfbe4;
      break;
    }
    case 0xfbe4: {
      CYCLES(0xfbe4, 8);
      /* $FBE4 LDA */ s_a = update_nz(0x0c);
      /* $FBE6 JSR */ push16(0xfbe8), s_pc = 0xfca8;
      branchTarget = true;
      break;
    }
    case 0xfbe9: {
      CYCLES(0xfbe9, 8);
      s_io_owed = 4; /* $FBE9 LDA */ s_a = update_nz(peek(0xc030));
      /* $FBEC DEY */ s_y = update_nz(s_y - 1);
      /* $FBED BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfbe4) : 0xfbef;
      branchTarget = true;
      break;
    }
    case 0xfbef: {
      CYCLES(0xfbef, 6);
      /* $FBEF RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xfbfd: {
      CYCLES(0xfbfd, 4);
      /* $FBFD CMP */ update_nz_inv_c(s_a - 0xa0);
      /* $FBFF BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xfbf0) : 0xfc01;
      branchTarget = true;
      break;
    }
    case 0xfc01: {
      CYCLES(0xfc01, 4);
      /* $FC01 TAY */ s_y = update_nz(s_a);
      /* $FC02 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xfbf0) : 0xfc04;
      branchTarget = true;
      break;
    }
    case 0xfc04: {
      CYCLES(0xfc04, 4);
      /* $FC04 CMP */ update_nz_inv_c(s_a - 0x8d);
      /* $FC06 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xfc62) : 0xfc08;
      branchTarget = true;
      break;
    }
    case 0xfc08: {
      CYCLES(0xfc08, 4);
      /* $FC08 CMP */ update_nz_inv_c(s_a - 0x8a);
      /* $FC0A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xfc66) : 0xfc0c;
      branchTarget = true;
      break;
    }
    case 0xfc0c: {
      CYCLES(0xfc0c, 4);
      /* $FC0C CMP */ update_nz_inv_c(s_a - 0x88);
      /* $FC0E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfbd9) : 0xfc10;
      branchTarget = true;
      break;
    }
    case 0xfc22: {
      CYCLES(0xfc22, 3);
      /* $FC22 LDA */ s_a = update_nz(peek_zpg(0x25));
      s_pc = 0xfc24;
      break;
    }
    case 0xfc24: {
      CYCLES(0xfc24, 6);
      /* $FC24 JSR */ push16(0xfc26), s_pc = 0xfbc1;
      branchTarget = true;
      break;
    }
    case 0xfc27: {
      CYCLES(0xfc27, 12);
      /* $FC27 ADC */ tmp = peek_zpg(0x20), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $FC29 STA */ poke_zpg(0x28, s_a);
      /* $FC2B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xfc46: {
      CYCLES(0xfc46, 9);
      /* $FC46 PHA */ push8(s_a);
      /* $FC47 JSR */ push16(0xfc49), s_pc = 0xfc24;
      branchTarget = true;
      break;
    }
    case 0xfc4a: {
      CYCLES(0xfc4a, 6);
      /* $FC4A JSR */ push16(0xfc4c), s_pc = 0xfc9e;
      branchTarget = true;
      break;
    }
    case 0xfc4d: {
      CYCLES(0xfc4d, 13);
      /* $FC4D LDY */ s_y = update_nz(0x00);
      /* $FC4F PLA */ s_a = update_nz(pop8());
      /* $FC50 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $FC52 CMP */ update_nz_inv_c(s_a - peek_zpg(0x23));
      /* $FC54 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xfc46) : 0xfc56;
      branchTarget = true;
      break;
    }
    case 0xfc56: {
      CYCLES(0xfc56, 2);
      /* $FC56 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xfc22) : 0xfc58;
      branchTarget = true;
      break;
    }
    case 0xfc58: {
      CYCLES(0xfc58, 13);
      /* $FC58 LDA */ s_a = update_nz(peek_zpg(0x22));
      /* $FC5A STA */ poke_zpg(0x25, s_a);
      /* $FC5C LDY */ s_y = update_nz(0x00);
      /* $FC5E STY */ poke_zpg(0x24, s_y);
      /* $FC60 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xfc46) : 0xfc62;
      branchTarget = true;
      break;
    }
    case 0xfc9e: {
      CYCLES(0xfc9e, 2);
      /* $FC9E LDA */ s_a = update_nz(0xa0);
      s_pc = 0xfca0;
      break;
    }
    case 0xfca0: {
      CYCLES(0xfca0, 13);
      s_io_owed = 7; /* $FCA0 STA */ poke(peek16_zpg(0x28) + s_y, s_a);
      s_upper_rechecks++;
      if (upper_read_store(0xfca2) != 0) {
        s_upper_recheck_exits++;
        s_cycles -= 7;
        s_remaining_cycles += 7;
        s_pc = 0xfca2;
        return true;
      }
      /* $FCA2 INY */ s_y = update_nz(s_y + 1);
      /* $FCA3 CPY */ update_nz_inv_c(s_y - peek_zpg(0x21));
      /* $FCA5 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xfca0) : 0xfca7;
      branchTarget = true;
      break;
    }
    case 0xfca7: {
      CYCLES(0xfca7, 6);
      /* $FCA7 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xfca8: {
      CYCLES(0xfca8, 2);
      /* $FCA8 SEC */ s_status |= STATUS_C;
      s_pc = 0xfca9;
      break;
    }
    case 0xfca9: {
      CYCLES(0xfca9, 3);
      /* $FCA9 PHA */ push8(s_a);
      s_pc = 0xfcaa;
      break;
    }
    case 0xfcaa: {
      CYCLES(0xfcaa, 4);
      /* $FCAA SBC */ tmp = 0x01, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $FCAC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfcaa) : 0xfcae;
      branchTarget = true;
      break;
    }
    case 0xfcae: {
      CYCLES(0xfcae, 8);
      /* $FCAE PLA */ s_a = update_nz(pop8());
      /* $FCAF SBC */ tmp = 0x01, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $FCB1 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfca9) : 0xfcb3;
      branchTarget = true;
      break;
    }
    case 0xfcb3: {
      CYCLES(0xfcb3, 6);
      /* $FCB3 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xfded: {
      CYCLES(0xfded, 5);
      /* $FDED JMP */ s_pc = peek16(0x0036);
      branchTarget = true;
      break;
    }
    case 0xfdf0: {
      CYCLES(0xfdf0, 4);
      /* $FDF0 CMP */ update_nz_inv_c(s_a - 0xa0);
      /* $FDF2 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xfdf6) : 0xfdf4;
      branchTarget = true;
      break;
    }
    case 0xfdf6: {
      CYCLES(0xfdf6, 12);
      /* $FDF6 STY */ poke_zpg(0x35, s_y);
      /* $FDF8 PHA */ push8(s_a);
      /* $FDF9 JSR */ push16(0xfdfb), s_pc = 0xfb78;
      branchTarget = true;
      break;
    }
    case 0xfdfc: {
      CYCLES(0xfdfc, 13);
      /* $FDFC PLA */ s_a = update_nz(pop8());
      /* $FDFD LDY */ s_y = update_nz(peek_zpg(0x35));
      /* $FDFF RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xfe84: {
      CYCLES(0xfe84, 11);
      /* $FE84 LDY */ s_y = update_nz(0xff);
      /* $FE86 STY */ poke_zpg(0x32, s_y);
      /* $FE88 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xfe89: {
      CYCLES(0xfe89, 11);
      /* $FE89 LDA */ s_a = update_nz(0x00);
      /* $FE8B STA */ poke_zpg(0x3e, s_a);
      /* $FE8D LDX */ s_x = update_nz(0x38);
      /* $FE8F LDY */ s_y = update_nz(0x1b);
      /* $FE91 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xfe9b) : 0xfe93;
      branchTarget = true;
      break;
    }
    case 0xfe93: {
      CYCLES(0xfe93, 9);
      /* $FE93 LDA */ s_a = update_nz(0x00);
      /* $FE95 STA */ poke_zpg(0x3e, s_a);
      /* $FE97 LDX */ s_x = update_nz(0x36);
      /* $FE99 LDY */ s_y = update_nz(0xf0);
      s_pc = 0xfe9b;
      break;
    }
    case 0xfe9b: {
      CYCLES(0xfe9b, 7);
      /* $FE9B LDA */ s_a = update_nz(peek_zpg(0x3e));
      /* $FE9D AND */ s_a = update_nz(s_a & 0x0f);
      /* $FE9F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xfea7) : 0xfea1;
      branchTarget = true;
      break;
    }
    case 0xfea7: {
      CYCLES(0xfea7, 16);
      /* $FEA7 LDA */ s_a = update_nz(0xfd);
      // WARNING: performs self modification.
      /* $FEA9 STY */ poke_zpg((uint8_t)(0x00 + s_x), s_y);
      // WARNING: performs self modification.
      /* $FEAB STA */ poke_zpg((uint8_t)(0x01 + s_x), s_a);
      /* $FEAD RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xff3a: {
      CYCLES(0xff3a, 5);
      /* $FF3A LDA */ s_a = update_nz(0x87);
      /* $FF3C JMP */ s_pc = 0xfded;
      branchTarget = true;
      break;
    }
    case 0xff58: {
      CYCLES(0xff58, 6);
      /* $FF58 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    default:
      fprintf(stderr, "Unrecorded code in language-card store rom at $%04X\n", s_pc);
      error_handler(s_pc);
      return false;
    }
    s_upper_rechecks++;
    if (upper_read_store(s_pc) != 0) {
      s_upper_recheck_exits++;
      return true; /* the next pc is in another store or main RAM */
    }
  }
  return true;
}

static bool store_bank1(void) {
  bool branchTarget = true;
  (void)branchTarget;
  /* upper_dispatch() selected this store for s_pc. */
  while (s_remaining_cycles > 0) {
    uint16_t tmp16;
    uint8_t tmp;
    (void)tmp16;
    (void)tmp;
    switch (s_pc) {
    case 0xd100: {
      CYCLES(0xd100, 7);
      s_io_owed = 2; /* $D100 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xd102) != 1) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xd102;
        return true;
      }
      /* $D102 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd107) : 0xd104;
      branchTarget = true;
      break;
    }
    case 0xd104: {
      CYCLES(0xd104, 3);
      /* $D104 JMP */ s_pc = 0xd24a;
      branchTarget = true;
      break;
    }
    case 0xd107: {
      CYCLES(0xd107, 15);
      /* $D107 LDA */ s_a = update_nz(0x01);
      /* $D109 STA */ poke_zpg(0x80, s_a);
      /* $D10B STA */ poke_zpg(0x88, s_a);
      /* $D10D BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd10d);
                      push16(0xd10f);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd129: {
      CYCLES(0xd129, 18);
      /* $D129 LDX */ s_x = update_nz(peek_zpg(0x05));
      s_io_owed = 11; /* $D12B LDA */ s_a = update_nz(peek(0xd004 + s_x));
      s_io_owed = 7; /* $D12E STA */ poke(0xd134, s_a);
      /* $D131 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd131);
                      push16(0xd133);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd136: {
      CYCLES(0xd136, 6);
      s_io_owed = 2; /* $D136 LDA */ s_a = update_nz(peek(0xf460));
      /* $D139 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd178) : 0xd13b;
      branchTarget = true;
      break;
    }
    case 0xd178: {
      CYCLES(0xd178, 41);
      /* $D178 LDY */ s_y = update_nz(peek_zpg(0x05));
      s_io_owed = 34; /* $D17A LDX */ s_x = update_nz(peek(0xd004 + s_y));
      /* $D17D LDA */ s_a = update_nz(0x22);
      s_io_owed = 28; /* $D17F STA */ poke(0xd1c4, s_a);
      /* $D182 LDA */ s_a = update_nz(0x07);
      s_io_owed = 22; /* $D184 STA */ poke(0xd202, s_a);
      /* $D187 LDA */ s_a = update_nz(0x03);
      /* $D189 STA */ poke_zpg(0x82, s_a);
      /* $D18B LDA */ s_a = update_nz(0x14);
      s_io_owed = 11; /* $D18D STA */ poke(0xd1c2, s_a);
      /* $D190 LDA */ s_a = update_nz(0x1a);
      s_io_owed = 5; /* $D192 STA */ poke(0xd1c8, s_a);
      /* $D195 LDA */ s_a = update_nz(0x07);
      /* $D197 STA */ poke_zpg(0x84, s_a);
      s_pc = 0xd199;
      break;
    }
    case 0xd199: {
      CYCLES(0xd199, 11);
      s_io_owed = 7; /* $D199 STX */ poke(0xd19f, s_x);
      /* $D19C BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd19c);
                      push16(0xd19e);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd1a1: {
      CYCLES(0xd1a1, 9);
      s_io_owed = 5; /* $D1A1 LDA */ s_a = update_nz(peek(0xf460));
      /* $D1A4 STA */ poke_zpg(0x86, s_a);
      /* $D1A6 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd1b3) : 0xd1a8;
      branchTarget = true;
      break;
    }
    case 0xd1a8: {
      CYCLES(0xd1a8, 5);
      /* $D1A8 LDA */ s_a = update_nz(peek_zpg(0x80));
      /* $D1AA BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd1e6) : 0xd1ac;
      branchTarget = true;
      break;
    }
    case 0xd1ac: {
      CYCLES(0xd1ac, 6);
      /* $D1AC JSR */ push16(0xd1ae), s_pc = 0xd232;
      branchTarget = true;
      break;
    }
    case 0xd1af: {
      CYCLES(0xd1af, 5);
      /* $D1AF LDA */ s_a = update_nz(0x00);
      /* $D1B1 STA */ poke_zpg(0x80, s_a);
      s_pc = 0xd1b3;
      break;
    }
    case 0xd1b3: {
      CYCLES(0xd1b3, 24);
      s_io_owed = 20; /* $D1B3 LDY */ s_y = update_nz(peek(0xf46a));
      s_io_owed = 16; /* $D1B6 LDA */ s_a = update_nz(peek(0x923e + s_y));
      s_io_owed = 12; /* $D1B9 STA */ poke(0xd1c6, s_a);
      /* $D1BC LDA */ s_a = update_nz(0x05);
      /* $D1BE STA */ poke_zpg(0x5d, s_a);
      /* $D1C0 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd1c0);
                      push16(0xd1c2);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd1cf: {
      CYCLES(0xd1cf, 33);
      /* $D1CF CLC */ s_status &= ~STATUS_C;
      s_io_owed = 27; /* $D1D0 LDA */ s_a = update_nz(peek(0xd1c2));
      /* $D1D3 ADC */ tmp = 0x20, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 21; /* $D1D5 STA */ poke(0xd1c2, s_a);
      /* $D1D8 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 15; /* $D1D9 LDA */ s_a = update_nz(peek(0xd1c8));
      /* $D1DC ADC */ tmp = 0x20, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 9; /* $D1DE STA */ poke(0xd1c8, s_a);
      /* $D1E1 INX */ s_x = update_nz(s_x + 1);
      /* $D1E2 DEC */ tmp16 = 0x84, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $D1E4 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xd199) : 0xd1e6;
      branchTarget = true;
      break;
    }
    case 0xd1e6: {
      CYCLES(0xd1e6, 7);
      /* $D1E6 LDA */ s_a = update_nz(peek_zpg(0x84));
      /* $D1E8 CMP */ update_nz_inv_c(s_a - 0x07);
      /* $D1EA BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd223) : 0xd1ec;
      branchTarget = true;
      break;
    }
    case 0xd1ec: {
      CYCLES(0xd1ec, 38);
      /* $D1EC DEX */ s_x = update_nz(s_x - 1);
      /* $D1ED TXA */ s_a = update_nz(s_x);
      /* $D1EE INX */ s_x = update_nz(s_x + 1);
      /* $D1EF AND */ s_a = update_nz(s_a & 0x07);
      /* $D1F1 ASL */ s_a = update_nzc(s_a << 1);
      /* $D1F2 ASL */ s_a = update_nzc(s_a << 1);
      /* $D1F3 ASL */ s_a = update_nzc(s_a << 1);
      /* $D1F4 ASL */ s_a = update_nzc(s_a << 1);
      s_io_owed = 18; /* $D1F5 STA */ poke(0xd209, s_a);
      /* $D1F8 LDY */ s_y = update_nz(peek_zpg(0x82));
      s_io_owed = 11; /* $D1FA LDA */ s_a = update_nz(peek(0xd00c + s_y));
      s_io_owed = 7; /* $D1FD STA */ poke(0xd204, s_a);
      /* $D200 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd200);
                      push16(0xd202);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd20c: {
      CYCLES(0xd20c, 23);
      s_io_owed = 17; /* $D20C INC */ tmp16 = 0xd202, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $D20F CLC */ s_status &= ~STATUS_C;
      s_io_owed = 11; /* $D210 LDA */ s_a = update_nz(peek(0xd1c4));
      /* $D213 ADC */ tmp = 0x24, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 5; /* $D215 STA */ poke(0xd1c4, s_a);
      /* $D218 LDA */ s_a = update_nz(peek_zpg(0x86));
      /* $D21A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd223) : 0xd21c;
      branchTarget = true;
      break;
    }
    case 0xd223: {
      CYCLES(0xd223, 7);
      /* $D223 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd223);
                      push16(0xd225);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd22f: {
      CYCLES(0xd22f, 3);
      /* $D22F JMP */ s_pc = 0xd32a;
      branchTarget = true;
      break;
    }
    case 0xd232: {
      CYCLES(0xd232, 2);
      /* $D232 LDY */ s_y = update_nz(0x03);
      s_pc = 0xd234;
      break;
    }
    case 0xd234: {
      CYCLES(0xd234, 13);
      s_io_owed = 9; /* $D234 LDA */ s_a = update_nz(peek(0xd23e + s_y));
      s_io_owed = 4; /* $D237 STA */ poke(0xf460 + s_y, s_a);
      /* $D23A DEY */ s_y = update_nz(s_y - 1);
      /* $D23B BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xd234) : 0xd23d;
      branchTarget = true;
      break;
    }
    case 0xd23d: {
      CYCLES(0xd23d, 6);
      /* $D23D RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xd24a: {
      CYCLES(0xd24a, 44);
      /* $D24A LDX */ s_x = update_nz(peek_zpg(0x05));
      /* $D24C LDY */ s_y = update_nz(peek_zpg(0x66));
      /* $D24E LDA */ s_a = update_nz(peek_zpg(0x67));
      /* $D250 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $D251 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $D252 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $D253 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      s_io_owed = 23; /* $D254 ORA */ s_a = update_nz(s_a | peek(0xd004 + s_x));
      s_io_owed = 19; /* $D257 ORA */ s_a = update_nz(s_a | peek(0xd001 + s_y));
      s_io_owed = 15; /* $D25A STA */ poke(0xd265, s_a);
      s_io_owed = 11; /* $D25D LDA */ s_a = update_nz(peek(0x9208));
      s_io_owed = 7; /* $D260 STA */ poke(0xd267, s_a);
      /* $D263 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd263);
                      push16(0xd265);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd29c: {
      CYCLES(0xd29c, 6);
      s_io_owed = 2; /* $D29C LDA */ s_a = update_nz(peek(0xf460));
      /* $D29F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd2fb) : 0xd2a1;
      branchTarget = true;
      break;
    }
    case 0xd2a1: {
      CYCLES(0xd2a1, 68);
      /* $D2A1 LDX */ s_x = update_nz(peek_zpg(0x05));
      s_io_owed = 58; /* $D2A3 DEC */ tmp16 = 0x920c + s_x, poke(tmp16, update_nz(peek(tmp16) - 1));
      s_io_owed = 54; /* $D2A6 STX */ poke(0xf46d, s_x);
      /* $D2A9 LDA */ s_a = update_nz(peek_zpg(0x05));
      /* $D2AB CLC */ s_status &= ~STATUS_C;
      /* $D2AC ADC */ tmp = 0x31, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 43; /* $D2AE STA */ poke(0xd246, s_a);
      /* $D2B1 LDA */ s_a = update_nz(peek_zpg(0x06));
      /* $D2B3 AND */ s_a = update_nz(s_a & 0x1f);
      /* $D2B5 TAX */ s_x = update_nz(s_a);
      s_io_owed = 32; /* $D2B6 LDA */ s_a = update_nz(peek(0xd0e0 + s_x));
      /* $D2B9 AND */ s_a = update_nz(s_a & 0x0f);
      /* $D2BB CLC */ s_status &= ~STATUS_C;
      /* $D2BC ADC */ tmp = 0x30, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 22; /* $D2BE STA */ poke(0xd248, s_a);
      s_io_owed = 18; /* $D2C1 LDA */ s_a = update_nz(peek(0xd0e0 + s_x));
      /* $D2C4 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $D2C5 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $D2C6 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $D2C7 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $D2C8 CLC */ s_status &= ~STATUS_C;
      /* $D2C9 ADC */ tmp = 0x30, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 2; /* $D2CB STA */ poke(0xd247, s_a);
      /* $D2CE LDX */ s_x = update_nz(0x05);
      s_pc = 0xd2d0;
      break;
    }
    case 0xd2d0: {
      CYCLES(0xd2d0, 13);
      s_io_owed = 9; /* $D2D0 LDA */ s_a = update_nz(peek(0xd243 + s_x));
      s_io_owed = 4; /* $D2D3 STA */ poke(0xf460 + s_x, s_a);
      /* $D2D6 DEX */ s_x = update_nz(s_x - 1);
      /* $D2D7 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xd2d0) : 0xd2d9;
      branchTarget = true;
      break;
    }
    case 0xd2d9: {
      CYCLES(0xd2d9, 24);
      /* $D2D9 LDA */ s_a = update_nz(peek_zpg(0x04));
      s_io_owed = 17; /* $D2DB STA */ poke(0xf46c, s_a);
      /* $D2DE LDA */ s_a = update_nz(0x02);
      s_io_owed = 11; /* $D2E0 STA */ poke(0xf46f, s_a);
      /* $D2E3 LDA */ s_a = update_nz(0x14);
      s_io_owed = 5; /* $D2E5 STA */ poke(0xf28e, s_a);
      /* $D2E8 LDA */ s_a = update_nz(peek_zpg(0x88));
      /* $D2EA BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd2fb) : 0xd2ec;
      branchTarget = true;
      break;
    }
    case 0xd2fb: {
      CYCLES(0xd2fb, 8);
      s_io_owed = 4; /* $D2FB LDA */ s_a = update_nz(peek(0xf46a));
      /* $D2FE CMP */ update_nz_inv_c(s_a - 0x07);
      /* $D300 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd324) : 0xd302;
      branchTarget = true;
      break;
    }
    case 0xd302: {
      CYCLES(0xd302, 8);
      s_io_owed = 4; /* $D302 LDA */ s_a = update_nz(peek(0xf46f));
      /* $D305 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $D307 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd324) : 0xd309;
      branchTarget = true;
      break;
    }
    case 0xd309: {
      CYCLES(0xd309, 6);
      s_io_owed = 2; /* $D309 LDA */ s_a = update_nz(peek(0xf470));
      /* $D30C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd324) : 0xd30e;
      branchTarget = true;
      break;
    }
    case 0xd30e: {
      CYCLES(0xd30e, 6);
      s_io_owed = 2; /* $D30E LDA */ s_a = update_nz(peek(0xf46b));
      /* $D311 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd324) : 0xd313;
      branchTarget = true;
      break;
    }
    case 0xd313: {
      CYCLES(0xd313, 17);
      /* $D313 LDA */ s_a = update_nz(0x09);
      /* $D315 STA */ poke_zpg(0x0b, s_a);
      /* $D317 LDA */ s_a = update_nz(0x00);
      /* $D319 STA */ poke_zpg(0x0c, s_a);
      /* $D31B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd31b);
                      push16(0xd31d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd321: {
      CYCLES(0xd321, 3);
      /* $D321 JMP */ s_pc = 0xd32a;
      branchTarget = true;
      break;
    }
    case 0xd32a: {
      CYCLES(0xd32a, 8);
      /* $D32A LDY */ s_y = update_nz(0x02);
      /* $D32C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xd338: {
      CYCLES(0xd338, 7);
      s_io_owed = 2; /* $D338 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xd33a) != 1) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xd33a;
        return true;
      }
      /* $D33A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd33f) : 0xd33c;
      branchTarget = true;
      break;
    }
    case 0xd33f: {
      CYCLES(0xd33f, 21);
      /* $D33F LDA */ s_a = update_nz(0x00);
      /* $D341 STA */ poke_zpg(0x80, s_a);
      s_io_owed = 12; /* $D343 STA */ poke(0xd002, s_a);
      s_io_owed = 8; /* $D346 STA */ poke(0xd014, s_a);
      s_io_owed = 4; /* $D349 LDA */ s_a = update_nz(peek(0xf46a));
      /* $D34C CMP */ update_nz_inv_c(s_a - 0x20);
      /* $D34E BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xd35d) : 0xd350;
      branchTarget = true;
      break;
    }
    case 0xd350: {
      CYCLES(0xd350, 4);
      /* $D350 CMP */ update_nz_inv_c(s_a - 0x08);
      /* $D352 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xd35d) : 0xd354;
      branchTarget = true;
      break;
    }
    case 0xd35d: {
      CYCLES(0xd35d, 11);
      /* $D35D LDX */ s_x = update_nz(peek_zpg(0x80));
      s_io_owed = 4; /* $D35F LDA */ s_a = update_nz(peek(0xf2a0 + s_x));
      /* $D362 CMP */ update_nz_inv_c(s_a - 0x28);
      /* $D364 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xd36e) : 0xd366;
      branchTarget = true;
      break;
    }
    case 0xd36e: {
      CYCLES(0xd36e, 10);
      /* $D36E INC */ tmp16 = 0x80, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $D370 LDA */ s_a = update_nz(peek_zpg(0x80));
      /* $D372 CMP */ update_nz_inv_c(s_a - 0x90);
      s_pc = 0xd374;
      break;
    }
    case 0xd374: {
      CYCLES(0xd374, 2);
      // WARNING: operand self modification.
      /* $D374 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xd376 + (int8_t)peek(0xd375))) : 0xd376;
      branchTarget = true;
      break;
    }
    case 0xd376: {
      CYCLES(0xd376, 6);
      /* $D376 JSR */ push16(0xd378), s_pc = 0xd69b;
      branchTarget = true;
      break;
    }
    case 0xd379: {
      CYCLES(0xd379, 7);
      // WARNING: operand self modification.
      /* $D379 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd379);
                      push16(0xd37b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd385: {
      CYCLES(0xd385, 8);
      /* $D385 LDA */ s_a = update_nz(0x01);
      /* $D387 STA */ poke_zpg(0x14, s_a);
      /* $D389 JMP */ s_pc = 0xd633;
      branchTarget = true;
      break;
    }
    case 0xd633: {
      CYCLES(0xd633, 8);
      /* $D633 LDY */ s_y = update_nz(0x02);
      /* $D635 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xd69b: {
      CYCLES(0xd69b, 4);
      /* $D69B LDA */ s_a = update_nz(0x00);
      /* $D69D LDX */ s_x = update_nz(0x27);
      s_pc = 0xd69f;
      break;
    }
    case 0xd69f: {
      CYCLES(0xd69f, 9);
      s_io_owed = 4; /* $D69F STA */ poke(0xd058 + s_x, s_a);
      /* $D6A2 DEX */ s_x = update_nz(s_x - 1);
      /* $D6A3 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xd69f) : 0xd6a5;
      branchTarget = true;
      break;
    }
    case 0xd6a5: {
      CYCLES(0xd6a5, 2);
      /* $D6A5 LDY */ s_y = update_nz(0x90);
      s_pc = 0xd6a7;
      break;
    }
    case 0xd6a7: {
      CYCLES(0xd6a7, 8);
      s_io_owed = 4; /* $D6A7 LDA */ s_a = update_nz(peek(0xf29f + s_y));
      /* $D6AA CMP */ update_nz_inv_c(s_a - 0x28);
      /* $D6AC BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xd6bb) : 0xd6ae;
      branchTarget = true;
      break;
    }
    case 0xd6bb: {
      CYCLES(0xd6bb, 4);
      /* $D6BB DEY */ s_y = update_nz(s_y - 1);
      /* $D6BC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd6a7) : 0xd6be;
      branchTarget = true;
      break;
    }
    case 0xd6be: {
      CYCLES(0xd6be, 6);
      s_io_owed = 2; /* $D6BE LDA */ s_a = update_nz(peek(0xd002));
      /* $D6C1 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd71c) : 0xd6c3;
      branchTarget = true;
      break;
    }
    case 0xd71c: {
      CYCLES(0xd71c, 21);
      s_io_owed = 17; /* $D71C LDA */ s_a = update_nz(peek(0xf46a));
      /* $D71F STA */ poke_zpg(0x08, s_a);
      s_io_owed = 10; /* $D721 LDA */ s_a = update_nz(peek(0xd07e));
      // WARNING: operand self modification.
      s_io_owed = 6; /* $D724 STA */ poke(peek16(0xd725), s_a);
      /* $D727 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xd7f1: {
      CYCLES(0xd7f1, 7);
      s_io_owed = 2; /* $D7F1 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xd7f3) != 1) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xd7f3;
        return true;
      }
      /* $D7F3 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd7f8) : 0xd7f5;
      branchTarget = true;
      break;
    }
    case 0xd7f5: {
      CYCLES(0xd7f5, 3);
      /* $D7F5 JMP */ s_pc = 0xd992;
      branchTarget = true;
      break;
    }
    case 0xd7f8: {
      CYCLES(0xd7f8, 25);
      /* $D7F8 LDX */ s_x = update_nz(peek_zpg(0x0b));
      s_io_owed = 18; /* $D7FA STX */ poke(0xd81d, s_x);
      /* $D7FD LDA */ s_a = update_nz(0x2e);
      s_io_owed = 12; /* $D7FF STA */ poke(0xd91c, s_a);
      /* $D802 LDA */ s_a = update_nz(0x00);
      s_io_owed = 6; /* $D804 STA */ poke(0xd016, s_a);
      s_io_owed = 2; /* $D807 LDA */ s_a = update_nz(peek(0xd014));
      /* $D80A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd81a) : 0xd80c;
      branchTarget = true;
      break;
    }
    case 0xd81a: {
      CYCLES(0xd81a, 7);
      /* $D81A BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd81a);
                      push16(0xd81c);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd84c: {
      CYCLES(0xd84c, 14);
      s_io_owed = 10; /* $D84C LDA */ s_a = update_nz(peek(0xf3d3));
      s_io_owed = 6; /* $D84F STA */ poke(0xd97d, s_a);
      /* $D852 JSR */ push16(0xd854), s_pc = 0xd95a;
      branchTarget = true;
      break;
    }
    case 0xd855: {
      CYCLES(0xd855, 7);
      /* $D855 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd855);
                      push16(0xd857);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd85f: {
      CYCLES(0xd85f, 14);
      s_io_owed = 10; /* $D85F LDA */ s_a = update_nz(peek(0xf3d4));
      s_io_owed = 6; /* $D862 STA */ poke(0xd97d, s_a);
      /* $D865 JSR */ push16(0xd867), s_pc = 0xd95a;
      branchTarget = true;
      break;
    }
    case 0xd868: {
      CYCLES(0xd868, 7);
      /* $D868 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd868);
                      push16(0xd86a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd872: {
      CYCLES(0xd872, 14);
      s_io_owed = 10; /* $D872 LDA */ s_a = update_nz(peek(0xf3d5));
      s_io_owed = 6; /* $D875 STA */ poke(0xd97d, s_a);
      /* $D878 JSR */ push16(0xd87a), s_pc = 0xd95a;
      branchTarget = true;
      break;
    }
    case 0xd87b: {
      CYCLES(0xd87b, 7);
      /* $D87B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd87b);
                      push16(0xd87d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd885: {
      CYCLES(0xd885, 22);
      /* $D885 LDA */ s_a = update_nz(0x03);
      s_io_owed = 16; /* $D887 STA */ poke(0xd944, s_a);
      /* $D88A LDA */ s_a = update_nz(0x00);
      s_io_owed = 10; /* $D88C STA */ poke(0xd018, s_a);
      s_io_owed = 6; /* $D88F STA */ poke(0xd012, s_a);
      s_io_owed = 2; /* $D892 LDA */ s_a = update_nz(peek(0xd016));
      /* $D895 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd8eb) : 0xd897;
      branchTarget = true;
      break;
    }
    case 0xd897: {
      CYCLES(0xd897, 25);
      /* $D897 LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $D899 ASL */ s_a = update_nzc(s_a << 1);
      /* $D89A TAX */ s_x = update_nz(s_a);
      s_io_owed = 14; /* $D89B LDA */ s_a = update_nz(peek(0xf0c8 + s_x));
      s_io_owed = 10; /* $D89E STA */ poke(0xd010, s_a);
      s_io_owed = 6; /* $D8A1 LDA */ s_a = update_nz(peek(0xf0c9 + s_x));
      s_io_owed = 2; /* $D8A4 STA */ poke(0xd011, s_a);
      /* $D8A7 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd8c9) : 0xd8a9;
      branchTarget = true;
      break;
    }
    case 0xd8a9: {
      CYCLES(0xd8a9, 6);
      s_io_owed = 2; /* $D8A9 LDA */ s_a = update_nz(peek(0xd010));
      /* $D8AC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd8c9) : 0xd8ae;
      branchTarget = true;
      break;
    }
    case 0xd8ae: {
      CYCLES(0xd8ae, 5);
      /* $D8AE LDA */ s_a = update_nz(peek_zpg(0x16));
      /* $D8B0 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd8c9) : 0xd8b2;
      branchTarget = true;
      break;
    }
    case 0xd8b2: {
      CYCLES(0xd8b2, 7);
      /* $D8B2 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd8b2);
                      push16(0xd8b4);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd8c6: {
      CYCLES(0xd8c6, 3);
      /* $D8C6 JMP */ s_pc = 0xd915;
      branchTarget = true;
      break;
    }
    case 0xd915: {
      CYCLES(0xd915, 7);
      /* $D915 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd915);
                      push16(0xd917);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd927: {
      CYCLES(0xd927, 7);
      /* $D927 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd927);
                      push16(0xd929);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd950: {
      CYCLES(0xd950, 6);
      /* $D950 JSR */ push16(0xd952), s_pc = 0xd97e;
      branchTarget = true;
      break;
    }
    case 0xd953: {
      CYCLES(0xd953, 8);
      /* $D953 LDA */ s_a = update_nz(0x45);
      /* $D955 STA */ poke_zpg(0x60, s_a);
      /* $D957 JMP */ s_pc = 0xda17;
      branchTarget = true;
      break;
    }
    case 0xd95a: {
      CYCLES(0xd95a, 6);
      s_io_owed = 2; /* $D95A LDA */ s_a = update_nz(peek(0xd97d));
      /* $D95D BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xd967) : 0xd95f;
      branchTarget = true;
      break;
    }
    case 0xd95f: {
      CYCLES(0xd95f, 7);
      /* $D95F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd95f);
                      push16(0xd961);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd964: {
      CYCLES(0xd964, 3);
      /* $D964 JMP */ s_pc = 0xd975;
      branchTarget = true;
      break;
    }
    case 0xd975: {
      CYCLES(0xd975, 7);
      /* $D975 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd975);
                      push16(0xd977);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd97c: {
      CYCLES(0xd97c, 6);
      /* $D97C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xd97e: {
      CYCLES(0xd97e, 21);
      /* $D97E LDA */ s_a = update_nz(peek_zpg(0x0b));
      s_io_owed = 14; /* $D980 STA */ poke(0xd98a, s_a);
      /* $D983 LDA */ s_a = update_nz(peek_zpg(0x0c));
      s_io_owed = 7; /* $D985 STA */ poke(0xd98b, s_a);
      /* $D988 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd988);
                      push16(0xd98a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd991: {
      CYCLES(0xd991, 6);
      /* $D991 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xd992: {
      CYCLES(0xd992, 7);
      /* $D992 LDA */ s_a = update_nz(peek_zpg(0x66));
      /* $D994 CMP */ update_nz_inv_c(s_a - 0x07);
      /* $D996 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xd99b) : 0xd998;
      branchTarget = true;
      break;
    }
    case 0xd99b: {
      CYCLES(0xd99b, 11);
      /* $D99B LDA */ s_a = update_nz(peek_zpg(0x67));
      /* $D99D CLC */ s_status &= ~STATUS_C;
      s_io_owed = 2; /* $D99E ADC */ tmp = peek(0xd018), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $D9A1 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xd9f3) : 0xd9a3;
      branchTarget = true;
      break;
    }
    case 0xd9f3: {
      CYCLES(0xd9f3, 4);
      /* $D9F3 CMP */ update_nz_inv_c(s_a - 0x01);
      /* $D9F5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xda08) : 0xd9f7;
      branchTarget = true;
      break;
    }
    case 0xda08: {
      CYCLES(0xda08, 4);
      /* $DA08 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $DA0A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xda13) : 0xda0c;
      branchTarget = true;
      break;
    }
    case 0xda13: {
      CYCLES(0xda13, 7);
      /* $DA13 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xda13);
                      push16(0xda15);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xda17: {
      CYCLES(0xda17, 8);
      /* $DA17 LDY */ s_y = update_nz(0x02);
      /* $DA19 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    default:
      fprintf(stderr, "Unrecorded code in language-card store bank1 at $%04X\n", s_pc);
      error_handler(s_pc);
      return false;
    }
    s_upper_rechecks++;
    if (upper_read_store(s_pc) != 1) {
      s_upper_recheck_exits++;
      return true; /* the next pc is in another store or main RAM */
    }
  }
  return true;
}

static bool store_bank2(void) {
  bool branchTarget = true;
  (void)branchTarget;
  /* upper_dispatch() selected this store for s_pc. */
  while (s_remaining_cycles > 0) {
    uint16_t tmp16;
    uint8_t tmp;
    (void)tmp16;
    (void)tmp;
    switch (s_pc) {
    case 0xd374: {
      CYCLES(0xd374, 6);
      // WARNING: operand self modification.
      /* $D374 JSR */ push16(0xd376), s_pc = peek16(0xd375);
      branchTarget = true;
      break;
    }
    case 0xd377: {
      CYCLES(0xd377, 3);
      /* $D377 LDX */ s_x = update_nz(peek_zpg(0x0b));
      s_pc = 0xd379;
      break;
    }
    case 0xd379: {
      CYCLES(0xd379, 143);
      // WARNING: operand self modification.
      s_io_owed = 139; /* $D379 LDA */ s_a = update_nz(peek(peek16(0xd37a) + s_x));
      /* $D37C STA */ poke_zpg(0x8c, s_a);
      /* $D37E SEC */ s_status |= STATUS_C;
      /* $D37F LDA */ s_a = update_nz(0xa0);
      /* $D381 SBC */ tmp = peek_zpg(0x8c), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $D383 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      s_io_owed = 123; /* $D384 STA */ poke(0xd49e, s_a);
      /* $D387 TXA */ s_a = update_nz(s_x);
      /* $D388 ASL */ s_a = update_nzc(s_a << 1);
      /* $D389 TAX */ s_x = update_nz(s_a);
      /* $D38A SEC */ s_status |= STATUS_C;
      s_io_owed = 111; /* $D38B LDA */ s_a = update_nz(peek(0xf029 + s_x));
      s_io_owed = 107; /* $D38E SBC */ tmp = peek(0xf107 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $D391 STA */ poke_zpg(0x81, s_a);
      s_io_owed = 100; /* $D393 LDA */ s_a = update_nz(peek(0xf028 + s_x));
      s_io_owed = 96; /* $D396 SBC */ tmp = peek(0xf106 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $D399 STA */ poke_zpg(0x80, s_a);
      /* $D39B SEC */ s_status |= STATUS_C;
      s_io_owed = 87; /* $D39C LDA */ s_a = update_nz(peek(0xf079 + s_x));
      s_io_owed = 83; /* $D39F SBC */ tmp = peek(0xf12f + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $D3A2 STA */ poke_zpg(0x83, s_a);
      s_io_owed = 76; /* $D3A4 LDA */ s_a = update_nz(peek(0xf078 + s_x));
      s_io_owed = 72; /* $D3A7 SBC */ tmp = peek(0xf12e + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $D3AA STA */ poke_zpg(0x82, s_a);
      /* $D3AC TXA */ s_a = update_nz(s_x);
      /* $D3AD ASL */ s_a = update_nzc(s_a << 1);
      /* $D3AE TAX */ s_x = update_nz(s_a);
      s_io_owed = 59; /* $D3AF LDA */ s_a = update_nz(peek(0xf1bc + s_x));
      /* $D3B2 STA */ poke_zpg(0x84, s_a);
      s_io_owed = 52; /* $D3B4 LDA */ s_a = update_nz(peek(0xf1bd + s_x));
      /* $D3B7 STA */ poke_zpg(0x85, s_a);
      s_io_owed = 45; /* $D3B9 LDA */ s_a = update_nz(peek(0xf1be + s_x));
      /* $D3BC STA */ poke_zpg(0x86, s_a);
      s_io_owed = 38; /* $D3BE LDA */ s_a = update_nz(peek(0xf1bf + s_x));
      /* $D3C1 STA */ poke_zpg(0x87, s_a);
      s_io_owed = 31; /* $D3C3 LDA */ s_a = update_nz(peek(0xf20c + s_x));
      /* $D3C6 STA */ poke_zpg(0x88, s_a);
      s_io_owed = 24; /* $D3C8 LDA */ s_a = update_nz(peek(0xf20d + s_x));
      /* $D3CB STA */ poke_zpg(0x89, s_a);
      s_io_owed = 17; /* $D3CD LDA */ s_a = update_nz(peek(0xf20e + s_x));
      /* $D3D0 STA */ poke_zpg(0x8a, s_a);
      s_io_owed = 10; /* $D3D2 LDA */ s_a = update_nz(peek(0xf20f + s_x));
      /* $D3D5 STA */ poke_zpg(0x8b, s_a);
      /* $D3D7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd3d7);
                      push16(0xd3d9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd40e: {
      CYCLES(0xd40e, 12);
      /* $D40E LDA */ s_a = update_nz(0x0a);
      s_io_owed = 6; /* $D410 STA */ poke(0xd584, s_a);
      s_io_owed = 2; /* $D413 LDA */ s_a = update_nz(peek(0xd0cc));
      /* $D416 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xd42a) : 0xd418;
      branchTarget = true;
      break;
    }
    case 0xd42a: {
      CYCLES(0xd42a, 6);
      /* $D42A RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xd6e5: {
      CYCLES(0xd6e5, 24);
      s_io_owed = 19; /* $D6E5 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xd6e7) != 2) {
        s_upper_recheck_exits++;
        s_cycles -= 19;
        s_remaining_cycles += 19;
        s_pc = 0xd6e7;
        return true;
      }
      s_io_owed = 15; /* $D6E7 STA */ poke(0xd6f3, s_a);
      s_io_owed = 11; /* $D6EA LDA */ s_a = update_nz(peek(0xf42e));
      s_io_owed = 7; /* $D6ED STA */ poke(0xd705, s_a);
      /* $D6F0 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd6f0);
                      push16(0xd6f2);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd71e: {
      CYCLES(0xd71e, 8);
      s_io_owed = 4; /* $D71E LDA */ s_a = update_nz(peek(0xd0bf));
      /* $D721 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $D722 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xd742) : 0xd724;
      branchTarget = true;
      break;
    }
    case 0xd724: {
      CYCLES(0xd724, 21);
      // WARNING: operand self modification.
      /* $D724 LDA */ s_a = update_nz(peek(0xd725));
      /* $D726 STA */ poke_zpg(0xf4, s_a);
      /* $D728 STA */ poke_zpg(0xf5, s_a);
      /* $D72A STA */ poke_zpg(0xf6, s_a);
      /* $D72C STA */ poke_zpg(0xf7, s_a);
      /* $D72E BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd72e);
                      push16(0xd730);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd739: {
      CYCLES(0xd739, 12);
      /* $D739 SEC */ s_status |= STATUS_C;
      /* $D73A LDA */ s_a = update_nz(0x00);
      s_io_owed = 4; /* $D73C SBC */ tmp = peek(0x921c), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_io_owed = 0; /* $D73F STA */ poke(0x921c, s_a);
      s_pc = 0xd742;
      break;
    }
    case 0xd742: {
      CYCLES(0xd742, 7);
      /* $D742 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xd742);
                      push16(0xd744);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xd758: {
      CYCLES(0xd758, 8);
      /* $D758 LDY */ s_y = update_nz(0x02);
      /* $D75A RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xda2d: {
      CYCLES(0xda2d, 12);
      /* $DA2D LDA */ s_a = update_nz(0x00);
      /* $DA2F STA */ poke_zpg(0x8c, s_a);
      /* $DA31 LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $DA33 CMP */ update_nz_inv_c(s_a - 0x09);
      /* $DA35 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xda6f) : 0xda37;
      branchTarget = true;
      break;
    }
    case 0xda37: {
      CYCLES(0xda37, 4);
      /* $DA37 CMP */ update_nz_inv_c(s_a - 0x1c);
      /* $DA39 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xda6f) : 0xda3b;
      branchTarget = true;
      break;
    }
    case 0xda3b: {
      CYCLES(0xda3b, 13);
      /* $DA3B LDA */ s_a = update_nz(peek_zpg(0x0d));
      s_io_owed = 6; /* $DA3D STA */ poke(0xda6d, s_a);
      /* $DA40 LDA */ s_a = update_nz(0x0f);
      s_io_owed = 0; /* $DA42 STA */ poke(0xda48, s_a);
      s_pc = 0xda45;
      break;
    }
    case 0xda45: {
      CYCLES(0xda45, 7);
      /* $DA45 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xda45);
                      push16(0xda47);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xda4a: {
      CYCLES(0xda4a, 9);
      s_io_owed = 5; /* $DA4A LDA */ s_a = update_nz(peek(0xf42d));
      /* $DA4D CMP */ update_nz_inv_c(s_a - peek_zpg(0x05));
      /* $DA4F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xda5d) : 0xda51;
      branchTarget = true;
      break;
    }
    case 0xda5d: {
      CYCLES(0xda5d, 8);
      s_io_owed = 2; /* $DA5D DEC */ tmp16 = 0xda48, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $DA60 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xda45) : 0xda62;
      branchTarget = true;
      break;
    }
    case 0xda62: {
      CYCLES(0xda62, 3);
      /* $DA62 JMP */ s_pc = 0xda6a;
      branchTarget = true;
      break;
    }
    case 0xda6a: {
      CYCLES(0xda6a, 7);
      /* $DA6A BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xda6a);
                      push16(0xda6c);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xda6f: {
      CYCLES(0xda6f, 8);
      /* $DA6F LDY */ s_y = update_nz(0x01);
      /* $DA71 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xdb52: {
      CYCLES(0xdb52, 7);
      /* $DB52 LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $DB54 CMP */ update_nz_inv_c(s_a - 0x09);
      /* $DB56 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xdb5c) : 0xdb58;
      branchTarget = true;
      break;
    }
    case 0xdb58: {
      CYCLES(0xdb58, 4);
      /* $DB58 CMP */ update_nz_inv_c(s_a - 0x1c);
      /* $DB5A BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xdb5e) : 0xdb5c;
      branchTarget = true;
      break;
    }
    case 0xdb5e: {
      CYCLES(0xdb5e, 19);
      s_io_owed = 15; /* $DB5E STA */ poke(0xdb6a, s_a);
      s_io_owed = 11; /* $DB61 STA */ poke(0xd494, s_a);
      s_io_owed = 7; /* $DB64 STA */ poke(0xd812, s_a);
      /* $DB67 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdb67);
                      push16(0xdb69);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdb6c: {
      CYCLES(0xdb6c, 6);
      /* $DB6C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xddd9: {
      CYCLES(0xddd9, 7);
      s_io_owed = 2; /* $DDD9 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xdddb) != 2) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xdddb;
        return true;
      }
      /* $DDDB BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xdde4) : 0xdddd;
      branchTarget = true;
      break;
    }
    case 0xdddd: {
      CYCLES(0xdddd, 4);
      /* $DDDD CMP */ update_nz_inv_c(s_a - 0x02);
      /* $DDDF BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xdde4) : 0xdde1;
      branchTarget = true;
      break;
    }
    case 0xdde4: {
      CYCLES(0xdde4, 6);
      /* $DDE4 JSR */ push16(0xdde6), s_pc = 0xdef6;
      branchTarget = true;
      break;
    }
    case 0xdde7: {
      CYCLES(0xdde7, 7);
      /* $DDE7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdde7);
                      push16(0xdde9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdeb7: {
      CYCLES(0xdeb7, 9);
      /* $DEB7 LDY */ s_y = update_nz(0x01);
      s_io_owed = 2; /* $DEB9 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xdebb) != 2) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xdebb;
        return true;
      }
      /* $DEBB BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xdeec) : 0xdebd;
      branchTarget = true;
      break;
    }
    case 0xdeec: {
      CYCLES(0xdeec, 7);
      /* $DEEC BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdeec);
                      push16(0xdeee);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdef0: {
      CYCLES(0xdef0, 8);
      /* $DEF0 LDY */ s_y = update_nz(0x02);
      /* $DEF2 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xdef6: {
      CYCLES(0xdef6, 4);
      /* $DEF6 LDX */ s_x = update_nz(0x1f);
      /* $DEF8 LDA */ s_a = update_nz(0x00);
      s_pc = 0xdefa;
      break;
    }
    case 0xdefa: {
      CYCLES(0xdefa, 9);
      s_io_owed = 4; /* $DEFA STA */ poke(0xd0e0 + s_x, s_a);
      /* $DEFD DEX */ s_x = update_nz(s_x - 1);
      /* $DEFE BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xdefa) : 0xdf00;
      branchTarget = true;
      break;
    }
    case 0xdf00: {
      CYCLES(0xdf00, 12);
      /* $DF00 LDA */ s_a = update_nz(peek_zpg(0x0b));
      s_io_owed = 5; /* $DF02 STA */ poke(0xdf6d, s_a);
      /* $DF05 LDA */ s_a = update_nz(0x09);
      /* $DF07 STA */ poke_zpg(0x0b, s_a);
      s_pc = 0xdf09;
      break;
    }
    case 0xdf09: {
      CYCLES(0xdf09, 6);
      /* $DF09 JSR */ push16(0xdf0b), s_pc = 0xd374;
      branchTarget = true;
      break;
    }
    case 0xdf0c: {
      CYCLES(0xdf0c, 7);
      /* $DF0C BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdf0c);
                      push16(0xdf0e);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdf28: {
      CYCLES(0xdf28, 12);
      /* $DF28 INC */ tmp16 = 0x0b, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $DF2A LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $DF2C CMP */ update_nz_inv_c(s_a - 0x1c);
      /* $DF2E BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xdf09) : 0xdf30;
      branchTarget = true;
      break;
    }
    case 0xdf30: {
      CYCLES(0xdf30, 4);
      /* $DF30 LDX */ s_x = update_nz(0x27);
      /* $DF32 LDY */ s_y = update_nz(0xc6);
      s_pc = 0xdf34;
      break;
    }
    case 0xdf34: {
      CYCLES(0xdf34, 15);
      s_io_owed = 11; /* $DF34 STX */ poke(0xdf3d, s_x);
      s_io_owed = 7; /* $DF37 STY */ poke(0xdf3f, s_y);
      /* $DF3A BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdf3a);
                      push16(0xdf3c);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdf52: {
      CYCLES(0xdf52, 5);
      /* $DF52 LDA */ s_a = update_nz(peek_zpg(0x8c));
      /* $DF54 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xdf65) : 0xdf56;
      branchTarget = true;
      break;
    }
    case 0xdf65: {
      CYCLES(0xdf65, 8);
      /* $DF65 DEY */ s_y = update_nz(s_y - 1);
      /* $DF66 DEY */ s_y = update_nz(s_y - 1);
      /* $DF67 DEX */ s_x = update_nz(s_x - 1);
      /* $DF68 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xdf34) : 0xdf6a;
      branchTarget = true;
      break;
    }
    case 0xdf6a: {
      CYCLES(0xdf6a, 7);
      /* $DF6A BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdf6a);
                      push16(0xdf6c);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdf81: {
      CYCLES(0xdf81, 5);
      /* $DF81 LDA */ s_a = update_nz(peek_zpg(0xf4));
      /* $DF83 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xdf8b) : 0xdf85;
      branchTarget = true;
      break;
    }
    case 0xdf85: {
      CYCLES(0xdf85, 7);
      /* $DF85 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdf85);
                      push16(0xdf87);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdf8b: {
      CYCLES(0xdf8b, 12);
      /* $DF8B LDA */ s_a = update_nz(0x3b);
      s_io_owed = 6; /* $DF8D STA */ poke(0xde44, s_a);
      s_io_owed = 2; /* $DF90 LDA */ s_a = update_nz(peek(0xd0ec));
      /* $DF93 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xdfaa) : 0xdf95;
      branchTarget = true;
      break;
    }
    case 0xdfaa: {
      CYCLES(0xdfaa, 7);
      /* $DFAA BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdfaa);
                      push16(0xdfac);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdfbe: {
      CYCLES(0xdfbe, 5);
      /* $DFBE LDA */ s_a = update_nz(peek_zpg(0xf4));
      /* $DFC0 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xdfd4) : 0xdfc2;
      branchTarget = true;
      break;
    }
    case 0xdfc2: {
      CYCLES(0xdfc2, 22);
      /* $DFC2 LDA */ s_a = update_nz(0x00);
      s_io_owed = 16; /* $DFC4 STA */ poke(0xd0f4, s_a);
      s_io_owed = 12; /* $DFC7 STA */ poke(0xd0f5, s_a);
      /* $DFCA LDA */ s_a = update_nz(0x01);
      s_io_owed = 6; /* $DFCC STA */ poke(0xd0f6, s_a);
      /* $DFCF LDA */ s_a = update_nz(0xf4);
      s_io_owed = 0; /* $DFD1 STA */ poke(0xd0f7, s_a);
      s_pc = 0xdfd4;
      break;
    }
    case 0xdfd4: {
      CYCLES(0xdfd4, 7);
      /* $DFD4 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xdfd4);
                      push16(0xdfd6);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xdfe3: {
      CYCLES(0xdfe3, 6);
      s_io_owed = 2; /* $DFE3 LDA */ s_a = update_nz(peek(0xd0f8));
      /* $DFE6 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xdff6) : 0xdfe8;
      branchTarget = true;
      break;
    }
    case 0xdff6: {
      CYCLES(0xdff6, 6);
      /* $DFF6 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    default:
      fprintf(stderr, "Unrecorded code in language-card store bank2 at $%04X\n", s_pc);
      error_handler(s_pc);
      return false;
    }
    s_upper_rechecks++;
    if (upper_read_store(s_pc) != 2) {
      s_upper_recheck_exits++;
      return true; /* the next pc is in another store or main RAM */
    }
  }
  return true;
}
static const uint16_t s_sites_high_e300[] = {0xe300,};
static const uint8_t s_values_high_e300[] = {0x8d,0xa2,};
static const int s_bodies_high_e300[] = {193,487,};
static const uint16_t s_sites_high_e309[] = {0xe309,};
static const uint8_t s_values_high_e309[] = {0x00,0xa9,};
static const int s_bodies_high_e309[] = {488,195,};
static const uint16_t s_sites_high_e30e[] = {0xe30e,};
static const uint8_t s_values_high_e30e[] = {0xa9,0xad,};
static const int s_bodies_high_e30e[] = {197,489,};
static const uint16_t s_sites_high_e31c[] = {0xe323,};
static const uint8_t s_values_high_e31c[] = {0x80,0xa9,};
static const int s_bodies_high_e31c[] = {490,510,};
static const uint16_t s_sites_high_e32b[] = {0xe32b,};
static const uint8_t s_values_high_e32b[] = {0xa5,0xae,};
static const int s_bodies_high_e32b[] = {491,201,};
static const uint16_t s_sites_high_e36c[] = {0xe36f,};
static const uint8_t s_values_high_e36c[] = {0x13,0xee,};
static const int s_bodies_high_e36c[] = {494,511,};
static const uint16_t s_sites_high_e458[] = {0xe458,};
static const uint8_t s_values_high_e458[] = {0x00,0x18,};
static const int s_bodies_high_e458[] = {217,501,};
static const uint16_t s_sites_high_e49e[] = {0xe49e,};
static const uint8_t s_values_high_e49e[] = {0xc8,0xc9,};
static const int s_bodies_high_e49e[] = {516,502,};
static const uint16_t s_sites_high_e5c4[] = {0xe5c4,};
static const uint8_t s_values_high_e5c4[] = {0x00,0xb1,};
static const int s_bodies_high_e5c4[] = {229,506,};
static const uint16_t s_sites_high_e5de[] = {0xe5e1,};
static const uint8_t s_values_high_e5de[] = {0x8d,0xc9,};
static const int s_bodies_high_e5de[] = {236,507,};
static const uint16_t s_sites_high_e600[] = {0xe600,};
static const uint8_t s_values_high_e600[] = {0x00,0xb1,};
static const int s_bodies_high_e600[] = {242,85,};
static const uint16_t s_sites_high_e619[] = {0xe61c,};
static const uint8_t s_values_high_e619[] = {0x03,0xad,};
static const int s_bodies_high_e619[] = {88,243,};
static const uint16_t s_sites_high_e64a[] = {0xe64a,};
static const uint8_t s_values_high_e64a[] = {0x20,0x8d,};
static const int s_bodies_high_e64a[] = {93,250,};
static const uint16_t s_sites_high_e64d[] = {0xe64d,};
static const uint8_t s_values_high_e64d[] = {0x8d,0xce,};
static const int s_bodies_high_e64d[] = {251,94,};
static const uint16_t s_sites_high_e650[] = {0xe650,};
static const uint8_t s_values_high_e650[] = {0xa5,0xd0,};
static const int s_bodies_high_e650[] = {252,95,};
static const uint16_t s_sites_high_e652[] = {0xe652,};
static const uint8_t s_values_high_e652[] = {0x00,0xee,};
static const int s_bodies_high_e652[] = {253,96,};
static const uint16_t s_sites_high_e68c[] = {0xe68c,};
static const uint8_t s_values_high_e68c[] = {0x85,0xee,};
static const int s_bodies_high_e68c[] = {259,98,};
static const uint16_t s_sites_high_e696[] = {0xe696,};
static const uint8_t s_values_high_e696[] = {0x88,0xbd,};
static const int s_bodies_high_e696[] = {101,262,};
static const uint16_t s_sites_high_e699[] = {0xe699,};
static const uint8_t s_values_high_e699[] = {0x9d,0xca,};
static const int s_bodies_high_e699[] = {263,102,};
static const uint16_t s_sites_high_e69c[] = {0xe69c,};
static const uint8_t s_values_high_e69c[] = {0x60,0x85,};
static const int s_bodies_high_e69c[] = {103,264,};
static const uint16_t s_sites_high_e6cd[] = {0xe6cd,};
static const uint8_t s_values_high_e6cd[] = {0xa5,0xf0,};
static const int s_bodies_high_e6cd[] = {270,480,};
static const uint16_t s_sites_high_e6cf[] = {0xe6cf,};
static const uint8_t s_values_high_e6cf[] = {0x00,0x0a,};
static const int s_bodies_high_e6cf[] = {481,271,};
static const uint16_t s_sites_high_e9d2[] = {0xe9d2,};
static const uint8_t s_values_high_e9d2[] = {0xa5,0xb1,};
static const int s_bodies_high_e9d2[] = {333,21,};
static const uint16_t s_sites_high_e9d6[] = {0xe9d6,};
static const uint8_t s_values_high_e9d6[] = {0x38,0x4c,};
static const int s_bodies_high_e9d6[] = {334,22,};
static const uint16_t s_sites_high_ea1b[] = {0xea1b,};
static const uint8_t s_values_high_ea1b[] = {0x00,0xa9,};
static const int s_bodies_high_ea1b[] = {340,26,};
static const uint16_t s_sites_high_ea20[] = {0xea20,};
static const uint8_t s_values_high_ea20[] = {0x00,0x20,};
static const int s_bodies_high_ea20[] = {28,341,};
static const uint16_t s_sites_high_ea28[] = {0xea28,};
static const uint8_t s_values_high_ea28[] = {0x20,0xc9,};
static const int s_bodies_high_ea28[] = {29,343,};
static const uint16_t s_sites_high_ea2d[] = {0xea31,};
static const uint8_t s_values_high_ea2d[] = {0x19,0x8d,};
static const int s_bodies_high_ea2d[] = {31,344,};
static const uint16_t s_sites_high_ea4b[] = {0xea4b,};
static const uint8_t s_values_high_ea4b[] = {0x00,0x85,};
static const int s_bodies_high_ea4b[] = {35,348,};
static const uint16_t s_sites_high_ea83[] = {0xea83,};
static const uint8_t s_values_high_ea83[] = {0x60,0xf0,};
static const int s_bodies_high_ea83[] = {354,41,};
static const uint16_t s_sites_high_ea92[] = {0xea92,};
static const uint8_t s_values_high_ea92[] = {0x8d,0xa5,};
static const int s_bodies_high_ea92[] = {43,358,};
static const uint16_t s_sites_high_ea9e[] = {0xea9e,};
static const uint8_t s_values_high_ea9e[] = {0x9d,0xa9,0xb1,};
static const int s_bodies_high_ea9e[] = {360,46,522,};
static const uint16_t s_sites_high_eaa2[] = {0xeaa2,};
static const uint8_t s_values_high_eaa2[] = {0x85,0xc9,};
static const int s_bodies_high_eaa2[] = {47,523,};
static const uint16_t s_sites_high_eab8[] = {0xeab8,};
static const uint8_t s_values_high_eab8[] = {0xa5,0xc9,};
static const int s_bodies_high_eab8[] = {364,526,};
static const uint16_t s_sites_high_eadb[] = {0xeade,};
static const uint8_t s_values_high_eadb[] = {0x29,0xc9,};
static const int s_bodies_high_eadb[] = {106,527,};
static const uint16_t s_sites_high_eb43[] = {0xeb4c,};
static const uint8_t s_values_high_eb43[] = {0x5a,0xe6,};
static const int s_bodies_high_eb43[] = {122,366,};
static const uint16_t s_sites_high_eb57[] = {0xeb57,};
static const uint8_t s_values_high_eb57[] = {0x00,0xa0,};
static const int s_bodies_high_eb57[] = {369,531,};
static const uint16_t s_sites_high_eb5b[] = {0xeb5b,};
static const uint8_t s_values_high_eb5b[] = {0x8d,0xce,0xee,};
static const int s_bodies_high_eb5b[] = {532,370,125,};
static const uint16_t s_sites_high_eb5e[] = {0xeb5e,};
static const uint8_t s_values_high_eb5e[] = {0x30,0xa9,0xc8,};
static const int s_bodies_high_eb5e[] = {371,126,533,};
static const uint16_t s_sites_high_eb60[] = {0xeb60,};
static const uint8_t s_values_high_eb60[] = {0x4c,0x8d,};
static const int s_bodies_high_eb60[] = {372,127,};
static const uint16_t s_sites_high_eb63[] = {0xeb63,};
static const uint8_t s_values_high_eb63[] = {0x60,0x8d,};
static const int s_bodies_high_eb63[] = {373,128,};
static const uint16_t s_sites_high_eb64[] = {0xeb64,};
static const uint8_t s_values_high_eb64[] = {0xa2,0xc8,};
static const int s_bodies_high_eb64[] = {374,534,};
static const uint16_t s_sites_high_eb6e[] = {0xeb6e,};
static const uint8_t s_values_high_eb6e[] = {0x8d,0xa9,};
static const int s_bodies_high_eb6e[] = {132,376,};
static const uint16_t s_sites_high_eb76[] = {0xeb76,};
static const uint8_t s_values_high_eb76[] = {0xa2,0xc8,};
static const int s_bodies_high_eb76[] = {378,535,};
static const uint16_t s_sites_high_eb79[] = {0xeb79,};
static const uint8_t s_values_high_eb79[] = {0x00,0x8d,};
static const int s_bodies_high_eb79[] = {135,536,};
static const uint16_t s_sites_high_eb87[] = {0xeb87,};
static const uint8_t s_values_high_eb87[] = {0xa9,0xae,};
static const int s_bodies_high_eb87[] = {136,538,};
static const uint16_t s_sites_high_eb96[] = {0xeb96,};
static const uint8_t s_values_high_eb96[] = {0x8d,0xa2,};
static const int s_bodies_high_eb96[] = {539,137,};
static const uint16_t s_sites_high_eb98[] = {0xeb98,};
static const uint8_t s_values_high_eb98[] = {0x8e,0xc9,};
static const int s_bodies_high_eb98[] = {138,386,};
static const uint16_t s_sites_high_eba3[] = {0xeba3,};
static const uint8_t s_values_high_eba3[] = {0x6c,0xbd,};
static const int s_bodies_high_eba3[] = {141,388,};
static const uint16_t s_sites_high_ebe0[] = {0xebe0,};
static const uint8_t s_values_high_ebe0[] = {0x69,0xe6,};
static const int s_bodies_high_ebe0[] = {544,389,};
static const uint16_t s_sites_high_ec0d[] = {0xec0d,};
static const uint8_t s_values_high_ec0d[] = {0x20,0xad,};
static const int s_bodies_high_ec0d[] = {547,143,};
static const uint16_t s_sites_high_ec10[] = {0xec10,};
static const uint8_t s_values_high_ec10[] = {0x00,0x29,};
static const int s_bodies_high_ec10[] = {548,144,};
static const uint16_t s_sites_high_ec12[] = {0xec15,};
static const uint8_t s_values_high_ec12[] = {0x1b,0xa0,};
static const int s_bodies_high_ec12[] = {145,549,};
static const uint16_t s_sites_high_ec20[] = {0xec20,};
static const uint8_t s_values_high_ec20[] = {0x85,0xa0,};
static const int s_bodies_high_ec20[] = {148,551,};
static const uint16_t s_sites_high_ec24[] = {0xec24,};
static const uint8_t s_values_high_ec24[] = {0x85,0xa6,};
static const int s_bodies_high_ec24[] = {150,392,};
static const uint16_t s_sites_high_ec5c[] = {0xec5c,};
static const uint8_t s_values_high_ec5c[] = {0x00,0x60,};
static const int s_bodies_high_ec5c[] = {393,57,};
static const uint16_t s_sites_high_ec60[] = {0xec60,};
static const uint8_t s_values_high_ec60[] = {0x18,0xce,};
static const int s_bodies_high_ec60[] = {59,394,};
static const uint16_t s_sites_high_ec8c[] = {0xec8c,};
static const uint8_t s_values_high_ec8c[] = {0x00,0x2c,};
static const int s_bodies_high_ec8c[] = {403,61,};
static const uint16_t s_sites_high_ec94[] = {0xec94,};
static const uint8_t s_values_high_ec94[] = {0x0a,0x60,0xad,};
static const int s_bodies_high_ec94[] = {553,404,63,};
static const uint16_t s_sites_high_ec99[] = {0xec99,};
static const uint8_t s_values_high_ec99[] = {0x8d,0xad,};
static const int s_bodies_high_ec99[] = {554,65,};
static const uint16_t s_sites_high_ee5f[] = {0xee63,};
static const uint8_t s_values_high_ee5f[] = {0xad,0xf7,};
static const int s_bodies_high_ee5f[] = {556,427,};
static const uint16_t s_sites_high_ee6f[] = {0xee6f,};
static const uint8_t s_values_high_ee6f[] = {0x00,0x8a,};
static const int s_bodies_high_ee6f[] = {428,558,};
static const uint16_t s_sites_high_ee73[] = {0xee73,};
static const uint8_t s_values_high_ee73[] = {0x4a,0xca,};
static const int s_bodies_high_ee73[] = {559,429,};
static const uint16_t s_sites_high_ee7a[] = {0xee7a,};
static const uint8_t s_values_high_ee7a[] = {0xa2,0xad,};
static const int s_bodies_high_ee7a[] = {432,560,};
static const uint16_t s_sites_high_ee8b[] = {0xee8b,};
static const uint8_t s_values_high_ee8b[] = {0x60,0x88,};
static const int s_bodies_high_ee8b[] = {561,436,};
static const uint16_t s_sites_high_ef46[] = {0xef46,};
static const uint8_t s_values_high_ef46[] = {0x38,0xa0,};
static const int s_bodies_high_ef46[] = {0,451,};
static const uint16_t s_sites_high_ef55[] = {0xef55,};
static const uint8_t s_values_high_ef55[] = {0x18,0xc9,};
static const int s_bodies_high_ef55[] = {3,454,};
static const uint16_t s_sites_high_ef6f[] = {0xef6f,};
static const uint8_t s_values_high_ef6f[] = {0x00,0xc9,};
static const int s_bodies_high_ef6f[] = {459,8,};
static const uint16_t s_sites_high_ef76[] = {0xef76,};
static const uint8_t s_values_high_ef76[] = {0xa5,0xa9,};
static const int s_bodies_high_ef76[] = {460,10,};
static const uint16_t s_sites_high_ef78[] = {0xef78,};
static const uint8_t s_values_high_ef78[] = {0x8d,0xa0,};
static const int s_bodies_high_ef78[] = {11,461,};

static bool store_high(void) {
  bool branchTarget = true;
  (void)branchTarget;
  /* upper_dispatch() selected this store for s_pc. */
  while (s_remaining_cycles > 0) {
    uint16_t tmp16;
    uint8_t tmp;
    (void)tmp16;
    (void)tmp;
    switch (s_pc) {
    case 0xe100: {
      CYCLES(0xe100, 6);
      /* $E100 JSR */ push16(0xe102), s_pc = 0xe133;
      branchTarget = true;
      break;
    }
    case 0xe103: {
      CYCLES(0xe103, 6);
      /* $E103 JSR */ push16(0xe105), s_pc = 0xe1b0;
      branchTarget = true;
      break;
    }
    case 0xe106: {
      CYCLES(0xe106, 6);
      /* $E106 JSR */ push16(0xe108), s_pc = 0xe2e2;
      branchTarget = true;
      break;
    }
    case 0xe109: {
      CYCLES(0xe109, 6);
      /* $E109 JSR */ push16(0xe10b), s_pc = 0xe561;
      branchTarget = true;
      break;
    }
    case 0xe10c: {
      CYCLES(0xe10c, 6);
      /* $E10C JSR */ push16(0xe10e), s_pc = 0xe5ce;
      branchTarget = true;
      break;
    }
    case 0xe10f: {
      CYCLES(0xe10f, 6);
      /* $E10F JSR */ push16(0xe111), s_pc = 0xe69f;
      branchTarget = true;
      break;
    }
    case 0xe112: {
      CYCLES(0xe112, 6);
      /* $E112 JSR */ push16(0xe114), s_pc = 0xe794;
      branchTarget = true;
      break;
    }
    case 0xe115: {
      CYCLES(0xe115, 6);
      /* $E115 JSR */ push16(0xe117), s_pc = 0xe939;
      branchTarget = true;
      break;
    }
    case 0xe118: {
      CYCLES(0xe118, 6);
      /* $E118 JSR */ push16(0xe11a), s_pc = 0xea84;
      branchTarget = true;
      break;
    }
    case 0xe11b: {
      CYCLES(0xe11b, 6);
      /* $E11B JSR */ push16(0xe11d), s_pc = 0xeb64;
      branchTarget = true;
      break;
    }
    case 0xe11e: {
      CYCLES(0xe11e, 5);
      /* $E11E LDA */ s_a = update_nz(peek_zpg(0x19));
      /* $E120 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe125) : 0xe122;
      branchTarget = true;
      break;
    }
    case 0xe125: {
      CYCLES(0xe125, 6);
      /* $E125 JSR */ push16(0xe127), s_pc = 0xed46;
      branchTarget = true;
      break;
    }
    case 0xe128: {
      CYCLES(0xe128, 6);
      /* $E128 JSR */ push16(0xe12a), s_pc = 0xede7;
      branchTarget = true;
      break;
    }
    case 0xe12b: {
      CYCLES(0xe12b, 11);
      /* $E12B INC */ tmp16 = 0x04, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $E12D JSR */ push16(0xe12f), s_pc = 0xee7a;
      branchTarget = true;
      break;
    }
    case 0xe130: {
      CYCLES(0xe130, 8);
      /* $E130 LDY */ s_y = update_nz(0x02);
      /* $E132 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe133: {
      CYCLES(0xe133, 2);
      /* $E133 LDX */ s_x = update_nz(0x03);
      s_pc = 0xe135;
      break;
    }
    case 0xe135: {
      CYCLES(0xe135, 11);
      s_io_owed = 7; /* $E135 STX */ poke(0xe13b, s_x);
      /* $E138 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe138);
                      push16(0xe13a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe169: {
      CYCLES(0xe169, 8);
      s_io_owed = 4; /* $E169 LDA */ s_a = update_nz(peek(0xf026));
      /* $E16C CMP */ update_nz_inv_c(s_a - 0x02);
      /* $E16E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe175) : 0xe170;
      branchTarget = true;
      break;
    }
    case 0xe175: {
      CYCLES(0xe175, 45);
      /* $E175 LDA */ s_a = update_nz(0x00);
      s_io_owed = 39; /* $E177 STA */ poke(0xf022, s_a);
      s_io_owed = 34; /* $E17A STA */ poke(0xe05c + s_x, s_a);
      s_io_owed = 29; /* $E17D STA */ poke(0xe060 + s_x, s_a);
      s_io_owed = 24; /* $E180 STA */ poke(0xe064 + s_x, s_a);
      s_io_owed = 19; /* $E183 STA */ poke(0xe068 + s_x, s_a);
      s_io_owed = 14; /* $E186 STA */ poke(0xe06c + s_x, s_a);
      /* $E189 LDA */ s_a = update_nz(0x01);
      s_io_owed = 7; /* $E18B STA */ poke(0x920c + s_x, s_a);
      /* $E18E BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe18e);
                      push16(0xe190);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe192: {
      CYCLES(0xe192, 4);
      /* $E192 DEX */ s_x = update_nz(s_x - 1);
      /* $E193 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe135) : 0xe195;
      branchTarget = true;
      break;
    }
    case 0xe195: {
      CYCLES(0xe195, 4);
      /* $E195 LDX */ s_x = update_nz(0xb0);
      /* $E197 LDA */ s_a = update_nz(0xff);
      s_pc = 0xe199;
      break;
    }
    case 0xe199: {
      CYCLES(0xe199, 9);
      s_io_owed = 4; /* $E199 STA */ poke(0x404f + s_x, s_a);
      /* $E19C DEX */ s_x = update_nz(s_x - 1);
      /* $E19D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe199) : 0xe19f;
      branchTarget = true;
      break;
    }
    case 0xe19f: {
      CYCLES(0xe19f, 2);
      /* $E19F LDX */ s_x = update_nz(0x00);
      s_pc = 0xe1a1;
      break;
    }
    case 0xe1a1: {
      CYCLES(0xe1a1, 9);
      // WARNING: performs self modification.
      s_io_owed = 4; /* $E1A1 STA */ poke(0x4100 + s_x, s_a);
      /* $E1A4 DEX */ s_x = update_nz(s_x - 1);
      /* $E1A5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe1a1) : 0xe1a7;
      branchTarget = true;
      break;
    }
    case 0xe1a7: {
      CYCLES(0xe1a7, 16);
      /* $E1A7 LDA */ s_a = update_nz(0x50);
      /* $E1A9 STA */ poke_zpg(0x3e, s_a);
      /* $E1AB LDA */ s_a = update_nz(0x40);
      /* $E1AD STA */ poke_zpg(0x3f, s_a);
      /* $E1AF RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe1b0: {
      CYCLES(0xe1b0, 6);
      /* $E1B0 LDA */ s_a = update_nz(0x7f);
      s_io_owed = 0; /* $E1B2 STA */ poke(0xe1b8, s_a);
      s_pc = 0xe1b5;
      break;
    }
    case 0xe1b5: {
      CYCLES(0xe1b5, 7);
      /* $E1B5 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe1b5);
                      push16(0xe1b7);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe1ba: {
      CYCLES(0xe1ba, 8);
      s_io_owed = 4; /* $E1BA LDA */ s_a = update_nz(peek(0xf46a));
      /* $E1BD CMP */ update_nz_inv_c(s_a - 0x20);
      /* $E1BF BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xe22e) : 0xe1c1;
      branchTarget = true;
      break;
    }
    case 0xe22e: {
      CYCLES(0xe22e, 8);
      s_io_owed = 2; /* $E22E DEC */ tmp16 = 0xe1b8, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E231 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe1b5) : 0xe233;
      branchTarget = true;
      break;
    }
    case 0xe233: {
      CYCLES(0xe233, 6);
      /* $E233 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe234: {
      CYCLES(0xe234, 17);
      /* $E234 LDA */ s_a = update_nz(0xff);
      s_io_owed = 11; /* $E236 STA */ poke(0xe002, s_a);
      /* $E239 LDX */ s_x = update_nz(peek_zpg(0x05));
      s_io_owed = 4; /* $E23B LDA */ s_a = update_nz(peek(0xe004 + s_x));
      s_io_owed = 0; /* $E23E STA */ poke(0xe244, s_a);
      s_pc = 0xe241;
      break;
    }
    case 0xe241: {
      CYCLES(0xe241, 7);
      /* $E241 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe241);
                      push16(0xe243);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe246: {
      CYCLES(0xe246, 10);
      s_io_owed = 6; /* $E246 LDA */ s_a = update_nz(peek(0xf46a));
      s_io_owed = 2; /* $E249 CMP */ update_nz_inv_c(s_a - peek(0xe03a));
      /* $E24C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe26c) : 0xe24e;
      branchTarget = true;
      break;
    }
    case 0xe26c: {
      CYCLES(0xe26c, 14);
      s_io_owed = 8; /* $E26C INC */ tmp16 = 0xe244, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 4; /* $E26F LDA */ s_a = update_nz(peek(0xe244));
      /* $E272 AND */ s_a = update_nz(s_a & 0x1f);
      /* $E274 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe241) : 0xe276;
      branchTarget = true;
      break;
    }
    case 0xe276: {
      CYCLES(0xe276, 6);
      /* $E276 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe291: {
      CYCLES(0xe291, 7);
      s_io_owed = 2; /* $E291 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xe293) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xe293;
        return true;
      }
      /* $E293 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe29f) : 0xe295;
      branchTarget = true;
      break;
    }
    case 0xe295: {
      CYCLES(0xe295, 4);
      /* $E295 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $E297 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe29c) : 0xe299;
      branchTarget = true;
      break;
    }
    case 0xe299: {
      CYCLES(0xe299, 3);
      /* $E299 JMP */ s_pc = 0xe458;
      branchTarget = true;
      break;
    }
    case 0xe29f: {
      CYCLES(0xe29f, 12);
      /* $E29F LDA */ s_a = update_nz(0x64);
      /* $E2A1 STA */ poke_zpg(0x60, s_a);
      /* $E2A3 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe2a3);
                      push16(0xe2a5);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe2e2: {
      CYCLES(0xe2e2, 6);
      /* $E2E2 LDX */ s_x = update_nz(0x03);
      s_io_owed = 0; /* $E2E4 STX */ poke(0xe2ea, s_x);
      s_pc = 0xe2e7;
      break;
    }
    case 0xe2e7: {
      CYCLES(0xe2e7, 7);
      /* $E2E7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe2e7);
                      push16(0xe2e9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe2ec: {
      CYCLES(0xe2ec, 4);
      /* $E2EC LDX */ s_x = update_nz(0x1f);
      /* $E2EE LDA */ s_a = update_nz(0x00);
      s_pc = 0xe2f0;
      break;
    }
    case 0xe2f0: {
      CYCLES(0xe2f0, 9);
      s_io_owed = 4; /* $E2F0 STA */ poke(0xe010 + s_x, s_a);
      /* $E2F3 DEX */ s_x = update_nz(s_x - 1);
      /* $E2F4 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe2f0) : 0xe2f6;
      branchTarget = true;
      break;
    }
    case 0xe2f6: {
      CYCLES(0xe2f6, 6);
      /* $E2F6 LDX */ s_x = update_nz(0x08);
      s_io_owed = 0; /* $E2F8 STX */ poke(0xe036, s_x);
      s_pc = 0xe2fb;
      break;
    }
    case 0xe2fb: {
      CYCLES(0xe2fb, 6);
      /* $E2FB LDA */ s_a = update_nz(0x00);
      s_io_owed = 0; /* $E2FD STA */ poke(0xe008, s_a);
      s_pc = 0xe300;
      break;
    }
    case 0xe300: {
      switch (select_variant_upper(s_sites_high_e300, 1, s_values_high_e300, s_bodies_high_e300, 2)) {
      case 193:
      CYCLES(0xe300, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E300 STA */ poke(peek16(0xe301), s_a);
      s_pc = 0xe303;
      break;
      case 487:
      CYCLES(0xe300, 12);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E300 LDX */ s_x = update_nz(peek(0xe301));
      /* $E302 STX */ poke_zpg(0x80, s_x);
      /* $E304 STX */ poke_zpg(0x8a, s_x);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E306 STX */ poke(peek16(0xe307), s_x);
      s_pc = 0xe309;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe303: {
      CYCLES(0xe303, 8);
      s_io_owed = 4; /* $E303 STA */ poke(0xe00c, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E306 STA */ poke(peek16(0xe307), s_a);
      s_pc = 0xe309;
      break;
    }
    case 0xe309: {
      switch (select_variant_upper(s_sites_high_e309, 1, s_values_high_e309, s_bodies_high_e309, 2)) {
      case 488:
      CYCLES(0xe309, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E309 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe309);
                      push16(0xe30b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 195:
      CYCLES(0xe309, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E309 LDA */ s_a = update_nz(peek(0xe30a));
      s_pc = 0xe30b;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe30b: {
      CYCLES(0xe30b, 4);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E30B STA */ poke(peek16(0xe30c), s_a);
      s_pc = 0xe30e;
      break;
    }
    case 0xe30e: {
      switch (select_variant_upper(s_sites_high_e30e, 1, s_values_high_e30e, s_bodies_high_e30e, 2)) {
      case 197:
      CYCLES(0xe30e, 12);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E30E LDA */ s_a = update_nz(peek(0xe30f));
      s_io_owed = 6; /* $E310 STA */ poke(0xe038, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E313 JSR */ push16(0xe315), s_pc = peek16(0xe314);
      branchTarget = true;
      break;
      case 489:
      CYCLES(0xe30e, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $E30E LDA */ s_a = update_nz(peek(peek16(0xe30f)));
      s_upper_rechecks++;
      if (upper_read_store(0xe311) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xe311;
        return true;
      }
      /* $E311 CMP */ update_nz_inv_c(s_a - 0x64);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E313 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xe315 + (int8_t)peek(0xe314))) : 0xe315;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe316: {
      CYCLES(0xe316, 6);
      s_io_owed = 2; /* $E316 LDX */ s_x = update_nz(peek(0xe002));
      /* $E319 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe323) : 0xe31b;
      branchTarget = true;
      break;
    }
    case 0xe31c: {
      if (ram_peek(0xe31c) != 0xa5) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_e31c, 1, s_values_high_e31c, s_bodies_high_e31c, 2)) {
      case 490:
      CYCLES(0xe31c, 18);
      /* $E31C LDA */ s_a = update_nz(peek_zpg(0x80));
      /* $E31E AND */ s_a = update_nz(s_a & 0xf0);
      /* $E320 STA */ poke_zpg(0x82, s_a);
      /* $E322 STX */ poke_zpg(0x80, s_x);
      /* $E324 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe324);
                      push16(0xe326);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 510:
      CYCLES(0xe31c, 8);
      /* $E31C LDA */ s_a = update_nz(peek_zpg(0x80));
      /* $E31E AND */ s_a = update_nz(s_a & 0xf0);
      /* $E320 STA */ poke_zpg(0x82, s_a);
      s_pc = 0xe322;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe323: {
      CYCLES(0xe323, 6);
      /* $E323 LDA */ s_a = update_nz(0x0b);
      s_io_owed = 0; /* $E325 STA */ poke(0xe03a, s_a);
      s_pc = 0xe328;
      break;
    }
    case 0xe328: {
      CYCLES(0xe328, 6);
      /* $E328 JSR */ push16(0xe32a), s_pc = 0xe234;
      branchTarget = true;
      break;
    }
    case 0xe32b: {
      switch (select_variant_upper(s_sites_high_e32b, 1, s_values_high_e32b, s_bodies_high_e32b, 2)) {
      case 491:
      CYCLES(0xe32b, 5);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E32B LDA */ s_a = update_nz(peek_zpg(peek(0xe32c)));
      /* $E32D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe35d) : 0xe32f;
      branchTarget = true;
      break;
      case 201:
      CYCLES(0xe32b, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 2; /* $E32B LDX */ s_x = update_nz(peek(peek16(0xe32c)));
      s_upper_rechecks++;
      if (upper_read_store(0xe32e) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xe32e;
        return true;
      }
      /* $E32E BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe33d) : 0xe330;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe32f: {
      CYCLES(0xe32f, 7);
      /* $E32F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe32f);
                      push16(0xe331);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe33d: {
      CYCLES(0xe33d, 12);
      s_io_owed = 6; /* $E33D INC */ tmp16 = 0xe03a, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $E340 JSR */ push16(0xe342), s_pc = 0xe234;
      branchTarget = true;
      break;
    }
    case 0xe343: {
      CYCLES(0xe343, 6);
      s_io_owed = 2; /* $E343 LDX */ s_x = update_nz(peek(0xe002));
      /* $E346 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe36f) : 0xe348;
      branchTarget = true;
      break;
    }
    case 0xe35d: {
      CYCLES(0xe35d, 18);
      /* $E35D LDA */ s_a = update_nz(0x02);
      // WARNING: performs self modification.
      s_io_owed = 12; /* $E35F STA */ poke(0xe3a4, s_a);
      /* $E362 LDA */ s_a = update_nz(0x01);
      /* $E364 STA */ poke_zpg(0x88, s_a);
      /* $E366 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe366);
                      push16(0xe368);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe36c: {
      if (ram_peek(0xe36c) != 0xa5) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_e36c, 1, s_values_high_e36c, s_bodies_high_e36c, 2)) {
      case 494:
      CYCLES(0xe36c, 5);
      /* $E36C LDA */ s_a = update_nz(peek_zpg(0x8a));
      /* $E36E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe383) : 0xe370;
      branchTarget = true;
      break;
      case 511:
      CYCLES(0xe36c, 3);
      /* $E36C LDA */ s_a = update_nz(peek_zpg(0x8a));
      s_pc = 0xe36e;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe36f: {
      CYCLES(0xe36f, 12);
      s_io_owed = 6; /* $E36F INC */ tmp16 = 0xe03a, poke(tmp16, update_nz(peek(tmp16) + 1));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E372 JSR */ push16(0xe374), s_pc = peek16(0xe373);
      branchTarget = true;
      break;
    }
    case 0xe370: {
      CYCLES(0xe370, 5);
      /* $E370 LDA */ s_a = update_nz(peek_zpg(0xf4));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E372 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xe374 + (int8_t)peek(0xe373))) : 0xe374;
      branchTarget = true;
      break;
    }
    case 0xe374: {
      CYCLES(0xe374, 18);
      // WARNING: performs self modification.
      s_io_owed = 12; /* $E374 INC */ tmp16 = 0xe3a4, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $E377 DEC */ tmp16 = 0x88, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $E379 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe379);
                      push16(0xe37b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe375: {
      CYCLES(0xe375, 6);
      s_io_owed = 2; /* $E375 LDX */ s_x = update_nz(peek(0xe002));
      /* $E378 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe3a1) : 0xe37a;
      branchTarget = true;
      break;
    }
    case 0xe383: {
      CYCLES(0xe383, 7);
      /* $E383 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe383);
                      push16(0xe385);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe3a1: {
      CYCLES(0xe3a1, 18);
      s_io_owed = 12; /* $E3A1 INC */ tmp16 = 0xe03a, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $E3A4 LDA */ s_a = update_nz(0x00);
      s_io_owed = 6; /* $E3A6 STA */ poke(0xe038, s_a);
      /* $E3A9 JSR */ push16(0xe3ab), s_pc = 0xe234;
      branchTarget = true;
      break;
    }
    case 0xe3ac: {
      CYCLES(0xe3ac, 6);
      s_io_owed = 2; /* $E3AC LDX */ s_x = update_nz(peek(0xe002));
      /* $E3AF BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe3b7) : 0xe3b1;
      branchTarget = true;
      break;
    }
    case 0xe3b1: {
      CYCLES(0xe3b1, 7);
      /* $E3B1 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe3b1);
                      push16(0xe3b3);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe3b7: {
      CYCLES(0xe3b7, 8);
      s_io_owed = 2; /* $E3B7 DEC */ tmp16 = 0xe036, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E3BA BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe3bf) : 0xe3bc;
      branchTarget = true;
      break;
    }
    case 0xe3bc: {
      CYCLES(0xe3bc, 3);
      /* $E3BC JMP */ s_pc = 0xe2fb;
      branchTarget = true;
      break;
    }
    case 0xe3bf: {
      CYCLES(0xe3bf, 11);
      /* $E3BF LDX */ s_x = update_nz(peek_zpg(0x05));
      s_io_owed = 4; /* $E3C1 LDA */ s_a = update_nz(peek(0xe004 + s_x));
      s_io_owed = 0; /* $E3C4 STA */ poke(0xe3ca, s_a);
      s_pc = 0xe3c7;
      break;
    }
    case 0xe3c7: {
      CYCLES(0xe3c7, 7);
      /* $E3C7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe3c7);
                      push16(0xe3c9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe3cc: {
      CYCLES(0xe3cc, 6);
      s_io_owed = 2; /* $E3CC LDA */ s_a = update_nz(peek(0xf46a));
      /* $E3CF BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe3d5) : 0xe3d1;
      branchTarget = true;
      break;
    }
    case 0xe3d5: {
      CYCLES(0xe3d5, 3);
      /* $E3D5 JMP */ s_pc = 0xe445;
      branchTarget = true;
      break;
    }
    case 0xe3e0: {
      CYCLES(0xe3e0, 16);
      /* $E3E0 LDX */ s_x = update_nz(peek_zpg(0x82));
      /* $E3E2 LDY */ s_y = update_nz(0x10);
      s_io_owed = 7; /* $E3E4 STX */ poke(0xe3ea, s_x);
      /* $E3E7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe3e7);
                      push16(0xe3e9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe3ec: {
      CYCLES(0xe3ec, 8);
      s_io_owed = 4; /* $E3EC LDA */ s_a = update_nz(peek(0xf47c));
      /* $E3EF CMP */ update_nz_inv_c(s_a - 0x64);
      /* $E3F1 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe455) : 0xe3f3;
      branchTarget = true;
      break;
    }
    case 0xe445: {
      CYCLES(0xe445, 7);
      /* $E445 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe445);
                      push16(0xe447);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe44b: {
      CYCLES(0xe44b, 14);
      s_io_owed = 8; /* $E44B INC */ tmp16 = 0xe3ca, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 4; /* $E44E LDA */ s_a = update_nz(peek(0xe3ca));
      /* $E451 AND */ s_a = update_nz(s_a & 0x1f);
      /* $E453 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe458) : 0xe455;
      branchTarget = true;
      break;
    }
    case 0xe455: {
      CYCLES(0xe455, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E455 JMP */ s_pc = peek16(0xe456);
      branchTarget = true;
      break;
    }
    case 0xe458: {
      switch (select_variant_upper(s_sites_high_e458, 1, s_values_high_e458, s_bodies_high_e458, 2)) {
      case 217:
      CYCLES(0xe458, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E458 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe458);
                      push16(0xe45a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 501:
      CYCLES(0xe458, 10);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E458 CLC */ s_status &= ~STATUS_C;
      /* $E459 LDA */ s_a = update_nz(peek_zpg(0x67));
      /* $E45B ADC */ tmp = peek_zpg(0x88), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $E45D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe49e) : 0xe45f;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe45c: {
      CYCLES(0xe45c, 6);
      s_io_owed = 0; /* $E45C DEC */ tmp16 = 0xe2ea, poke(tmp16, update_nz(peek(tmp16) - 1));
      s_pc = 0xe45f;
      break;
    }
    case 0xe45f: {
      CYCLES(0xe45f, 2);
      /* $E45F BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe464) : 0xe461;
      branchTarget = true;
      break;
    }
    case 0xe461: {
      CYCLES(0xe461, 3);
      /* $E461 JMP */ s_pc = 0xe2e7;
      branchTarget = true;
      break;
    }
    case 0xe464: {
      CYCLES(0xe464, 6);
      /* $E464 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe465: {
      CYCLES(0xe465, 35);
      s_io_owed = 31; /* $E465 LDA */ s_a = update_nz(peek(0xe090));
      /* $E468 TAX */ s_x = update_nz(s_a);
      /* $E469 ASL */ s_a = update_nzc(s_a << 1);
      /* $E46A ASL */ s_a = update_nzc(s_a << 1);
      /* $E46B ASL */ s_a = update_nzc(s_a << 1);
      /* $E46C ASL */ s_a = update_nzc(s_a << 1);
      s_io_owed = 17; /* $E46D ORA */ s_a = update_nz(s_a | peek(0xe092));
      s_io_owed = 13; /* $E470 STA */ poke(0xe55b, s_a);
      /* $E473 INX */ s_x = update_nz(s_x + 1);
      s_io_owed = 7; /* $E474 STX */ poke(0xe47a, s_x);
      /* $E477 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe477);
                      push16(0xe479);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe47c: {
      CYCLES(0xe47c, 32);
      s_io_owed = 28; /* $E47C LDA */ s_a = update_nz(peek(0xe092));
      /* $E47F ASL */ s_a = update_nzc(s_a << 1);
      /* $E480 TAX */ s_x = update_nz(s_a);
      s_io_owed = 20; /* $E481 LDA */ s_a = update_nz(peek(0xe070 + s_x));
      /* $E484 STA */ poke_zpg(0x58, s_a);
      s_io_owed = 13; /* $E486 LDA */ s_a = update_nz(peek(0xe071 + s_x));
      /* $E489 STA */ poke_zpg(0x59, s_a);
      s_io_owed = 6; /* $E48B LDX */ s_x = update_nz(peek(0xe094));
      s_io_owed = 2; /* $E48E LDY */ s_y = update_nz(peek(0xe08c + s_x));
      /* $E491 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe499) : 0xe493;
      branchTarget = true;
      break;
    }
    case 0xe493: {
      CYCLES(0xe493, 11);
      s_io_owed = 6; /* $E493 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xe495) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 6;
        s_remaining_cycles += 6;
        s_pc = 0xe495;
        return true;
      }
      s_io_owed = 2; /* $E495 STA */ poke(0xe0a0, s_a);
      /* $E498 INY */ s_y = update_nz(s_y + 1);
      s_pc = 0xe499;
      break;
    }
    case 0xe499: {
      CYCLES(0xe499, 9);
      s_io_owed = 4; /* $E499 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xe49b) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xe49b;
        return true;
      }
      s_io_owed = 0; /* $E49B STA */ poke(0xe55c, s_a);
      s_pc = 0xe49e;
      break;
    }
    case 0xe49e: {
      switch (select_variant_upper(s_sites_high_e49e, 1, s_values_high_e49e, s_bodies_high_e49e, 2)) {
      case 516:
      CYCLES(0xe49e, 40);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E49E INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 33; /* $E49F LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xe4a1) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 33;
        s_remaining_cycles += 33;
        s_pc = 0xe4a1;
        return true;
      }
      s_io_owed = 29; /* $E4A1 STA */ poke(0xe55e, s_a);
      /* $E4A4 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 22; /* $E4A5 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xe4a7) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 22;
        s_remaining_cycles += 22;
        s_pc = 0xe4a7;
        return true;
      }
      s_io_owed = 18; /* $E4A7 STA */ poke(0xe098, s_a);
      s_io_owed = 14; /* $E4AA LDX */ s_x = update_nz(peek(0xe096));
      s_io_owed = 10; /* $E4AD LDA */ s_a = update_nz(peek(0xe09c + s_x));
      s_io_owed = 6; /* $E4B0 STA */ poke(0xe09a, s_a);
      s_io_owed = 2; /* $E4B3 LDA */ s_a = update_nz(peek(0xe55c));
      /* $E4B6 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe4eb) : 0xe4b8;
      branchTarget = true;
      break;
      case 502:
      CYCLES(0xe49e, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E49E CMP */ update_nz_inv_c(s_a - peek(0xe49f));
      /* $E4A0 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe4af) : 0xe4a2;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe4af: {
      CYCLES(0xe4af, 4);
      /* $E4AF CMP */ update_nz_inv_c(s_a - 0x02);
      /* $E4B1 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe4c0) : 0xe4b3;
      branchTarget = true;
      break;
    }
    case 0xe4c0: {
      CYCLES(0xe4c0, 7);
      /* $E4C0 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe4c0);
                      push16(0xe4c2);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe4c4: {
      CYCLES(0xe4c4, 8);
      /* $E4C4 LDY */ s_y = update_nz(0x02);
      /* $E4C6 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe4eb: {
      CYCLES(0xe4eb, 3);
      /* $E4EB JMP */ s_pc = 0xe560;
      branchTarget = true;
      break;
    }
    case 0xe560: {
      CYCLES(0xe560, 6);
      /* $E560 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe561: {
      CYCLES(0xe561, 6);
      /* $E561 LDA */ s_a = update_nz(0x7f);
      s_io_owed = 0; /* $E563 STA */ poke(0xe569, s_a);
      s_pc = 0xe566;
      break;
    }
    case 0xe566: {
      CYCLES(0xe566, 7);
      /* $E566 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe566);
                      push16(0xe568);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe56b: {
      CYCLES(0xe56b, 6);
      s_io_owed = 2; /* $E56B LDA */ s_a = update_nz(peek(0xf460));
      /* $E56E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe58f) : 0xe570;
      branchTarget = true;
      break;
    }
    case 0xe570: {
      CYCLES(0xe570, 30);
      s_io_owed = 26; /* $E570 LDA */ s_a = update_nz(peek(0xf46d));
      s_io_owed = 22; /* $E573 STA */ poke(0xe096, s_a);
      s_io_owed = 18; /* $E576 LDA */ s_a = update_nz(peek(0xf46f));
      s_io_owed = 14; /* $E579 STA */ poke(0xe090, s_a);
      s_io_owed = 10; /* $E57C LDA */ s_a = update_nz(peek(0xf470));
      s_io_owed = 6; /* $E57F STA */ poke(0xe092, s_a);
      /* $E582 LDX */ s_x = update_nz(0x03);
      s_io_owed = 0; /* $E584 STX */ poke(0xe094, s_x);
      s_pc = 0xe587;
      break;
    }
    case 0xe587: {
      CYCLES(0xe587, 6);
      /* $E587 JSR */ push16(0xe589), s_pc = 0xe465;
      branchTarget = true;
      break;
    }
    case 0xe58a: {
      CYCLES(0xe58a, 8);
      s_io_owed = 2; /* $E58A DEC */ tmp16 = 0xe094, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E58D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe587) : 0xe58f;
      branchTarget = true;
      break;
    }
    case 0xe58f: {
      CYCLES(0xe58f, 8);
      s_io_owed = 2; /* $E58F DEC */ tmp16 = 0xe569, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E592 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe566) : 0xe594;
      branchTarget = true;
      break;
    }
    case 0xe594: {
      CYCLES(0xe594, 10);
      /* $E594 LDX */ s_x = update_nz(0x00);
      s_io_owed = 4; /* $E596 STX */ poke(0xe094, s_x);
      s_io_owed = 0; /* $E599 STX */ poke(0xe59f, s_x);
      s_pc = 0xe59c;
      break;
    }
    case 0xe59c: {
      CYCLES(0xe59c, 7);
      /* $E59C BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe59c);
                      push16(0xe59e);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe5a1: {
      CYCLES(0xe5a1, 8);
      s_io_owed = 4; /* $E5A1 LDA */ s_a = update_nz(peek(0xf47c));
      /* $E5A4 CMP */ update_nz_inv_c(s_a - 0x64);
      /* $E5A6 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe5c4) : 0xe5a8;
      branchTarget = true;
      break;
    }
    case 0xe5c4: {
      switch (select_variant_upper(s_sites_high_e5c4, 1, s_values_high_e5c4, s_bodies_high_e5c4, 2)) {
      case 229:
      CYCLES(0xe5c4, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E5C4 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe5c4);
                      push16(0xe5c6);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 506:
      CYCLES(0xe5c4, 16);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 11; /* $E5C4 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xe5c5)) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xe5c6) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 11;
        s_remaining_cycles += 11;
        s_pc = 0xe5c6;
        return true;
      }
      // WARNING: performs self modification.
      s_io_owed = 7; /* $E5C6 STA */ poke(0xe5dc, s_a);
      /* $E5C9 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe5c9);
                      push16(0xe5cb);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe5c8: {
      CYCLES(0xe5c8, 6);
      s_io_owed = 0; /* $E5C8 DEC */ tmp16 = 0xe59f, poke(tmp16, update_nz(peek(tmp16) - 1));
      s_pc = 0xe5cb;
      break;
    }
    case 0xe5cb: {
      CYCLES(0xe5cb, 2);
      /* $E5CB BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe59c) : 0xe5cd;
      branchTarget = true;
      break;
    }
    case 0xe5cd: {
      CYCLES(0xe5cd, 6);
      /* $E5CD RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe5ce: {
      CYCLES(0xe5ce, 6);
      /* $E5CE LDX */ s_x = update_nz(0x0f);
      s_io_owed = 0; /* $E5D0 STX */ poke(0xe5d6, s_x);
      s_pc = 0xe5d3;
      break;
    }
    case 0xe5d3: {
      CYCLES(0xe5d3, 7);
      /* $E5D3 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe5d3);
                      push16(0xe5d5);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe5d8: {
      CYCLES(0xe5d8, 8);
      s_io_owed = 4; /* $E5D8 LDA */ s_a = update_nz(peek(0xf410));
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E5DB STA */ poke(peek16(0xe5dc), s_a);
      s_pc = 0xe5de;
      break;
    }
    case 0xe5de: {
      if (ram_peek(0xe5de) != 0xad) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_e5de, 1, s_values_high_e5de, s_bodies_high_e5de, 2)) {
      case 236:
      CYCLES(0xe5de, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $E5DE LDA */ s_a = update_nz(peek(peek16(0xe5df)));
      s_upper_rechecks++;
      if (upper_read_store(0xe5e1) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xe5e1;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E5E1 STA */ poke(peek16(0xe5e2), s_a);
      s_pc = 0xe5e4;
      break;
      case 507:
      CYCLES(0xe5de, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $E5DE LDA */ s_a = update_nz(peek(peek16(0xe5df)));
      s_upper_rechecks++;
      if (upper_read_store(0xe5e1) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xe5e1;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E5E1 CMP */ update_nz_inv_c(s_a - peek(0xe5e2));
      /* $E5E3 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xe5e8) : 0xe5e5;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe5e4: {
      CYCLES(0xe5e4, 8);
      s_io_owed = 4; /* $E5E4 LDA */ s_a = update_nz(peek(0xf412));
      s_io_owed = 0; /* $E5E7 STA */ poke(0xf416, s_a);
      s_pc = 0xe5ea;
      break;
    }
    case 0xe5e5: {
      CYCLES(0xe5e5, 3);
      /* $E5E5 JMP */ s_pc = 0xe8f7;
      branchTarget = true;
      break;
    }
    case 0xe5ea: {
      CYCLES(0xe5ea, 15);
      s_io_owed = 11; /* $E5EA LDA */ s_a = update_nz(peek(0xf413));
      s_io_owed = 7; /* $E5ED STA */ poke(0xf417, s_a);
      /* $E5F0 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe5f0);
                      push16(0xe5f2);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe5f4: {
      CYCLES(0xe5f4, 8);
      s_io_owed = 2; /* $E5F4 DEC */ tmp16 = 0xe5d6, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E5F7 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe5d3) : 0xe5f9;
      branchTarget = true;
      break;
    }
    case 0xe5f9: {
      CYCLES(0xe5f9, 2);
      /* $E5F9 LDY */ s_y = update_nz(0x0c);
      s_pc = 0xe5fb;
      break;
    }
    case 0xe5fb: {
      CYCLES(0xe5fb, 6);
      /* $E5FB LDX */ s_x = update_nz(0x0f);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $E5FD STX */ poke(0xe603, s_x);
      s_pc = 0xe600;
      break;
    }
    case 0xe600: {
      switch (select_variant_upper(s_sites_high_e600, 1, s_values_high_e600, s_bodies_high_e600, 2)) {
      case 242:
      CYCLES(0xe600, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E600 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe600);
                      push16(0xe602);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 85:
      CYCLES(0xe600, 5);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E600 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xe601)) + s_y));
      s_pc = 0xe602;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe602: {
      CYCLES(0xe602, 2);
      // WARNING: operand self modification.
      /* $E602 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xe604 + (int8_t)peek(0xe603))) : 0xe604;
      branchTarget = true;
      break;
    }
    case 0xe604: {
      CYCLES(0xe604, 4);
      /* $E604 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $E606 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe60b) : 0xe608;
      branchTarget = true;
      break;
    }
    case 0xe60b: {
      CYCLES(0xe60b, 7);
      /* $E60B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe60b);
                      push16(0xe60d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe619: {
      if (ram_peek(0xe619) != 0xa5) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_e619, 1, s_values_high_e619, s_bodies_high_e619, 2)) {
      case 88:
      CYCLES(0xe619, 5);
      /* $E619 LDA */ s_a = update_nz(peek_zpg(0x04));
      /* $E61B BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe620) : 0xe61d;
      branchTarget = true;
      break;
      case 243:
      CYCLES(0xe619, 3);
      /* $E619 LDA */ s_a = update_nz(peek_zpg(0x04));
      s_pc = 0xe61b;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe61c: {
      CYCLES(0xe61c, 6);
      s_io_owed = 2; /* $E61C LDA */ s_a = update_nz(peek(0xf412));
      /* $E61F CMP */ update_nz_inv_c(s_a - 0x2b);
      s_pc = 0xe621;
      break;
    }
    case 0xe61d: {
      CYCLES(0xe61d, 3);
      /* $E61D JMP */ s_pc = 0xe69d;
      branchTarget = true;
      break;
    }
    case 0xe620: {
      CYCLES(0xe620, 6);
      /* $E620 LDA */ s_a = update_nz(0x03);
      s_io_owed = 0; /* $E622 STA */ poke(0xe010, s_a);
      s_pc = 0xe625;
      break;
    }
    case 0xe621: {
      CYCLES(0xe621, 2);
      /* $E621 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xe632) : 0xe623;
      branchTarget = true;
      break;
    }
    case 0xe625: {
      CYCLES(0xe625, 7);
      /* $E625 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe625);
                      push16(0xe627);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe632: {
      CYCLES(0xe632, 7);
      /* $E632 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe632);
                      push16(0xe634);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe636: {
      CYCLES(0xe636, 8);
      // WARNING: performs self modification.
      s_io_owed = 2; /* $E636 DEC */ tmp16 = 0xe603, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E639 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe600) : 0xe63b;
      branchTarget = true;
      break;
    }
    case 0xe63b: {
      CYCLES(0xe63b, 4);
      /* $E63B CPY */ update_nz_inv_c(s_y - 0x09);
      /* $E63D BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xe675) : 0xe63f;
      branchTarget = true;
      break;
    }
    case 0xe63c: {
      CYCLES(0xe63c, 6);
      /* $E63C JSR */ push16(0xe63e), s_pc = 0xe692;
      branchTarget = true;
      break;
    }
    case 0xe63f: {
      CYCLES(0xe63f, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E63F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe63f);
                      push16(0xe641);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe646: {
      CYCLES(0xe646, 5);
      /* $E646 LDA */ s_a = update_nz(peek_zpg(0xf7));
      /* $E648 AND */ s_a = update_nz(s_a & 0x0f);
      s_pc = 0xe64a;
      break;
    }
    case 0xe64a: {
      switch (select_variant_upper(s_sites_high_e64a, 1, s_values_high_e64a, s_bodies_high_e64a, 2)) {
      case 93:
      CYCLES(0xe64a, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E64A JSR */ push16(0xe64c), s_pc = peek16(0xe64b);
      branchTarget = true;
      break;
      case 250:
      CYCLES(0xe64a, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E64A STA */ poke(peek16(0xe64b), s_a);
      s_pc = 0xe64d;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe64d: {
      switch (select_variant_upper(s_sites_high_e64d, 1, s_values_high_e64d, s_bodies_high_e64d, 2)) {
      case 251:
      CYCLES(0xe64d, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E64D STA */ poke(peek16(0xe64e), s_a);
      s_pc = 0xe650;
      break;
      case 94:
      CYCLES(0xe64d, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E64D DEC */ tmp16 = peek16(0xe64e), poke(tmp16, update_nz(peek(tmp16) - 1));
      s_pc = 0xe650;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe650: {
      switch (select_variant_upper(s_sites_high_e650, 1, s_values_high_e650, s_bodies_high_e650, 2)) {
      case 252:
      CYCLES(0xe650, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E650 LDA */ s_a = update_nz(peek_zpg(peek(0xe651)));
      s_pc = 0xe652;
      break;
      case 95:
      CYCLES(0xe650, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E650 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xe652 + (int8_t)peek(0xe651))) : 0xe652;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe652: {
      switch (select_variant_upper(s_sites_high_e652, 1, s_values_high_e652, s_bodies_high_e652, 2)) {
      case 253:
      CYCLES(0xe652, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E652 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe652);
                      push16(0xe654);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 96:
      CYCLES(0xe652, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E652 INC */ tmp16 = peek16(0xe653), poke(tmp16, update_nz(peek(tmp16) + 1));
      s_pc = 0xe655;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe655: {
      CYCLES(0xe655, 7);
      /* $E655 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe655);
                      push16(0xe657);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe656: {
      CYCLES(0xe656, 19);
      s_io_owed = 15; /* $E656 LDX */ s_x = update_nz(peek(0x921c));
      /* $E659 INX */ s_x = update_nz(s_x + 1);
      /* $E65A INX */ s_x = update_nz(s_x + 1);
      s_io_owed = 7; /* $E65B STX */ poke(0xe662, s_x);
      /* $E65E BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe65e);
                      push16(0xe660);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe666: {
      CYCLES(0xe666, 4);
      /* $E666 CMP */ update_nz_inv_c(s_a - 0x59);
      /* $E668 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xe675) : 0xe66a;
      branchTarget = true;
      break;
    }
    case 0xe675: {
      CYCLES(0xe675, 4);
      /* $E675 DEY */ s_y = update_nz(s_y - 1);
      /* $E676 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe5fb) : 0xe678;
      branchTarget = true;
      break;
    }
    case 0xe678: {
      CYCLES(0xe678, 6);
      /* $E678 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe679: {
      CYCLES(0xe679, 30);
      /* $E679 LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $E67B ASL */ s_a = update_nzc(s_a << 1);
      /* $E67C ASL */ s_a = update_nzc(s_a << 1);
      /* $E67D TAX */ s_x = update_nz(s_a);
      s_io_owed = 17; /* $E67E LDA */ s_a = update_nz(peek(0xf1bc + s_x));
      s_io_owed = 12; /* $E681 STA */ poke(0xf20c + s_x, s_a);
      /* $E684 STA */ poke_zpg(0x80, s_a);
      s_io_owed = 5; /* $E686 LDA */ s_a = update_nz(peek(0xf1bd + s_x));
      s_io_owed = 0; /* $E689 STA */ poke(0xf20d + s_x, s_a);
      s_pc = 0xe68c;
      break;
    }
    case 0xe68c: {
      switch (select_variant_upper(s_sites_high_e68c, 1, s_values_high_e68c, s_bodies_high_e68c, 2)) {
      case 259:
      CYCLES(0xe68c, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E68C STA */ poke_zpg(peek(0xe68d), s_a);
      s_pc = 0xe68e;
      break;
      case 98:
      CYCLES(0xe68c, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E68C INC */ tmp16 = peek16(0xe68d), poke(tmp16, update_nz(peek(tmp16) + 1));
      s_pc = 0xe68f;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe68e: {
      CYCLES(0xe68e, 9);
      s_io_owed = 5; /* $E68E LDA */ s_a = update_nz(peek(0xf1be + s_x));
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E691 STA */ poke(peek16(0xe692) + s_x, s_a);
      s_pc = 0xe694;
      break;
    }
    case 0xe68f: {
      CYCLES(0xe68f, 8);
      /* $E68F LDY */ s_y = update_nz(0x02);
      // WARNING: operand self modification.
      /* $E691 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe692: {
      CYCLES(0xe692, 4);
      /* $E692 LDX */ s_x = update_nz(0x00);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E694 LDY */ s_y = update_nz(peek(0xe695));
      s_pc = 0xe696;
      break;
    }
    case 0xe694: {
      CYCLES(0xe694, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E694 STA */ poke_zpg(peek(0xe695), s_a);
      s_pc = 0xe696;
      break;
    }
    case 0xe696: {
      switch (select_variant_upper(s_sites_high_e696, 1, s_values_high_e696, s_bodies_high_e696, 2)) {
      case 101:
      CYCLES(0xe696, 4);
      // WARNING: operand self modification.
      /* $E696 DEY */ s_y = update_nz(s_y - 1);
      /* $E697 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe696) : 0xe699;
      branchTarget = true;
      break;
      case 262:
      CYCLES(0xe696, 4);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E696 LDA */ s_a = update_nz(peek(peek16(0xe697) + s_x));
      s_pc = 0xe699;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe699: {
      switch (select_variant_upper(s_sites_high_e699, 1, s_values_high_e699, s_bodies_high_e699, 2)) {
      case 263:
      CYCLES(0xe699, 5);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $E699 STA */ poke(peek16(0xe69a) + s_x, s_a);
      s_pc = 0xe69c;
      break;
      case 102:
      CYCLES(0xe699, 4);
      // WARNING: operand self modification.
      /* $E699 DEX */ s_x = update_nz(s_x - 1);
      /* $E69A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe696) : 0xe69c;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe69c: {
      switch (select_variant_upper(s_sites_high_e69c, 1, s_values_high_e69c, s_bodies_high_e69c, 2)) {
      case 103:
      CYCLES(0xe69c, 6);
      // WARNING: operand self modification.
      /* $E69C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 264:
      CYCLES(0xe69c, 3);
      // WARNING: operand self modification.
      /* $E69C STA */ poke_zpg(peek(0xe69d), s_a);
      s_pc = 0xe69e;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe69d: {
      CYCLES(0xe69d, 7);
      /* $E69D BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe69d);
                      push16(0xe69f);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe69e: {
      CYCLES(0xe69e, 6);
      /* $E69E RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe69f: {
      CYCLES(0xe69f, 6);
      /* $E69F LDX */ s_x = update_nz(0x09);
      s_io_owed = 0; /* $E6A1 STX */ poke(0xe6a7, s_x);
      s_pc = 0xe6a4;
      break;
    }
    case 0xe6a4: {
      CYCLES(0xe6a4, 7);
      /* $E6A4 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe6a4);
                      push16(0xe6a6);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe6a9: {
      CYCLES(0xe6a9, 42);
      /* $E6A9 LDA */ s_a = update_nz(0x00);
      /* $E6AB STA */ poke_zpg(0x84, s_a);
      /* $E6AD STA */ poke_zpg(0x85, s_a);
      /* $E6AF STA */ poke_zpg(0x86, s_a);
      /* $E6B1 STA */ poke_zpg(0x87, s_a);
      /* $E6B3 LDA */ s_a = update_nz(0x7f);
      /* $E6B5 STA */ poke_zpg(0x88, s_a);
      /* $E6B7 LDA */ s_a = update_nz(0xff);
      /* $E6B9 STA */ poke_zpg(0x89, s_a);
      /* $E6BB STA */ poke_zpg(0x8a, s_a);
      /* $E6BD STA */ poke_zpg(0x8b, s_a);
      /* $E6BF STA */ poke_zpg(0x8c, s_a);
      /* $E6C1 STA */ poke_zpg(0x8d, s_a);
      /* $E6C3 LDX */ s_x = update_nz(0x03);
      s_io_owed = 0; /* $E6C5 STX */ poke(0xe6cb, s_x);
      s_pc = 0xe6c8;
      break;
    }
    case 0xe6c8: {
      CYCLES(0xe6c8, 7);
      /* $E6C8 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe6c8);
                      push16(0xe6ca);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe6c9: {
      CYCLES(0xe6c9, 2);
      /* $E6C9 LDY */ s_y = update_nz(0x01);
      s_pc = 0xe6cb;
      break;
    }
    case 0xe6cb: {
      CYCLES(0xe6cb, 5);
      // WARNING: opcode self modification.
      s_io_owed = 0; /* $E6CB LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_pc = 0xe6cd;
      break;
    }
    case 0xe6cd: {
      switch (select_variant_upper(s_sites_high_e6cd, 1, s_values_high_e6cd, s_bodies_high_e6cd, 2)) {
      case 270:
      CYCLES(0xe6cd, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E6CD LDA */ s_a = update_nz(peek_zpg(peek(0xe6ce)));
      s_pc = 0xe6cf;
      break;
      case 480:
      CYCLES(0xe6cd, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E6CD BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xe6cf + (int8_t)peek(0xe6ce))) : 0xe6cf;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe6cf: {
      switch (select_variant_upper(s_sites_high_e6cf, 1, s_values_high_e6cf, s_bodies_high_e6cf, 2)) {
      case 481:
      CYCLES(0xe6cf, 7);
      // WARNING: operand self modification.
      /* $E6CF BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe6cf);
                      push16(0xe6d1);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 271:
      CYCLES(0xe6cf, 4);
      // WARNING: operand self modification.
      /* $E6CF ASL */ s_a = update_nzc(s_a << 1);
      /* $E6D0 TAX */ s_x = update_nz(s_a);
      s_pc = 0xe6d1;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe6d1: {
      CYCLES(0xe6d1, 12);
      /* $E6D1 SEC */ s_status |= STATUS_C;
      s_io_owed = 6; /* $E6D2 LDA */ s_a = update_nz(peek(0xf029 + s_x));
      s_io_owed = 2; /* $E6D5 SBC */ tmp = peek(0xf107 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $E6D8 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe6e2) : 0xe6da;
      branchTarget = true;
      break;
    }
    case 0xe6da: {
      CYCLES(0xe6da, 10);
      s_io_owed = 6; /* $E6DA LDA */ s_a = update_nz(peek(0xf028 + s_x));
      s_io_owed = 2; /* $E6DD SBC */ tmp = peek(0xf106 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $E6E0 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe735) : 0xe6e2;
      branchTarget = true;
      break;
    }
    case 0xe6e8: {
      CYCLES(0xe6e8, 8);
      /* $E6E8 LDY */ s_y = update_nz(0x02);
      /* $E6EA RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe735: {
      CYCLES(0xe735, 7);
      /* $E735 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe735);
                      push16(0xe737);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe739: {
      CYCLES(0xe739, 8);
      s_io_owed = 2; /* $E739 DEC */ tmp16 = 0xe6cb, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E73C BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe741) : 0xe73e;
      branchTarget = true;
      break;
    }
    case 0xe73e: {
      CYCLES(0xe73e, 3);
      /* $E73E JMP */ s_pc = 0xe6c8;
      branchTarget = true;
      break;
    }
    case 0xe741: {
      CYCLES(0xe741, 6);
      /* $E741 LDX */ s_x = update_nz(0x0f);
      s_io_owed = 0; /* $E743 STX */ poke(0xe749, s_x);
      s_pc = 0xe746;
      break;
    }
    case 0xe746: {
      CYCLES(0xe746, 7);
      /* $E746 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe746);
                      push16(0xe748);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe74b: {
      CYCLES(0xe74b, 2);
      /* $E74B LDY */ s_y = update_nz(0x03);
      s_pc = 0xe74d;
      break;
    }
    case 0xe74d: {
      CYCLES(0xe74d, 9);
      s_io_owed = 5; /* $E74D LDA */ s_a = update_nz(peek(0xf43c + s_y));
      /* $E750 CMP */ update_nz_inv_c(s_a - peek_zpg(0x0b));
      /* $E752 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe776) : 0xe754;
      branchTarget = true;
      break;
    }
    case 0xe754: {
      CYCLES(0xe754, 5);
      /* $E754 LDX */ s_x = update_nz(peek_zpg(0x8d));
      /* $E756 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe765) : 0xe758;
      branchTarget = true;
      break;
    }
    case 0xe765: {
      CYCLES(0xe765, 5);
      /* $E765 LDX */ s_x = update_nz(peek_zpg(0x8c));
      /* $E767 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe776) : 0xe769;
      branchTarget = true;
      break;
    }
    case 0xe776: {
      CYCLES(0xe776, 4);
      /* $E776 DEY */ s_y = update_nz(s_y - 1);
      /* $E777 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe74d) : 0xe779;
      branchTarget = true;
      break;
    }
    case 0xe779: {
      CYCLES(0xe779, 7);
      /* $E779 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe779);
                      push16(0xe77b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe77d: {
      CYCLES(0xe77d, 8);
      s_io_owed = 2; /* $E77D DEC */ tmp16 = 0xe749, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E780 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe746) : 0xe782;
      branchTarget = true;
      break;
    }
    case 0xe782: {
      CYCLES(0xe782, 7);
      /* $E782 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe782);
                      push16(0xe784);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe786: {
      CYCLES(0xe786, 14);
      s_io_owed = 8; /* $E786 INC */ tmp16 = 0xe6a7, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 4; /* $E789 LDA */ s_a = update_nz(peek(0xe6a7));
      /* $E78C CMP */ update_nz_inv_c(s_a - 0x1c);
      /* $E78E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe793) : 0xe790;
      branchTarget = true;
      break;
    }
    case 0xe790: {
      CYCLES(0xe790, 3);
      /* $E790 JMP */ s_pc = 0xe6a4;
      branchTarget = true;
      break;
    }
    case 0xe793: {
      CYCLES(0xe793, 6);
      /* $E793 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe794: {
      CYCLES(0xe794, 6);
      /* $E794 LDX */ s_x = update_nz(0x09);
      s_io_owed = 0; /* $E796 STX */ poke(0xe79c, s_x);
      s_pc = 0xe799;
      break;
    }
    case 0xe799: {
      CYCLES(0xe799, 7);
      /* $E799 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe799);
                      push16(0xe79b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe79e: {
      CYCLES(0xe79e, 6);
      /* $E79E LDX */ s_x = update_nz(0x03);
      s_io_owed = 0; /* $E7A0 STX */ poke(0xe7a6, s_x);
      s_pc = 0xe7a3;
      break;
    }
    case 0xe7a3: {
      CYCLES(0xe7a3, 7);
      /* $E7A3 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe7a3);
                      push16(0xe7a5);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe7a8: {
      CYCLES(0xe7a8, 6);
      /* $E7A8 JSR */ push16(0xe7aa), s_pc = 0xe679;
      branchTarget = true;
      break;
    }
    case 0xe7ab: {
      CYCLES(0xe7ab, 4);
      /* $E7AB LDA */ s_a = update_nz(0x00);
      /* $E7AD LDX */ s_x = update_nz(0x09);
      s_pc = 0xe7af;
      break;
    }
    case 0xe7af: {
      CYCLES(0xe7af, 8);
      /* $E7AF STA */ poke_zpg((uint8_t)(0x84 + s_x), s_a);
      /* $E7B1 DEX */ s_x = update_nz(s_x - 1);
      /* $E7B2 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe7af) : 0xe7b4;
      branchTarget = true;
      break;
    }
    case 0xe7b4: {
      CYCLES(0xe7b4, 6);
      /* $E7B4 LDX */ s_x = update_nz(0x0f);
      s_io_owed = 0; /* $E7B6 STX */ poke(0xe7bc, s_x);
      s_pc = 0xe7b9;
      break;
    }
    case 0xe7b9: {
      CYCLES(0xe7b9, 7);
      /* $E7B9 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe7b9);
                      push16(0xe7bb);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe7be: {
      CYCLES(0xe7be, 2);
      /* $E7BE LDY */ s_y = update_nz(0x03);
      s_pc = 0xe7c0;
      break;
    }
    case 0xe7c0: {
      CYCLES(0xe7c0, 9);
      s_io_owed = 5; /* $E7C0 LDA */ s_a = update_nz(peek(0xf43c + s_y));
      /* $E7C3 CMP */ update_nz_inv_c(s_a - peek_zpg(0x0b));
      /* $E7C5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe7fe) : 0xe7c7;
      branchTarget = true;
      break;
    }
    case 0xe7c7: {
      CYCLES(0xe7c7, 27);
      /* $E7C7 LDX */ s_x = update_nz(peek_zpg(0x05));
      /* $E7C9 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 18; /* $E7CA LDA */ s_a = update_nz(peek(0xf438 + s_x));
      /* $E7CD ADC */ tmp = peek_zpg(0x8c), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $E7CF STA */ poke_zpg(0x8c, s_a);
      /* $E7D1 INC */ tmp16 = 0x8d, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $E7D3 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe7d3);
                      push16(0xe7d5);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe7fe: {
      CYCLES(0xe7fe, 4);
      /* $E7FE DEY */ s_y = update_nz(s_y - 1);
      /* $E7FF BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe7c0) : 0xe801;
      branchTarget = true;
      break;
    }
    case 0xe801: {
      CYCLES(0xe801, 7);
      /* $E801 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe801);
                      push16(0xe803);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe805: {
      CYCLES(0xe805, 8);
      s_io_owed = 2; /* $E805 DEC */ tmp16 = 0xe7bc, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E808 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe7b9) : 0xe80a;
      branchTarget = true;
      break;
    }
    case 0xe80a: {
      CYCLES(0xe80a, 17);
      /* $E80A LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $E80C ASL */ s_a = update_nzc(s_a << 1);
      /* $E80D TAX */ s_x = update_nz(s_a);
      s_io_owed = 6; /* $E80E LDA */ s_a = update_nz(peek(0xf028 + s_x));
      s_io_owed = 2; /* $E811 CMP */ update_nz_inv_c(s_a - peek(0xf106 + s_x));
      /* $E814 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe821) : 0xe816;
      branchTarget = true;
      break;
    }
    case 0xe816: {
      CYCLES(0xe816, 10);
      s_io_owed = 6; /* $E816 LDA */ s_a = update_nz(peek(0xf029 + s_x));
      s_io_owed = 2; /* $E819 CMP */ update_nz_inv_c(s_a - peek(0xf107 + s_x));
      /* $E81C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe821) : 0xe81e;
      branchTarget = true;
      break;
    }
    case 0xe81e: {
      CYCLES(0xe81e, 3);
      /* $E81E JMP */ s_pc = 0xe911;
      branchTarget = true;
      break;
    }
    case 0xe8f7: {
      CYCLES(0xe8f7, 8);
      /* $E8F7 LDY */ s_y = update_nz(0x02);
      /* $E8F9 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe911: {
      CYCLES(0xe911, 24);
      /* $E911 LDA */ s_a = update_nz(0x00);
      /* $E913 LDX */ s_x = update_nz(peek_zpg(0x0b));
      s_io_owed = 14; /* $E915 STA */ poke(0xf1c3 + s_x, s_a);
      s_io_owed = 7; /* $E918 INC */ tmp16 = 0xf1c3 + s_x, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $E91B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe91b);
                      push16(0xe91d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe91f: {
      CYCLES(0xe91f, 8);
      s_io_owed = 2; /* $E91F DEC */ tmp16 = 0xe7a6, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E922 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xe927) : 0xe924;
      branchTarget = true;
      break;
    }
    case 0xe924: {
      CYCLES(0xe924, 3);
      /* $E924 JMP */ s_pc = 0xe7a3;
      branchTarget = true;
      break;
    }
    case 0xe927: {
      CYCLES(0xe927, 7);
      /* $E927 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe927);
                      push16(0xe929);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe92b: {
      CYCLES(0xe92b, 14);
      s_io_owed = 8; /* $E92B INC */ tmp16 = 0xe79c, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 4; /* $E92E LDA */ s_a = update_nz(peek(0xe79c));
      /* $E931 CMP */ update_nz_inv_c(s_a - 0x1c);
      /* $E933 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe938) : 0xe935;
      branchTarget = true;
      break;
    }
    case 0xe932: {
      CYCLES(0xe932, 7);
      s_io_owed = 2; /* $E932 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xe934) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xe934;
        return true;
      }
      /* $E934 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe96c) : 0xe936;
      branchTarget = true;
      break;
    }
    case 0xe935: {
      CYCLES(0xe935, 3);
      /* $E935 JMP */ s_pc = 0xe799;
      branchTarget = true;
      break;
    }
    case 0xe936: {
      CYCLES(0xe936, 7);
      /* $E936 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe936);
                      push16(0xe938);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe938: {
      CYCLES(0xe938, 6);
      /* $E938 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe939: {
      CYCLES(0xe939, 6);
      /* $E939 LDX */ s_x = update_nz(0x09);
      s_io_owed = 0; /* $E93B STX */ poke(0xe941, s_x);
      s_pc = 0xe93e;
      break;
    }
    case 0xe93e: {
      CYCLES(0xe93e, 7);
      /* $E93E BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe93e);
                      push16(0xe940);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe943: {
      CYCLES(0xe943, 4);
      /* $E943 LDX */ s_x = update_nz(0x0b);
      /* $E945 LDA */ s_a = update_nz(0x00);
      s_pc = 0xe947;
      break;
    }
    case 0xe947: {
      CYCLES(0xe947, 8);
      /* $E947 STA */ poke_zpg((uint8_t)(0x80 + s_x), s_a);
      /* $E949 DEX */ s_x = update_nz(s_x - 1);
      /* $E94A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe947) : 0xe94c;
      branchTarget = true;
      break;
    }
    case 0xe94c: {
      CYCLES(0xe94c, 6);
      /* $E94C LDX */ s_x = update_nz(0x0f);
      s_io_owed = 0; /* $E94E STX */ poke(0xe954, s_x);
      s_pc = 0xe951;
      break;
    }
    case 0xe951: {
      CYCLES(0xe951, 7);
      /* $E951 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe951);
                      push16(0xe953);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe956: {
      CYCLES(0xe956, 2);
      /* $E956 LDY */ s_y = update_nz(0x03);
      s_pc = 0xe958;
      break;
    }
    case 0xe958: {
      CYCLES(0xe958, 9);
      s_io_owed = 5; /* $E958 LDA */ s_a = update_nz(peek(0xf43c + s_y));
      /* $E95B CMP */ update_nz_inv_c(s_a - peek_zpg(0x0b));
      /* $E95D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe97d) : 0xe95f;
      branchTarget = true;
      break;
    }
    case 0xe95f: {
      CYCLES(0xe95f, 12);
      /* $E95F INC */ tmp16 = 0x88, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $E961 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe961);
                      push16(0xe963);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe969: {
      CYCLES(0xe969, 8);
      /* $E969 LDY */ s_y = update_nz(0x02);
      /* $E96B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe96c: {
      CYCLES(0xe96c, 5);
      /* $E96C LDX */ s_x = update_nz(peek_zpg(0x67));
      /* $E96E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xe977) : 0xe970;
      branchTarget = true;
      break;
    }
    case 0xe970: {
      CYCLES(0xe970, 7);
      /* $E970 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe970);
                      push16(0xe972);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe974: {
      CYCLES(0xe974, 8);
      /* $E974 LDY */ s_y = update_nz(0x02);
      /* $E976 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xe97d: {
      CYCLES(0xe97d, 4);
      /* $E97D DEY */ s_y = update_nz(s_y - 1);
      /* $E97E BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe958) : 0xe980;
      branchTarget = true;
      break;
    }
    case 0xe980: {
      CYCLES(0xe980, 8);
      s_io_owed = 2; /* $E980 DEC */ tmp16 = 0xe954, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $E983 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe951) : 0xe985;
      branchTarget = true;
      break;
    }
    case 0xe985: {
      CYCLES(0xe985, 7);
      /* $E985 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe985);
                      push16(0xe987);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe9b0: {
      CYCLES(0xe9b0, 4);
      /* $E9B0 LDX */ s_x = update_nz(0x0b);
      /* $E9B2 LDA */ s_a = update_nz(0x00);
      s_pc = 0xe9b4;
      break;
    }
    case 0xe9b4: {
      CYCLES(0xe9b4, 8);
      /* $E9B4 STA */ poke_zpg((uint8_t)(0x8c + s_x), s_a);
      /* $E9B6 DEX */ s_x = update_nz(s_x - 1);
      /* $E9B7 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe9b4) : 0xe9b9;
      branchTarget = true;
      break;
    }
    case 0xe9b9: {
      CYCLES(0xe9b9, 6);
      /* $E9B9 LDX */ s_x = update_nz(0x03);
      s_io_owed = 0; /* $E9BB STX */ poke(0xe9c1, s_x);
      s_pc = 0xe9be;
      break;
    }
    case 0xe9be: {
      CYCLES(0xe9be, 7);
      /* $E9BE BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe9be);
                      push16(0xe9c0);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe9c3: {
      CYCLES(0xe9c3, 9);
      /* $E9C3 LDX */ s_x = update_nz(peek_zpg(0x0b));
      s_io_owed = 2; /* $E9C5 LDA */ s_a = update_nz(peek(0xf1c3 + s_x));
      /* $E9C8 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xe9fb) : 0xe9ca;
      branchTarget = true;
      break;
    }
    case 0xe9ca: {
      CYCLES(0xe9ca, 14);
      s_io_owed = 7; /* $E9CA DEC */ tmp16 = 0xf1c3 + s_x, poke(tmp16, update_nz(peek(tmp16) - 1));
      s_io_owed = 3; /* $E9CD LDA */ s_a = update_nz(peek(0xf1c3 + s_x));
      /* $E9D0 STA */ poke_zpg(0x90, s_a);
      s_pc = 0xe9d2;
      break;
    }
    case 0xe9d2: {
      switch (select_variant_upper(s_sites_high_e9d2, 1, s_values_high_e9d2, s_bodies_high_e9d2, 2)) {
      case 333:
      CYCLES(0xe9d2, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E9D2 LDA */ s_a = update_nz(peek_zpg(peek(0xe9d3)));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E9D4 ASL */ s_a = update_nzc(s_a << 1);
      /* $E9D5 TAX */ s_x = update_nz(s_a);
      s_pc = 0xe9d6;
      break;
      case 21:
      CYCLES(0xe9d2, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 2; /* $E9D2 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xe9d3)) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xe9d4) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xe9d4;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E9D4 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xe9d6 + (int8_t)peek(0xe9d5))) : 0xe9d6;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe9d6: {
      switch (select_variant_upper(s_sites_high_e9d6, 1, s_values_high_e9d6, s_bodies_high_e9d6, 2)) {
      case 334:
      CYCLES(0xe9d6, 31);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E9D6 SEC */ s_status |= STATUS_C;
      s_io_owed = 25; /* $E9D7 LDA */ s_a = update_nz(peek(0xf029 + s_x));
      s_io_owed = 21; /* $E9DA SBC */ tmp = peek(0xf107 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $E9DD STA */ poke_zpg(0x8f, s_a);
      s_io_owed = 14; /* $E9DF LDA */ s_a = update_nz(peek(0xf028 + s_x));
      s_io_owed = 10; /* $E9E2 SBC */ tmp = peek(0xf106 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $E9E5 STA */ poke_zpg(0x8e, s_a);
      /* $E9E7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe9e7);
                      push16(0xe9e9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 22:
      CYCLES(0xe9d6, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $E9D6 JMP */ s_pc = peek16(0xe9d7);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xe9d9: {
      CYCLES(0xe9d9, 7);
      /* $E9D9 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe9d9);
                      push16(0xe9db);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe9fb: {
      CYCLES(0xe9fb, 7);
      /* $E9FB BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xe9fb);
                      push16(0xe9fd);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xe9ff: {
      CYCLES(0xe9ff, 8);
      s_io_owed = 2; /* $E9FF DEC */ tmp16 = 0xe9c1, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $EA02 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xe9be) : 0xea04;
      branchTarget = true;
      break;
    }
    case 0xea04: {
      CYCLES(0xea04, 7);
      /* $EA04 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea04);
                      push16(0xea06);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xea05: {
      CYCLES(0xea05, 2);
      /* $EA05 LDA */ s_a = update_nz(0xff);
      s_pc = 0xea07;
      break;
    }
    case 0xea07: {
      CYCLES(0xea07, 11);
      s_io_owed = 7; /* $EA07 STA */ poke(0xea54, s_a);
      /* $EA0A BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea0a);
                      push16(0xea0c);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xea0f: {
      CYCLES(0xea0f, 5);
      /* $EA0F LDA */ s_a = update_nz(peek_zpg(0xf4));
      /* $EA11 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xea16) : 0xea13;
      branchTarget = true;
      break;
    }
    case 0xea16: {
      CYCLES(0xea16, 6);
      /* $EA16 LDX */ s_x = update_nz(0x03);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $EA18 STX */ poke(0xea1e, s_x);
      s_pc = 0xea1b;
      break;
    }
    case 0xea1b: {
      switch (select_variant_upper(s_sites_high_ea1b, 1, s_values_high_ea1b, s_bodies_high_ea1b, 2)) {
      case 340:
      CYCLES(0xea1b, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA1B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea1b);
                      push16(0xea1d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 26:
      CYCLES(0xea1b, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA1B LDA */ s_a = update_nz(peek(0xea1c));
      s_pc = 0xea1d;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xea1d: {
      CYCLES(0xea1d, 4);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA1D STA */ poke(peek16(0xea1e), s_a);
      s_pc = 0xea20;
      break;
    }
    case 0xea20: {
      switch (select_variant_upper(s_sites_high_ea20, 1, s_values_high_ea20, s_bodies_high_ea20, 2)) {
      case 28:
      CYCLES(0xea20, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA20 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea20);
                      push16(0xea22);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 341:
      CYCLES(0xea20, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA20 JSR */ push16(0xea22), s_pc = peek16(0xea21);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xea23: {
      CYCLES(0xea23, 7);
      /* $EA23 LDX */ s_x = update_nz(peek_zpg(0x0b));
      s_io_owed = 0; /* $EA25 LDA */ s_a = update_nz(peek(0xf1c3 + s_x));
      s_pc = 0xea28;
      break;
    }
    case 0xea28: {
      switch (select_variant_upper(s_sites_high_ea28, 1, s_values_high_ea28, s_bodies_high_ea28, 2)) {
      case 29:
      CYCLES(0xea28, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA28 JSR */ push16(0xea2a), s_pc = peek16(0xea29);
      branchTarget = true;
      break;
      case 343:
      CYCLES(0xea28, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA28 CMP */ update_nz_inv_c(s_a - peek(0xea29));
      /* $EA2A BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xea31) : 0xea2c;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xea2b: {
      CYCLES(0xea2b, 2);
      /* $EA2B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xea4b) : 0xea2d;
      branchTarget = true;
      break;
    }
    case 0xea2d: {
      if (ram_peek(0xea2d) != 0xad) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_ea2d, 1, s_values_high_ea2d, s_bodies_high_ea2d, 2)) {
      case 31:
      CYCLES(0xea2d, 6);
      s_io_owed = 2; /* $EA2D LDA */ s_a = update_nz(peek(0xf500));
      /* $EA30 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xea4b) : 0xea32;
      branchTarget = true;
      break;
      case 344:
      CYCLES(0xea2d, 4);
      s_io_owed = 0; /* $EA2D LDA */ s_a = update_nz(peek(0xf500));
      s_pc = 0xea30;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xea31: {
      CYCLES(0xea31, 24);
      s_io_owed = 20; /* $EA31 STA */ poke(0xea54, s_a);
      /* $EA34 LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $EA36 ASL */ s_a = update_nzc(s_a << 1);
      /* $EA37 TAX */ s_x = update_nz(s_a);
      /* $EA38 SEC */ s_status |= STATUS_C;
      s_io_owed = 7; /* $EA39 LDA */ s_a = update_nz(peek(0xf029 + s_x));
      s_io_owed = 3; /* $EA3C SBC */ tmp = peek(0xf107 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA3F STA */ poke_zpg(peek(0xea40), s_a);
      s_pc = 0xea41;
      break;
    }
    case 0xea32: {
      CYCLES(0xea32, 13);
      s_io_owed = 7; /* $EA32 INC */ tmp16 = 0xea54, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $EA35 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea35);
                      push16(0xea37);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xea3e: {
      CYCLES(0xea3e, 12);
      /* $EA3E CLC */ s_status &= ~STATUS_C;
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 6; /* $EA3F LDA */ s_a = update_nz(peek(peek16(0xea40)));
      s_upper_rechecks++;
      if (upper_read_store(0xea42) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 6;
        s_remaining_cycles += 6;
        s_pc = 0xea42;
        return true;
      }
      /* $EA42 ADC */ tmp = 0x05, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA44 STA */ poke(peek16(0xea45), s_a);
      s_pc = 0xea47;
      break;
    }
    case 0xea41: {
      CYCLES(0xea41, 11);
      s_io_owed = 7; /* $EA41 LDA */ s_a = update_nz(peek(0xf028 + s_x));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 3; /* $EA44 SBC */ tmp = peek(peek16(0xea45) + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_upper_rechecks++;
      if (upper_read_store(0xea47) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 3;
        s_remaining_cycles += 3;
        s_pc = 0xea47;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA47 STA */ poke_zpg(peek(0xea48), s_a);
      s_pc = 0xea49;
      break;
    }
    case 0xea47: {
      CYCLES(0xea47, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA47 CMP */ update_nz_inv_c(s_a - peek(0xea48));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA49 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xea4b + (int8_t)peek(0xea4a))) : 0xea4b;
      branchTarget = true;
      break;
    }
    case 0xea49: {
      CYCLES(0xea49, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA49 LDA */ s_a = update_nz(peek(0xea4a));
      s_pc = 0xea4b;
      break;
    }
    case 0xea4b: {
      switch (select_variant_upper(s_sites_high_ea4b, 1, s_values_high_ea4b, s_bodies_high_ea4b, 2)) {
      case 35:
      CYCLES(0xea4b, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA4B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea4b);
                      push16(0xea4d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 348:
      CYCLES(0xea4b, 13);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA4B STA */ poke_zpg(peek(0xea4c), s_a);
      /* $EA4D STA */ poke_zpg(0xf4, s_a);
      /* $EA4F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea4f);
                      push16(0xea51);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xea57: {
      CYCLES(0xea57, 6);
      s_io_owed = 2; /* $EA57 LDA */ s_a = update_nz(peek(0xea54));
      /* $EA5A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xea6b) : 0xea5c;
      branchTarget = true;
      break;
    }
    case 0xea69: {
      CYCLES(0xea69, 7);
      /* $EA69 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea69);
                      push16(0xea6b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xea6b: {
      CYCLES(0xea6b, 7);
      /* $EA6B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea6b);
                      push16(0xea6d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xea6d: {
      CYCLES(0xea6d, 8);
      // WARNING: performs self modification.
      s_io_owed = 2; /* $EA6D DEC */ tmp16 = 0xea1e, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $EA70 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xea1b) : 0xea72;
      branchTarget = true;
      break;
    }
    case 0xea72: {
      CYCLES(0xea72, 7);
      /* $EA72 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea72);
                      push16(0xea74);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xea76: {
      CYCLES(0xea76, 14);
      s_io_owed = 8; /* $EA76 INC */ tmp16 = 0xe941, poke(tmp16, update_nz(peek(tmp16) + 1));
      // WARNING: operand self modification.
      s_io_owed = 4; /* $EA79 LDA */ s_a = update_nz(peek(peek16(0xea7a)));
      s_upper_rechecks++;
      if (upper_read_store(0xea7c) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xea7c;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA7C CMP */ update_nz_inv_c(s_a - peek(0xea7d));
      /* $EA7E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xea83) : 0xea80;
      branchTarget = true;
      break;
    }
    case 0xea77: {
      CYCLES(0xea77, 8);
      /* $EA77 LDY */ s_y = update_nz(0x02);
      // WARNING: operand self modification.
      /* $EA79 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xea7a: {
      CYCLES(0xea7a, 6);
      /* $EA7A LDA */ s_a = update_nz(0x00);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA7C STA */ poke(peek16(0xea7d), s_a);
      s_pc = 0xea7f;
      break;
    }
    case 0xea7f: {
      CYCLES(0xea7f, 5);
      /* $EA7F LDA */ s_a = update_nz(peek_zpg(0x66));
      /* $EA81 CMP */ update_nz_inv_c(s_a - 0x07);
      s_pc = 0xea83;
      break;
    }
    case 0xea80: {
      CYCLES(0xea80, 3);
      /* $EA80 JMP */ s_pc = 0xe93e;
      branchTarget = true;
      break;
    }
    case 0xea83: {
      switch (select_variant_upper(s_sites_high_ea83, 1, s_values_high_ea83, s_bodies_high_ea83, 2)) {
      case 354:
      CYCLES(0xea83, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA83 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 41:
      CYCLES(0xea83, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA83 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xea85 + (int8_t)peek(0xea84))) : 0xea85;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xea84: {
      CYCLES(0xea84, 6);
      /* $EA84 LDX */ s_x = update_nz(0x03);
      s_io_owed = 0; /* $EA86 STX */ poke(0xea8c, s_x);
      s_pc = 0xea89;
      break;
    }
    case 0xea89: {
      CYCLES(0xea89, 7);
      /* $EA89 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xea89);
                      push16(0xea8b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xea8d: {
      CYCLES(0xea8d, 7);
      /* $EA8D LDX */ s_x = update_nz(peek_zpg(0x67));
      s_io_owed = 0; /* $EA8F LDA */ s_a = update_nz(peek(0xe9ca + s_x));
      s_pc = 0xea92;
      break;
    }
    case 0xea8e: {
      CYCLES(0xea8e, 5);
      /* $EA8E LDX */ s_x = update_nz(0x09);
      /* $EA90 STX */ poke_zpg(0x82, s_x);
      s_pc = 0xea92;
      break;
    }
    case 0xea92: {
      switch (select_variant_upper(s_sites_high_ea92, 1, s_values_high_ea92, s_bodies_high_ea92, 2)) {
      case 43:
      CYCLES(0xea92, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA92 STA */ poke(peek16(0xea93), s_a);
      s_pc = 0xea95;
      break;
      case 358:
      CYCLES(0xea92, 14);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA92 LDA */ s_a = update_nz(peek_zpg(peek(0xea93)));
      /* $EA94 ASL */ s_a = update_nzc(s_a << 1);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA95 TAX */ s_x = update_nz(s_a);
      /* $EA96 LDA */ s_a = update_nz(0x00);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA98 STA */ poke(peek16(0xea99) + s_x, s_a);
      s_pc = 0xea9b;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xea95: {
      CYCLES(0xea95, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA95 STA */ poke(peek16(0xea96), s_a);
      s_pc = 0xea98;
      break;
    }
    case 0xea98: {
      CYCLES(0xea98, 8);
      // WARNING: operand self modification.
      /* $EA98 CLC */ s_status &= ~STATUS_C;
      /* $EA99 ADC */ tmp = 0x03, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA9B STA */ poke(peek16(0xea9c), s_a);
      s_pc = 0xea9e;
      break;
    }
    case 0xea9b: {
      CYCLES(0xea9b, 5);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA9B STA */ poke(peek16(0xea9c) + s_x, s_a);
      s_pc = 0xea9e;
      break;
    }
    case 0xea9e: {
      switch (select_variant_upper(s_sites_high_ea9e, 1, s_values_high_ea9e, s_bodies_high_ea9e, 3)) {
      case 360:
      CYCLES(0xea9e, 5);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EA9E STA */ poke(peek16(0xea9f) + s_x, s_a);
      s_pc = 0xeaa1;
      break;
      case 46:
      CYCLES(0xea9e, 5);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EA9E LDA */ s_a = update_nz(peek(0xea9f));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAA0 STA */ poke_zpg(peek(0xeaa1), s_a);
      s_pc = 0xeaa2;
      break;
      case 522:
      CYCLES(0xea9e, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 2; /* $EA9E LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xea9f)) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xeaa0) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xeaa0;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAA0 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeaa2 + (int8_t)peek(0xeaa1))) : 0xeaa2;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeaa1: {
      CYCLES(0xeaa1, 17);
      s_io_owed = 12; /* $EAA1 STA */ poke(0xf17f + s_x, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 8; /* $EAA4 LDA */ s_a = update_nz(peek(peek16(0xeaa5) + s_x));
      s_upper_rechecks++;
      if (upper_read_store(0xeaa7) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 8;
        s_remaining_cycles += 8;
        s_pc = 0xeaa7;
        return true;
      }
      s_io_owed = 3; /* $EAA7 STA */ poke(0xf12e + s_x, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAAA STA */ poke_zpg(peek(0xeaab), s_a);
      s_pc = 0xeaac;
      break;
    }
    case 0xeaa2: {
      switch (select_variant_upper(s_sites_high_eaa2, 1, s_values_high_eaa2, s_bodies_high_eaa2, 2)) {
      case 47:
      CYCLES(0xeaa2, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAA2 STA */ poke_zpg(peek(0xeaa3), s_a);
      s_pc = 0xeaa4;
      break;
      case 523:
      CYCLES(0xeaa2, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAA2 CMP */ update_nz_inv_c(s_a - peek(0xeaa3));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAA4 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeaa6 + (int8_t)peek(0xeaa5))) : 0xeaa6;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeaa4: {
      CYCLES(0xeaa4, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAA4 STA */ poke_zpg(peek(0xeaa5), s_a);
      s_pc = 0xeaa6;
      break;
    }
    case 0xeaa6: {
      CYCLES(0xeaa6, 11);
      /* $EAA6 STA */ poke_zpg(0x07, s_a);
      /* $EAA8 STA */ poke_zpg(0x06, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAAA LDA */ s_a = update_nz(peek(0xeaab));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAAC STA */ poke_zpg(peek(0xeaad), s_a);
      s_pc = 0xeaae;
      break;
    }
    case 0xeaa9: {
      CYCLES(0xeaa9, 10);
      /* $EAA9 LDA */ s_a = update_nz(0x50);
      /* $EAAB STA */ poke_zpg(0x3e, s_a);
      /* $EAAD LDA */ s_a = update_nz(0x40);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAAF STA */ poke_zpg(peek(0xeab0), s_a);
      s_pc = 0xeab1;
      break;
    }
    case 0xeaac: {
      CYCLES(0xeaac, 9);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 5; /* $EAAC LDA */ s_a = update_nz(peek(peek16(0xeaad) + s_x));
      s_upper_rechecks++;
      if (upper_read_store(0xeaaf) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 5;
        s_remaining_cycles += 5;
        s_pc = 0xeaaf;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EAAF STA */ poke(peek16(0xeab0) + s_x, s_a);
      s_pc = 0xeab2;
      break;
    }
    case 0xeaae: {
      CYCLES(0xeaae, 13);
      s_io_owed = 7; /* $EAAE INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAB1 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeab1);
                      push16(0xeab3);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeab1: {
      CYCLES(0xeab1, 11);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAB1 LDY */ s_y = update_nz(peek(0xeab2));
      s_io_owed = 5; /* $EAB3 STY */ poke(0xe002, s_y);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EAB6 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xeab7)) + s_y));
      s_pc = 0xeab8;
      break;
    }
    case 0xeab2: {
      CYCLES(0xeab2, 8);
      /* $EAB2 STA */ poke_zpg(0x81, s_a);
      /* $EAB4 LDA */ s_a = update_nz(peek_zpg(0x81));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAB6 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeab8 + (int8_t)peek(0xeab7))) : 0xeab8;
      branchTarget = true;
      break;
    }
    case 0xeab8: {
      switch (select_variant_upper(s_sites_high_eab8, 1, s_values_high_eab8, s_bodies_high_eab8, 2)) {
      case 364:
      CYCLES(0xeab8, 5);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAB8 LDA */ s_a = update_nz(peek_zpg(peek(0xeab9)));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EABA BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeabc + (int8_t)peek(0xeabb))) : 0xeabc;
      branchTarget = true;
      break;
      case 526:
      CYCLES(0xeab8, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAB8 CMP */ update_nz_inv_c(s_a - peek(0xeab9));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EABA BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeabc + (int8_t)peek(0xeabb))) : 0xeabc;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeabc: {
      CYCLES(0xeabc, 3);
      /* $EABC JMP */ s_pc = 0xeb4c;
      branchTarget = true;
      break;
    }
    case 0xead2: {
      CYCLES(0xead2, 12);
      s_io_owed = 6; /* $EAD2 INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $EAD5 JSR */ push16(0xead7), s_pc = 0xec06;
      branchTarget = true;
      break;
    }
    case 0xead8: {
      CYCLES(0xead8, 6);
      s_io_owed = 0; /* $EAD8 INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_pc = 0xeadb;
      break;
    }
    case 0xeadb: {
      if (ram_peek(0xeadb) != 0xad) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_eadb, 1, s_values_high_eadb, s_bodies_high_eadb, 2)) {
      case 106:
      CYCLES(0xeadb, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $EADB LDA */ s_a = update_nz(peek(peek16(0xeadc)));
      s_upper_rechecks++;
      if (upper_read_store(0xeade) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xeade;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EADE AND */ s_a = update_nz(s_a & peek(0xeadf));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAE0 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeae2 + (int8_t)peek(0xeae1))) : 0xeae2;
      branchTarget = true;
      break;
      case 527:
      CYCLES(0xeadb, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $EADB LDA */ s_a = update_nz(peek(peek16(0xeadc)));
      s_upper_rechecks++;
      if (upper_read_store(0xeade) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xeade;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EADE CMP */ update_nz_inv_c(s_a - peek(0xeadf));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EAE0 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeae2 + (int8_t)peek(0xeae1))) : 0xeae2;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeae5: {
      CYCLES(0xeae5, 6);
      s_io_owed = 0; /* $EAE5 INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_pc = 0xeae8;
      break;
    }
    case 0xeae7: {
      CYCLES(0xeae7, 7);
      /* $EAE7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeae7);
                      push16(0xeae9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeae8: {
      CYCLES(0xeae8, 7);
      /* $EAE8 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeae8);
                      push16(0xeaea);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeaf3: {
      CYCLES(0xeaf3, 12);
      s_io_owed = 6; /* $EAF3 INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $EAF6 LDX */ s_x = update_nz(0x0f);
      s_io_owed = 0; /* $EAF8 STX */ poke(0xeafd, s_x);
      s_pc = 0xeafb;
      break;
    }
    case 0xeafb: {
      CYCLES(0xeafb, 7);
      /* $EAFB BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeafb);
                      push16(0xeafd);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeaff: {
      CYCLES(0xeaff, 8);
      s_io_owed = 2; /* $EAFF DEC */ tmp16 = 0xeafd, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $EB02 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xeafb) : 0xeb04;
      branchTarget = true;
      break;
    }
    case 0xeb04: {
      CYCLES(0xeb04, 18);
      s_io_owed = 12; /* $EB04 INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $EB07 LDY */ s_y = update_nz(0x00);
      /* $EB09 LDA */ s_a = update_nz(0x7c);
      /* $EB0B STA */ poke_zpg(0x23, s_a);
      /* $EB0D LDA */ s_a = update_nz(0x00);
      /* $EB0F STA */ poke_zpg(0x22, s_a);
      s_pc = 0xeb11;
      break;
    }
    case 0xeb11: {
      CYCLES(0xeb11, 13);
      s_io_owed = 7; /* $EB11 STA */ poke(peek16_zpg(0x22) + s_y, s_a);
      s_upper_rechecks++;
      if (upper_read_store(0xeb13) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 7;
        s_remaining_cycles += 7;
        s_pc = 0xeb13;
        return true;
      }
      /* $EB13 INC */ tmp16 = 0x22, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $EB15 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xeb11) : 0xeb17;
      branchTarget = true;
      break;
    }
    case 0xeb17: {
      CYCLES(0xeb17, 12);
      /* $EB17 INC */ tmp16 = 0x23, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $EB19 LDX */ s_x = update_nz(peek_zpg(0x23));
      /* $EB1B CPX */ update_nz_inv_c(s_x - 0x90);
      /* $EB1D BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xeb11) : 0xeb1f;
      branchTarget = true;
      break;
    }
    case 0xeb1f: {
      CYCLES(0xeb1f, 13);
      s_io_owed = 7; /* $EB1F INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $EB22 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb22);
                      push16(0xeb24);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeb26: {
      CYCLES(0xeb26, 13);
      /* $EB26 LDA */ s_a = update_nz(0x10);
      s_io_owed = 7; /* $EB28 STA */ poke(0xeb4b, s_a);
      /* $EB2B LDA */ s_a = update_nz(peek_zpg(0x60));
      /* $EB2D CMP */ update_nz_inv_c(s_a - 0x3a);
      /* $EB2F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xeb40) : 0xeb31;
      branchTarget = true;
      break;
    }
    case 0xeb2a: {
      CYCLES(0xeb2a, 4);
      /* $EB2A LDA */ s_a = update_nz(0x64);
      /* $EB2C LDX */ s_x = update_nz(0x90);
      s_pc = 0xeb2e;
      break;
    }
    case 0xeb2e: {
      CYCLES(0xeb2e, 5);
      s_io_owed = 0; /* $EB2E STA */ poke(0xf29f + s_x, s_a);
      s_pc = 0xeb31;
      break;
    }
    case 0xeb31: {
      CYCLES(0xeb31, 4);
      /* $EB31 DEX */ s_x = update_nz(s_x - 1);
      /* $EB32 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xeb2e) : 0xeb34;
      branchTarget = true;
      break;
    }
    case 0xeb34: {
      CYCLES(0xeb34, 11);
      s_io_owed = 5; /* $EB34 INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $EB37 LDA */ s_a = update_nz(0x07);
      /* $EB39 STA */ poke_zpg(0x07, s_a);
      s_pc = 0xeb3b;
      break;
    }
    case 0xeb3b: {
      CYCLES(0xeb3b, 7);
      /* $EB3B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb3b);
                      push16(0xeb3d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeb3f: {
      CYCLES(0xeb3f, 7);
      /* $EB3F DEC */ tmp16 = 0x07, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $EB41 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xeb3b) : 0xeb43;
      branchTarget = true;
      break;
    }
    case 0xeb40: {
      CYCLES(0xeb40, 7);
      /* $EB40 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb40);
                      push16(0xeb42);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeb43: {
      if (ram_peek(0xeb43) != 0xee) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_eb43, 1, s_values_high_eb43, s_bodies_high_eb43, 2)) {
      case 122:
      CYCLES(0xeb43, 19);
      s_io_owed = 13; /* $EB43 INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $EB46 LDA */ s_a = update_nz(0x4d);
      s_io_owed = 7; /* $EB48 STA */ poke(0x4043, s_a);
      /* $EB4B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb4b);
                      push16(0xeb4d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 366:
      CYCLES(0xeb43, 12);
      s_io_owed = 6; /* $EB43 INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $EB46 LDA */ s_a = update_nz(0x4d);
      s_io_owed = 0; /* $EB48 STA */ poke(0x4043, s_a);
      s_pc = 0xeb4b;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb4c: {
      CYCLES(0xeb4c, 12);
      /* $EB4C INC */ tmp16 = 0x82, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $EB4E LDA */ s_a = update_nz(peek_zpg(0x82));
      /* $EB50 CMP */ update_nz_inv_c(s_a - 0x1c);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB52 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeb54 + (int8_t)peek(0xeb53))) : 0xeb54;
      branchTarget = true;
      break;
    }
    case 0xeb4f: {
      CYCLES(0xeb4f, 13);
      s_io_owed = 7; /* $EB4F INC */ tmp16 = 0x0fff, poke(tmp16, update_nz(peek(tmp16) + 1));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB52 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb52);
                      push16(0xeb54);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeb54: {
      CYCLES(0xeb54, 3);
      /* $EB54 JMP */ s_pc = 0xea92;
      branchTarget = true;
      break;
    }
    case 0xeb56: {
      CYCLES(0xeb56, 6);
      /* $EB56 LDA */ s_a = update_nz(0x01);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $EB58 STA */ poke(0x4031, s_a);
      s_pc = 0xeb5b;
      break;
    }
    case 0xeb57: {
      switch (select_variant_upper(s_sites_high_eb57, 1, s_values_high_eb57, s_bodies_high_eb57, 2)) {
      case 369:
      CYCLES(0xeb57, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB57 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb57);
                      push16(0xeb59);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 531:
      CYCLES(0xeb57, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB57 LDY */ s_y = update_nz(peek(0xeb58));
      s_io_owed = 0; /* $EB59 LDA */ s_a = update_nz(peek(peek16_zpg(0x3e) + s_y));
      s_pc = 0xeb5b;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb5b: {
      switch (select_variant_upper(s_sites_high_eb5b, 1, s_values_high_eb5b, s_bodies_high_eb5b, 3)) {
      case 532:
      CYCLES(0xeb5b, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB5B STA */ poke(peek16(0xeb5c), s_a);
      s_pc = 0xeb5e;
      break;
      case 370:
      CYCLES(0xeb5b, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB5B DEC */ tmp16 = peek16(0xeb5c), poke(tmp16, update_nz(peek(tmp16) - 1));
      s_pc = 0xeb5e;
      break;
      case 125:
      CYCLES(0xeb5b, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB5B INC */ tmp16 = peek16(0xeb5c), poke(tmp16, update_nz(peek(tmp16) + 1));
      s_pc = 0xeb5e;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb5e: {
      switch (select_variant_upper(s_sites_high_eb5e, 1, s_values_high_eb5e, s_bodies_high_eb5e, 3)) {
      case 371:
      CYCLES(0xeb5e, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB5E BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeb60 + (int8_t)peek(0xeb5f))) : 0xeb60;
      branchTarget = true;
      break;
      case 126:
      CYCLES(0xeb5e, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB5E LDA */ s_a = update_nz(peek(0xeb5f));
      s_pc = 0xeb60;
      break;
      case 533:
      CYCLES(0xeb5e, 11);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB5E INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 4; /* $EB5F LDA */ s_a = update_nz(peek(peek16_zpg(0x3e) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xeb61) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xeb61;
        return true;
      }
      s_io_owed = 0; /* $EB61 STA */ poke(0xe006, s_a);
      s_pc = 0xeb64;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb60: {
      switch (select_variant_upper(s_sites_high_eb60, 1, s_values_high_eb60, s_bodies_high_eb60, 2)) {
      case 372:
      CYCLES(0xeb60, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB60 JMP */ s_pc = peek16(0xeb61);
      branchTarget = true;
      break;
      case 127:
      CYCLES(0xeb60, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB60 STA */ poke(peek16(0xeb61), s_a);
      s_pc = 0xeb63;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb63: {
      switch (select_variant_upper(s_sites_high_eb63, 1, s_values_high_eb63, s_bodies_high_eb63, 2)) {
      case 373:
      CYCLES(0xeb63, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB63 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 128:
      CYCLES(0xeb63, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB63 STA */ poke(peek16(0xeb64), s_a);
      s_pc = 0xeb66;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb64: {
      switch (select_variant_upper(s_sites_high_eb64, 1, s_values_high_eb64, s_bodies_high_eb64, 2)) {
      case 374:
      CYCLES(0xeb64, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB64 LDX */ s_x = update_nz(peek(0xeb65));
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB66 STX */ poke(peek16(0xeb67), s_x);
      s_pc = 0xeb69;
      break;
      case 534:
      CYCLES(0xeb64, 33);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB64 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 26; /* $EB65 LDA */ s_a = update_nz(peek(peek16_zpg(0x3e) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xeb67) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 26;
        s_remaining_cycles += 26;
        s_pc = 0xeb67;
        return true;
      }
      s_io_owed = 22; /* $EB67 STA */ poke(0xe008, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB6A INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      s_io_owed = 15; /* $EB6B LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xeb6c)) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xeb6d) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 15;
        s_remaining_cycles += 15;
        s_pc = 0xeb6d;
        return true;
      }
      s_io_owed = 11; /* $EB6D STA */ poke(0xe00a, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB70 INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $EB71 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xeb72)) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xeb73) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xeb73;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB73 STA */ poke(peek16(0xeb74), s_a);
      s_pc = 0xeb76;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb66: {
      CYCLES(0xeb66, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB66 STA */ poke_zpg(peek(0xeb67), s_a);
      s_pc = 0xeb68;
      break;
    }
    case 0xeb68: {
      CYCLES(0xeb68, 5);
      /* $EB68 LDA */ s_a = update_nz(0x40);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB6A STA */ poke_zpg(peek(0xeb6b), s_a);
      s_pc = 0xeb6c;
      break;
    }
    case 0xeb69: {
      CYCLES(0xeb69, 7);
      /* $EB69 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb69);
                      push16(0xeb6b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeb6c: {
      CYCLES(0xeb6c, 2);
      /* $EB6C LDA */ s_a = update_nz(0x02);
      s_pc = 0xeb6e;
      break;
    }
    case 0xeb6e: {
      switch (select_variant_upper(s_sites_high_eb6e, 1, s_values_high_eb6e, s_bodies_high_eb6e, 2)) {
      case 132:
      CYCLES(0xeb6e, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB6E STA */ poke(peek16(0xeb6f), s_a);
      s_pc = 0xeb71;
      break;
      case 376:
      CYCLES(0xeb6e, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB6E LDA */ s_a = update_nz(peek(0xeb6f));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB70 STA */ poke(peek16(0xeb71), s_a);
      s_pc = 0xeb73;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb71: {
      CYCLES(0xeb71, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB71 JSR */ push16(0xeb73), s_pc = peek16(0xeb72);
      branchTarget = true;
      break;
    }
    case 0xeb73: {
      CYCLES(0xeb73, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB73 STA */ poke(peek16(0xeb74), s_a);
      s_pc = 0xeb76;
      break;
    }
    case 0xeb74: {
      CYCLES(0xeb74, 2);
      /* $EB74 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xeb79) : 0xeb76;
      branchTarget = true;
      break;
    }
    case 0xeb76: {
      switch (select_variant_upper(s_sites_high_eb76, 1, s_values_high_eb76, s_bodies_high_eb76, 2)) {
      case 378:
      CYCLES(0xeb76, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB76 LDX */ s_x = update_nz(peek(0xeb77));
      s_io_owed = 0; /* $EB78 STX */ poke(0xeb7e, s_x);
      s_pc = 0xeb7b;
      break;
      case 535:
      CYCLES(0xeb76, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB76 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 0; /* $EB77 LDA */ s_a = update_nz(peek(peek16_zpg(0x3e) + s_y));
      s_pc = 0xeb79;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb79: {
      switch (select_variant_upper(s_sites_high_eb79, 1, s_values_high_eb79, s_bodies_high_eb79, 2)) {
      case 135:
      CYCLES(0xeb79, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB79 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb79);
                      push16(0xeb7b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 536:
      CYCLES(0xeb79, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB79 STA */ poke(peek16(0xeb7a), s_a);
      s_pc = 0xeb7c;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb7b: {
      CYCLES(0xeb7b, 7);
      /* $EB7B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb7b);
                      push16(0xeb7d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeb7c: {
      CYCLES(0xeb7c, 18);
      /* $EB7C INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      s_io_owed = 11; /* $EB7D LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xeb7e)) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xeb7f) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 11;
        s_remaining_cycles += 11;
        s_pc = 0xeb7f;
        return true;
      }
      s_io_owed = 7; /* $EB7F STA */ poke(0xe010, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB82 LDA */ s_a = update_nz(peek_zpg(peek(0xeb83)));
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB84 STA */ poke(peek16(0xeb85), s_a);
      s_pc = 0xeb87;
      break;
    }
    case 0xeb80: {
      CYCLES(0xeb80, 5);
      /* $EB80 LDA */ s_a = update_nz(0x00);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB82 STA */ poke_zpg(peek(0xeb83), s_a);
      s_pc = 0xeb84;
      break;
    }
    case 0xeb84: {
      CYCLES(0xeb84, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB84 STA */ poke_zpg(peek(0xeb85), s_a);
      s_pc = 0xeb86;
      break;
    }
    case 0xeb86: {
      CYCLES(0xeb86, 9);
      /* $EB86 STA */ poke_zpg(0x82, s_a);
      /* $EB88 STA */ poke_zpg(0x83, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB8A STA */ poke_zpg(peek(0xeb8b), s_a);
      s_pc = 0xeb8c;
      break;
    }
    case 0xeb87: {
      switch (select_variant_upper(s_sites_high_eb87, 1, s_values_high_eb87, s_bodies_high_eb87, 2)) {
      case 136:
      CYCLES(0xeb87, 14);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB87 LDA */ s_a = update_nz(peek(0xeb88));
      // WARNING: performs self modification.
      s_io_owed = 8; /* $EB89 STA */ poke(0x4031, s_a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $EB8C LDA */ s_a = update_nz(peek(peek16(0xeb8d)));
      s_upper_rechecks++;
      if (upper_read_store(0xeb8f) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xeb8f;
        return true;
      }
      /* $EB8F CMP */ update_nz_inv_c(s_a - 0x32);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB91 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeb93 + (int8_t)peek(0xeb92))) : 0xeb93;
      branchTarget = true;
      break;
      case 538:
      CYCLES(0xeb87, 20);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 16; /* $EB87 LDX */ s_x = update_nz(peek(peek16(0xeb88)));
      s_upper_rechecks++;
      if (upper_read_store(0xeb8a) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 16;
        s_remaining_cycles += 16;
        s_pc = 0xeb8a;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 12; /* $EB8A LDA */ s_a = update_nz(peek(peek16(0xeb8b) + s_x));
      s_upper_rechecks++;
      if (upper_read_store(0xeb8d) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 12;
        s_remaining_cycles += 12;
        s_pc = 0xeb8d;
        return true;
      }
      s_io_owed = 8; /* $EB8D STA */ poke(0xebbe, s_a);
      /* $EB90 CLC */ s_status &= ~STATUS_C;
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 2; /* $EB91 LDA */ s_a = update_nz(peek(peek16(0xeb92)));
      s_upper_rechecks++;
      if (upper_read_store(0xeb94) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xeb94;
        return true;
      }
      /* $EB94 ADC */ tmp = 0x0c, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0xeb96;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb8c: {
      CYCLES(0xeb8c, 10);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB8C LDX */ s_x = update_nz(peek_zpg(peek(0xeb8d)));
      s_io_owed = 3; /* $EB8E LDA */ s_a = update_nz(peek(0xf434 + s_x));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB91 STA */ poke_zpg(peek(0xeb92), s_a);
      s_pc = 0xeb93;
      break;
    }
    case 0xeb93: {
      CYCLES(0xeb93, 2);
      /* $EB93 LDY */ s_y = update_nz(0x00);
      s_pc = 0xeb95;
      break;
    }
    case 0xeb95: {
      CYCLES(0xeb95, 4);
      s_io_owed = 0; /* $EB95 LDA */ s_a = update_nz(peek(0xf43c + s_y));
      s_pc = 0xeb98;
      break;
    }
    case 0xeb96: {
      switch (select_variant_upper(s_sites_high_eb96, 1, s_values_high_eb96, s_bodies_high_eb96, 2)) {
      case 539:
      CYCLES(0xeb96, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB96 STA */ poke(peek16(0xeb97), s_a);
      s_pc = 0xeb99;
      break;
      case 137:
      CYCLES(0xeb96, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB96 LDX */ s_x = update_nz(peek(0xeb97));
      s_pc = 0xeb98;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb98: {
      switch (select_variant_upper(s_sites_high_eb98, 1, s_values_high_eb98, s_bodies_high_eb98, 2)) {
      case 138:
      CYCLES(0xeb98, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EB98 STX */ poke(peek16(0xeb99), s_x);
      s_pc = 0xeb9b;
      break;
      case 386:
      CYCLES(0xeb98, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EB98 CMP */ update_nz_inv_c(s_a - peek(0xeb99));
      /* $EB9A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xebe7) : 0xeb9c;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xeb99: {
      CYCLES(0xeb99, 7);
      /* $EB99 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb99);
                      push16(0xeb9b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeb9b: {
      CYCLES(0xeb9b, 7);
      /* $EB9B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeb9b);
                      push16(0xeb9d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeb9c: {
      CYCLES(0xeb9c, 11);
      /* $EB9C ASL */ s_a = update_nzc(s_a << 1);
      /* $EB9D TAX */ s_x = update_nz(s_a);
      s_io_owed = 3; /* $EB9E LDA */ s_a = update_nz(peek(0xf156 + s_x));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EBA1 STA */ poke_zpg(peek(0xeba2), s_a);
      s_pc = 0xeba3;
      break;
    }
    case 0xeba0: {
      CYCLES(0xeba0, 4);
      /* $EBA0 DEX */ s_x = update_nz(s_x - 1);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EBA1 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xeba3 + (int8_t)peek(0xeba2))) : 0xeba3;
      branchTarget = true;
      break;
    }
    case 0xeba3: {
      switch (select_variant_upper(s_sites_high_eba3, 1, s_values_high_eba3, s_bodies_high_eba3, 2)) {
      case 141:
      CYCLES(0xeba3, 5);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EBA3 JMP */ s_pc = peek16(peek16(0xeba4));
      branchTarget = true;
      break;
      case 388:
      CYCLES(0xeba3, 28);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 24; /* $EBA3 LDA */ s_a = update_nz(peek(peek16(0xeba4) + s_x));
      s_upper_rechecks++;
      if (upper_read_store(0xeba6) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 24;
        s_remaining_cycles += 24;
        s_pc = 0xeba6;
        return true;
      }
      /* $EBA6 STA */ poke_zpg(0x85, s_a);
      // WARNING: operand self modification.
      s_io_owed = 17; /* $EBA8 LDA */ s_a = update_nz(peek(peek16(0xeba9) + s_x));
      s_upper_rechecks++;
      if (upper_read_store(0xebab) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 17;
        s_remaining_cycles += 17;
        s_pc = 0xebab;
        return true;
      }
      /* $EBAB STA */ poke_zpg(0x88, s_a);
      s_io_owed = 10; /* $EBAD LDA */ s_a = update_nz(peek(0xf17f + s_x));
      /* $EBB0 STA */ poke_zpg(0x89, s_a);
      /* $EBB2 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xebb2);
                      push16(0xebb4);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xebd1: {
      CYCLES(0xebd1, 8);
      s_io_owed = 4; /* $EBD1 LDA */ s_a = update_nz(peek(0xe004));
      /* $EBD4 CMP */ update_nz_inv_c(s_a - 0x02);
      /* $EBD6 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xec0d) : 0xebd8;
      branchTarget = true;
      break;
    }
    case 0xebd8: {
      CYCLES(0xebd8, 4);
      /* $EBD8 CMP */ update_nz_inv_c(s_a - 0x04);
      /* $EBDA BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xebed) : 0xebdc;
      branchTarget = true;
      break;
    }
    case 0xebdc: {
      CYCLES(0xebdc, 6);
      /* $EBDC CLC */ s_status &= ~STATUS_C;
      s_io_owed = 0; /* $EBDD LDA */ s_a = update_nz(peek(0xe010));
      s_pc = 0xebe0;
      break;
    }
    case 0xebe0: {
      switch (select_variant_upper(s_sites_high_ebe0, 1, s_values_high_ebe0, s_bodies_high_ebe0, 2)) {
      case 544:
      CYCLES(0xebe0, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EBE0 ADC */ tmp = peek(0xebe1), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 0; /* $EBE2 STA */ poke(peek16(0xebe3), s_a);
      s_pc = 0xebe5;
      break;
      case 389:
      CYCLES(0xebe0, 5);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EBE0 INC */ tmp16 = peek(0xebe1), poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xebe2;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xebe2: {
      CYCLES(0xebe2, 6);
      // WARNING: operand self modification.
      /* $EBE2 INY */ s_y = update_nz(s_y + 1);
      /* $EBE3 CPY */ update_nz_inv_c(s_y - 0x04);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EBE5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xebe7 + (int8_t)peek(0xebe6))) : 0xebe7;
      branchTarget = true;
      break;
    }
    case 0xebe5: {
      CYCLES(0xebe5, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EBE5 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xebe5);
                      push16(0xebe7);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xebe7: {
      CYCLES(0xebe7, 7);
      // WARNING: operand self modification.
      /* $EBE7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xebe7);
                      push16(0xebe9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xebed: {
      CYCLES(0xebed, 31);
      /* $EBED CLC */ s_status &= ~STATUS_C;
      s_io_owed = 25; /* $EBEE LDA */ s_a = update_nz(peek(0xe00c));
      /* $EBF1 ADC */ tmp = 0x20, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 19; /* $EBF3 STA */ poke(0xec02, s_a);
      /* $EBF6 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 13; /* $EBF7 LDA */ s_a = update_nz(peek(0xe00e));
      /* $EBFA ADC */ tmp = 0x40, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: performs self modification.
      s_io_owed = 7; /* $EBFC STA */ poke(0xec08, s_a);
      /* $EBFF BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xebff);
                      push16(0xec01);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xec06: {
      CYCLES(0xec06, 9);
      // WARNING: operand self modification.
      s_io_owed = 5; /* $EC06 LDA */ s_a = update_nz(peek(peek16(0xec07)));
      s_upper_rechecks++;
      if (upper_read_store(0xec09) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 5;
        s_remaining_cycles += 5;
        s_pc = 0xec09;
        return true;
      }
      /* $EC09 AND */ s_a = update_nz(s_a & 0x01);
      /* $EC0B STA */ poke_zpg(0x1a, s_a);
      s_pc = 0xec0d;
      break;
    }
    case 0xec0d: {
      switch (select_variant_upper(s_sites_high_ec0d, 1, s_values_high_ec0d, s_bodies_high_ec0d, 2)) {
      case 547:
      CYCLES(0xec0d, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC0D JSR */ push16(0xec0f), s_pc = peek16(0xec0e);
      branchTarget = true;
      break;
      case 143:
      CYCLES(0xec0d, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EC0D LDA */ s_a = update_nz(peek(peek16(0xec0e)));
      s_pc = 0xec10;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec10: {
      switch (select_variant_upper(s_sites_high_ec10, 1, s_values_high_ec10, s_bodies_high_ec10, 2)) {
      case 548:
      CYCLES(0xec10, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC10 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xec10);
                      push16(0xec12);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 144:
      CYCLES(0xec10, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC10 AND */ s_a = update_nz(s_a & peek(0xec11));
      s_pc = 0xec12;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec12: {
      if (ram_peek(0xec12) != 0x85) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_ec12, 1, s_values_high_ec12, s_bodies_high_ec12, 2)) {
      case 145:
      CYCLES(0xec12, 12);
      /* $EC12 STA */ poke_zpg(0x19, s_a);
      s_io_owed = 5; /* $EC14 LDA */ s_a = update_nz(peek(0x401b));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC17 AND */ s_a = update_nz(s_a & peek(0xec18));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC19 STA */ poke_zpg(peek(0xec1a), s_a);
      s_pc = 0xec1b;
      break;
      case 549:
      CYCLES(0xec12, 3);
      /* $EC12 STA */ poke_zpg(0x19, s_a);
      s_pc = 0xec14;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec15: {
      CYCLES(0xec15, 11);
      /* $EC15 LDY */ s_y = update_nz(0x01);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $EC17 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xec18)) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xec19) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xec19;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC19 CMP */ update_nz_inv_c(s_a - peek(0xec1a));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC1B BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xec1d + (int8_t)peek(0xec1c))) : 0xec1d;
      branchTarget = true;
      break;
    }
    case 0xec1b: {
      CYCLES(0xec1b, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EC1B LDA */ s_a = update_nz(peek(peek16(0xec1c)));
      s_pc = 0xec1e;
      break;
    }
    case 0xec1e: {
      CYCLES(0xec1e, 2);
      /* $EC1E AND */ s_a = update_nz(s_a & 0x02);
      s_pc = 0xec20;
      break;
    }
    case 0xec20: {
      switch (select_variant_upper(s_sites_high_ec20, 1, s_values_high_ec20, s_bodies_high_ec20, 2)) {
      case 148:
      CYCLES(0xec20, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC20 STA */ poke_zpg(peek(0xec21), s_a);
      s_pc = 0xec22;
      break;
      case 551:
      CYCLES(0xec20, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC20 LDY */ s_y = update_nz(peek(0xec21));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC22 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec22: {
      CYCLES(0xec22, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC22 LDA */ s_a = update_nz(peek(0xec23));
      s_pc = 0xec24;
      break;
    }
    case 0xec24: {
      switch (select_variant_upper(s_sites_high_ec24, 1, s_values_high_ec24, s_bodies_high_ec24, 2)) {
      case 150:
      CYCLES(0xec24, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC24 STA */ poke_zpg(peek(0xec25), s_a);
      s_pc = 0xec26;
      break;
      case 392:
      CYCLES(0xec24, 39);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC24 LDX */ s_x = update_nz(peek_zpg(peek(0xec25)));
      // WARNING: operand self modification.
      /* $EC26 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 30; /* $EC27 LDA */ s_a = update_nz(peek(0xf430 + s_x));
      /* $EC2A ADC */ tmp = peek_zpg(0x90), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 22; /* $EC2C STA */ poke(0xf430 + s_x, s_a);
      /* $EC2F SEC */ s_status |= STATUS_C;
      /* $EC30 SBC */ tmp = 0x41, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $EC32 STA */ poke_zpg(0x90, s_a);
      /* $EC34 LDA */ s_a = update_nz(peek_zpg(0x83));
      s_io_owed = 7; /* $EC36 STA */ poke(0xf434 + s_x, s_a);
      /* $EC39 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xec39);
                      push16(0xec3b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec26: {
      CYCLES(0xec26, 6);
      // WARNING: operand self modification.
      /* $EC26 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xec3e: {
      CYCLES(0xec3e, 9);
      s_io_owed = 4; /* $EC3E LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xec40) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xec40;
        return true;
      }
      s_io_owed = 0; /* $EC40 STA */ poke(0xe020, s_a);
      s_pc = 0xec43;
      break;
    }
    case 0xec43: {
      CYCLES(0xec43, 11);
      s_io_owed = 7; /* $EC43 LDA */ s_a = update_nz(peek(0xe020));
      /* $EC46 LDX */ s_x = update_nz(0x02);
      /* $EC48 CMP */ update_nz_inv_c(s_a - peek_zpg(0x39));
      /* $EC4A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xec57) : 0xec4c;
      branchTarget = true;
      break;
    }
    case 0xec4c: {
      CYCLES(0xec4c, 7);
      /* $EC4C DEX */ s_x = update_nz(s_x - 1);
      /* $EC4D CMP */ update_nz_inv_c(s_a - peek_zpg(0x38));
      /* $EC4F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xec57) : 0xec51;
      branchTarget = true;
      break;
    }
    case 0xec51: {
      CYCLES(0xec51, 6);
      /* $EC51 JSR */ push16(0xec53), s_pc = 0xec5d;
      branchTarget = true;
      break;
    }
    case 0xec54: {
      CYCLES(0xec54, 3);
      /* $EC54 JMP */ s_pc = 0xec43;
      branchTarget = true;
      break;
    }
    case 0xec57: {
      CYCLES(0xec57, 6);
      s_io_owed = 2; /* $EC57 STX */ poke(0x0b00, s_x);
      /* $EC5A LDY */ s_y = update_nz(0x02);
      s_pc = 0xec5c;
      break;
    }
    case 0xec5c: {
      switch (select_variant_upper(s_sites_high_ec5c, 1, s_values_high_ec5c, s_bodies_high_ec5c, 2)) {
      case 393:
      CYCLES(0xec5c, 7);
      // WARNING: operand self modification.
      /* $EC5C BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xec5c);
                      push16(0xec5e);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 57:
      CYCLES(0xec5c, 6);
      // WARNING: operand self modification.
      /* $EC5C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec5d: {
      CYCLES(0xec5d, 4);
      s_io_owed = 0; /* $EC5D LDA */ s_a = update_nz(peek(0xe020));
      s_pc = 0xec60;
      break;
    }
    case 0xec60: {
      switch (select_variant_upper(s_sites_high_ec60, 1, s_values_high_ec60, s_bodies_high_ec60, 2)) {
      case 59:
      CYCLES(0xec60, 8);
      // WARNING: operand self modification.
      /* $EC60 CLC */ s_status &= ~STATUS_C;
      /* $EC61 ADC */ tmp = 0x06, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EC63 STA */ poke(peek16(0xec64), s_a);
      s_pc = 0xec66;
      break;
      case 394:
      CYCLES(0xec60, 6);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EC60 DEC */ tmp16 = peek16(0xec61), poke(tmp16, update_nz(peek(tmp16) - 1));
      s_pc = 0xec63;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec63: {
      CYCLES(0xec63, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC63 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xec65 + (int8_t)peek(0xec64))) : 0xec65;
      branchTarget = true;
      break;
    }
    case 0xec65: {
      CYCLES(0xec65, 3);
      /* $EC65 JMP */ s_pc = 0xeb7b;
      branchTarget = true;
      break;
    }
    case 0xec66: {
      CYCLES(0xec66, 7);
      /* $EC66 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xec66);
                      push16(0xec68);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xec68: {
      CYCLES(0xec68, 7);
      /* $EC68 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xec68);
                      push16(0xec6a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xec6c: {
      CYCLES(0xec6c, 8);
      // WARNING: performs self modification.
      s_io_owed = 2; /* $EC6C DEC */ tmp16 = 0xeb6c, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $EC6F BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xec74) : 0xec71;
      branchTarget = true;
      break;
    }
    case 0xec71: {
      CYCLES(0xec71, 3);
      /* $EC71 JMP */ s_pc = 0xeb69;
      branchTarget = true;
      break;
    }
    case 0xec74: {
      CYCLES(0xec74, 7);
      /* $EC74 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xec74);
                      push16(0xec76);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xec7b: {
      CYCLES(0xec7b, 14);
      /* $EC7B LDA */ s_a = update_nz(peek_zpg(0xf7));
      // WARNING: performs self modification.
      s_io_owed = 7; /* $EC7D STA */ poke(0xec8f, s_a);
      /* $EC80 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xec80);
                      push16(0xec82);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xec87: {
      CYCLES(0xec87, 7);
      /* $EC87 LDA */ s_a = update_nz(peek_zpg(0xf7));
      // WARNING: performs self modification.
      s_io_owed = 0; /* $EC89 STA */ poke(0xec90, s_a);
      s_pc = 0xec8c;
      break;
    }
    case 0xec8c: {
      switch (select_variant_upper(s_sites_high_ec8c, 1, s_values_high_ec8c, s_bodies_high_ec8c, 2)) {
      case 403:
      CYCLES(0xec8c, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC8C BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xec8c);
                      push16(0xec8e);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 61:
      CYCLES(0xec8c, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EC8C BIT */ tmp = peek(peek16(0xec8d)), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      s_pc = 0xec8f;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec8f: {
      CYCLES(0xec8f, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $EC8F LDA */ s_a = update_nz(peek(peek16(0xec90)));
      s_upper_rechecks++;
      if (upper_read_store(0xec92) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xec92;
        return true;
      }
      /* $EC92 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xeca5) : 0xec94;
      branchTarget = true;
      break;
    }
    case 0xec91: {
      CYCLES(0xec91, 4);
      s_io_owed = 0; /* $EC91 LDA */ s_a = update_nz(peek(0xe006));
      s_pc = 0xec94;
      break;
    }
    case 0xec94: {
      switch (select_variant_upper(s_sites_high_ec94, 1, s_values_high_ec94, s_bodies_high_ec94, 3)) {
      case 553:
      CYCLES(0xec94, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC94 ASL */ s_a = update_nzc(s_a << 1);
      /* $EC95 TAX */ s_x = update_nz(s_a);
      s_io_owed = 0; /* $EC96 LDA */ s_a = update_nz(peek(0xeca7 + s_x));
      s_pc = 0xec99;
      break;
      case 404:
      CYCLES(0xec94, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC94 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 63:
      CYCLES(0xec94, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EC94 LDA */ s_a = update_nz(peek(peek16(0xec95)));
      s_pc = 0xec97;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec97: {
      CYCLES(0xec97, 2);
      /* $EC97 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xeca0) : 0xec99;
      branchTarget = true;
      break;
    }
    case 0xec99: {
      switch (select_variant_upper(s_sites_high_ec99, 1, s_values_high_ec99, s_bodies_high_ec99, 2)) {
      case 554:
      CYCLES(0xec99, 4);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EC99 STA */ poke(peek16(0xec9a), s_a);
      s_pc = 0xec9c;
      break;
      case 65:
      CYCLES(0xec99, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 2; /* $EC99 LDA */ s_a = update_nz(peek(peek16(0xec9a)));
      s_upper_rechecks++;
      if (upper_read_store(0xec9c) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xec9c;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EC9C BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xec9e + (int8_t)peek(0xec9d))) : 0xec9e;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xec9c: {
      CYCLES(0xec9c, 13);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 9; /* $EC9C LDA */ s_a = update_nz(peek(peek16(0xec9d) + s_x));
      s_upper_rechecks++;
      if (upper_read_store(0xec9f) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 9;
        s_remaining_cycles += 9;
        s_pc = 0xec9f;
        return true;
      }
      // WARNING: performs self modification.
      s_io_owed = 5; /* $EC9F STA */ poke(0xeca6, s_a);
      /* $ECA2 JMP */ s_pc = peek16(0xeca5);
      branchTarget = true;
      break;
    }
    case 0xec9e: {
      CYCLES(0xec9e, 2);
      /* $EC9E BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xec8f) : 0xeca0;
      branchTarget = true;
      break;
    }
    case 0xeca5: {
      CYCLES(0xeca5, 10);
      // WARNING: operand self modification.
      s_io_owed = 6; /* $ECA5 BIT */ tmp = peek(peek16(0xeca6)), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      s_upper_rechecks++;
      if (upper_read_store(0xeca8) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 6;
        s_remaining_cycles += 6;
        s_pc = 0xeca8;
        return true;
      }
      /* $ECA8 JSR */ push16(0xecaa), s_pc = 0xeddc;
      branchTarget = true;
      break;
    }
    case 0xecab: {
      CYCLES(0xecab, 36);
      /* $ECAB LDA */ s_a = update_nz(0x00);
      s_io_owed = 30; /* $ECAD STA */ poke(0x0b01, s_a);
      s_io_owed = 26; /* $ECB0 STA */ poke(0x0b02, s_a);
      /* $ECB3 STA */ poke_zpg(0x50, s_a);
      /* $ECB5 LDA */ s_a = update_nz(0xf5);
      /* $ECB7 STA */ poke_zpg(0x51, s_a);
      /* $ECB9 LDA */ s_a = update_nz(0x01);
      s_io_owed = 12; /* $ECBB STA */ poke(0x0b03, s_a);
      /* $ECBE LDA */ s_a = update_nz(0x01);
      s_io_owed = 6; /* $ECC0 STA */ poke(0x0b00, s_a);
      /* $ECC3 JSR */ push16(0xecc5), s_pc = 0x0b04;
      branchTarget = true;
      break;
    }
    case 0xecc6: {
      CYCLES(0xecc6, 6);
      /* $ECC6 JSR */ push16(0xecc8), s_pc = 0x0b04;
      branchTarget = true;
      break;
    }
    case 0xecc9: {
      CYCLES(0xecc9, 6);
      /* $ECC9 JSR */ push16(0xeccb), s_pc = 0xecef;
      branchTarget = true;
      break;
    }
    case 0xeccc: {
      CYCLES(0xeccc, 2);
      /* $ECCC BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xecee) : 0xecce;
      branchTarget = true;
      break;
    }
    case 0xecce: {
      CYCLES(0xecce, 12);
      /* $ECCE LDA */ s_a = update_nz(0x02);
      s_io_owed = 6; /* $ECD0 STA */ poke(0x0b00, s_a);
      /* $ECD3 JSR */ push16(0xecd5), s_pc = 0x0b04;
      branchTarget = true;
      break;
    }
    case 0xecd6: {
      CYCLES(0xecd6, 6);
      /* $ECD6 JSR */ push16(0xecd8), s_pc = 0x0b04;
      branchTarget = true;
      break;
    }
    case 0xecd9: {
      CYCLES(0xecd9, 6);
      /* $ECD9 JSR */ push16(0xecdb), s_pc = 0xecef;
      branchTarget = true;
      break;
    }
    case 0xecdc: {
      CYCLES(0xecdc, 2);
      /* $ECDC BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xecee) : 0xecde;
      branchTarget = true;
      break;
    }
    case 0xecee: {
      CYCLES(0xecee, 6);
      /* $ECEE RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xecef: {
      CYCLES(0xecef, 8);
      s_io_owed = 4; /* $ECEF LDA */ s_a = update_nz(peek(0xf540));
      /* $ECF2 CMP */ update_nz_inv_c(s_a - 0x45);
      /* $ECF4 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xed16) : 0xecf6;
      branchTarget = true;
      break;
    }
    case 0xecf6: {
      CYCLES(0xecf6, 8);
      s_io_owed = 4; /* $ECF6 LDA */ s_a = update_nz(peek(0xf541));
      /* $ECF9 CMP */ update_nz_inv_c(s_a - 0x4f);
      /* $ECFB BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xed16) : 0xecfd;
      branchTarget = true;
      break;
    }
    case 0xecfd: {
      CYCLES(0xecfd, 8);
      s_io_owed = 4; /* $ECFD LDA */ s_a = update_nz(peek(0xf542));
      /* $ED00 CMP */ update_nz_inv_c(s_a - 0x53);
      /* $ED02 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xed16) : 0xed04;
      branchTarget = true;
      break;
    }
    case 0xed04: {
      CYCLES(0xed04, 14);
      s_io_owed = 10; /* $ED04 LDX */ s_x = update_nz(peek(0xe020));
      s_io_owed = 6; /* $ED07 LDA */ s_a = update_nz(peek(0xec3a + s_x));
      s_io_owed = 2; /* $ED0A CMP */ update_nz_inv_c(s_a - peek(0xf543));
      /* $ED0D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xed16) : 0xed0f;
      branchTarget = true;
      break;
    }
    case 0xed0f: {
      CYCLES(0xed0f, 10);
      s_io_owed = 6; /* $ED0F LDY */ s_y = update_nz(peek(0x0b00));
      /* $ED12 STX */ poke_zpg((uint8_t)(0x37 + s_y), s_x);
      /* $ED14 LDA */ s_a = update_nz(0x00);
      s_pc = 0xed16;
      break;
    }
    case 0xed16: {
      CYCLES(0xed16, 6);
      /* $ED16 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xed46: {
      CYCLES(0xed46, 6);
      /* $ED46 LDX */ s_x = update_nz(0x03);
      s_io_owed = 0; /* $ED48 STX */ poke(0xed4e, s_x);
      s_pc = 0xed4b;
      break;
    }
    case 0xed4b: {
      CYCLES(0xed4b, 7);
      /* $ED4B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xed4b);
                      push16(0xed4d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xed50: {
      CYCLES(0xed50, 4);
      /* $ED50 LDX */ s_x = update_nz(0x27);
      /* $ED52 LDY */ s_y = update_nz(0x76);
      s_pc = 0xed54;
      break;
    }
    case 0xed54: {
      CYCLES(0xed54, 15);
      s_io_owed = 11; /* $ED54 STX */ poke(0xed5d, s_x);
      s_io_owed = 7; /* $ED57 STY */ poke(0xed5f, s_y);
      /* $ED5A BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xed5a);
                      push16(0xed5c);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xed7a: {
      CYCLES(0xed7a, 5);
      /* $ED7A LDA */ s_a = update_nz(peek_zpg(0x8c));
      /* $ED7C BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xed8d) : 0xed7e;
      branchTarget = true;
      break;
    }
    case 0xed8d: {
      CYCLES(0xed8d, 7);
      /* $ED8D BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xed8d);
                      push16(0xed8f);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xed91: {
      CYCLES(0xed91, 8);
      /* $ED91 DEY */ s_y = update_nz(s_y - 1);
      /* $ED92 DEY */ s_y = update_nz(s_y - 1);
      /* $ED93 DEX */ s_x = update_nz(s_x - 1);
      /* $ED94 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xed54) : 0xed96;
      branchTarget = true;
      break;
    }
    case 0xed96: {
      CYCLES(0xed96, 2);
      /* $ED96 LDX */ s_x = update_nz(0x4f);
      s_pc = 0xed98;
      break;
    }
    case 0xed98: {
      CYCLES(0xed98, 13);
      s_io_owed = 9; /* $ED98 LDA */ s_a = update_nz(peek(0xf028 + s_x));
      s_io_owed = 4; /* $ED9B STA */ poke(0xf078 + s_x, s_a);
      /* $ED9E DEX */ s_x = update_nz(s_x - 1);
      /* $ED9F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xed98) : 0xeda1;
      branchTarget = true;
      break;
    }
    case 0xeda1: {
      CYCLES(0xeda1, 6);
      s_io_owed = 2; /* $EDA1 LDA */ s_a = update_nz(peek(0xf012));
      /* $EDA4 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xedda) : 0xeda6;
      branchTarget = true;
      break;
    }
    case 0xedda: {
      CYCLES(0xedda, 7);
      /* $EDDA BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xedda);
                      push16(0xeddc);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xeddc: {
      CYCLES(0xeddc, 7);
      /* $EDDC BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xeddc);
                      push16(0xedde);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xedde: {
      CYCLES(0xedde, 8);
      s_io_owed = 2; /* $EDDE DEC */ tmp16 = 0xed4e, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $EDE1 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xede6) : 0xede3;
      branchTarget = true;
      break;
    }
    case 0xede3: {
      CYCLES(0xede3, 3);
      /* $EDE3 JMP */ s_pc = 0xed4b;
      branchTarget = true;
      break;
    }
    case 0xede6: {
      CYCLES(0xede6, 6);
      /* $EDE6 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xede7: {
      CYCLES(0xede7, 2);
      /* $EDE7 LDX */ s_x = update_nz(0x26);
      s_pc = 0xede9;
      break;
    }
    case 0xede9: {
      CYCLES(0xede9, 11);
      s_io_owed = 7; /* $EDE9 STX */ poke(0xedef, s_x);
      /* $EDEC BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xedec);
                      push16(0xedee);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xedeb: {
      CYCLES(0xedeb, 6);
      /* $EDEB RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xedfe: {
      CYCLES(0xedfe, 7);
      /* $EDFE LDA */ s_a = update_nz(peek_zpg(0xf7));
      /* $EE00 CMP */ update_nz_inv_c(s_a - 0x05);
      /* $EE02 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xee33) : 0xee04;
      branchTarget = true;
      break;
    }
    case 0xee04: {
      CYCLES(0xee04, 7);
      /* $EE04 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee04);
                      push16(0xee06);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xee23: {
      CYCLES(0xee23, 18);
      s_io_owed = 14; /* $EE23 STX */ poke(0xee2e, s_x);
      /* $EE26 LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_io_owed = 7; /* $EE28 STA */ poke(0xee2f, s_a);
      /* $EE2B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee2b);
                      push16(0xee2d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xee33: {
      CYCLES(0xee33, 7);
      /* $EE33 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee33);
                      push16(0xee35);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xee3a: {
      CYCLES(0xee3a, 7);
      /* $EE3A LDA */ s_a = update_nz(peek_zpg(0xf7));
      /* $EE3C CMP */ update_nz_inv_c(s_a - 0x05);
      /* $EE3E BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xee6f) : 0xee40;
      branchTarget = true;
      break;
    }
    case 0xee40: {
      CYCLES(0xee40, 7);
      /* $EE40 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee40);
                      push16(0xee42);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xee5f: {
      if (ram_peek(0xee5f) != 0x8e) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      switch (select_variant_upper(s_sites_high_ee5f, 1, s_values_high_ee5f, s_bodies_high_ee5f, 2)) {
      case 556:
      CYCLES(0xee5f, 4);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $EE5F STX */ poke(0xee6a, s_x);
      s_pc = 0xee62;
      break;
      case 427:
      CYCLES(0xee5f, 18);
      s_io_owed = 14; /* $EE5F STX */ poke(0xee6a, s_x);
      /* $EE62 LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_io_owed = 7; /* $EE64 STA */ poke(0xee6b, s_a);
      /* $EE67 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee67);
                      push16(0xee69);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xee63: {
      CYCLES(0xee63, 16);
      s_io_owed = 12; /* $EE63 LDA */ s_a = update_nz(peek(0xe008));
      /* $EE66 AND */ s_a = update_nz(s_a & 0x0f);
      /* $EE68 ASL */ s_a = update_nzc(s_a << 1);
      /* $EE69 TAX */ s_x = update_nz(s_a);
      // WARNING: opcode self modification.
      /* $EE6A AND */ s_a = update_nz(s_a & 0x0f);
      s_io_owed = 0; /* $EE6C STA */ poke(0xee83, s_a);
      s_pc = 0xee6f;
      break;
    }
    case 0xee6f: {
      switch (select_variant_upper(s_sites_high_ee6f, 1, s_values_high_ee6f, s_bodies_high_ee6f, 2)) {
      case 428:
      CYCLES(0xee6f, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EE6F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee6f);
                      push16(0xee71);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 558:
      CYCLES(0xee6f, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EE6F TXA */ s_a = update_nz(s_x);
      /* $EE70 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $EE71 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $EE72 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      s_pc = 0xee73;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xee73: {
      switch (select_variant_upper(s_sites_high_ee73, 1, s_values_high_ee73, s_bodies_high_ee73, 2)) {
      case 559:
      CYCLES(0xee73, 10);
      // WARNING: operand self modification.
      /* $EE73 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EE74 CLC */ s_status &= ~STATUS_C;
      /* $EE75 ADC */ tmp = 0x1b, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 0; /* $EE77 STA */ poke(0xee82, s_a);
      s_pc = 0xee7a;
      break;
      case 429:
      CYCLES(0xee73, 4);
      // WARNING: operand self modification.
      /* $EE73 DEX */ s_x = update_nz(s_x - 1);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EE74 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xee76 + (int8_t)peek(0xee75))) : 0xee76;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xee76: {
      CYCLES(0xee76, 3);
      /* $EE76 JMP */ s_pc = 0xede9;
      branchTarget = true;
      break;
    }
    case 0xee79: {
      CYCLES(0xee79, 6);
      /* $EE79 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xee7a: {
      switch (select_variant_upper(s_sites_high_ee7a, 1, s_values_high_ee7a, s_bodies_high_ee7a, 2)) {
      case 432:
      CYCLES(0xee7a, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EE7A LDX */ s_x = update_nz(peek(0xee7b));
      s_pc = 0xee7c;
      break;
      case 560:
      CYCLES(0xee7a, 15);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 11; /* $EE7A LDA */ s_a = update_nz(peek(peek16(0xee7b)));
      s_upper_rechecks++;
      if (upper_read_store(0xee7d) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 11;
        s_remaining_cycles += 11;
        s_pc = 0xee7d;
        return true;
      }
      // WARNING: performs self modification.
      s_io_owed = 7; /* $EE7D STA */ poke(0xee89, s_a);
      /* $EE80 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee80);
                      push16(0xee82);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xee7c: {
      CYCLES(0xee7c, 11);
      s_io_owed = 7; /* $EE7C STX */ poke(0xee82, s_x);
      /* $EE7F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee7f);
                      push16(0xee81);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xee84: {
      CYCLES(0xee84, 4);
      /* $EE84 LDY */ s_y = update_nz(0x4f);
      /* $EE86 LDA */ s_a = update_nz(0x00);
      s_pc = 0xee88;
      break;
    }
    case 0xee88: {
      CYCLES(0xee88, 5);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EE88 STA */ poke(peek16(0xee89) + s_y, s_a);
      s_pc = 0xee8b;
      break;
    }
    case 0xee8b: {
      switch (select_variant_upper(s_sites_high_ee8b, 1, s_values_high_ee8b, s_bodies_high_ee8b, 2)) {
      case 561:
      CYCLES(0xee8b, 6);
      // WARNING: operand self modification.
      /* $EE8B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 436:
      CYCLES(0xee8b, 2);
      // WARNING: operand self modification.
      /* $EE8B DEY */ s_y = update_nz(s_y - 1);
      s_pc = 0xee8c;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xee8c: {
      CYCLES(0xee8c, 2);
      /* $EE8C BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xee88) : 0xee8e;
      branchTarget = true;
      break;
    }
    case 0xee8e: {
      CYCLES(0xee8e, 7);
      /* $EE8E BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee8e);
                      push16(0xee90);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xee92: {
      CYCLES(0xee92, 4);
      /* $EE92 DEX */ s_x = update_nz(s_x - 1);
      /* $EE93 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xee7c) : 0xee95;
      branchTarget = true;
      break;
    }
    case 0xee95: {
      CYCLES(0xee95, 13);
      /* $EE95 LDY */ s_y = update_nz(0x00);
      s_io_owed = 7; /* $EE97 STY */ poke(0xee9d, s_y);
      /* $EE9A BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xee9a);
                      push16(0xee9c);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xee9f: {
      CYCLES(0xee9f, 9);
      s_io_owed = 5; /* $EE9F LDA */ s_a = update_nz(peek(0xf452));
      /* $EEA2 CMP */ update_nz_inv_c(s_a - peek_zpg(0x04));
      /* $EEA4 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xeed4) : 0xeea6;
      branchTarget = true;
      break;
    }
    case 0xeed4: {
      CYCLES(0xeed4, 4);
      /* $EED4 CPY */ update_nz_inv_c(s_y - 0x00);
      /* $EED6 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xef10) : 0xeed8;
      branchTarget = true;
      break;
    }
    case 0xef10: {
      CYCLES(0xef10, 2);
      /* $EF10 LDX */ s_x = update_nz(0x64);
      s_pc = 0xef12;
      break;
    }
    case 0xef12: {
      CYCLES(0xef12, 7);
      /* $EF12 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xef12);
                      push16(0xef14);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xef19: {
      CYCLES(0xef19, 18);
      /* $EF19 LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_io_owed = 11; /* $EF1B STA */ poke(0xef40, s_a);
      s_io_owed = 7; /* $EF1E STA */ poke(0xef24, s_a);
      /* $EF21 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xef21);
                      push16(0xef23);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xef26: {
      CYCLES(0xef26, 6);
      s_io_owed = 2; /* $EF26 LDA */ s_a = update_nz(peek(0xf44f));
      /* $EF29 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xef31) : 0xef2b;
      branchTarget = true;
      break;
    }
    case 0xef2b: {
      CYCLES(0xef2b, 4);
      /* $EF2B DEX */ s_x = update_nz(s_x - 1);
      /* $EF2C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xef12) : 0xef2e;
      branchTarget = true;
      break;
    }
    case 0xef31: {
      CYCLES(0xef31, 7);
      /* $EF31 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xef31);
                      push16(0xef33);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xef38: {
      CYCLES(0xef38, 14);
      /* $EF38 LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_io_owed = 7; /* $EF3A STA */ poke(0xef41, s_a);
      /* $EF3D BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xef3d);
                      push16(0xef3f);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xef45: {
      CYCLES(0xef45, 6);
      /* $EF45 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xef46: {
      switch (select_variant_upper(s_sites_high_ef46, 1, s_values_high_ef46, s_bodies_high_ef46, 2)) {
      case 0:
      CYCLES(0xef46, 6);
      // WARNING: operand self modification.
      /* $EF46 SEC */ s_status |= STATUS_C;
      /* $EF47 LDA */ s_a = update_nz(0x00);
      /* $EF49 LDX */ s_x = update_nz(0x00);
      s_pc = 0xef4b;
      break;
      case 451:
      CYCLES(0xef46, 2);
      // WARNING: operand self modification.
      /* $EF46 LDY */ s_y = update_nz(peek(0xef47));
      s_pc = 0xef48;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xef48: {
      CYCLES(0xef48, 14);
      s_io_owed = 9; /* $EF48 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_upper_rechecks++;
      if (upper_read_store(0xef4a) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 9;
        s_remaining_cycles += 9;
        s_pc = 0xef4a;
        return true;
      }
      s_io_owed = 4; /* $EF4A STA */ poke(0xe0df + s_y, s_a);
      /* $EF4D DEY */ s_y = update_nz(s_y - 1);
      // WARNING: operand self modification.
      /* $EF4E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xef50 + (int8_t)peek(0xef4f))) : 0xef50;
      branchTarget = true;
      break;
    }
    case 0xef4b: {
      CYCLES(0xef4b, 8);
      s_io_owed = 4; /* $EF4B ADC */ tmp = peek(0x4000 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: operand self modification.
      /* $EF4E DEX */ s_x = update_nz(s_x - 1);
      /* $EF4F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xef4b) : 0xef51;
      branchTarget = true;
      break;
    }
    case 0xef50: {
      CYCLES(0xef50, 7);
      s_io_owed = 3; /* $EF50 STY */ poke(0xe0e5, s_y);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF53 LDA */ s_a = update_nz(peek_zpg(peek(0xef54)));
      s_pc = 0xef55;
      break;
    }
    case 0xef51: {
      CYCLES(0xef51, 4);
      /* $EF51 CMP */ update_nz_inv_c(s_a - 0x5d);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF53 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xef55 + (int8_t)peek(0xef54))) : 0xef55;
      branchTarget = true;
      break;
    }
    case 0xef55: {
      switch (select_variant_upper(s_sites_high_ef55, 1, s_values_high_ef55, s_bodies_high_ef55, 2)) {
      case 3:
      CYCLES(0xef55, 6);
      // WARNING: operand self modification.
      /* $EF55 CLC */ s_status &= ~STATUS_C;
      /* $EF56 LDA */ s_a = update_nz(0x00);
      /* $EF58 LDY */ s_y = update_nz(0x00);
      s_pc = 0xef5a;
      break;
      case 454:
      CYCLES(0xef55, 4);
      // WARNING: operand self modification.
      /* $EF55 CMP */ update_nz_inv_c(s_a - peek(0xef56));
      /* $EF57 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xef5c) : 0xef59;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xef5a: {
      CYCLES(0xef5a, 8);
      s_io_owed = 4; /* $EF5A SBC */ tmp = peek(0x4300 + s_y), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $EF5D DEY */ s_y = update_nz(s_y - 1);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF5E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xef60 + (int8_t)peek(0xef5f))) : 0xef60;
      branchTarget = true;
      break;
    }
    case 0xef5c: {
      CYCLES(0xef5c, 8);
      /* $EF5C LDA */ s_a = update_nz(0x00);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 2; /* $EF5E LDX */ s_x = update_nz(peek(peek16(0xef5f)));
      s_upper_rechecks++;
      if (upper_read_store(0xef61) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 2;
        s_remaining_cycles += 2;
        s_pc = 0xef61;
        return true;
      }
      /* $EF61 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xef78) : 0xef63;
      branchTarget = true;
      break;
    }
    case 0xef60: {
      CYCLES(0xef60, 4);
      /* $EF60 CMP */ update_nz_inv_c(s_a - 0xf5);
      /* $EF62 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xef73) : 0xef64;
      branchTarget = true;
      break;
    }
    case 0xef63: {
      CYCLES(0xef63, 4);
      /* $EF63 CPX */ update_nz_inv_c(s_x - 0x03);
      /* $EF65 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xef78) : 0xef67;
      branchTarget = true;
      break;
    }
    case 0xef64: {
      CYCLES(0xef64, 4);
      /* $EF64 LDA */ s_a = update_nz(0x00);
      /* $EF66 LDY */ s_y = update_nz(0xc0);
      s_pc = 0xef68;
      break;
    }
    case 0xef67: {
      CYCLES(0xef67, 4);
      /* $EF67 CPX */ update_nz_inv_c(s_x - 0x04);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF69 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xef6b + (int8_t)peek(0xef6a))) : 0xef6b;
      branchTarget = true;
      break;
    }
    case 0xef68: {
      CYCLES(0xef68, 10);
      /* $EF68 SEC */ s_status |= STATUS_C;
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 4; /* $EF69 ADC */ tmp = peek(peek16(0xef6a) + s_y), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_upper_rechecks++;
      if (upper_read_store(0xef6c) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 4;
        s_remaining_cycles += 4;
        s_pc = 0xef6c;
        return true;
      }
      /* $EF6C DEY */ s_y = update_nz(s_y - 1);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF6D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xef6f + (int8_t)peek(0xef6e))) : 0xef6f;
      branchTarget = true;
      break;
    }
    case 0xef6b: {
      CYCLES(0xef6b, 4);
      /* $EF6B CPX */ update_nz_inv_c(s_x - 0x0a);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF6D BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xef6f + (int8_t)peek(0xef6e))) : 0xef6f;
      branchTarget = true;
      break;
    }
    case 0xef6f: {
      switch (select_variant_upper(s_sites_high_ef6f, 1, s_values_high_ef6f, s_bodies_high_ef6f, 2)) {
      case 459:
      CYCLES(0xef6f, 7);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF6F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xef6f);
                      push16(0xef71);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 8:
      CYCLES(0xef6f, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF6F CMP */ update_nz_inv_c(s_a - peek(0xef70));
      s_pc = 0xef71;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xef71: {
      CYCLES(0xef71, 2);
      /* $EF71 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xef76) : 0xef73;
      branchTarget = true;
      break;
    }
    case 0xef76: {
      switch (select_variant_upper(s_sites_high_ef76, 1, s_values_high_ef76, s_bodies_high_ef76, 2)) {
      case 460:
      CYCLES(0xef76, 3);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF76 LDA */ s_a = update_nz(peek_zpg(peek(0xef77)));
      s_pc = 0xef78;
      break;
      case 10:
      CYCLES(0xef76, 2);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF76 LDA */ s_a = update_nz(peek(0xef77));
      s_pc = 0xef78;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xef78: {
      switch (select_variant_upper(s_sites_high_ef78, 1, s_values_high_ef78, s_bodies_high_ef78, 2)) {
      case 11:
      CYCLES(0xef78, 4);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EF78 STA */ poke(peek16(0xef79), s_a);
      s_pc = 0xef7b;
      break;
      case 461:
      CYCLES(0xef78, 8);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF78 LDY */ s_y = update_nz(peek(0xef79));
      s_io_owed = 0; /* $EF7A STA */ poke(peek16_zpg(0x3e) + s_y, s_a);
      s_pc = 0xef7c;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return false;
      }
      break;
    }
    case 0xef7b: {
      CYCLES(0xef7b, 6);
      /* $EF7B LDA */ s_a = update_nz(0xad);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EF7D STA */ poke(peek16(0xef7e), s_a);
      s_pc = 0xef80;
      break;
    }
    case 0xef7c: {
      CYCLES(0xef7c, 12);
      /* $EF7C INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 6; /* $EF7D LDA */ s_a = update_nz(peek(peek16(0xef7e)));
      s_upper_rechecks++;
      if (upper_read_store(0xef80) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 6;
        s_remaining_cycles += 6;
        s_pc = 0xef80;
        return true;
      }
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EF80 STA */ poke(peek16_zpg(peek(0xef81)) + s_y, s_a);
      s_pc = 0xef82;
      break;
    }
    case 0xef80: {
      CYCLES(0xef80, 6);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF80 LDA */ s_a = update_nz(peek(0xef81));
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      s_io_owed = 0; /* $EF82 STA */ poke(peek16(0xef83), s_a);
      s_pc = 0xef85;
      break;
    }
    case 0xef82: {
      CYCLES(0xef82, 34);
      // WARNING: operand self modification.
      // WARNING: operand self modification.
      /* $EF82 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 28; /* $EF83 LDA */ s_a = update_nz(peek(0xe0e1));
      s_io_owed = 22; /* $EF86 STA */ poke(peek16_zpg(0x3e) + s_y, s_a);
      s_upper_rechecks++;
      if (upper_read_store(0xef88) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 22;
        s_remaining_cycles += 22;
        s_pc = 0xef88;
        return true;
      }
      /* $EF88 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 16; /* $EF89 LDA */ s_a = update_nz(peek(0xe0e2));
      s_io_owed = 10; /* $EF8C STA */ poke(peek16_zpg(0x3e) + s_y, s_a);
      s_upper_rechecks++;
      if (upper_read_store(0xef8e) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 10;
        s_remaining_cycles += 10;
        s_pc = 0xef8e;
        return true;
      }
      /* $EF8E INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 4; /* $EF8F LDA */ s_a = update_nz(peek(0xe0e3));
      /* $EF92 CMP */ update_nz_inv_c(s_a - 0x64);
      /* $EF94 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xefb0) : 0xef96;
      branchTarget = true;
      break;
    }
    case 0xef85: {
      CYCLES(0xef85, 8);
      /* $EF85 LDY */ s_y = update_nz(0x02);
      /* $EF87 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xef96: {
      CYCLES(0xef96, 7);
      /* $EF96 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xef96);
                      push16(0xef98);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xef9d: {
      CYCLES(0xef9d, 15);
      /* $EF9D LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_io_owed = 8; /* $EF9F STA */ poke(0xe0e5, s_a);
      s_io_owed = 4; /* $EFA2 LDX */ s_x = update_nz(peek(0xe0e0));
      /* $EFA5 CPX */ update_nz_inv_c(s_x - 0x05);
      /* $EFA7 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xefb0) : 0xefa9;
      branchTarget = true;
      break;
    }
    case 0xefa9: {
      CYCLES(0xefa9, 4);
      /* $EFA9 CPX */ update_nz_inv_c(s_x - 0x0a);
      /* $EFAB BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xefb0) : 0xefad;
      branchTarget = true;
      break;
    }
    case 0xefad: {
      CYCLES(0xefad, 4);
      /* $EFAD CLC */ s_status &= ~STATUS_C;
      /* $EFAE ADC */ tmp = 0x10, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0xefb0;
      break;
    }
    case 0xefb0: {
      CYCLES(0xefb0, 16);
      s_io_owed = 10; /* $EFB0 STA */ poke(peek16_zpg(0x3e) + s_y, s_a);
      s_upper_rechecks++;
      if (upper_read_store(0xefb2) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 10;
        s_remaining_cycles += 10;
        s_pc = 0xefb2;
        return true;
      }
      /* $EFB2 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 4; /* $EFB3 LDA */ s_a = update_nz(peek(0xe0e4));
      /* $EFB6 CMP */ update_nz_inv_c(s_a - 0x64);
      /* $EFB8 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xefc3) : 0xefba;
      branchTarget = true;
      break;
    }
    case 0xefba: {
      CYCLES(0xefba, 7);
      /* $EFBA BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xefba);
                      push16(0xefbc);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xefc1: {
      CYCLES(0xefc1, 3);
      /* $EFC1 LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_pc = 0xefc3;
      break;
    }
    case 0xefc3: {
      CYCLES(0xefc3, 15);
      s_io_owed = 9; /* $EFC3 STA */ poke(peek16_zpg(0x3e) + s_y, s_a);
      s_upper_rechecks++;
      if (upper_read_store(0xefc5) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 9;
        s_remaining_cycles += 9;
        s_pc = 0xefc5;
        return true;
      }
      /* $EFC5 INY */ s_y = update_nz(s_y + 1);
      /* $EFC6 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xefc6);
                      push16(0xefc8);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xefcd: {
      CYCLES(0xefcd, 11);
      /* $EFCD LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_io_owed = 4; /* $EFCF LDX */ s_x = update_nz(peek(0xe0e5));
      /* $EFD2 CPX */ update_nz_inv_c(s_x - 0x08);
      /* $EFD4 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xefd9) : 0xefd6;
      branchTarget = true;
      break;
    }
    case 0xefd6: {
      CYCLES(0xefd6, 4);
      /* $EFD6 CLC */ s_status &= ~STATUS_C;
      /* $EFD7 ADC */ tmp = 0x04, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0xefd9;
      break;
    }
    case 0xefd9: {
      CYCLES(0xefd9, 32);
      s_io_owed = 26; /* $EFD9 STA */ poke(peek16_zpg(0x3e) + s_y, s_a);
      s_upper_rechecks++;
      if (upper_read_store(0xefdb) != 3) {
        s_upper_recheck_exits++;
        s_cycles -= 26;
        s_remaining_cycles += 26;
        s_pc = 0xefdb;
        return true;
      }
      /* $EFDB CLC */ s_status &= ~STATUS_C;
      /* $EFDC LDA */ s_a = update_nz(peek_zpg(0x3e));
      /* $EFDE ADC */ tmp = 0x07, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $EFE0 STA */ poke_zpg(0x3e, s_a);
      /* $EFE2 LDA */ s_a = update_nz(peek_zpg(0x3f));
      /* $EFE4 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $EFE6 STA */ poke_zpg(0x3f, s_a);
      /* $EFE8 LDY */ s_y = update_nz(0x06);
      /* $EFEA RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    default:
      fprintf(stderr, "Unrecorded code in language-card store high at $%04X\n", s_pc);
      error_handler(s_pc);
      return false;
    }
    s_upper_rechecks++;
    if (upper_read_store(s_pc) != 3) {
      s_upper_recheck_exits++;
      return true; /* the next pc is in another store or main RAM */
    }
  }
  return true;
}

static bool upper_dispatch(void) {
  bool ok = false;
  const int before = s_remaining_cycles;
  s_upper_dispatches++;
  switch (upper_read_store(s_pc)) {
  case 0:
    ok = store_rom();
    break;
  case 1:
    ok = store_bank1();
    break;
  case 2:
    ok = store_bank2();
    break;
  case 3:
    ok = store_high();
    break;
  default:
    fprintf(stderr, "Unrecorded language-card mapping at $%04X\n", s_pc);
    error_handler(s_pc);
    return false;
  }
  if (before > s_remaining_cycles)
    s_upper_cycles += (uint64_t)(before - s_remaining_cycles);
  return ok;
}

void run_emulated(unsigned run_cycles) {
  bool branchTarget = true;
  s_remaining_cycles += (int)run_cycles;
  while (s_remaining_cycles > 0) {
    uint16_t tmp16;
    uint8_t tmp;
    switch (s_pc) {
    case 0x0000: {
      CYCLES(0x0000, 7);
      // WARNING: operand self modification.
      // WARNING: opcode self modification.
      /* $0000 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x0000);
                      push16(0x0002);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x0002: {
      CYCLES(0x0002, 0);
      // WARNING: opcode self modification.
      /* $0002 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0002);
                      error_handler(s_pc);
      break;
    }
    case 0x0045: {
      CYCLES(0x0045, 0);
      // WARNING: opcode self modification.
      /* $0045 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0045);
                      error_handler(s_pc);
      break;
    }
    case 0x0055: {
      CYCLES(0x0055, 0);
      // WARNING: opcode self modification.
      /* $0055 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0055);
                      error_handler(s_pc);
      break;
    }
    case 0x0082: {
      CYCLES(0x0082, 0);
      // WARNING: opcode self modification.
      /* $0082 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0082);
                      error_handler(s_pc);
      break;
    }
    case 0x00f8: {
      CYCLES(0x00f8, 0);
      // WARNING: opcode self modification.
      /* $00F8 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x00f8);
                      error_handler(s_pc);
      break;
    }
    case 0x03a2: {
      CYCLES(0x03a2, 0);
      /* $03A2 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x03a2);
                      error_handler(s_pc);
      break;
    }
    case 0x0500: {
      CYCLES(0x0500, 3);
      // WARNING: opcode self modification.
      /* $0500 JMP */ s_pc = 0x0569;
      branchTarget = true;
      break;
    }
    case 0x0503: {
      CYCLES(0x0503, 2);
      /* $0503 LDY */ s_y = update_nz(0x20);
      s_pc = 0x0505;
      break;
    }
    case 0x0505: {
      CYCLES(0x0505, 4);
      /* $0505 DEY */ s_y = update_nz(s_y - 1);
      /* $0506 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0560) : 0x0508;
      branchTarget = true;
      break;
    }
    case 0x0508: {
      CYCLES(0x0508, 6);
      s_io_owed = 2; /* $0508 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $050B BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0508) : 0x050d;
      branchTarget = true;
      break;
    }
    case 0x050d: {
      CYCLES(0x050d, 4);
      /* $050D EOR */ s_a = update_nz(s_a ^ 0xd5);
      /* $050F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0505) : 0x0511;
      branchTarget = true;
      break;
    }
    case 0x0511: {
      CYCLES(0x0511, 6);
      s_io_owed = 2; /* $0511 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0514 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0511) : 0x0516;
      branchTarget = true;
      break;
    }
    case 0x0516: {
      CYCLES(0x0516, 4);
      /* $0516 CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $0518 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x050d) : 0x051a;
      branchTarget = true;
      break;
    }
    case 0x051a: {
      CYCLES(0x051a, 6);
      s_io_owed = 2; /* $051A LDA */ s_a = update_nz(peek(0xc0ec));
      /* $051D BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x051a) : 0x051f;
      branchTarget = true;
      break;
    }
    case 0x051f: {
      CYCLES(0x051f, 4);
      /* $051F CMP */ update_nz_inv_c(s_a - 0xad);
      /* $0521 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x050d) : 0x0523;
      branchTarget = true;
      break;
    }
    case 0x0523: {
      CYCLES(0x0523, 9);
      /* $0523 PHA */ push8(s_a);
      /* $0524 PLA */ s_a = update_nz(pop8());
      /* $0525 LDY */ s_y = update_nz(0x56);
      s_pc = 0x0527;
      break;
    }
    case 0x0527: {
      CYCLES(0x0527, 6);
      s_io_owed = 2; /* $0527 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $052A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0527) : 0x052c;
      branchTarget = true;
      break;
    }
    case 0x052c: {
      CYCLES(0x052c, 8);
      s_io_owed = 4; /* $052C BIT */ tmp = peek(0xc000), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $052F CMP */ update_nz_inv_c(s_a - 0xaf);
      /* $0531 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0564) : 0x0533;
      branchTarget = true;
      break;
    }
    case 0x0533: {
      CYCLES(0x0533, 4);
      /* $0533 DEY */ s_y = update_nz(s_y - 1);
      /* $0534 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0527) : 0x0536;
      branchTarget = true;
      break;
    }
    case 0x0536: {
      CYCLES(0x0536, 2);
      /* $0536 LDY */ s_y = update_nz(0x00);
      s_pc = 0x0538;
      break;
    }
    case 0x0538: {
      CYCLES(0x0538, 6);
      s_io_owed = 2; /* $0538 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $053B BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0538) : 0x053d;
      branchTarget = true;
      break;
    }
    case 0x053d: {
      CYCLES(0x053d, 8);
      s_io_owed = 4; /* $053D BIT */ tmp = peek(0xc000), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $0540 CMP */ update_nz_inv_c(s_a - 0xaf);
      /* $0542 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0564) : 0x0544;
      branchTarget = true;
      break;
    }
    case 0x0544: {
      CYCLES(0x0544, 4);
      /* $0544 DEY */ s_y = update_nz(s_y - 1);
      /* $0545 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0538) : 0x0547;
      branchTarget = true;
      break;
    }
    case 0x0547: {
      CYCLES(0x0547, 6);
      s_io_owed = 2; /* $0547 LDY */ s_y = update_nz(peek(0xc0ec));
      /* $054A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0547) : 0x054c;
      branchTarget = true;
      break;
    }
    case 0x054c: {
      CYCLES(0x054c, 7);
      /* $054C PHA */ push8(s_a);
      /* $054D PLA */ s_a = update_nz(pop8());
      s_pc = 0x054e;
      break;
    }
    case 0x054e: {
      CYCLES(0x054e, 6);
      s_io_owed = 2; /* $054E LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0551 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x054e) : 0x0553;
      branchTarget = true;
      break;
    }
    case 0x0553: {
      CYCLES(0x0553, 4);
      /* $0553 CMP */ update_nz_inv_c(s_a - 0xde);
      /* $0555 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0560) : 0x0557;
      branchTarget = true;
      break;
    }
    case 0x0557: {
      CYCLES(0x0557, 6);
      s_io_owed = 2; /* $0557 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $055A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0557) : 0x055c;
      branchTarget = true;
      break;
    }
    case 0x055c: {
      CYCLES(0x055c, 4);
      /* $055C CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $055E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0562) : 0x0560;
      branchTarget = true;
      break;
    }
    case 0x0560: {
      CYCLES(0x0560, 8);
      /* $0560 SEC */ s_status |= STATUS_C;
      /* $0561 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0562: {
      CYCLES(0x0562, 8);
      /* $0562 CLC */ s_status &= ~STATUS_C;
      /* $0563 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0564: {
      CYCLES(0x0564, 12);
      s_io_owed = 8; /* $0564 STA */ poke(0x07f6, s_a);
      /* $0567 SEC */ s_status |= STATUS_C;
      /* $0568 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0569: {
      CYCLES(0x0569, 6);
      /* $0569 JSR */ push16(0x056b), s_pc = 0x06e0;
      branchTarget = true;
      break;
    }
    case 0x056c: {
      CYCLES(0x056c, 6);
      /* $056C JSR */ push16(0x056e), s_pc = 0x06b3;
      branchTarget = true;
      break;
    }
    case 0x056f: {
      CYCLES(0x056f, 0);
      /* $056F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x056f);
                      error_handler(s_pc);
      break;
    }
    case 0x05fe: {
      CYCLES(0x05fe, 6);
      /* $05FE LDY */ s_y = update_nz(0xff);
      // WARNING: opcode self modification.
      s_io_owed = 0; /* $0600 LDX */ s_x = update_nz(peek(0x064c));
      s_pc = 0x0603;
      break;
    }
    case 0x0603: {
      CYCLES(0x0603, 6);
      s_io_owed = 2; /* $0603 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0606 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0603) : 0x0608;
      branchTarget = true;
      break;
    }
    case 0x0608: {
      CYCLES(0x0608, 4);
      /* $0608 CMP */ update_nz_inv_c(s_a - 0xd5);
      /* $060A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0613) : 0x060c;
      branchTarget = true;
      break;
    }
    case 0x060c: {
      CYCLES(0x060c, 4);
      /* $060C DEY */ s_y = update_nz(s_y - 1);
      /* $060D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0603) : 0x060f;
      branchTarget = true;
      break;
    }
    case 0x060f: {
      CYCLES(0x060f, 4);
      /* $060F DEX */ s_x = update_nz(s_x - 1);
      // WARNING: opcode self modification.
      /* $0610 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0603) : 0x0612;
      branchTarget = true;
      break;
    }
    case 0x0612: {
      CYCLES(0x0612, 6);
      /* $0612 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0613: {
      CYCLES(0x0613, 6);
      s_io_owed = 2; /* $0613 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0616 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0613) : 0x0618;
      branchTarget = true;
      break;
    }
    case 0x0618: {
      CYCLES(0x0618, 4);
      /* $0618 CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $061A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0621) : 0x061c;
      branchTarget = true;
      break;
    }
    case 0x061c: {
      CYCLES(0x061c, 0);
      /* $061C ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x061c);
                      error_handler(s_pc);
      break;
    }
    case 0x0621: {
      CYCLES(0x0621, 6);
      s_io_owed = 2; /* $0621 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0624 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0621) : 0x0626;
      branchTarget = true;
      break;
    }
    case 0x0626: {
      CYCLES(0x0626, 4);
      /* $0626 CMP */ update_nz_inv_c(s_a - 0x96);
      /* $0628 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x062f) : 0x062a;
      branchTarget = true;
      break;
    }
    case 0x062a: {
      CYCLES(0x062a, 4);
      /* $062A DEY */ s_y = update_nz(s_y - 1);
      /* $062B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0603) : 0x062d;
      branchTarget = true;
      break;
    }
    case 0x062d: {
      CYCLES(0x062d, 0);
      /* $062D ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x062d);
                      error_handler(s_pc);
      break;
    }
    case 0x062f: {
      CYCLES(0x062f, 2);
      // WARNING: operand self modification.
      /* $062F LDY */ s_y = update_nz(peek(0x0630));
      s_pc = 0x0631;
      break;
    }
    case 0x0631: {
      CYCLES(0x0631, 6);
      s_io_owed = 2; /* $0631 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $0634 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0631) : 0x0636;
      branchTarget = true;
      break;
    }
    case 0x0636: {
      CYCLES(0x0636, 5);
      /* $0636 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      /* $0637 STA */ poke_zpg(0x50, s_a);
      s_pc = 0x0639;
      break;
    }
    case 0x0639: {
      CYCLES(0x0639, 6);
      s_io_owed = 2; /* $0639 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $063C BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0639) : 0x063e;
      branchTarget = true;
      break;
    }
    case 0x063e: {
      CYCLES(0x063e, 14);
      /* $063E AND */ s_a = update_nz(s_a & peek_zpg(0x50));
      /* $0640 STA */ poke_zpg(0x50, s_a);
      /* $0642 DEY */ s_y = update_nz(s_y - 1);
      s_io_owed = 2; /* $0643 STX */ poke(0x064c, s_x);
      /* $0646 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0631) : 0x0648;
      branchTarget = true;
      break;
    }
    case 0x0648: {
      CYCLES(0x0648, 10);
      /* $0648 CLC */ s_status &= ~STATUS_C;
      /* $0649 LDX */ s_x = update_nz(0x01);
      /* $064B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x064d: {
      CYCLES(0x064d, 6);
      /* $064D JSR */ push16(0x064f), s_pc = 0x05fe;
      branchTarget = true;
      break;
    }
    case 0x0650: {
      CYCLES(0x0650, 2);
      /* $0650 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x0655) : 0x0652;
      branchTarget = true;
      break;
    }
    case 0x0652: {
      CYCLES(0x0652, 6);
      /* $0652 JSR */ push16(0x0654), s_pc = 0x0503;
      branchTarget = true;
      break;
    }
    case 0x0655: {
      CYCLES(0x0655, 32);
      /* $0655 LDA */ s_a = update_nz(0x00);
      s_io_owed = 26; /* $0657 ADC */ tmp = peek(0x07e2), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 22; /* $065A STA */ poke(0x07e2, s_a);
      s_io_owed = 18; /* $065D LDA */ s_a = update_nz(peek(0xc0e0));
      s_io_owed = 14; /* $0660 LDA */ s_a = update_nz(peek(0xc0e2));
      s_io_owed = 10; /* $0663 LDA */ s_a = update_nz(peek(0xc0e4));
      s_io_owed = 6; /* $0666 LDA */ s_a = update_nz(peek(0xc0e6));
      /* $0669 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0681: {
      CYCLES(0x0681, 2);
      /* $0681 LDX */ s_x = update_nz(0x20);
      s_pc = 0x0683;
      break;
    }
    case 0x0683: {
      CYCLES(0x0683, 4);
      /* $0683 DEX */ s_x = update_nz(s_x - 1);
      /* $0684 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0683) : 0x0686;
      branchTarget = true;
      break;
    }
    case 0x0686: {
      CYCLES(0x0686, 6);
      /* $0686 SEC */ s_status |= STATUS_C;
      /* $0687 SBC */ tmp = 0x01, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $0689 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0681) : 0x068b;
      branchTarget = true;
      break;
    }
    case 0x068b: {
      CYCLES(0x068b, 6);
      /* $068B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x06a6: {
      CYCLES(0x06a6, 6);
      /* $06A6 JSR */ push16(0x06a8), s_pc = 0x06e0;
      branchTarget = true;
      break;
    }
    case 0x06a9: {
      CYCLES(0x06a9, 8);
      /* $06A9 CLC */ s_status &= ~STATUS_C;
      /* $06AA RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x06b3: {
      CYCLES(0x06b3, 16);
      /* $06B3 TXA */ s_a = update_nz(s_x);
      /* $06B4 PHA */ push8(s_a);
      /* $06B5 TYA */ s_a = update_nz(s_y);
      /* $06B6 PHA */ push8(s_a);
      /* $06B7 JSR */ push16(0x06b9), s_pc = 0x0738;
      branchTarget = true;
      break;
    }
    case 0x06ba: {
      CYCLES(0x06ba, 16);
      /* $06BA PLA */ s_a = update_nz(pop8());
      /* $06BB STA */ poke_zpg(0x52, s_a);
      /* $06BD PLA */ s_a = update_nz(pop8());
      /* $06BE STA */ poke_zpg(0x53, s_a);
      /* $06C0 LDY */ s_y = update_nz(0x04);
      s_pc = 0x06c2;
      break;
    }
    case 0x06c2: {
      CYCLES(0x06c2, 9);
      s_io_owed = 4; /* $06C2 LDA */ s_a = update_nz(peek(peek16_zpg(0x52) + s_y));
      /* $06C4 INY */ s_y = update_nz(s_y + 1);
      /* $06C5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x06c9) : 0x06c7;
      branchTarget = true;
      break;
    }
    case 0x06c7: {
      CYCLES(0x06c7, 0);
      /* $06C7 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x06c7);
                      error_handler(s_pc);
      break;
    }
    case 0x06c9: {
      CYCLES(0x06c9, 13);
      /* $06C9 TAX */ s_x = update_nz(s_a);
      s_io_owed = 7; /* $06CA LDA */ s_a = update_nz(peek(0x06d3 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 3; /* $06CD STA */ poke(0x07e0, s_a);
      /* $06D0 JMP */ s_pc = 0x07df;
      branchTarget = true;
      break;
    }
    case 0x06e0: {
      CYCLES(0x06e0, 2);
      /* $06E0 LDX */ s_x = update_nz(0x0f);
      s_pc = 0x06e2;
      break;
    }
    case 0x06e2: {
      CYCLES(0x06e2, 28);
      /* $06E2 LDA */ s_a = update_nz(peek_zpg((uint8_t)(0x50 + s_x)));
      /* $06E4 PHA */ push8(s_a);
      s_io_owed = 17; /* $06E5 LDA */ s_a = update_nz(peek(0x07e5 + s_x));
      /* $06E8 STA */ poke_zpg((uint8_t)(0x50 + s_x), s_a);
      /* $06EA PLA */ s_a = update_nz(pop8());
      s_io_owed = 4; /* $06EB STA */ poke(0x07e5 + s_x, s_a);
      /* $06EE DEX */ s_x = update_nz(s_x - 1);
      /* $06EF BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x06e2) : 0x06f1;
      branchTarget = true;
      break;
    }
    case 0x06f1: {
      CYCLES(0x06f1, 6);
      /* $06F1 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0700: {
      CYCLES(0x0700, 6);
      // WARNING: opcode self modification.
      /* $0700 JSR */ push16(0x0702), s_pc = 0x0710;
      branchTarget = true;
      break;
    }
    case 0x0703: {
      CYCLES(0x0703, 17);
      /* $0703 LDA */ s_a = update_nz(peek_zpg(0x54));
      /* $0705 STA */ poke_zpg(0x52, s_a);
      /* $0707 LDA */ s_a = update_nz(peek_zpg(0x55));
      /* $0709 STA */ poke_zpg(0x53, s_a);
      /* $070B LDY */ s_y = update_nz(0x00);
      /* $070D JMP */ s_pc = 0x06c2;
      branchTarget = true;
      break;
    }
    case 0x0710: {
      CYCLES(0x0710, 11);
      s_io_owed = 6; /* $0710 LDA */ s_a = update_nz(peek(peek16_zpg(0x52) + s_y));
      /* $0712 EOR */ s_a = update_nz(s_a ^ 0x03);
      /* $0714 INY */ s_y = update_nz(s_y + 1);
      /* $0715 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0719) : 0x0717;
      branchTarget = true;
      break;
    }
    case 0x0717: {
      CYCLES(0x0717, 0);
      /* $0717 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0717);
                      error_handler(s_pc);
      break;
    }
    case 0x0719: {
      CYCLES(0x0719, 12);
      /* $0719 STA */ poke_zpg(0x54, s_a);
      s_io_owed = 4; /* $071B LDA */ s_a = update_nz(peek(peek16_zpg(0x52) + s_y));
      /* $071D INY */ s_y = update_nz(s_y + 1);
      /* $071E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0722) : 0x0720;
      branchTarget = true;
      break;
    }
    case 0x0720: {
      CYCLES(0x0720, 0);
      /* $0720 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0720);
                      error_handler(s_pc);
      break;
    }
    case 0x0722: {
      CYCLES(0x0722, 11);
      /* $0722 EOR */ s_a = update_nz(s_a ^ 0xd9);
      // WARNING: performs self modification.
      /* $0724 STA */ poke_zpg(0x55, s_a);
      /* $0726 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0727: {
      CYCLES(0x0727, 6);
      /* $0727 JSR */ push16(0x0729), s_pc = 0x0710;
      branchTarget = true;
      break;
    }
    case 0x072a: {
      CYCLES(0x072a, 14);
      /* $072A TYA */ s_a = update_nz(s_y);
      /* $072B PHA */ push8(s_a);
      /* $072C LDA */ s_a = update_nz(peek_zpg(0x56));
      /* $072E JSR */ push16(0x0730), s_pc = 0x0752;
      branchTarget = true;
      break;
    }
    case 0x0731: {
      CYCLES(0x0731, 12);
      /* $0731 STA */ poke_zpg(0x56, s_a);
      /* $0733 PLA */ s_a = update_nz(pop8());
      /* $0734 TAY */ s_y = update_nz(s_a);
      /* $0735 JMP */ s_pc = 0x06c2;
      branchTarget = true;
      break;
    }
    case 0x0738: {
      CYCLES(0x0738, 40);
      /* $0738 PLA */ s_a = update_nz(pop8());
      /* $0739 STA */ poke_zpg(0x54, s_a);
      /* $073B PLA */ s_a = update_nz(pop8());
      // WARNING: performs self modification.
      /* $073C STA */ poke_zpg(0x55, s_a);
      /* $073E PLA */ s_a = update_nz(pop8());
      /* $073F STA */ poke_zpg(0x52, s_a);
      /* $0741 PLA */ s_a = update_nz(pop8());
      /* $0742 STA */ poke_zpg(0x53, s_a);
      /* $0744 INC */ tmp16 = 0x52, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $0746 INC */ tmp16 = 0x54, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $0748 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x074c) : 0x074a;
      branchTarget = true;
      break;
    }
    case 0x074a: {
      CYCLES(0x074a, 0);
      /* $074A ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x074a);
                      error_handler(s_pc);
      break;
    }
    case 0x074c: {
      CYCLES(0x074c, 5);
      /* $074C JMP */ s_pc = peek16(0x0054);
      branchTarget = true;
      break;
    }
    case 0x074f: {
      CYCLES(0x074f, 6);
      /* $074F JSR */ push16(0x0751), s_pc = 0x0710;
      branchTarget = true;
      break;
    }
    case 0x0752: {
      CYCLES(0x0752, 5);
      /* $0752 JMP */ s_pc = peek16(0x0054);
      branchTarget = true;
      break;
    }
    case 0x0755: {
      CYCLES(0x0755, 6);
      /* $0755 JSR */ push16(0x0757), s_pc = 0x0710;
      branchTarget = true;
      break;
    }
    case 0x0758: {
      CYCLES(0x0758, 5);
      /* $0758 LDA */ s_a = update_nz(peek_zpg(0x56));
      /* $075A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0703) : 0x075c;
      branchTarget = true;
      break;
    }
    case 0x075c: {
      CYCLES(0x075c, 3);
      /* $075C JMP */ s_pc = 0x06c2;
      branchTarget = true;
      break;
    }
    case 0x075f: {
      CYCLES(0x075f, 9);
      s_io_owed = 4; /* $075F LDA */ s_a = update_nz(peek(peek16_zpg(0x52) + s_y));
      /* $0761 INY */ s_y = update_nz(s_y + 1);
      /* $0762 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0766) : 0x0764;
      branchTarget = true;
      break;
    }
    case 0x0764: {
      CYCLES(0x0764, 0);
      /* $0764 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0764);
                      error_handler(s_pc);
      break;
    }
    case 0x0766: {
      CYCLES(0x0766, 8);
      /* $0766 EOR */ s_a = update_nz(s_a ^ 0x4c);
      /* $0768 STA */ poke_zpg(0x56, s_a);
      /* $076A JMP */ s_pc = 0x06c2;
      branchTarget = true;
      break;
    }
    case 0x076d: {
      CYCLES(0x076d, 6);
      /* $076D JSR */ push16(0x076f), s_pc = 0x0710;
      branchTarget = true;
      break;
    }
    case 0x0770: {
      CYCLES(0x0770, 14);
      /* $0770 LDX */ s_x = update_nz(0x00);
      s_io_owed = 6; /* $0772 LDA */ s_a = update_nz(peek(peek16_zpg(0x54 + s_x)));
      /* $0774 STA */ poke_zpg(0x56, s_a);
      /* $0776 JMP */ s_pc = 0x06c2;
      branchTarget = true;
      break;
    }
    case 0x078a: {
      CYCLES(0x078a, 6);
      /* $078A JSR */ push16(0x078c), s_pc = 0x0710;
      branchTarget = true;
      break;
    }
    case 0x078d: {
      CYCLES(0x078d, 12);
      /* $078D TYA */ s_a = update_nz(s_y);
      /* $078E CLC */ s_status &= ~STATUS_C;
      /* $078F ADC */ tmp = peek_zpg(0x52), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $0791 STA */ poke_zpg(0x52, s_a);
      /* $0793 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x0797) : 0x0795;
      branchTarget = true;
      break;
    }
    case 0x0795: {
      CYCLES(0x0795, 0);
      /* $0795 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0795);
                      error_handler(s_pc);
      break;
    }
    case 0x0797: {
      CYCLES(0x0797, 17);
      /* $0797 LDA */ s_a = update_nz(peek_zpg(0x52));
      /* $0799 PHA */ push8(s_a);
      /* $079A LDA */ s_a = update_nz(peek_zpg(0x53));
      /* $079C PHA */ push8(s_a);
      /* $079D LDY */ s_y = update_nz(0x00);
      /* $079F JMP */ s_pc = 0x0703;
      branchTarget = true;
      break;
    }
    case 0x07a2: {
      CYCLES(0x07a2, 19);
      /* $07A2 PLA */ s_a = update_nz(pop8());
      /* $07A3 STA */ poke_zpg(0x53, s_a);
      /* $07A5 PLA */ s_a = update_nz(pop8());
      /* $07A6 STA */ poke_zpg(0x52, s_a);
      /* $07A8 LDY */ s_y = update_nz(0x00);
      /* $07AA JMP */ s_pc = 0x06c2;
      branchTarget = true;
      break;
    }
    case 0x07ad: {
      CYCLES(0x07ad, 6);
      /* $07AD JSR */ push16(0x07af), s_pc = 0x0710;
      branchTarget = true;
      break;
    }
    case 0x07b0: {
      CYCLES(0x07b0, 14);
      /* $07B0 LDA */ s_a = update_nz(peek_zpg(0x56));
      /* $07B2 LDX */ s_x = update_nz(0x00);
      s_io_owed = 3; /* $07B4 STA */ poke(peek16_zpg(0x54 + s_x), s_a);
      /* $07B6 JMP */ s_pc = 0x06c2;
      branchTarget = true;
      break;
    }
    case 0x07b9: {
      CYCLES(0x07b9, 9);
      s_io_owed = 4; /* $07B9 LDA */ s_a = update_nz(peek(peek16_zpg(0x52) + s_y));
      /* $07BB INY */ s_y = update_nz(s_y + 1);
      /* $07BC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x07c0) : 0x07be;
      branchTarget = true;
      break;
    }
    case 0x07be: {
      CYCLES(0x07be, 0);
      /* $07BE ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x07be);
                      error_handler(s_pc);
      break;
    }
    case 0x07c0: {
      CYCLES(0x07c0, 19);
      /* $07C0 EOR */ s_a = update_nz(s_a ^ 0x4c);
      /* $07C2 STA */ poke_zpg(0x54, s_a);
      /* $07C4 LDA */ s_a = update_nz(peek_zpg(0x56));
      /* $07C6 SEC */ s_status |= STATUS_C;
      /* $07C7 SBC */ tmp = peek_zpg(0x54), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $07C9 STA */ poke_zpg(0x56, s_a);
      /* $07CB JMP */ s_pc = 0x06c2;
      branchTarget = true;
      break;
    }
    case 0x07df: {
      CYCLES(0x07df, 3);
      // WARNING: operand self modification.
      /* $07DF JMP */ s_pc = peek16(0x07e0);
      branchTarget = true;
      break;
    }
    case 0x0801: {
      CYCLES(0x0801, 3);
      /* $0801 JMP */ s_pc = 0x0804;
      branchTarget = true;
      break;
    }
    case 0x0804: {
      CYCLES(0x0804, 41);
      /* $0804 LDA */ s_a = update_nz(0x00);
      s_io_owed = 35; /* $0806 STA */ poke(0x03f2, s_a);
      /* $0809 LDA */ s_a = update_nz(0xc6);
      s_io_owed = 29; /* $080B STA */ poke(0x03f3, s_a);
      /* $080E EOR */ s_a = update_nz(s_a ^ 0xa5);
      s_io_owed = 23; /* $0810 STA */ poke(0x03f4, s_a);
      /* $0813 LDA */ s_a = update_nz(0x00);
      s_io_owed = 17; /* $0815 STA */ poke(0x09c7, s_a);
      s_io_owed = 13; /* $0818 LDA */ s_a = update_nz(peek(0xc0e9));
      /* $081B LDA */ s_a = update_nz(0xb0);
      /* $081D STA */ poke_zpg(0x3e, s_a);
      /* $081F LDA */ s_a = update_nz(0x02);
      /* $0821 JSR */ push16(0x0823), s_pc = 0x0c00;
      branchTarget = true;
      break;
    }
    case 0x0824: {
      CYCLES(0x0824, 18);
      /* $0824 LDA */ s_a = update_nz(0xa0);
      /* $0826 STA */ poke_zpg(0x3e, s_a);
      /* $0828 LDA */ s_a = update_nz(0xa8);
      /* $082A PHA */ push8(s_a);
      /* $082B LDA */ s_a = update_nz(0x01);
      /* $082D JSR */ push16(0x082f), s_pc = 0x0c00;
      branchTarget = true;
      break;
    }
    case 0x0830: {
      CYCLES(0x0830, 13);
      /* $0830 LDA */ s_a = update_nz(0x05);
      /* $0832 PHA */ push8(s_a);
      /* $0833 LDA */ s_a = update_nz(0x00);
      /* $0835 JSR */ push16(0x0837), s_pc = 0x09c8;
      branchTarget = true;
      break;
    }
    case 0x0838: {
      CYCLES(0x0838, 6);
      s_io_owed = 2; /* $0838 LDA */ s_a = update_nz(peek(0x09c7));
      /* $083B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0804) : 0x083d;
      branchTarget = true;
      break;
    }
    case 0x083d: {
      CYCLES(0x083d, 3);
      /* $083D JMP */ s_pc = 0x0a05;
      branchTarget = true;
      break;
    }
    case 0x0856: {
      CYCLES(0x0856, 17);
      /* $0856 SEC */ s_status |= STATUS_C;
      /* $0857 LDX */ s_x = update_nz(0x60);
      /* $0859 STX */ poke_zpg(0x27, s_x);
      s_io_owed = 6; /* $085B LDA */ s_a = update_nz(peek(0xc08d + s_x));
      s_io_owed = 2; /* $085E LDA */ s_a = update_nz(peek(0xc08e + s_x));
      /* $0861 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x08df) : 0x0863;
      branchTarget = true;
      break;
    }
    case 0x0863: {
      CYCLES(0x0863, 29);
      s_io_owed = 25; /* $0863 LDA */ s_a = update_nz(peek(0x0800));
      /* $0866 STA */ poke_zpg(0x26, s_a);
      /* $0868 LDA */ s_a = update_nz(0xff);
      s_io_owed = 15; /* $086A STA */ poke(0xc08f + s_x, s_a);
      s_io_owed = 11; /* $086D ORA */ s_a = update_nz(s_a | peek(0xc08c + s_x));
      /* $0870 PHA */ push8(s_a);
      /* $0871 PLA */ s_a = update_nz(pop8());
      /* $0872 NOP */ (void)0;
      /* $0873 LDY */ s_y = update_nz(0x04);
      s_pc = 0x0875;
      break;
    }
    case 0x0875: {
      CYCLES(0x0875, 13);
      /* $0875 PHA */ push8(s_a);
      /* $0876 PLA */ s_a = update_nz(pop8());
      /* $0877 JSR */ push16(0x0879), s_pc = 0x08e4;
      branchTarget = true;
      break;
    }
    case 0x087a: {
      CYCLES(0x087a, 4);
      /* $087A DEY */ s_y = update_nz(s_y - 1);
      /* $087B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0875) : 0x087d;
      branchTarget = true;
      break;
    }
    case 0x087d: {
      CYCLES(0x087d, 8);
      /* $087D LDA */ s_a = update_nz(0xd5);
      /* $087F JSR */ push16(0x0881), s_pc = 0x08e3;
      branchTarget = true;
      break;
    }
    case 0x0882: {
      CYCLES(0x0882, 8);
      /* $0882 LDA */ s_a = update_nz(0xaa);
      /* $0884 JSR */ push16(0x0886), s_pc = 0x08e3;
      branchTarget = true;
      break;
    }
    case 0x0887: {
      CYCLES(0x0887, 8);
      /* $0887 LDA */ s_a = update_nz(0xad);
      /* $0889 JSR */ push16(0x088b), s_pc = 0x08e3;
      branchTarget = true;
      break;
    }
    case 0x088c: {
      CYCLES(0x088c, 6);
      /* $088C TYA */ s_a = update_nz(s_y);
      /* $088D LDY */ s_y = update_nz(0x56);
      /* $088F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0894) : 0x0891;
      branchTarget = true;
      break;
    }
    case 0x0891: {
      CYCLES(0x0891, 4);
      s_io_owed = 0; /* $0891 LDA */ s_a = update_nz(peek(0x0800 + s_y));
      s_pc = 0x0894;
      break;
    }
    case 0x0894: {
      CYCLES(0x0894, 26);
      s_io_owed = 22; /* $0894 EOR */ s_a = update_nz(s_a ^ peek(0x07ff + s_y));
      /* $0897 TAX */ s_x = update_nz(s_a);
      s_io_owed = 16; /* $0898 LDA */ s_a = update_nz(peek(0x0a28 + s_x));
      /* $089B LDX */ s_x = update_nz(peek_zpg(0x27));
      s_io_owed = 8; /* $089D STA */ poke(0xc08d + s_x, s_a);
      s_io_owed = 4; /* $08A0 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $08A3 DEY */ s_y = update_nz(s_y - 1);
      /* $08A4 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0891) : 0x08a6;
      branchTarget = true;
      break;
    }
    case 0x08a6: {
      CYCLES(0x08a6, 5);
      /* $08A6 LDA */ s_a = update_nz(peek_zpg(0x26));
      /* $08A8 NOP */ (void)0;
      s_pc = 0x08a9;
      break;
    }
    case 0x08a9: {
      CYCLES(0x08a9, 31);
      s_io_owed = 27; /* $08A9 EOR */ s_a = update_nz(s_a ^ peek(0x0700 + s_y));
      /* $08AC TAX */ s_x = update_nz(s_a);
      s_io_owed = 21; /* $08AD LDA */ s_a = update_nz(peek(0x0a28 + s_x));
      /* $08B0 LDX */ s_x = update_nz(0x60);
      /* $08B2 NOP */ (void)0;
      s_io_owed = 12; /* $08B3 STA */ poke(0xc08d + s_x, s_a);
      s_io_owed = 8; /* $08B6 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      s_io_owed = 4; /* $08B9 LDA */ s_a = update_nz(peek(0x0700 + s_y));
      /* $08BC INY */ s_y = update_nz(s_y + 1);
      /* $08BD BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x08a9) : 0x08bf;
      branchTarget = true;
      break;
    }
    case 0x08bf: {
      CYCLES(0x08bf, 15);
      /* $08BF TAX */ s_x = update_nz(s_a);
      s_io_owed = 9; /* $08C0 LDA */ s_a = update_nz(peek(0x0a28 + s_x));
      /* $08C3 LDX */ s_x = update_nz(peek_zpg(0x27));
      /* $08C5 JSR */ push16(0x08c7), s_pc = 0x08e6;
      branchTarget = true;
      break;
    }
    case 0x08c8: {
      CYCLES(0x08c8, 8);
      /* $08C8 LDA */ s_a = update_nz(0xde);
      /* $08CA JSR */ push16(0x08cc), s_pc = 0x08e3;
      branchTarget = true;
      break;
    }
    case 0x08cd: {
      CYCLES(0x08cd, 8);
      /* $08CD LDA */ s_a = update_nz(0xaa);
      /* $08CF JSR */ push16(0x08d1), s_pc = 0x08e3;
      branchTarget = true;
      break;
    }
    case 0x08d2: {
      CYCLES(0x08d2, 8);
      /* $08D2 LDA */ s_a = update_nz(0xeb);
      /* $08D4 JSR */ push16(0x08d6), s_pc = 0x08e3;
      branchTarget = true;
      break;
    }
    case 0x08d7: {
      CYCLES(0x08d7, 8);
      /* $08D7 LDA */ s_a = update_nz(0xff);
      /* $08D9 JSR */ push16(0x08db), s_pc = 0x08e3;
      branchTarget = true;
      break;
    }
    case 0x08dc: {
      CYCLES(0x08dc, 4);
      s_io_owed = 0; /* $08DC LDA */ s_a = update_nz(peek(0xc08e + s_x));
      s_pc = 0x08df;
      break;
    }
    case 0x08df: {
      CYCLES(0x08df, 10);
      s_io_owed = 6; /* $08DF LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $08E2 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x08e3: {
      CYCLES(0x08e3, 2);
      /* $08E3 CLC */ s_status &= ~STATUS_C;
      s_pc = 0x08e4;
      break;
    }
    case 0x08e4: {
      CYCLES(0x08e4, 7);
      /* $08E4 PHA */ push8(s_a);
      /* $08E5 PLA */ s_a = update_nz(pop8());
      s_pc = 0x08e6;
      break;
    }
    case 0x08e6: {
      CYCLES(0x08e6, 15);
      s_io_owed = 10; /* $08E6 STA */ poke(0xc08d + s_x, s_a);
      s_io_owed = 6; /* $08E9 ORA */ s_a = update_nz(s_a | peek(0xc08c + s_x));
      /* $08EC RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x08ed: {
      CYCLES(0x08ed, 4);
      /* $08ED LDX */ s_x = update_nz(0x00);
      /* $08EF LDY */ s_y = update_nz(0x02);
      s_pc = 0x08f1;
      break;
    }
    case 0x08f1: {
      CYCLES(0x08f1, 34);
      /* $08F1 DEY */ s_y = update_nz(s_y - 1);
      s_io_owed = 27; /* $08F2 LDA */ s_a = update_nz(peek(peek16_zpg(0x50) + s_y));
      /* $08F4 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      s_io_owed = 18; /* $08F5 ROL */ tmp16 = 0x0800 + s_x, tmp = peek(tmp16), poke(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $08F8 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      s_io_owed = 9; /* $08F9 ROL */ tmp16 = 0x0800 + s_x, tmp = peek(tmp16), poke(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      // WARNING: performs self modification.
      s_io_owed = 4; /* $08FC STA */ poke(0x0700 + s_y, s_a);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $08FF LDA */ s_a = update_nz(peek(peek16(0x0900) + s_x));
      s_pc = 0x0902;
      break;
    }
    case 0x0900: {
      CYCLES(0x0900, 7);
      // WARNING: opcode self modification.
      /* $0900 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x0900);
                      push16(0x0902);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x0902: {
      switch (select_variant(s_sites_0902, 1, s_values_0902, s_bodies_0902, 2)) {
      case 1357:
      CYCLES(0x0902, 7);
      // WARNING: operand self modification.
      /* $0902 AND */ s_a = update_nz(s_a & peek(0x0903));
      // WARNING: operand self modification.
      s_io_owed = 0; /* $0904 STA */ poke(peek16(0x0905) + s_x, s_a);
      s_pc = 0x0907;
      break;
      case 136:
      CYCLES(0x0902, 9);
      // WARNING: operand self modification.
      /* $0902 LDA */ s_a = update_nz(peek(0x0903));
      // WARNING: operand self modification.
      /* $0904 LDY */ s_y = update_nz(peek_zpg(peek(0x0905)));
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 0; /* $0906 STA */ poke(peek16(0x0907), s_a);
      s_pc = 0x0909;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0x0907: {
      CYCLES(0x0907, 6);
      /* $0907 INX */ s_x = update_nz(s_x + 1);
      /* $0908 CPX */ update_nz_inv_c(s_x - 0x56);
      /* $090A BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x08f1) : 0x090c;
      branchTarget = true;
      break;
    }
    case 0x0909: {
      CYCLES(0x0909, 4);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $0909 STY */ poke(0x09a1, s_y);
      s_pc = 0x090c;
      break;
    }
    case 0x090b: {
      CYCLES(0x090b, 7);
      /* $090B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x090b);
                      push16(0x090d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x090c: {
      switch (select_variant(s_sites_090c, 1, s_values_090c, s_bodies_090c, 2)) {
      case 1272:
      CYCLES(0x090c, 2);
      /* $090C SEC */ s_status |= STATUS_C;
      s_pc = 0x090d;
      break;
      case 1359:
      CYCLES(0x090c, 6);
      /* $090C LDX */ s_x = update_nz(0x00);
      /* $090E TYA */ s_a = update_nz(s_y);
      // WARNING: operand self modification.
      /* $090F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0911 + (int8_t)peek(0x0910))) : 0x0911;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0x090d: {
      CYCLES(0x090d, 4);
      // WARNING: operand self modification.
      /* $090D SBC */ tmp = peek(0x090e), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      // WARNING: operand self modification.
      /* $090F BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0x0911 + (int8_t)peek(0x0910))) : 0x0911;
      branchTarget = true;
      break;
    }
    case 0x0911: {
      switch (select_variant(s_sites_0911, 1, s_values_0911, s_bodies_0911, 2)) {
      case 1360:
      CYCLES(0x0911, 6);
      /* $0911 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 140:
      CYCLES(0x0911, 2);
      /* $0911 DEY */ s_y = update_nz(s_y - 1);
      s_pc = 0x0912;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0x0c00: {
      CYCLES(0x0c00, 6);
      /* $0C00 JSR */ push16(0x0c02), s_pc = 0x09c8;
      branchTarget = true;
      break;
    }
    case 0x0c03: {
      CYCLES(0x0c03, 2);
      /* $0C03 LDY */ s_y = update_nz(0x0f);
      s_pc = 0x0c05;
      break;
    }
    case 0x0c05: {
      CYCLES(0x0c05, 18);
      s_io_owed = 14; /* $0C05 LDA */ s_a = update_nz(peek(0x0c48 + s_y));
      /* $0C08 CLC */ s_status &= ~STATUS_C;
      /* $0C09 ADC */ tmp = peek_zpg(0x3e), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 4; /* $0C0B STA */ poke(0x0c58 + s_y, s_a);
      /* $0C0E DEY */ s_y = update_nz(s_y - 1);
      /* $0C0F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0c05) : 0x0c11;
      branchTarget = true;
      break;
    }
    case 0x0c11: {
      CYCLES(0x0c11, 8);
      /* $0C11 LDX */ s_x = update_nz(peek_zpg(0x2b));
      /* $0C13 LDA */ s_a = update_nz(0x60);
      /* $0C15 STA */ poke_zpg(0x40, s_a);
      s_pc = 0x0c17;
      break;
    }
    case 0x0c17: {
      CYCLES(0x0c17, 7);
      /* $0C17 DEC */ tmp16 = 0x40, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $0C19 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0c44) : 0x0c1b;
      branchTarget = true;
      break;
    }
    case 0x0c1b: {
      CYCLES(0x0c1b, 6);
      /* $0C1B JSR */ push16(0x0c1d), s_pc = 0x0a15;
      branchTarget = true;
      break;
    }
    case 0x0c1e: {
      CYCLES(0x0c1e, 2);
      /* $0C1E BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x0c17) : 0x0c20;
      branchTarget = true;
      break;
    }
    case 0x0c20: {
      CYCLES(0x0c20, 9);
      /* $0C20 LDY */ s_y = update_nz(peek_zpg(0x2d));
      s_io_owed = 2; /* $0C22 LDA */ s_a = update_nz(peek(0x0c58 + s_y));
      /* $0C25 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x0c17) : 0x0c27;
      branchTarget = true;
      break;
    }
    case 0x0c27: {
      CYCLES(0x0c27, 14);
      // WARNING: performs self modification.
      /* $0C27 STA */ poke_zpg(0x45, s_a);
      /* $0C29 LDA */ s_a = update_nz(0x00);
      /* $0C2B STA */ poke_zpg(0x44, s_a);
      /* $0C2D JSR */ push16(0x0c2f), s_pc = 0x0902;
      branchTarget = true;
      break;
    }
    case 0x0c30: {
      CYCLES(0x0c30, 2);
      /* $0C30 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x0c17) : 0x0c32;
      branchTarget = true;
      break;
    }
    case 0x0c32: {
      CYCLES(0x0c32, 12);
      /* $0C32 LDY */ s_y = update_nz(peek_zpg(0x2d));
      /* $0C34 LDA */ s_a = update_nz(0x00);
      s_io_owed = 2; /* $0C36 STA */ poke(0x0c58 + s_y, s_a);
      /* $0C39 LDY */ s_y = update_nz(0x0f);
      s_pc = 0x0c3b;
      break;
    }
    case 0x0c3b: {
      CYCLES(0x0c3b, 6);
      s_io_owed = 2; /* $0C3B LDA */ s_a = update_nz(peek(0x0c58 + s_y));
      /* $0C3E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0c17) : 0x0c40;
      branchTarget = true;
      break;
    }
    case 0x0c40: {
      CYCLES(0x0c40, 4);
      /* $0C40 DEY */ s_y = update_nz(s_y - 1);
      /* $0C41 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x0c3b) : 0x0c43;
      branchTarget = true;
      break;
    }
    case 0x0c43: {
      CYCLES(0x0c43, 6);
      /* $0C43 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0c44: {
      CYCLES(0x0c44, 0);
      /* $0C44 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0c44);
                      error_handler(s_pc);
      break;
    }
    case 0x0f80: {
      CYCLES(0x0f80, 33);
      s_io_owed = 29; /* $0F80 LDA */ s_a = update_nz(peek(0x0c00 + s_y));
      /* $0F83 STA */ poke_zpg(0x40, s_a);
      s_io_owed = 22; /* $0F85 LDA */ s_a = update_nz(peek(0x0cc0 + s_y));
      /* $0F88 STA */ poke_zpg(0x41, s_a);
      /* $0F8A TYA */ s_a = update_nz(s_y);
      /* $0F8B AND */ s_a = update_nz(s_a & 0x01);
      /* $0F8D TAY */ s_y = update_nz(s_a);
      s_io_owed = 9; /* $0F8E LDA */ s_a = update_nz(peek(0x0054 + s_y));
      /* $0F91 STA */ poke_zpg(0x4b, s_a);
      /* $0F93 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0f94: {
      CYCLES(0x0f94, 9);
      /* $0F94 LDX */ s_x = update_nz(peek_zpg(0x42));
      s_io_owed = 2; /* $0F96 LDA */ s_a = update_nz(peek(0x0e34 + s_x));
      /* $0F99 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x0fae) : 0x0f9b;
      branchTarget = true;
      break;
    }
    case 0x0f9b: {
      CYCLES(0x0f9b, 12);
      /* $0F9B ORA */ s_a = update_nz(s_a | peek_zpg(0x43));
      /* $0F9D ORA */ s_a = update_nz(s_a | peek_zpg(0x4b));
      s_io_owed = 2; /* $0F9F LDY */ s_y = update_nz(peek(0x0d80 + s_x));
      /* $0FA2 TAX */ s_x = update_nz(s_a);
      s_pc = 0x0fa3;
      break;
    }
    case 0x0fa3: {
      CYCLES(0x0fa3, 25);
      s_io_owed = 21; /* $0FA3 LDA */ s_a = update_nz(peek(0x0f20 + s_x));
      s_io_owed = 16; /* $0FA6 AND */ s_a = update_nz(s_a & peek(peek16_zpg(0x40) + s_y));
      s_io_owed = 12; /* $0FA8 ORA */ s_a = update_nz(s_a | peek(0x0ec0 + s_x));
      s_io_owed = 6; /* $0FAB STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $0FAD RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x0fae: {
      CYCLES(0x0fae, 18);
      /* $0FAE LDA */ s_a = update_nz(0x06);
      /* $0FB0 ORA */ s_a = update_nz(s_a | peek_zpg(0x43));
      /* $0FB2 ORA */ s_a = update_nz(s_a | peek_zpg(0x4b));
      s_io_owed = 6; /* $0FB4 LDY */ s_y = update_nz(peek(0x0d80 + s_x));
      /* $0FB7 TAX */ s_x = update_nz(s_a);
      /* $0FB8 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $0FB9 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x0fa3) : 0x0fbb;
      branchTarget = true;
      break;
    }
    case 0x0fbb: {
      CYCLES(0x0fbb, 4);
      /* $0FBB INY */ s_y = update_nz(s_y + 1);
      /* $0FBC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x0fa3) : 0x0fbe;
      branchTarget = true;
      break;
    }
    case 0x0fbe: {
      CYCLES(0x0fbe, 0);
      /* $0FBE ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x0fbe);
                      error_handler(s_pc);
      break;
    }
    case 0x1845: {
      CYCLES(0x1845, 0);
      /* $1845 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x1845);
                      error_handler(s_pc);
      break;
    }
    case 0x4000: {
      CYCLES(0x4000, 14);
      s_io_owed = 10; /* $4000 LDA */ s_a = update_nz(peek(0xc083));
      s_io_owed = 6; /* $4003 LDA */ s_a = update_nz(peek(0xc083));
      /* $4006 JSR */ push16(0x4008), s_pc = 0x45d6;
      branchTarget = true;
      break;
    }
    case 0x4009: {
      CYCLES(0x4009, 36);
      /* $4009 LDA */ s_a = update_nz(0x00);
      s_io_owed = 30; /* $400B STA */ poke(0xfffe, s_a);
      /* $400E LDA */ s_a = update_nz(0x93);
      s_io_owed = 24; /* $4010 STA */ poke(0xffff, s_a);
      /* $4013 LDA */ s_a = update_nz(0xfa);
      s_io_owed = 18; /* $4015 STA */ poke(0x03f2, s_a);
      /* $4018 LDA */ s_a = update_nz(0x42);
      s_io_owed = 12; /* $401A STA */ poke(0x03f3, s_a);
      /* $401D LDA */ s_a = update_nz(0xe7);
      s_io_owed = 6; /* $401F STA */ poke(0x03f4, s_a);
      /* $4022 JSR */ push16(0x4024), s_pc = 0x45d6;
      branchTarget = true;
      break;
    }
    case 0x4025: {
      CYCLES(0x4025, 39);
      /* $4025 LDA */ s_a = update_nz(0x01);
      s_io_owed = 33; /* $4027 STA */ poke(0x0b00, s_a);
      // WARNING: operand self modification.
      s_io_owed = 29; /* $402A STA */ poke(peek16(0x402b), s_a);
      /* $402D LDA */ s_a = update_nz(0x00);
      // WARNING: operand self modification.
      s_io_owed = 23; /* $402F STA */ poke(peek16(0x4030), s_a);
      s_io_owed = 19; /* $4032 STA */ poke(0x0b02, s_a);
      /* $4035 STA */ poke_zpg(0x50, s_a);
      /* $4037 LDA */ s_a = update_nz(0xf5);
      /* $4039 STA */ poke_zpg(0x51, s_a);
      s_io_owed = 7; /* $403B SBC */ tmp = peek(0x407a + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $403E BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x403e);
                      push16(0x4040);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x4040: {
      CYCLES(0x4040, 0);
      /* $4040 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x4040);
                      error_handler(s_pc);
      break;
    }
    case 0x407a: {
      CYCLES(0x407a, 30);
      s_io_owed = 26; /* $407A LDA */ s_a = update_nz(peek(0xc050));
      s_io_owed = 22; /* $407D LDA */ s_a = update_nz(peek(0xc052));
      s_io_owed = 18; /* $4080 LDA */ s_a = update_nz(peek(0xc054));
      s_io_owed = 14; /* $4083 LDA */ s_a = update_nz(peek(0xc057));
      s_io_owed = 10; /* $4086 LDA */ s_a = update_nz(peek(0xc05f));
      s_io_owed = 6; /* $4089 STA */ poke(0xc00c, s_a);
      /* $408C JSR */ push16(0x408e), s_pc = 0x40bb;
      branchTarget = true;
      break;
    }
    case 0x408f: {
      CYCLES(0x408f, 7);
      /* $408F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x408f);
                      push16(0x4091);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x4091: {
      CYCLES(0x4091, 0);
      /* $4091 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x4091);
                      error_handler(s_pc);
      break;
    }
    case 0x40b2: {
      CYCLES(0x40b2, 6);
      /* $40B2 JSR */ push16(0x40b4), s_pc = 0x40bb;
      branchTarget = true;
      break;
    }
    case 0x40b5: {
      CYCLES(0x40b5, 6);
      /* $40B5 JSR */ push16(0x40b7), s_pc = 0x45d6;
      branchTarget = true;
      break;
    }
    case 0x40b8: {
      CYCLES(0x40b8, 3);
      /* $40B8 JMP */ s_pc = 0x40d0;
      branchTarget = true;
      break;
    }
    case 0x40bb: {
      CYCLES(0x40bb, 16);
      s_io_owed = 12; /* $40BB LDA */ s_a = update_nz(peek(0xc08a));
      s_io_owed = 8; /* $40BE BIT */ tmp = peek(0xc0e9), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $40C1 LDA */ s_a = update_nz(0x05);
      /* $40C3 JSR */ push16(0x40c5), s_pc = 0xbc00;
      branchTarget = true;
      break;
    }
    case 0x40c6: {
      CYCLES(0x40c6, 6);
      /* $40C6 JSR */ push16(0x40c8), s_pc = 0x0500;
      branchTarget = true;
      break;
    }
    case 0x40c9: {
      CYCLES(0x40c9, 14);
      s_io_owed = 10; /* $40C9 LDA */ s_a = update_nz(peek(0xc08b));
      s_io_owed = 6; /* $40CC LDA */ s_a = update_nz(peek(0xc08b));
      /* $40CF RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x40d0: {
      CYCLES(0x40d0, 7);
      /* $40D0 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x40d0);
                      push16(0x40d2);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x40d2: {
      CYCLES(0x40d2, 0);
      /* $40D2 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x40d2);
                      error_handler(s_pc);
      break;
    }
    case 0x40e2: {
      CYCLES(0x40e2, 8);
      s_io_owed = 4; /* $40E2 LDX */ s_x = update_nz(peek(0x42af));
      /* $40E5 CPX */ update_nz_inv_c(s_x - 0xd0);
      /* $40E7 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x4105) : 0x40e9;
      branchTarget = true;
      break;
    }
    case 0x40e9: {
      CYCLES(0x40e9, 23);
      s_io_owed = 19; /* $40E9 LDA */ s_a = update_nz(peek(0x43f6 + s_x));
      s_io_owed = 15; /* $40EC STA */ poke(0x40f9, s_a);
      s_io_owed = 11; /* $40EF LDA */ s_a = update_nz(peek(0x44e4 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 7; /* $40F2 STA */ poke(0x40f7, s_a);
      /* $40F5 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x40f5);
                      push16(0x40f7);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x40f7: {
      CYCLES(0x40f7, 0);
      // WARNING: opcode self modification.
      /* $40F7 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x40f7);
                      error_handler(s_pc);
      break;
    }
    case 0x40fd: {
      CYCLES(0x40fd, 8);
      /* $40FD LDY */ s_y = update_nz(0x08);
      // WARNING: operand self modification.
      /* $40FF JSR */ push16(0x4101), s_pc = peek16(0x4100);
      branchTarget = true;
      break;
    }
    case 0x4102: {
      CYCLES(0x4102, 3);
      /* $4102 JMP */ s_pc = 0x4195;
      branchTarget = true;
      break;
    }
    case 0x4105: {
      CYCLES(0x4105, 65);
      s_io_owed = 61; /* $4105 LDA */ s_a = update_nz(peek(0x43f6 + s_x));
      s_io_owed = 57; /* $4108 STA */ poke(0x4136, s_a);
      /* $410B SEC */ s_status |= STATUS_C;
      /* $410C SBC */ tmp = 0x04, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_io_owed = 49; /* $410E STA */ poke(0x4142, s_a);
      /* $4111 CLC */ s_status &= ~STATUS_C;
      /* $4112 ADC */ tmp = 0x08, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 41; /* $4114 STA */ poke(0x413c, s_a);
      s_io_owed = 37; /* $4117 LDA */ s_a = update_nz(peek(0x44e4 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 33; /* $411A STA */ poke(0x4134, s_a);
      /* $411D ADC */ tmp = 0x06, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 27; /* $411F STA */ poke(0x413a, s_a);
      /* $4122 ADC */ tmp = 0x03, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 21; /* $4124 STA */ poke(0x4140, s_a);
      s_io_owed = 17; /* $4127 EOR */ s_a = update_nz(s_a ^ peek(0x415a));
      // WARNING: performs self modification.
      s_io_owed = 13; /* $412A STA */ poke(0x415a, s_a);
      /* $412D EOR */ s_a = update_nz(s_a ^ 0xff);
      s_io_owed = 7; /* $412F STA */ poke(0x4160, s_a);
      /* $4132 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x4132);
                      push16(0x4134);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x4134: {
      CYCLES(0x4134, 0);
      // WARNING: opcode self modification.
      /* $4134 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x4134);
                      error_handler(s_pc);
      break;
    }
    case 0x4146: {
      CYCLES(0x4146, 4);
      /* $4146 CPX */ update_nz_inv_c(s_x - 0xb8);
      /* $4148 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x4195) : 0x414a;
      branchTarget = true;
      break;
    }
    case 0x414a: {
      CYCLES(0x414a, 4);
      /* $414A CPX */ update_nz_inv_c(s_x - 0xa8);
      /* $414C BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x4166) : 0x414e;
      branchTarget = true;
      break;
    }
    case 0x414e: {
      CYCLES(0x414e, 4);
      /* $414E CPX */ update_nz_inv_c(s_x - 0x58);
      /* $4150 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x4166) : 0x4152;
      branchTarget = true;
      break;
    }
    case 0x4152: {
      CYCLES(0x4152, 15);
      /* $4152 TXA */ s_a = update_nz(s_x);
      /* $4153 ADC */ tmp = 0x0a, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: opcode self modification.
      s_io_owed = 7; /* $4155 STA */ poke(0x415c, s_a);
      /* $4158 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x4158);
                      push16(0x415a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x415a: {
      CYCLES(0x415a, 0);
      // WARNING: opcode self modification.
      /* $415A ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x415a);
                      error_handler(s_pc);
      break;
    }
    case 0x4166: {
      CYCLES(0x4166, 16);
      s_io_owed = 12; /* $4166 LDA */ s_a = update_nz(peek(0x0c00));
      /* $4169 STA */ poke_zpg(0x58, s_a);
      s_io_owed = 5; /* $416B LDA */ s_a = update_nz(peek(0x0cc0));
      /* $416E STA */ poke_zpg(0x59, s_a);
      /* $4170 LDX */ s_x = update_nz(0x01);
      s_pc = 0x4172;
      break;
    }
    case 0x4172: {
      CYCLES(0x4172, 28);
      /* $4172 LDA */ s_a = update_nz(peek_zpg(0x58));
      /* $4174 STA */ poke_zpg(0x40, s_a);
      /* $4176 LDA */ s_a = update_nz(peek_zpg(0x59));
      /* $4178 STA */ poke_zpg(0x41, s_a);
      s_io_owed = 12; /* $417A LDA */ s_a = update_nz(peek(0x0c00 + s_x));
      /* $417D STA */ poke_zpg(0x58, s_a);
      s_io_owed = 5; /* $417F LDA */ s_a = update_nz(peek(0x0cc0 + s_x));
      /* $4182 STA */ poke_zpg(0x59, s_a);
      /* $4184 LDY */ s_y = update_nz(0x0c);
      s_pc = 0x4186;
      break;
    }
    case 0x4186: {
      CYCLES(0x4186, 17);
      s_io_owed = 12; /* $4186 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      s_io_owed = 6; /* $4188 STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $418A INY */ s_y = update_nz(s_y + 1);
      /* $418B CPY */ update_nz_inv_c(s_y - 0x18);
      /* $418D BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x4186) : 0x418f;
      branchTarget = true;
      break;
    }
    case 0x418f: {
      CYCLES(0x418f, 8);
      /* $418F INX */ s_x = update_nz(s_x + 1);
      s_io_owed = 2; /* $4190 CPX */ update_nz_inv_c(s_x - peek(0x42af));
      /* $4193 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x4172) : 0x4195;
      branchTarget = true;
      break;
    }
    case 0x4195: {
      CYCLES(0x4195, 8);
      s_io_owed = 2; /* $4195 DEC */ tmp16 = 0x42af, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $4198 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x419d) : 0x419a;
      branchTarget = true;
      break;
    }
    case 0x419a: {
      CYCLES(0x419a, 3);
      /* $419A JMP */ s_pc = 0x40e2;
      branchTarget = true;
      break;
    }
    case 0x419d: {
      CYCLES(0x419d, 6);
      /* $419D JSR */ push16(0x419f), s_pc = 0x42cb;
      branchTarget = true;
      break;
    }
    case 0x41a0: {
      CYCLES(0x41a0, 6);
      /* $41A0 JSR */ push16(0x41a2), s_pc = 0x42cb;
      branchTarget = true;
      break;
    }
    case 0x41a3: {
      CYCLES(0x41a3, 6);
      /* $41A3 JSR */ push16(0x41a5), s_pc = 0x42b4;
      branchTarget = true;
      break;
    }
    case 0x41a6: {
      CYCLES(0x41a6, 7);
      /* $41A6 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x41a6);
                      push16(0x41a8);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x41a8: {
      CYCLES(0x41a8, 0);
      /* $41A8 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x41a8);
                      error_handler(s_pc);
      break;
    }
    case 0x4259: {
      CYCLES(0x4259, 7);
      s_io_owed = 3; /* $4259 LDA */ s_a = update_nz(peek(0xc050));
      /* $425C JMP */ s_pc = 0x4652;
      branchTarget = true;
      break;
    }
    case 0x4262: {
      CYCLES(0x4262, 2);
      /* $4262 LDY */ s_y = update_nz(0x00);
      s_pc = 0x4264;
      break;
    }
    case 0x4264: {
      CYCLES(0x4264, 19);
      s_io_owed = 15; /* $4264 LDA */ s_a = update_nz(peek(0x9000 + s_y));
      s_io_owed = 11; /* $4267 EOR */ s_a = update_nz(s_a ^ peek(0x3700 + s_y));
      s_io_owed = 6; /* $426A STA */ poke(0x9000 + s_y, s_a);
      /* $426D DEY */ s_y = update_nz(s_y - 1);
      /* $426E DEY */ s_y = update_nz(s_y - 1);
      /* $426F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x4264) : 0x4271;
      branchTarget = true;
      break;
    }
    case 0x4271: {
      CYCLES(0x4271, 2);
      /* $4271 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x4274) : 0x4273;
      branchTarget = true;
      break;
    }
    case 0x4273: {
      CYCLES(0x4273, 0);
      /* $4273 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x4273);
                      error_handler(s_pc);
      break;
    }
    case 0x4274: {
      CYCLES(0x4274, 3);
      /* $4274 JMP */ s_pc = 0x4000;
      branchTarget = true;
      break;
    }
    case 0x42b4: {
      CYCLES(0x42b4, 4);
      /* $42B4 LDA */ s_a = update_nz(0xa0);
      /* $42B6 LDX */ s_x = update_nz(0x00);
      s_pc = 0x42b8;
      break;
    }
    case 0x42b8: {
      CYCLES(0x42b8, 24);
      s_io_owed = 19; /* $42B8 STA */ poke(0x0400 + s_x, s_a);
      // WARNING: performs self modification.
      s_io_owed = 14; /* $42BB STA */ poke(0x0500 + s_x, s_a);
      // WARNING: performs self modification.
      s_io_owed = 9; /* $42BE STA */ poke(0x0600 + s_x, s_a);
      // WARNING: performs self modification.
      s_io_owed = 4; /* $42C1 STA */ poke(0x0700 + s_x, s_a);
      /* $42C4 DEX */ s_x = update_nz(s_x - 1);
      /* $42C5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x42b8) : 0x42c7;
      branchTarget = true;
      break;
    }
    case 0x42c7: {
      CYCLES(0x42c7, 10);
      s_io_owed = 6; /* $42C7 LDA */ s_a = update_nz(peek(0xc051));
      /* $42CA RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x42cb: {
      CYCLES(0x42cb, 2);
      /* $42CB LDX */ s_x = update_nz(0x00);
      s_pc = 0x42cd;
      break;
    }
    case 0x42cd: {
      CYCLES(0x42cd, 12);
      s_io_owed = 8; /* $42CD ADC */ tmp = peek(0x42cb + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 4; /* $42D0 ADC */ tmp = peek(0x434f + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $42D3 DEX */ s_x = update_nz(s_x - 1);
      /* $42D4 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x42cd) : 0x42d6;
      branchTarget = true;
      break;
    }
    case 0x42d6: {
      CYCLES(0x42d6, 10);
      s_io_owed = 6; /* $42D6 ADC */ tmp = peek(0x43b2 + s_y), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $42D9 EOR */ s_a = update_nz(s_a ^ 0xa5);
      /* $42DB DEY */ s_y = update_nz(s_y - 1);
      /* $42DC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x42cd) : 0x42de;
      branchTarget = true;
      break;
    }
    case 0x42de: {
      CYCLES(0x42de, 6);
      /* $42DE RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x42e2: {
      CYCLES(0x42e2, 15);
      s_io_owed = 11; /* $42E2 LDA */ s_a = update_nz(peek(0xfbb3));
      s_io_owed = 7; /* $42E5 STA */ poke(0x9219, s_a);
      s_io_owed = 3; /* $42E8 LDA */ s_a = update_nz(peek(0xc070));
      /* $42EB JMP */ s_pc = 0x4262;
      branchTarget = true;
      break;
    }
    case 0x4314: {
      CYCLES(0x4314, 7);
      /* $4314 DEC */ tmp16 = 0x2b, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $4316 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x434f) : 0x4318;
      branchTarget = true;
      break;
    }
    case 0x4318: {
      CYCLES(0x4318, 6);
      /* $4318 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x434f: {
      CYCLES(0x434f, 0);
      /* $434F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x434f);
                      error_handler(s_pc);
      break;
    }
    case 0x43b2: {
      CYCLES(0x43b2, 6);
      /* $43B2 LDX */ s_x = update_nz(0x0f);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $43B4 STX */ poke(0x0630, s_x);
      s_pc = 0x43b7;
      break;
    }
    case 0x43b7: {
      CYCLES(0x43b7, 7);
      /* $43B7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x43b7);
                      push16(0x43b9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x43b9: {
      CYCLES(0x43b9, 0);
      /* $43B9 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x43b9);
                      error_handler(s_pc);
      break;
    }
    case 0x43be: {
      CYCLES(0x43be, 17);
      /* $43BE LDA */ s_a = update_nz(peek_zpg(0xf7));
      /* $43C0 AND */ s_a = update_nz(s_a & 0xfe);
      // WARNING: performs self modification.
      s_io_owed = 7; /* $43C2 STA */ poke(0x0600 + s_x, s_a);
      /* $43C5 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x43c5);
                      push16(0x43c7);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x43c7: {
      CYCLES(0x43c7, 0);
      /* $43C7 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x43c7);
                      error_handler(s_pc);
      break;
    }
    case 0x43cc: {
      CYCLES(0x43cc, 19);
      /* $43CC LDA */ s_a = update_nz(peek_zpg(0xf7));
      // WARNING: performs self modification.
      s_io_owed = 11; /* $43CE STA */ poke(0x0610 + s_x, s_a);
      /* $43D1 AND */ s_a = update_nz(s_a & 0x0f);
      s_io_owed = 4; /* $43D3 STA */ poke(0x0620 + s_x, s_a);
      /* $43D6 DEX */ s_x = update_nz(s_x - 1);
      /* $43D7 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x43b7) : 0x43d9;
      branchTarget = true;
      break;
    }
    case 0x43d9: {
      CYCLES(0x43d9, 11);
      /* $43D9 CLC */ s_status &= ~STATUS_C;
      /* $43DA LDA */ s_a = update_nz(0x00);
      /* $43DC BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x43dc);
                      push16(0x43de);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x43de: {
      CYCLES(0x43de, 0);
      /* $43DE ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x43de);
                      error_handler(s_pc);
      break;
    }
    case 0x43e0: {
      CYCLES(0x43e0, 8);
      s_io_owed = 4; /* $43E0 ADC */ tmp = peek(0x4000 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $43E3 DEX */ s_x = update_nz(s_x - 1);
      /* $43E4 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x43e0) : 0x43e6;
      branchTarget = true;
      break;
    }
    case 0x43e6: {
      CYCLES(0x43e6, 8);
      s_io_owed = 4; /* $43E6 SBC */ tmp = peek(0x9000 + s_x), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $43E9 DEX */ s_x = update_nz(s_x - 1);
      /* $43EA BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x43e6) : 0x43ec;
      branchTarget = true;
      break;
    }
    case 0x43ec: {
      CYCLES(0x43ec, 9);
      s_io_owed = 5; /* $43EC STA */ poke(0x920b, s_a);
      /* $43EF JMP */ s_pc = peek16(0x9010);
      branchTarget = true;
      break;
    }
    case 0x45d6: {
      CYCLES(0x45d6, 4);
      /* $45D6 LDA */ s_a = update_nz(0x00);
      /* $45D8 TAX */ s_x = update_nz(s_a);
      s_pc = 0x45d9;
      break;
    }
    case 0x45d9: {
      CYCLES(0x45d9, 8);
      // WARNING: performs self modification.
      /* $45D9 STA */ poke_zpg((uint8_t)(0x00 + s_x), s_a);
      /* $45DB DEX */ s_x = update_nz(s_x - 1);
      /* $45DC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x45d9) : 0x45de;
      branchTarget = true;
      break;
    }
    case 0x45de: {
      CYCLES(0x45de, 49);
      /* $45DE LDA */ s_a = update_nz(0x80);
      /* $45E0 STA */ poke_zpg(0x03, s_a);
      s_io_owed = 40; /* $45E2 BIT */ tmp = peek(0xc010), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $45E5 LDA */ s_a = update_nz(0x90);
      /* $45E7 STA */ poke_zpg(0x31, s_a);
      /* $45E9 LDA */ s_a = update_nz(0xd0);
      /* $45EB STA */ poke_zpg(0x33, s_a);
      /* $45ED LDA */ s_a = update_nz(0x01);
      /* $45EF STA */ poke_zpg(0x38, s_a);
      /* $45F1 LDA */ s_a = update_nz(0xff);
      /* $45F3 STA */ poke_zpg(0x39, s_a);
      /* $45F5 STA */ poke_zpg(0x5d, s_a);
      /* $45F7 STA */ poke_zpg(0x62, s_a);
      /* $45F9 STA */ poke_zpg(0x2b, s_a);
      /* $45FB LDA */ s_a = update_nz(0x05);
      /* $45FD STA */ poke_zpg(0x2a, s_a);
      /* $45FF RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x462a: {
      CYCLES(0x462a, 8);
      s_io_owed = 4; /* $462A BIT */ tmp = peek(0xc010), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $462D CMP */ update_nz_inv_c(s_a - 0xc3);
      /* $462F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x464b) : 0x4631;
      branchTarget = true;
      break;
    }
    case 0x4631: {
      CYCLES(0x4631, 0);
      /* $4631 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x4631);
                      error_handler(s_pc);
      break;
    }
    case 0x464b: {
      CYCLES(0x464b, 3);
      /* $464B JMP */ s_pc = 0x43b2;
      branchTarget = true;
      break;
    }
    case 0x4652: {
      CYCLES(0x4652, 52);
      /* $4652 LDX */ s_x = update_nz(0x00);
      /* $4654 STX */ poke_zpg(0x84, s_x);
      /* $4656 STX */ poke_zpg(0x86, s_x);
      /* $4658 STX */ poke_zpg(0x88, s_x);
      /* $465A STX */ poke_zpg(0x8a, s_x);
      /* $465C STX */ poke_zpg(0x8c, s_x);
      /* $465E STX */ poke_zpg(0x8d, s_x);
      s_io_owed = 28; /* $4660 LDA */ s_a = update_nz(peek(0x464e));
      /* $4663 STA */ poke_zpg(0x80, s_a);
      s_io_owed = 21; /* $4665 LDA */ s_a = update_nz(peek(0x464f));
      /* $4668 STA */ poke_zpg(0x81, s_a);
      s_io_owed = 14; /* $466A LDA */ s_a = update_nz(peek(0x4650));
      // WARNING: performs self modification.
      /* $466D STA */ poke_zpg(0x82, s_a);
      s_io_owed = 7; /* $466F LDA */ s_a = update_nz(peek(0x4651));
      /* $4672 STA */ poke_zpg(0x83, s_a);
      s_io_owed = 0; /* $4674 BIT */ tmp = peek(0xc010), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      s_pc = 0x4677;
      break;
    }
    case 0x4677: {
      CYCLES(0x4677, 6);
      s_io_owed = 2; /* $4677 LDA */ s_a = update_nz(peek(0xc000));
      /* $467A BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x462a) : 0x467c;
      branchTarget = true;
      break;
    }
    case 0x467c: {
      CYCLES(0x467c, 13);
      /* $467C SEC */ s_status |= STATUS_C;
      /* $467D LDA */ s_a = update_nz(peek_zpg(0x84));
      /* $467F SBC */ tmp = peek_zpg(0x8c), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $4681 STA */ poke_zpg(0x84, s_a);
      /* $4683 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x46b2) : 0x4685;
      branchTarget = true;
      break;
    }
    case 0x4685: {
      CYCLES(0x4685, 5);
      /* $4685 LDA */ s_a = update_nz(peek_zpg(0x88));
      /* $4687 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x46a4) : 0x4689;
      branchTarget = true;
      break;
    }
    case 0x4689: {
      CYCLES(0x4689, 12);
      /* $4689 INC */ tmp16 = 0x88, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $468B INC */ tmp16 = 0x80, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $468D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x4691) : 0x468f;
      branchTarget = true;
      break;
    }
    case 0x468f: {
      CYCLES(0x468f, 0);
      /* $468F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x468f);
                      error_handler(s_pc);
      break;
    }
    case 0x4691: {
      CYCLES(0x4691, 11);
      /* $4691 LDY */ s_y = update_nz(0x00);
      s_io_owed = 4; /* $4693 LDA */ s_a = update_nz(peek(peek16_zpg(0x80) + s_y));
      /* $4695 CMP */ update_nz_inv_c(s_a - 0xff);
      /* $4697 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x4652) : 0x4699;
      branchTarget = true;
      break;
    }
    case 0x4699: {
      CYCLES(0x4699, 6);
      /* $4699 JSR */ push16(0x469b), s_pc = 0x474f;
      branchTarget = true;
      break;
    }
    case 0x469c: {
      CYCLES(0x469c, 10);
      s_io_owed = 6; /* $469C LDA */ s_a = update_nz(peek(0x48c6 + s_y));
      /* $469F STA */ poke_zpg(0x84, s_a);
      /* $46A1 JMP */ s_pc = 0x46b2;
      branchTarget = true;
      break;
    }
    case 0x46a4: {
      CYCLES(0x46a4, 20);
      /* $46A4 DEC */ tmp16 = 0x88, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $46A6 LDY */ s_y = update_nz(0x00);
      s_io_owed = 8; /* $46A8 LDA */ s_a = update_nz(peek(peek16_zpg(0x80) + s_y));
      /* $46AA TAY */ s_y = update_nz(s_a);
      /* $46AB JSR */ push16(0x46ad), s_pc = 0x479f;
      branchTarget = true;
      break;
    }
    case 0x46ae: {
      CYCLES(0x46ae, 5);
      /* $46AE LDY */ s_y = update_nz(0x02);
      /* $46B0 STY */ poke_zpg(0x84, s_y);
      s_pc = 0x46b2;
      break;
    }
    case 0x46b2: {
      CYCLES(0x46b2, 13);
      /* $46B2 SEC */ s_status |= STATUS_C;
      /* $46B3 LDA */ s_a = update_nz(peek_zpg(0x86));
      /* $46B5 SBC */ tmp = peek_zpg(0x8c), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $46B7 STA */ poke_zpg(0x86, s_a);
      /* $46B9 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x46f1) : 0x46bb;
      branchTarget = true;
      break;
    }
    case 0x46bb: {
      CYCLES(0x46bb, 5);
      /* $46BB LDA */ s_a = update_nz(peek_zpg(0x8a));
      /* $46BD BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x46da) : 0x46bf;
      branchTarget = true;
      break;
    }
    case 0x46bf: {
      CYCLES(0x46bf, 12);
      /* $46BF INC */ tmp16 = 0x8a, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      // WARNING: performs self modification.
      /* $46C1 INC */ tmp16 = 0x82, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $46C3 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x46c7) : 0x46c5;
      branchTarget = true;
      break;
    }
    case 0x46c5: {
      CYCLES(0x46c5, 0);
      /* $46C5 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x46c5);
                      error_handler(s_pc);
      break;
    }
    case 0x46c7: {
      CYCLES(0x46c7, 11);
      /* $46C7 LDY */ s_y = update_nz(0x00);
      s_io_owed = 4; /* $46C9 LDA */ s_a = update_nz(peek(peek16_zpg(0x82) + s_y));
      /* $46CB CMP */ update_nz_inv_c(s_a - 0xff);
      /* $46CD BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x46eb) : 0x46cf;
      branchTarget = true;
      break;
    }
    case 0x46cf: {
      CYCLES(0x46cf, 6);
      /* $46CF JSR */ push16(0x46d1), s_pc = 0x47c7;
      branchTarget = true;
      break;
    }
    case 0x46d2: {
      CYCLES(0x46d2, 10);
      s_io_owed = 6; /* $46D2 LDA */ s_a = update_nz(peek(0x48c6 + s_y));
      /* $46D5 STA */ poke_zpg(0x86, s_a);
      /* $46D7 JMP */ s_pc = 0x46f1;
      branchTarget = true;
      break;
    }
    case 0x46da: {
      CYCLES(0x46da, 20);
      /* $46DA DEC */ tmp16 = 0x8a, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $46DC LDY */ s_y = update_nz(0x00);
      s_io_owed = 8; /* $46DE LDA */ s_a = update_nz(peek(peek16_zpg(0x82) + s_y));
      /* $46E0 TAY */ s_y = update_nz(s_a);
      /* $46E1 JSR */ push16(0x46e3), s_pc = 0x4817;
      branchTarget = true;
      break;
    }
    case 0x46e4: {
      CYCLES(0x46e4, 8);
      /* $46E4 LDY */ s_y = update_nz(0x02);
      /* $46E6 STY */ poke_zpg(0x86, s_y);
      /* $46E8 JMP */ s_pc = 0x46f1;
      branchTarget = true;
      break;
    }
    case 0x46eb: {
      CYCLES(0x46eb, 0);
      /* $46EB ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x46eb);
                      error_handler(s_pc);
      break;
    }
    case 0x46f1: {
      CYCLES(0x46f1, 8);
      /* $46F1 LDA */ s_a = update_nz(peek_zpg(0x84));
      /* $46F3 CMP */ update_nz_inv_c(s_a - peek_zpg(0x86));
      /* $46F5 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x46f9) : 0x46f7;
      branchTarget = true;
      break;
    }
    case 0x46f7: {
      CYCLES(0x46f7, 3);
      /* $46F7 LDA */ s_a = update_nz(peek_zpg(0x86));
      s_pc = 0x46f9;
      break;
    }
    case 0x46f9: {
      CYCLES(0x46f9, 7);
      /* $46F9 STA */ poke_zpg(0x8c, s_a);
      /* $46FB TAY */ s_y = update_nz(s_a);
      /* $46FC LDX */ s_x = update_nz(0x00);
      s_pc = 0x46fe;
      break;
    }
    case 0x46fe: {
      CYCLES(0x46fe, 18);
      s_io_owed = 14; /* $46FE LDA */ s_a = update_nz(peek(0xc030));
      // WARNING: operand self modification.
      /* $4701 LDA */ s_a = update_nz(peek(0x4702));
      s_io_owed = 8; /* $4703 ADC */ tmp = peek(0x4e00 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 4; /* $4706 STA */ poke(0xc030, s_a);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $4709 STA */ poke(0x4702, s_a);
      s_pc = 0x470c;
      break;
    }
    case 0x470c: {
      CYCLES(0x470c, 4);
      /* $470C CLC */ s_status &= ~STATUS_C;
      /* $470D BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x4739) : 0x470f;
      branchTarget = true;
      break;
    }
    case 0x470f: {
      CYCLES(0x470f, 18);
      s_io_owed = 14; /* $470F LDA */ s_a = update_nz(peek(0xc030));
      // WARNING: operand self modification.
      /* $4712 LDA */ s_a = update_nz(peek(0x4713));
      s_io_owed = 8; /* $4714 ADC */ tmp = peek(0x4f00 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 4; /* $4717 STA */ poke(0xc030, s_a);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $471A STA */ poke(0x4713, s_a);
      s_pc = 0x471d;
      break;
    }
    case 0x471d: {
      CYCLES(0x471d, 4);
      /* $471D CLC */ s_status &= ~STATUS_C;
      /* $471E BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x4746) : 0x4720;
      branchTarget = true;
      break;
    }
    case 0x4720: {
      CYCLES(0x4720, 4);
      /* $4720 INX */ s_x = update_nz(s_x + 1);
      /* $4721 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x46fe) : 0x4723;
      branchTarget = true;
      break;
    }
    case 0x4723: {
      CYCLES(0x4723, 4);
      /* $4723 DEY */ s_y = update_nz(s_y - 1);
      /* $4724 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x46fe) : 0x4726;
      branchTarget = true;
      break;
    }
    case 0x4726: {
      CYCLES(0x4726, 3);
      /* $4726 JMP */ s_pc = 0x4677;
      branchTarget = true;
      break;
    }
    case 0x472c: {
      CYCLES(0x472c, 17);
      /* $472C CLC */ s_status &= ~STATUS_C;
      s_io_owed = 11; /* $472D LDA */ s_a = update_nz(peek(0x4702));
      s_io_owed = 7; /* $4730 ADC */ tmp = peek(0x4e00 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: performs self modification.
      s_io_owed = 3; /* $4733 STA */ poke(0x4702, s_a);
      /* $4736 JMP */ s_pc = 0x470c;
      branchTarget = true;
      break;
    }
    case 0x4739: {
      CYCLES(0x4739, 17);
      /* $4739 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 11; /* $473A LDA */ s_a = update_nz(peek(0x4713));
      s_io_owed = 7; /* $473D ADC */ tmp = peek(0x4f00 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: performs self modification.
      s_io_owed = 3; /* $4740 STA */ poke(0x4713, s_a);
      /* $4743 JMP */ s_pc = 0x471d;
      branchTarget = true;
      break;
    }
    case 0x4746: {
      CYCLES(0x4746, 4);
      /* $4746 INX */ s_x = update_nz(s_x + 1);
      /* $4747 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x472c) : 0x4749;
      branchTarget = true;
      break;
    }
    case 0x4749: {
      CYCLES(0x4749, 4);
      /* $4749 DEY */ s_y = update_nz(s_y - 1);
      /* $474A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x472c) : 0x474c;
      branchTarget = true;
      break;
    }
    case 0x474c: {
      CYCLES(0x474c, 3);
      /* $474C JMP */ s_pc = 0x4677;
      branchTarget = true;
      break;
    }
    case 0x474f: {
      CYCLES(0x474f, 8);
      /* $474F TAY */ s_y = update_nz(s_a);
      /* $4750 AND */ s_a = update_nz(s_a & 0x1f);
      /* $4752 CMP */ update_nz_inv_c(s_a - 0x1f);
      /* $4754 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x479f) : 0x4756;
      branchTarget = true;
      break;
    }
    case 0x4756: {
      CYCLES(0x4756, 35);
      /* $4756 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 29; /* $4757 ADC */ tmp = peek(0x4600), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $475A TAX */ s_x = update_nz(s_a);
      s_io_owed = 23; /* $475B LDA */ s_a = update_nz(peek(0x4887 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 19; /* $475E STA */ poke(0x4772, s_a);
      s_io_owed = 15; /* $4761 LDA */ s_a = update_nz(peek(0x4844 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 11; /* $4764 STA */ poke(0x4778, s_a);
      /* $4767 LDA */ s_a = update_nz(0x00);
      // WARNING: performs self modification.
      s_io_owed = 5; /* $4769 STA */ poke(0x4702, s_a);
      /* $476C STA */ poke_zpg(0x8e, s_a);
      /* $476E LDX */ s_x = update_nz(0x3f);
      s_pc = 0x4770;
      break;
    }
    case 0x4770: {
      CYCLES(0x4770, 38);
      /* $4770 CLC */ s_status &= ~STATUS_C;
      // WARNING: operand self modification.
      /* $4771 LDA */ s_a = update_nz(peek(0x4772));
      /* $4773 ADC */ tmp = peek_zpg(0x8e), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $4775 STA */ poke_zpg(0x8e, s_a);
      // WARNING: operand self modification.
      /* $4777 LDA */ s_a = update_nz(peek(0x4778));
      /* $4779 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 19; /* $477B STA */ poke(0x4e00 + s_x, s_a);
      s_io_owed = 14; /* $477E STA */ poke(0x4e40 + s_x, s_a);
      s_io_owed = 9; /* $4781 STA */ poke(0x4e80 + s_x, s_a);
      s_io_owed = 4; /* $4784 STA */ poke(0x4ec0 + s_x, s_a);
      /* $4787 DEX */ s_x = update_nz(s_x - 1);
      /* $4788 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x4770) : 0x478a;
      branchTarget = true;
      break;
    }
    case 0x478a: {
      CYCLES(0x478a, 27);
      /* $478A SEC */ s_status |= STATUS_C;
      s_io_owed = 21; /* $478B LDA */ s_a = update_nz(peek(0x4e3f));
      /* $478E SBC */ tmp = 0x02, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_io_owed = 15; /* $4790 STA */ poke(0x4e3f, s_a);
      s_io_owed = 11; /* $4793 STA */ poke(0x4e7f, s_a);
      s_io_owed = 7; /* $4796 STA */ poke(0x4ebf, s_a);
      s_io_owed = 3; /* $4799 STA */ poke(0x4eff, s_a);
      /* $479C JMP */ s_pc = 0x483c;
      branchTarget = true;
      break;
    }
    case 0x479f: {
      CYCLES(0x479f, 8);
      /* $479F LDA */ s_a = update_nz(0x00);
      // WARNING: performs self modification.
      s_io_owed = 2; /* $47A1 STA */ poke(0x4702, s_a);
      /* $47A4 LDX */ s_x = update_nz(0x1f);
      s_pc = 0x47a6;
      break;
    }
    case 0x47a6: {
      CYCLES(0x47a6, 49);
      s_io_owed = 44; /* $47A6 STA */ poke(0x4e00 + s_x, s_a);
      s_io_owed = 39; /* $47A9 STA */ poke(0x4e20 + s_x, s_a);
      s_io_owed = 34; /* $47AC STA */ poke(0x4e40 + s_x, s_a);
      s_io_owed = 29; /* $47AF STA */ poke(0x4e60 + s_x, s_a);
      s_io_owed = 24; /* $47B2 STA */ poke(0x4e80 + s_x, s_a);
      s_io_owed = 19; /* $47B5 STA */ poke(0x4ea0 + s_x, s_a);
      s_io_owed = 14; /* $47B8 STA */ poke(0x4ec0 + s_x, s_a);
      s_io_owed = 9; /* $47BB STA */ poke(0x4ee0 + s_x, s_a);
      s_io_owed = 4; /* $47BE STA */ poke(0x4f00 + s_x, s_a);
      /* $47C1 DEX */ s_x = update_nz(s_x - 1);
      /* $47C2 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x47a6) : 0x47c4;
      branchTarget = true;
      break;
    }
    case 0x47c4: {
      CYCLES(0x47c4, 3);
      /* $47C4 JMP */ s_pc = 0x483c;
      branchTarget = true;
      break;
    }
    case 0x47c7: {
      CYCLES(0x47c7, 8);
      /* $47C7 TAY */ s_y = update_nz(s_a);
      /* $47C8 AND */ s_a = update_nz(s_a & 0x1f);
      /* $47CA CMP */ update_nz_inv_c(s_a - 0x1f);
      /* $47CC BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x4817) : 0x47ce;
      branchTarget = true;
      break;
    }
    case 0x47ce: {
      CYCLES(0x47ce, 35);
      /* $47CE CLC */ s_status &= ~STATUS_C;
      s_io_owed = 29; /* $47CF ADC */ tmp = peek(0x4601), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $47D2 TAX */ s_x = update_nz(s_a);
      s_io_owed = 23; /* $47D3 LDA */ s_a = update_nz(peek(0x4887 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 19; /* $47D6 STA */ poke(0x47ea, s_a);
      s_io_owed = 15; /* $47D9 LDA */ s_a = update_nz(peek(0x4844 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 11; /* $47DC STA */ poke(0x47f0, s_a);
      /* $47DF LDA */ s_a = update_nz(0x00);
      // WARNING: performs self modification.
      s_io_owed = 5; /* $47E1 STA */ poke(0x4713, s_a);
      /* $47E4 STA */ poke_zpg(0x8e, s_a);
      /* $47E6 LDX */ s_x = update_nz(0x3f);
      s_pc = 0x47e8;
      break;
    }
    case 0x47e8: {
      CYCLES(0x47e8, 38);
      /* $47E8 CLC */ s_status &= ~STATUS_C;
      // WARNING: operand self modification.
      /* $47E9 LDA */ s_a = update_nz(peek(0x47ea));
      /* $47EB ADC */ tmp = peek_zpg(0x8e), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $47ED STA */ poke_zpg(0x8e, s_a);
      // WARNING: operand self modification.
      /* $47EF LDA */ s_a = update_nz(peek(0x47f0));
      /* $47F1 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 19; /* $47F3 STA */ poke(0x4f00 + s_x, s_a);
      s_io_owed = 14; /* $47F6 STA */ poke(0x4f40 + s_x, s_a);
      s_io_owed = 9; /* $47F9 STA */ poke(0x4f80 + s_x, s_a);
      s_io_owed = 4; /* $47FC STA */ poke(0x4fc0 + s_x, s_a);
      /* $47FF DEX */ s_x = update_nz(s_x - 1);
      /* $4800 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x47e8) : 0x4802;
      branchTarget = true;
      break;
    }
    case 0x4802: {
      CYCLES(0x4802, 27);
      /* $4802 SEC */ s_status |= STATUS_C;
      s_io_owed = 21; /* $4803 LDA */ s_a = update_nz(peek(0x4f3f));
      /* $4806 SBC */ tmp = 0x00, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_io_owed = 15; /* $4808 STA */ poke(0x4f3f, s_a);
      s_io_owed = 11; /* $480B STA */ poke(0x4f7f, s_a);
      s_io_owed = 7; /* $480E STA */ poke(0x4fbf, s_a);
      s_io_owed = 3; /* $4811 STA */ poke(0x4fff, s_a);
      /* $4814 JMP */ s_pc = 0x483c;
      branchTarget = true;
      break;
    }
    case 0x4817: {
      CYCLES(0x4817, 8);
      /* $4817 LDA */ s_a = update_nz(0x00);
      // WARNING: performs self modification.
      s_io_owed = 2; /* $4819 STA */ poke(0x4713, s_a);
      /* $481C LDX */ s_x = update_nz(0x1f);
      s_pc = 0x481e;
      break;
    }
    case 0x481e: {
      CYCLES(0x481e, 49);
      s_io_owed = 44; /* $481E STA */ poke(0x4f00 + s_x, s_a);
      s_io_owed = 39; /* $4821 STA */ poke(0x4f20 + s_x, s_a);
      s_io_owed = 34; /* $4824 STA */ poke(0x4f40 + s_x, s_a);
      s_io_owed = 29; /* $4827 STA */ poke(0x4f60 + s_x, s_a);
      s_io_owed = 24; /* $482A STA */ poke(0x4f80 + s_x, s_a);
      s_io_owed = 19; /* $482D STA */ poke(0x4fa0 + s_x, s_a);
      s_io_owed = 14; /* $4830 STA */ poke(0x4fc0 + s_x, s_a);
      s_io_owed = 9; /* $4833 STA */ poke(0x4fe0 + s_x, s_a);
      s_io_owed = 4; /* $4836 STA */ poke(0x5000 + s_x, s_a);
      /* $4839 DEX */ s_x = update_nz(s_x - 1);
      /* $483A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x481e) : 0x483c;
      branchTarget = true;
      break;
    }
    case 0x483c: {
      CYCLES(0x483c, 20);
      /* $483C TYA */ s_a = update_nz(s_y);
      /* $483D LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $483E LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $483F LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $4840 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $4841 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $4842 TAY */ s_y = update_nz(s_a);
      /* $4843 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9300: {
      CYCLES(0x9300, 100);
      /* $9300 PHA */ push8(s_a);
      /* $9301 TXA */ s_a = update_nz(s_x);
      /* $9302 PHA */ push8(s_a);
      /* $9303 TYA */ s_a = update_nz(s_y);
      /* $9304 PHA */ push8(s_a);
      /* $9305 LDA */ s_a = update_nz(peek_zpg(0x36));
      /* $9307 ASL */ s_a = update_nzc(s_a << 1);
      /* $9308 TAX */ s_x = update_nz(s_a);
      /* $9309 LDA */ s_a = update_nz(peek_zpg(0xe0));
      /* $930B STA */ poke_zpg((uint8_t)(0xe0 + s_x), s_a);
      /* $930D LDA */ s_a = update_nz(peek_zpg(0xe1));
      /* $930F STA */ poke_zpg((uint8_t)(0xe1 + s_x), s_a);
      /* $9311 INC */ tmp16 = 0x36, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $9313 LDA */ s_a = update_nz(peek_zpg(0x36));
      /* $9315 ASL */ s_a = update_nzc(s_a << 1);
      /* $9316 ASL */ s_a = update_nzc(s_a << 1);
      /* $9317 TAX */ s_x = update_nz(s_a);
      /* $9318 PLA */ s_a = update_nz(pop8());
      /* $9319 STA */ poke_zpg((uint8_t)(0x96 + s_x), s_a);
      /* $931B PLA */ s_a = update_nz(pop8());
      /* $931C STA */ poke_zpg((uint8_t)(0x95 + s_x), s_a);
      /* $931E PLA */ s_a = update_nz(pop8());
      /* $931F STA */ poke_zpg((uint8_t)(0x94 + s_x), s_a);
      /* $9321 PLA */ s_a = update_nz(pop8());
      /* $9322 STA */ poke_zpg((uint8_t)(0x97 + s_x), s_a);
      /* $9324 PLA */ s_a = update_nz(pop8());
      /* $9325 SEC */ s_status |= STATUS_C;
      /* $9326 SBC */ tmp = 0x01, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $9328 STA */ poke_zpg(0xe0, s_a);
      /* $932A PLA */ s_a = update_nz(pop8());
      /* $932B SBC */ tmp = 0x00, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $932D STA */ poke_zpg(0xe1, s_a);
      s_pc = 0x932f;
      break;
    }
    case 0x932f: {
      CYCLES(0x932f, 11);
      /* $932F LDY */ s_y = update_nz(0x00);
      s_io_owed = 4; /* $9331 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9333 CMP */ update_nz_inv_c(s_a - 0xff);
      /* $9335 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9349) : 0x9337;
      branchTarget = true;
      break;
    }
    case 0x9337: {
      CYCLES(0x9337, 6);
      /* $9337 JSR */ push16(0x9339), s_pc = 0x937a;
      branchTarget = true;
      break;
    }
    case 0x933a: {
      CYCLES(0x933a, 21);
      /* $933A TYA */ s_a = update_nz(s_y);
      /* $933B CLC */ s_status &= ~STATUS_C;
      /* $933C ADC */ tmp = peek_zpg(0xe0), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $933E STA */ poke_zpg(0xe0, s_a);
      /* $9340 LDA */ s_a = update_nz(peek_zpg(0xe1));
      /* $9342 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9344 STA */ poke_zpg(0xe1, s_a);
      /* $9346 JMP */ s_pc = 0x932f;
      branchTarget = true;
      break;
    }
    case 0x9349: {
      CYCLES(0x9349, 7);
      /* $9349 INC */ tmp16 = 0xe0, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $934B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x934f) : 0x934d;
      branchTarget = true;
      break;
    }
    case 0x934d: {
      CYCLES(0x934d, 5);
      /* $934D INC */ tmp16 = 0xe1, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0x934f;
      break;
    }
    case 0x934f: {
      CYCLES(0x934f, 97);
      /* $934F LDA */ s_a = update_nz(peek_zpg(0xe1));
      /* $9351 PHA */ push8(s_a);
      /* $9352 LDA */ s_a = update_nz(peek_zpg(0xe0));
      /* $9354 PHA */ push8(s_a);
      /* $9355 LDA */ s_a = update_nz(peek_zpg(0x36));
      /* $9357 ASL */ s_a = update_nzc(s_a << 1);
      /* $9358 ASL */ s_a = update_nzc(s_a << 1);
      /* $9359 TAX */ s_x = update_nz(s_a);
      /* $935A LDA */ s_a = update_nz(peek_zpg((uint8_t)(0x97 + s_x)));
      /* $935C PHA */ push8(s_a);
      /* $935D LDA */ s_a = update_nz(peek_zpg((uint8_t)(0x94 + s_x)));
      /* $935F PHA */ push8(s_a);
      /* $9360 LDA */ s_a = update_nz(peek_zpg((uint8_t)(0x95 + s_x)));
      /* $9362 PHA */ push8(s_a);
      /* $9363 LDA */ s_a = update_nz(peek_zpg((uint8_t)(0x96 + s_x)));
      /* $9365 PHA */ push8(s_a);
      /* $9366 DEC */ tmp16 = 0x36, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $9368 LDA */ s_a = update_nz(peek_zpg(0x36));
      /* $936A ASL */ s_a = update_nzc(s_a << 1);
      /* $936B TAX */ s_x = update_nz(s_a);
      /* $936C LDA */ s_a = update_nz(peek_zpg((uint8_t)(0xe0 + s_x)));
      /* $936E STA */ poke_zpg(0xe0, s_a);
      /* $9370 LDA */ s_a = update_nz(peek_zpg((uint8_t)(0xe1 + s_x)));
      /* $9372 STA */ poke_zpg(0xe1, s_a);
      /* $9374 PLA */ s_a = update_nz(pop8());
      /* $9375 TAY */ s_y = update_nz(s_a);
      /* $9376 PLA */ s_a = update_nz(pop8());
      /* $9377 TAX */ s_x = update_nz(s_a);
      /* $9378 PLA */ s_a = update_nz(pop8());
      /* $9379 RTI */ s_status = pop8() & ~STATUS_B, s_pc = pop16();
      branchTarget = true;
      break;
    }
    case 0x937a: {
      CYCLES(0x937a, 6);
      /* $937A ASL */ s_a = update_nzc(s_a << 1);
      /* $937B TAY */ s_y = update_nz(s_a);
      /* $937C BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x93e1) : 0x937e;
      branchTarget = true;
      break;
    }
    case 0x937e: {
      CYCLES(0x937e, 6);
      s_io_owed = 2; /* $937E LDA */ s_a = update_nz(peek(0x9100 + s_y));
      /* $9381 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9392) : 0x9383;
      branchTarget = true;
      break;
    }
    case 0x9383: {
      CYCLES(0x9383, 21);
      s_io_owed = 17; /* $9383 LDA */ s_a = update_nz(peek(0x9000 + s_y));
      /* $9386 STA */ poke_zpg(0x34, s_a);
      s_io_owed = 10; /* $9388 LDA */ s_a = update_nz(peek(0x9001 + s_y));
      /* $938B STA */ poke_zpg(0x35, s_a);
      /* $938D LDY */ s_y = update_nz(0x01);
      /* $938F JMP */ s_pc = peek16(0x0034);
      branchTarget = true;
      break;
    }
    case 0x9392: {
      CYCLES(0x9392, 9);
      /* $9392 STA */ poke_zpg(0x3d, s_a);
      s_io_owed = 2; /* $9394 LDA */ s_a = update_nz(peek(0x9101 + s_y));
      /* $9397 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x93c6) : 0x9399;
      branchTarget = true;
      break;
    }
    case 0x9399: {
      CYCLES(0x9399, 15);
      s_io_owed = 11; /* $9399 LDA */ s_a = update_nz(peek(0x9200 + s_y));
      // WARNING: performs self modification.
      s_io_owed = 7; /* $939C STA */ poke(0x93a1, s_a);
      /* $939F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x939f);
                      push16(0x93a1);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x93a1: {
      CYCLES(0x93a1, 0);
      // WARNING: opcode self modification.
      /* $93A1 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x93a1);
                      error_handler(s_pc);
      break;
    }
    case 0x93a7: {
      CYCLES(0x93a7, 2);
      /* $93A7 LDX */ s_x = update_nz(0x00);
      s_pc = 0x93a9;
      break;
    }
    case 0x93a9: {
      CYCLES(0x93a9, 10);
      s_io_owed = 6; /* $93A9 LDA */ s_a = update_nz(peek(0x9200 + s_x));
      s_io_owed = 2; /* $93AC CMP */ update_nz_inv_c(s_a - peek(0x93a1));
      /* $93AF BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x93bd) : 0x93b1;
      branchTarget = true;
      break;
    }
    case 0x93b1: {
      CYCLES(0x93b1, 9);
      s_io_owed = 5; /* $93B1 LDA */ s_a = update_nz(peek(0x9100 + s_x));
      /* $93B4 CMP */ update_nz_inv_c(s_a - peek_zpg(0x3d));
      /* $93B6 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x93bd) : 0x93b8;
      branchTarget = true;
      break;
    }
    case 0x93b8: {
      CYCLES(0x93b8, 5);
      /* $93B8 LDA */ s_a = update_nz(0x01);
      /* $93BA JMP */ s_pc = 0x93bf;
      branchTarget = true;
      break;
    }
    case 0x93bd: {
      CYCLES(0x93bd, 2);
      /* $93BD LDA */ s_a = update_nz(0x00);
      s_pc = 0x93bf;
      break;
    }
    case 0x93bf: {
      CYCLES(0x93bf, 11);
      s_io_owed = 6; /* $93BF STA */ poke(0x9101 + s_x, s_a);
      /* $93C2 DEX */ s_x = update_nz(s_x - 1);
      /* $93C3 DEX */ s_x = update_nz(s_x - 1);
      /* $93C4 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x93a9) : 0x93c6;
      branchTarget = true;
      break;
    }
    case 0x93c6: {
      CYCLES(0x93c6, 16);
      /* $93C6 LDX */ s_x = update_nz(peek_zpg(0x3d));
      s_io_owed = 9; /* $93C8 LDA */ s_a = update_nz(peek(0x93e3 + s_x));
      /* $93CB STA */ poke_zpg(0x33, s_a);
      s_io_owed = 2; /* $93CD LDA */ s_a = update_nz(peek(0x93e7 + s_x));
      /* $93D0 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x93db) : 0x93d2;
      branchTarget = true;
      break;
    }
    case 0x93d2: {
      CYCLES(0x93d2, 11);
      s_io_owed = 7; /* $93D2 LDA */ s_a = update_nz(peek(0xc08b));
      s_io_owed = 3; /* $93D5 LDA */ s_a = update_nz(peek(0xc08b));
      /* $93D8 JMP */ s_pc = 0x93e1;
      branchTarget = true;
      break;
    }
    case 0x93db: {
      CYCLES(0x93db, 8);
      s_io_owed = 4; /* $93DB LDA */ s_a = update_nz(peek(0xc083));
      s_io_owed = 0; /* $93DE LDA */ s_a = update_nz(peek(0xc083));
      s_pc = 0x93e1;
      break;
    }
    case 0x93e1: {
      CYCLES(0x93e1, 25);
      s_io_owed = 20; /* $93E1 LDA */ s_a = update_nz(peek(peek16_zpg(0x32) + s_y));
      /* $93E3 STA */ poke_zpg(0x34, s_a);
      /* $93E5 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 10; /* $93E6 LDA */ s_a = update_nz(peek(peek16_zpg(0x32) + s_y));
      /* $93E8 STA */ poke_zpg(0x35, s_a);
      /* $93EA LDY */ s_y = update_nz(0x01);
      /* $93EC JMP */ s_pc = peek16(0x0034);
      branchTarget = true;
      break;
    }
    case 0x93f7: {
      CYCLES(0x93f7, 7);
      /* $93F7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x93f7);
                      push16(0x93f9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x93f9: {
      CYCLES(0x93f9, 0);
      /* $93F9 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x93f9);
                      error_handler(s_pc);
      break;
    }
    case 0x93fe: {
      CYCLES(0x93fe, 8);
      s_io_owed = 4; /* $93FE LDA */ s_a = update_nz(peek(0xc000));
      /* $9401 EOR */ s_a = update_nz(s_a ^ 0x80);
      /* $9403 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x940f) : 0x9405;
      branchTarget = true;
      break;
    }
    case 0x9405: {
      CYCLES(0x9405, 7);
      /* $9405 STA */ poke_zpg(0x03, s_a);
      s_io_owed = 0; /* $9407 BIT */ tmp = peek(0xc010), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      s_pc = 0x940a;
      break;
    }
    case 0x940a: {
      CYCLES(0x940a, 11);
      /* $940A LDA */ s_a = update_nz(0x00);
      /* $940C STA */ poke_zpg(0x69, s_a);
      /* $940E RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x940f: {
      CYCLES(0x940f, 8);
      /* $940F LDA */ s_a = update_nz(0x80);
      s_io_owed = 2; /* $9411 LDY */ s_y = update_nz(peek(0xc061));
      /* $9414 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9418) : 0x9416;
      branchTarget = true;
      break;
    }
    case 0x9416: {
      CYCLES(0x9416, 0);
      /* $9416 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9416);
                      error_handler(s_pc);
      break;
    }
    case 0x9418: {
      CYCLES(0x9418, 6);
      s_io_owed = 2; /* $9418 LDY */ s_y = update_nz(peek(0xc062));
      /* $941B BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x941f) : 0x941d;
      branchTarget = true;
      break;
    }
    case 0x941d: {
      CYCLES(0x941d, 0);
      /* $941D ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x941d);
                      error_handler(s_pc);
      break;
    }
    case 0x941f: {
      CYCLES(0x941f, 9);
      /* $941F STA */ poke_zpg(0x03, s_a);
      s_io_owed = 2; /* $9421 LDA */ s_a = update_nz(peek(0xc064));
      /* $9424 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x940a) : 0x9426;
      branchTarget = true;
      break;
    }
    case 0x9426: {
      CYCLES(0x9426, 6);
      /* $9426 JSR */ push16(0x9428), s_pc = 0x949b;
      branchTarget = true;
      break;
    }
    case 0x9429: {
      CYCLES(0x9429, 4);
      /* $9429 CPX */ update_nz_inv_c(s_x - 0x90);
      /* $942B BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x942f) : 0x942d;
      branchTarget = true;
      break;
    }
    case 0x942d: {
      CYCLES(0x942d, 0);
      /* $942D ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x942d);
                      error_handler(s_pc);
      break;
    }
    case 0x942f: {
      CYCLES(0x942f, 4);
      /* $942F CPY */ update_nz_inv_c(s_y - 0x90);
      /* $9431 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x9435) : 0x9433;
      branchTarget = true;
      break;
    }
    case 0x9433: {
      CYCLES(0x9433, 0);
      /* $9433 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9433);
                      error_handler(s_pc);
      break;
    }
    case 0x9435: {
      CYCLES(0x9435, 8);
      /* $9435 TXA */ s_a = update_nz(s_x);
      /* $9436 SEC */ s_status |= STATUS_C;
      /* $9437 SBC */ tmp = 0x48, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $9439 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9456) : 0x943b;
      branchTarget = true;
      break;
    }
    case 0x943b: {
      CYCLES(0x943b, 28);
      /* $943B EOR */ s_a = update_nz(s_a ^ 0xf0);
      /* $943D AND */ s_a = update_nz(s_a & 0xf0);
      /* $943F LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9440 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9441 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9442 STA */ poke_zpg(0xc0, s_a);
      /* $9444 SEC */ s_status |= STATUS_C;
      /* $9445 LDA */ s_a = update_nz(peek_zpg(0x00));
      /* $9447 SBC */ tmp = peek_zpg(0xc0), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      // WARNING: performs self modification.
      /* $9449 STA */ poke_zpg(0x00, s_a);
      /* $944B CMP */ update_nz_inv_c(s_a - 0x08);
      /* $944D BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x9466) : 0x944f;
      branchTarget = true;
      break;
    }
    case 0x944f: {
      CYCLES(0x944f, 0);
      /* $944F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x944f);
                      error_handler(s_pc);
      break;
    }
    case 0x9456: {
      CYCLES(0x9456, 0);
      /* $9456 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9456);
                      error_handler(s_pc);
      break;
    }
    case 0x9466: {
      CYCLES(0x9466, 8);
      /* $9466 TYA */ s_a = update_nz(s_y);
      /* $9467 SEC */ s_status |= STATUS_C;
      /* $9468 SBC */ tmp = 0x48, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $946A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9484) : 0x946c;
      branchTarget = true;
      break;
    }
    case 0x946c: {
      CYCLES(0x946c, 26);
      /* $946C EOR */ s_a = update_nz(s_a ^ 0xf0);
      /* $946E AND */ s_a = update_nz(s_a & 0xf0);
      /* $9470 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9471 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9472 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9473 STA */ poke_zpg(0xc1, s_a);
      /* $9475 SEC */ s_status |= STATUS_C;
      /* $9476 LDA */ s_a = update_nz(peek_zpg(0x02));
      /* $9478 SBC */ tmp = peek_zpg(0xc1), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      // WARNING: performs self modification.
      /* $947A STA */ poke_zpg(0x02, s_a);
      /* $947C BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x9496) : 0x947e;
      branchTarget = true;
      break;
    }
    case 0x947e: {
      CYCLES(0x947e, 0);
      /* $947E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x947e);
                      error_handler(s_pc);
      break;
    }
    case 0x9484: {
      CYCLES(0x9484, 0);
      /* $9484 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9484);
                      error_handler(s_pc);
      break;
    }
    case 0x9496: {
      CYCLES(0x9496, 11);
      /* $9496 LDA */ s_a = update_nz(0x01);
      /* $9498 STA */ poke_zpg(0x69, s_a);
      /* $949A RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x949b: {
      CYCLES(0x949b, 8);
      s_io_owed = 4; /* $949B LDA */ s_a = update_nz(peek(0xc070));
      /* $949E LDX */ s_x = update_nz(0x00);
      /* $94A0 LDY */ s_y = update_nz(0xff);
      s_pc = 0x94a2;
      break;
    }
    case 0x94a2: {
      CYCLES(0x94a2, 6);
      /* $94A2 INY */ s_y = update_nz(s_y + 1);
      /* $94A3 NOP */ (void)0;
      /* $94A4 NOP */ (void)0;
      s_pc = 0x94a5;
      break;
    }
    case 0x94a5: {
      CYCLES(0x94a5, 6);
      s_io_owed = 2; /* $94A5 LDA */ s_a = update_nz(peek(0xc064));
      /* $94A8 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x94b6) : 0x94aa;
      branchTarget = true;
      break;
    }
    case 0x94aa: {
      CYCLES(0x94aa, 8);
      /* $94AA INX */ s_x = update_nz(s_x + 1);
      s_io_owed = 2; /* $94AB LDA */ s_a = update_nz(peek(0xc065));
      /* $94AE BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x94b2) : 0x94b0;
      branchTarget = true;
      break;
    }
    case 0x94b0: {
      CYCLES(0x94b0, 2);
      /* $94B0 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x94b3) : 0x94b2;
      branchTarget = true;
      break;
    }
    case 0x94b2: {
      CYCLES(0x94b2, 2);
      /* $94B2 INY */ s_y = update_nz(s_y + 1);
      s_pc = 0x94b3;
      break;
    }
    case 0x94b3: {
      CYCLES(0x94b3, 3);
      /* $94B3 JMP */ s_pc = 0x94a5;
      branchTarget = true;
      break;
    }
    case 0x94b6: {
      CYCLES(0x94b6, 6);
      s_io_owed = 2; /* $94B6 LDA */ s_a = update_nz(peek(0xc065));
      /* $94B9 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x94a2) : 0x94bb;
      branchTarget = true;
      break;
    }
    case 0x94bb: {
      CYCLES(0x94bb, 6);
      /* $94BB RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x94bc: {
      CYCLES(0x94bc, 2);
      /* $94BC LDY */ s_y = update_nz(0x06);
      s_pc = 0x94be;
      break;
    }
    case 0x94be: {
      CYCLES(0x94be, 14);
      s_io_owed = 9; /* $94BE LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 4; /* $94C0 STA */ poke(0x00bf + s_y, s_a);
      /* $94C3 DEY */ s_y = update_nz(s_y - 1);
      /* $94C4 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x94be) : 0x94c6;
      branchTarget = true;
      break;
    }
    case 0x94c6: {
      CYCLES(0x94c6, 5);
      /* $94C6 LDA */ s_a = update_nz(peek_zpg(0xc5));
      /* $94C8 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x94db) : 0x94ca;
      branchTarget = true;
      break;
    }
    case 0x94ca: {
      CYCLES(0x94ca, 2);
      /* $94CA LDY */ s_y = update_nz(0x00);
      s_pc = 0x94cc;
      break;
    }
    case 0x94cc: {
      CYCLES(0x94cc, 15);
      s_io_owed = 10; /* $94CC LDA */ s_a = update_nz(peek(peek16_zpg(0xc0) + s_y));
      s_io_owed = 4; /* $94CE STA */ poke(peek16_zpg(0xc2) + s_y, s_a);
      /* $94D0 DEY */ s_y = update_nz(s_y - 1);
      /* $94D1 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x94cc) : 0x94d3;
      branchTarget = true;
      break;
    }
    case 0x94d3: {
      CYCLES(0x94d3, 17);
      /* $94D3 INC */ tmp16 = 0xc1, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $94D5 INC */ tmp16 = 0xc3, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $94D7 DEC */ tmp16 = 0xc5, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $94D9 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x94cc) : 0x94db;
      branchTarget = true;
      break;
    }
    case 0x94db: {
      CYCLES(0x94db, 5);
      /* $94DB LDY */ s_y = update_nz(peek_zpg(0xc4));
      /* $94DD BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x94e8) : 0x94df;
      branchTarget = true;
      break;
    }
    case 0x94df: {
      CYCLES(0x94df, 17);
      /* $94DF DEY */ s_y = update_nz(s_y - 1);
      s_io_owed = 10; /* $94E0 LDA */ s_a = update_nz(peek(peek16_zpg(0xc0) + s_y));
      s_io_owed = 4; /* $94E2 STA */ poke(peek16_zpg(0xc2) + s_y, s_a);
      /* $94E4 CPY */ update_nz_inv_c(s_y - 0x00);
      /* $94E6 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x94df) : 0x94e8;
      branchTarget = true;
      break;
    }
    case 0x94e8: {
      CYCLES(0x94e8, 8);
      /* $94E8 LDY */ s_y = update_nz(0x07);
      /* $94EA RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x94eb: {
      CYCLES(0x94eb, 34);
      s_io_owed = 29; /* $94EB LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $94ED AND */ s_a = update_nz(s_a & 0xf0);
      /* $94EF STA */ poke_zpg(0x54, s_a);
      s_io_owed = 19; /* $94F1 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $94F3 ASL */ s_a = update_nzc(s_a << 1);
      /* $94F4 ASL */ s_a = update_nzc(s_a << 1);
      /* $94F5 ASL */ s_a = update_nzc(s_a << 1);
      /* $94F6 ASL */ s_a = update_nzc(s_a << 1);
      // WARNING: performs self modification.
      /* $94F7 STA */ poke_zpg(0x55, s_a);
      /* $94F9 LDY */ s_y = update_nz(0x02);
      /* $94FB RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x94fc: {
      CYCLES(0x94fc, 82);
      s_io_owed = 77; /* $94FC LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $94FE STA */ poke_zpg(0x44, s_a);
      /* $9500 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 67; /* $9501 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9503 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9504 ROR */ tmp16 = 0x44, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp >> 1) | ((s_status & STATUS_C) << 7))), set_c_to_bit0(tmp);
      /* $9506 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      // WARNING: performs self modification.
      /* $9507 STA */ poke_zpg(0x45, s_a);
      /* $9509 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 48; /* $950A LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $950C STA */ poke_zpg(0x49, s_a);
      /* $950E INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 38; /* $950F LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9511 STA */ poke_zpg(0x46, s_a);
      /* $9513 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 28; /* $9514 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9516 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9517 ROR */ tmp16 = 0x46, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp >> 1) | ((s_status & STATUS_C) << 7))), set_c_to_bit0(tmp);
      /* $9519 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      /* $951A STA */ poke_zpg(0x47, s_a);
      /* $951C INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 9; /* $951D LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $951F STA */ poke_zpg(0x4a, s_a);
      /* $9521 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9522: {
      CYCLES(0x9522, 6);
      /* $9522 JSR */ push16(0x9524), s_pc = 0x94fc;
      branchTarget = true;
      break;
    }
    case 0x9525: {
      CYCLES(0x9525, 20);
      /* $9525 LDX */ s_x = update_nz(peek_zpg(0x44));
      s_io_owed = 13; /* $9527 LDA */ s_a = update_nz(peek(0x0d80 + s_x));
      /* $952A STA */ poke_zpg(0x4e, s_a);
      /* $952C LDX */ s_x = update_nz(peek_zpg(0x46));
      s_io_owed = 3; /* $952E LDA */ s_a = update_nz(peek(0x0d80 + s_x));
      /* $9531 STA */ poke_zpg(0x4f, s_a);
      s_pc = 0x9533;
      break;
    }
    case 0x9533: {
      CYCLES(0x9533, 21);
      /* $9533 LDA */ s_a = update_nz(peek_zpg(0x44));
      /* $9535 STA */ poke_zpg(0x42, s_a);
      /* $9537 LDA */ s_a = update_nz(peek_zpg(0x45));
      /* $9539 STA */ poke_zpg(0x43, s_a);
      /* $953B LDY */ s_y = update_nz(peek_zpg(0x49));
      /* $953D JSR */ push16(0x953f), s_pc = 0x0f80;
      branchTarget = true;
      break;
    }
    case 0x9540: {
      CYCLES(0x9540, 16);
      /* $9540 TAY */ s_y = update_nz(s_a);
      s_io_owed = 10; /* $9541 LDA */ s_a = update_nz(peek(0x0ece + s_y));
      /* $9544 STA */ poke_zpg(0x4c, s_a);
      s_io_owed = 3; /* $9546 LDA */ s_a = update_nz(peek(0x0ecf + s_y));
      /* $9549 STA */ poke_zpg(0x4d, s_a);
      s_pc = 0x954b;
      break;
    }
    case 0x954b: {
      CYCLES(0x954b, 12);
      /* $954B LDX */ s_x = update_nz(peek_zpg(0x42));
      s_io_owed = 5; /* $954D LDY */ s_y = update_nz(peek(0x0d80 + s_x));
      /* $9550 CPY */ update_nz_inv_c(s_y - peek_zpg(0x4e));
      /* $9552 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9578) : 0x9554;
      branchTarget = true;
      break;
    }
    case 0x9554: {
      CYCLES(0x9554, 5);
      /* $9554 CPY */ update_nz_inv_c(s_y - peek_zpg(0x4f));
      /* $9556 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9578) : 0x9558;
      branchTarget = true;
      break;
    }
    case 0x9558: {
      CYCLES(0x9558, 9);
      /* $9558 LDX */ s_x = update_nz(peek_zpg(0x4c));
      /* $955A TYA */ s_a = update_nz(s_y);
      /* $955B LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $955C BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x9567) : 0x955e;
      branchTarget = true;
      break;
    }
    case 0x955e: {
      CYCLES(0x955e, 16);
      /* $955E LDA */ s_a = update_nz(peek_zpg(0x4d));
      s_io_owed = 7; /* $9560 STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $9562 INY */ s_y = update_nz(s_y + 1);
      /* $9563 CPY */ update_nz_inv_c(s_y - peek_zpg(0x4f));
      /* $9565 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9573) : 0x9567;
      branchTarget = true;
      break;
    }
    case 0x9567: {
      CYCLES(0x9567, 15);
      /* $9567 TXA */ s_a = update_nz(s_x);
      s_io_owed = 7; /* $9568 STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $956A INY */ s_y = update_nz(s_y + 1);
      /* $956B CPY */ update_nz_inv_c(s_y - peek_zpg(0x4f));
      /* $956D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x955e) : 0x956f;
      branchTarget = true;
      break;
    }
    case 0x956f: {
      CYCLES(0x956f, 5);
      /* $956F LDX */ s_x = update_nz(0x01);
      /* $9571 STX */ poke_zpg(0x43, s_x);
      s_pc = 0x9573;
      break;
    }
    case 0x9573: {
      CYCLES(0x9573, 7);
      s_io_owed = 3; /* $9573 LDX */ s_x = update_nz(peek(0x0e0c + s_y));
      /* $9576 STX */ poke_zpg(0x42, s_x);
      s_pc = 0x9578;
      break;
    }
    case 0x9578: {
      CYCLES(0x9578, 6);
      /* $9578 JSR */ push16(0x957a), s_pc = 0x0f94;
      branchTarget = true;
      break;
    }
    case 0x957b: {
      CYCLES(0x957b, 13);
      /* $957B LDX */ s_x = update_nz(peek_zpg(0x42));
      /* $957D LDA */ s_a = update_nz(peek_zpg(0x43));
      /* $957F EOR */ s_a = update_nz(s_a ^ 0x01);
      /* $9581 STA */ poke_zpg(0x43, s_a);
      /* $9583 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9587) : 0x9585;
      branchTarget = true;
      break;
    }
    case 0x9585: {
      CYCLES(0x9585, 5);
      /* $9585 INC */ tmp16 = 0x42, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0x9587;
      break;
    }
    case 0x9587: {
      CYCLES(0x9587, 5);
      /* $9587 CPX */ update_nz_inv_c(s_x - peek_zpg(0x46));
      /* $9589 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x954b) : 0x958b;
      branchTarget = true;
      break;
    }
    case 0x958b: {
      CYCLES(0x958b, 5);
      /* $958B CMP */ update_nz_inv_c(s_a - peek_zpg(0x47));
      /* $958D BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x954b) : 0x958f;
      branchTarget = true;
      break;
    }
    case 0x958f: {
      CYCLES(0x958f, 13);
      /* $958F LDY */ s_y = update_nz(peek_zpg(0x49));
      /* $9591 INC */ tmp16 = 0x49, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $9593 CPY */ update_nz_inv_c(s_y - peek_zpg(0x4a));
      /* $9595 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9533) : 0x9597;
      branchTarget = true;
      break;
    }
    case 0x9597: {
      CYCLES(0x9597, 8);
      /* $9597 LDY */ s_y = update_nz(0x07);
      /* $9599 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x959a: {
      CYCLES(0x959a, 6);
      /* $959A JSR */ push16(0x959c), s_pc = 0x94fc;
      branchTarget = true;
      break;
    }
    case 0x959d: {
      CYCLES(0x959d, 26);
      /* $959D LDX */ s_x = update_nz(peek_zpg(0x44));
      s_io_owed = 19; /* $959F LDA */ s_a = update_nz(peek(0x0d80 + s_x));
      /* $95A2 STA */ poke_zpg(0x4e, s_a);
      /* $95A4 LDX */ s_x = update_nz(peek_zpg(0x46));
      s_io_owed = 9; /* $95A6 LDA */ s_a = update_nz(peek(0x0d80 + s_x));
      /* $95A9 STA */ poke_zpg(0x4f, s_a);
      s_io_owed = 2; /* $95AB LDA */ s_a = update_nz(peek(0x0e34 + s_x));
      /* $95AE BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x95b6) : 0x95b0;
      branchTarget = true;
      break;
    }
    case 0x95b0: {
      CYCLES(0x95b0, 5);
      /* $95B0 LDA */ s_a = update_nz(peek_zpg(0x47));
      /* $95B2 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x95b6) : 0x95b4;
      branchTarget = true;
      break;
    }
    case 0x95b4: {
      CYCLES(0x95b4, 5);
      /* $95B4 INC */ tmp16 = 0x4f, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0x95b6;
      break;
    }
    case 0x95b6: {
      CYCLES(0x95b6, 21);
      /* $95B6 LDA */ s_a = update_nz(peek_zpg(0x44));
      /* $95B8 STA */ poke_zpg(0x42, s_a);
      /* $95BA LDA */ s_a = update_nz(peek_zpg(0x45));
      /* $95BC STA */ poke_zpg(0x43, s_a);
      /* $95BE LDY */ s_y = update_nz(peek_zpg(0x49));
      /* $95C0 JSR */ push16(0x95c2), s_pc = 0x0f80;
      branchTarget = true;
      break;
    }
    case 0x95c3: {
      CYCLES(0x95c3, 12);
      /* $95C3 LDX */ s_x = update_nz(peek_zpg(0x42));
      s_io_owed = 5; /* $95C5 LDY */ s_y = update_nz(peek(0x0d80 + s_x));
      /* $95C8 CPY */ update_nz_inv_c(s_y - peek_zpg(0x4e));
      /* $95CA BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x95f3) : 0x95cc;
      branchTarget = true;
      break;
    }
    case 0x95cc: {
      CYCLES(0x95cc, 5);
      /* $95CC CPY */ update_nz_inv_c(s_y - peek_zpg(0x4f));
      /* $95CE BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x95f3) : 0x95d0;
      branchTarget = true;
      break;
    }
    case 0x95d0: {
      CYCLES(0x95d0, 6);
      /* $95D0 TYA */ s_a = update_nz(s_y);
      /* $95D1 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $95D2 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x95df) : 0x95d4;
      branchTarget = true;
      break;
    }
    case 0x95d4: {
      CYCLES(0x95d4, 20);
      s_io_owed = 15; /* $95D4 LDA */ s_a = update_nz(peek(peek16_zpg(0x40) + s_y));
      /* $95D6 EOR */ s_a = update_nz(s_a ^ 0x7f);
      s_io_owed = 7; /* $95D8 STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $95DA INY */ s_y = update_nz(s_y + 1);
      /* $95DB CPY */ update_nz_inv_c(s_y - peek_zpg(0x4f));
      /* $95DD BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x95ee) : 0x95df;
      branchTarget = true;
      break;
    }
    case 0x95df: {
      CYCLES(0x95df, 20);
      s_io_owed = 15; /* $95DF LDA */ s_a = update_nz(peek(peek16_zpg(0x40) + s_y));
      /* $95E1 EOR */ s_a = update_nz(s_a ^ 0x7f);
      s_io_owed = 7; /* $95E3 STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $95E5 INY */ s_y = update_nz(s_y + 1);
      /* $95E6 CPY */ update_nz_inv_c(s_y - peek_zpg(0x4f));
      /* $95E8 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x95d4) : 0x95ea;
      branchTarget = true;
      break;
    }
    case 0x95ea: {
      CYCLES(0x95ea, 5);
      /* $95EA LDX */ s_x = update_nz(0x01);
      /* $95EC STX */ poke_zpg(0x43, s_x);
      s_pc = 0x95ee;
      break;
    }
    case 0x95ee: {
      CYCLES(0x95ee, 7);
      s_io_owed = 3; /* $95EE LDX */ s_x = update_nz(peek(0x0e0c + s_y));
      /* $95F1 STX */ poke_zpg(0x42, s_x);
      s_pc = 0x95f3;
      break;
    }
    case 0x95f3: {
      CYCLES(0x95f3, 6);
      s_io_owed = 2; /* $95F3 LDA */ s_a = update_nz(peek(0x0e34 + s_x));
      /* $95F6 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9626) : 0x95f8;
      branchTarget = true;
      break;
    }
    case 0x95f8: {
      CYCLES(0x95f8, 11);
      /* $95F8 ORA */ s_a = update_nz(s_a | peek_zpg(0x43));
      /* $95FA ORA */ s_a = update_nz(s_a | 0x50);
      s_io_owed = 2; /* $95FC LDY */ s_y = update_nz(peek(0x0d80 + s_x));
      /* $95FF TAX */ s_x = update_nz(s_a);
      s_pc = 0x9600;
      break;
    }
    case 0x9600: {
      CYCLES(0x9600, 15);
      s_io_owed = 10; /* $9600 LDA */ s_a = update_nz(peek(peek16_zpg(0x40) + s_y));
      s_io_owed = 6; /* $9602 EOR */ s_a = update_nz(s_a ^ peek(0x0ec0 + s_x));
      s_io_owed = 0; /* $9605 STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      s_pc = 0x9607;
      break;
    }
    case 0x9607: {
      CYCLES(0x9607, 13);
      /* $9607 LDX */ s_x = update_nz(peek_zpg(0x42));
      /* $9609 LDA */ s_a = update_nz(peek_zpg(0x43));
      /* $960B EOR */ s_a = update_nz(s_a ^ 0x01);
      /* $960D STA */ poke_zpg(0x43, s_a);
      /* $960F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9613) : 0x9611;
      branchTarget = true;
      break;
    }
    case 0x9611: {
      CYCLES(0x9611, 5);
      /* $9611 INC */ tmp16 = 0x42, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0x9613;
      break;
    }
    case 0x9613: {
      CYCLES(0x9613, 5);
      /* $9613 CPX */ update_nz_inv_c(s_x - peek_zpg(0x46));
      /* $9615 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x95c3) : 0x9617;
      branchTarget = true;
      break;
    }
    case 0x9617: {
      CYCLES(0x9617, 5);
      /* $9617 CMP */ update_nz_inv_c(s_a - peek_zpg(0x47));
      /* $9619 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x95c3) : 0x961b;
      branchTarget = true;
      break;
    }
    case 0x961b: {
      CYCLES(0x961b, 13);
      /* $961B LDY */ s_y = update_nz(peek_zpg(0x49));
      /* $961D INC */ tmp16 = 0x49, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $961F CPY */ update_nz_inv_c(s_y - peek_zpg(0x4a));
      /* $9621 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x95b6) : 0x9623;
      branchTarget = true;
      break;
    }
    case 0x9623: {
      CYCLES(0x9623, 8);
      /* $9623 LDY */ s_y = update_nz(0x07);
      /* $9625 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9626: {
      CYCLES(0x9626, 17);
      /* $9626 LDA */ s_a = update_nz(0x06);
      /* $9628 ORA */ s_a = update_nz(s_a | peek_zpg(0x43));
      /* $962A ORA */ s_a = update_nz(s_a | 0x50);
      s_io_owed = 6; /* $962C LDY */ s_y = update_nz(peek(0x0d80 + s_x));
      /* $962F TAX */ s_x = update_nz(s_a);
      /* $9630 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9631 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x9600) : 0x9633;
      branchTarget = true;
      break;
    }
    case 0x9633: {
      CYCLES(0x9633, 7);
      /* $9633 INY */ s_y = update_nz(s_y + 1);
      /* $9634 CPY */ update_nz_inv_c(s_y - peek_zpg(0x4f));
      /* $9636 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9600) : 0x9638;
      branchTarget = true;
      break;
    }
    case 0x9638: {
      CYCLES(0x9638, 2);
      /* $9638 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9607) : 0x963a;
      branchTarget = true;
      break;
    }
    case 0x963a: {
      CYCLES(0x963a, 4);
      /* $963A LDY */ s_y = update_nz(0x06);
      /* $963C LDX */ s_x = update_nz(0x06);
      s_pc = 0x963e;
      break;
    }
    case 0x963e: {
      CYCLES(0x963e, 21);
      s_io_owed = 16; /* $963E LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 11; /* $9640 STA */ poke(0x9653 + s_x, s_a);
      // WARNING: performs self modification.
      s_io_owed = 6; /* $9643 STA */ poke(0x9691 + s_x, s_a);
      /* $9646 DEY */ s_y = update_nz(s_y - 1);
      /* $9647 DEX */ s_x = update_nz(s_x - 1);
      /* $9648 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x963e) : 0x964a;
      branchTarget = true;
      break;
    }
    case 0x964a: {
      CYCLES(0x964a, 9);
      /* $964A LDY */ s_y = update_nz(0x07);
      s_io_owed = 2; /* $964C LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $964E BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x965d) : 0x9650;
      branchTarget = true;
      break;
    }
    case 0x9650: {
      CYCLES(0x9650, 7);
      /* $9650 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9650);
                      push16(0x9652);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9652: {
      CYCLES(0x9652, 0);
      /* $9652 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9652);
                      error_handler(s_pc);
      break;
    }
    case 0x965d: {
      CYCLES(0x965d, 14);
      s_io_owed = 10; /* $965D LDA */ s_a = update_nz(peek(0x9694));
      s_io_owed = 6; /* $9660 STA */ poke(0x9697, s_a);
      /* $9663 JSR */ push16(0x9665), s_pc = 0x9690;
      branchTarget = true;
      break;
    }
    case 0x9666: {
      CYCLES(0x9666, 14);
      s_io_owed = 10; /* $9666 LDA */ s_a = update_nz(peek(0x9697));
      s_io_owed = 6; /* $9669 STA */ poke(0x9694, s_a);
      /* $966C JSR */ push16(0x966e), s_pc = 0x9690;
      branchTarget = true;
      break;
    }
    case 0x966f: {
      CYCLES(0x966f, 22);
      s_io_owed = 18; /* $966F LDA */ s_a = update_nz(peek(0x9692));
      s_io_owed = 14; /* $9672 STA */ poke(0x9695, s_a);
      s_io_owed = 10; /* $9675 LDA */ s_a = update_nz(peek(0x9693));
      s_io_owed = 6; /* $9678 STA */ poke(0x9696, s_a);
      /* $967B JSR */ push16(0x967d), s_pc = 0x9690;
      branchTarget = true;
      break;
    }
    case 0x967e: {
      CYCLES(0x967e, 22);
      s_io_owed = 18; /* $967E LDA */ s_a = update_nz(peek(0x9695));
      // WARNING: performs self modification.
      s_io_owed = 14; /* $9681 STA */ poke(0x9692, s_a);
      s_io_owed = 10; /* $9684 LDA */ s_a = update_nz(peek(0x9696));
      s_io_owed = 6; /* $9687 STA */ poke(0x9693, s_a);
      /* $968A JSR */ push16(0x968c), s_pc = 0x9690;
      branchTarget = true;
      break;
    }
    case 0x968d: {
      CYCLES(0x968d, 8);
      /* $968D LDY */ s_y = update_nz(0x08);
      /* $968F RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9690: {
      CYCLES(0x9690, 7);
      // WARNING: operand self modification.
      /* $9690 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9690);
                      push16(0x9692);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9692: {
      CYCLES(0x9692, 0);
      // WARNING: opcode self modification.
      /* $9692 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9692);
                      error_handler(s_pc);
      break;
    }
    case 0x9699: {
      CYCLES(0x9699, 2);
      /* $9699 LDX */ s_x = update_nz(0x06);
      s_pc = 0x969b;
      break;
    }
    case 0x969b: {
      CYCLES(0x969b, 13);
      s_io_owed = 9; /* $969B LDA */ s_a = update_nz(peek(0x9653 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 4; /* $969E STA */ poke(0x9691 + s_x, s_a);
      /* $96A1 DEX */ s_x = update_nz(s_x - 1);
      /* $96A2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x969b) : 0x96a4;
      branchTarget = true;
      break;
    }
    case 0x96a4: {
      CYCLES(0x96a4, 6);
      /* $96A4 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x96a5: {
      CYCLES(0x96a5, 7);
      /* $96A5 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x96a5);
                      push16(0x96a7);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x96a7: {
      CYCLES(0x96a7, 0);
      /* $96A7 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x96a7);
                      error_handler(s_pc);
      break;
    }
    case 0x96ad: {
      CYCLES(0x96ad, 8);
      /* $96AD LDY */ s_y = update_nz(0x02);
      /* $96AF RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x96b3: {
      CYCLES(0x96b3, 5);
      /* $96B3 LDA */ s_a = update_nz(peek_zpg(0x1f));
      /* $96B5 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x96dc) : 0x96b7;
      branchTarget = true;
      break;
    }
    case 0x96b7: {
      CYCLES(0x96b7, 31);
      s_io_owed = 26; /* $96B7 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 22; /* $96B9 STA */ poke(0x96b0, s_a);
      /* $96BC INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 15; /* $96BD LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 11; /* $96BF STA */ poke(0x96b1, s_a);
      /* $96C2 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 4; /* $96C3 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 0; /* $96C5 STA */ poke(0x96b2, s_a);
      s_pc = 0x96c8;
      break;
    }
    case 0x96c8: {
      CYCLES(0x96c8, 8);
      s_io_owed = 4; /* $96C8 LDA */ s_a = update_nz(peek(0xc030));
      s_io_owed = 0; /* $96CB LDX */ s_x = update_nz(peek(0x96b1));
      s_pc = 0x96ce;
      break;
    }
    case 0x96ce: {
      CYCLES(0x96ce, 4);
      s_io_owed = 0; /* $96CE LDY */ s_y = update_nz(peek(0x96b2));
      s_pc = 0x96d1;
      break;
    }
    case 0x96d1: {
      CYCLES(0x96d1, 4);
      /* $96D1 DEY */ s_y = update_nz(s_y - 1);
      /* $96D2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x96d1) : 0x96d4;
      branchTarget = true;
      break;
    }
    case 0x96d4: {
      CYCLES(0x96d4, 4);
      /* $96D4 DEX */ s_x = update_nz(s_x - 1);
      /* $96D5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x96ce) : 0x96d7;
      branchTarget = true;
      break;
    }
    case 0x96d7: {
      CYCLES(0x96d7, 8);
      s_io_owed = 2; /* $96D7 DEC */ tmp16 = 0x96b0, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $96DA BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x96c8) : 0x96dc;
      branchTarget = true;
      break;
    }
    case 0x96dc: {
      CYCLES(0x96dc, 8);
      /* $96DC LDY */ s_y = update_nz(0x04);
      /* $96DE RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x975c: {
      CYCLES(0x975c, 6);
      /* $975C JSR */ push16(0x975e), s_pc = 0x93f7;
      branchTarget = true;
      break;
    }
    case 0x975f: {
      CYCLES(0x975f, 5);
      /* $975F LDA */ s_a = update_nz(peek_zpg(0x69));
      /* $9761 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x97a1) : 0x9763;
      branchTarget = true;
      break;
    }
    case 0x9763: {
      CYCLES(0x9763, 3);
      /* $9763 JMP */ s_pc = 0x98c5;
      branchTarget = true;
      break;
    }
    case 0x9793: {
      CYCLES(0x9793, 0);
      /* $9793 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9793);
                      error_handler(s_pc);
      break;
    }
    case 0x97a1: {
      CYCLES(0x97a1, 6);
      /* $97A1 JSR */ push16(0x97a3), s_pc = 0x9a40;
      branchTarget = true;
      break;
    }
    case 0x97a4: {
      CYCLES(0x97a4, 5);
      /* $97A4 LDA */ s_a = update_nz(peek_zpg(0x66));
      /* $97A6 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9793) : 0x97a8;
      branchTarget = true;
      break;
    }
    case 0x97a8: {
      CYCLES(0x97a8, 48);
      /* $97A8 ASL */ s_a = update_nzc(s_a << 1);
      /* $97A9 ASL */ s_a = update_nzc(s_a << 1);
      /* $97AA ASL */ s_a = update_nzc(s_a << 1);
      /* $97AB TAX */ s_x = update_nz(s_a);
      s_io_owed = 36; /* $97AC LDA */ s_a = update_nz(peek(0x9702 + s_x));
      /* $97AF AND */ s_a = update_nz(s_a & 0x0f);
      /* $97B1 STA */ poke_zpg(0xc3, s_a);
      /* $97B3 INC */ tmp16 = 0xc3, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_io_owed = 22; /* $97B5 LDA */ s_a = update_nz(peek(0x9702 + s_x));
      /* $97B8 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $97B9 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $97BA LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $97BB LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $97BC STA */ poke_zpg(0xc2, s_a);
      /* $97BE INC */ tmp16 = 0xc2, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $97C0 JSR */ push16(0x97c2), s_pc = 0x9a54;
      branchTarget = true;
      break;
    }
    case 0x97c3: {
      CYCLES(0x97c3, 5);
      /* $97C3 LDA */ s_a = update_nz(peek_zpg(0x03));
      /* $97C5 LDX */ s_x = update_nz(0x0b);
      s_pc = 0x97c7;
      break;
    }
    case 0x97c7: {
      CYCLES(0x97c7, 6);
      s_io_owed = 2; /* $97C7 CMP */ update_nz_inv_c(s_a - peek(0x9766 + s_x));
      /* $97CA BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x97d2) : 0x97cc;
      branchTarget = true;
      break;
    }
    case 0x97cc: {
      CYCLES(0x97cc, 4);
      /* $97CC DEX */ s_x = update_nz(s_x - 1);
      /* $97CD BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x97c7) : 0x97cf;
      branchTarget = true;
      break;
    }
    case 0x97cf: {
      CYCLES(0x97cf, 0);
      /* $97CF ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x97cf);
                      error_handler(s_pc);
      break;
    }
    case 0x97d2: {
      CYCLES(0x97d2, 11);
      /* $97D2 LDY */ s_y = update_nz(peek_zpg(0x66));
      /* $97D4 TXA */ s_a = update_nz(s_x);
      /* $97D5 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $97D6 TAX */ s_x = update_nz(s_a);
      /* $97D7 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x97eb) : 0x97d9;
      branchTarget = true;
      break;
    }
    case 0x97d9: {
      CYCLES(0x97d9, 4);
      /* $97D9 DEX */ s_x = update_nz(s_x - 1);
      /* $97DA BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x97fb) : 0x97dc;
      branchTarget = true;
      break;
    }
    case 0x97dc: {
      CYCLES(0x97dc, 4);
      /* $97DC DEX */ s_x = update_nz(s_x - 1);
      /* $97DD BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x980b) : 0x97df;
      branchTarget = true;
      break;
    }
    case 0x97df: {
      CYCLES(0x97df, 4);
      /* $97DF DEX */ s_x = update_nz(s_x - 1);
      /* $97E0 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x981e) : 0x97e2;
      branchTarget = true;
      break;
    }
    case 0x97e2: {
      CYCLES(0x97e2, 4);
      /* $97E2 DEX */ s_x = update_nz(s_x - 1);
      /* $97E3 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x97e8) : 0x97e5;
      branchTarget = true;
      break;
    }
    case 0x97e5: {
      CYCLES(0x97e5, 0);
      /* $97E5 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x97e5);
                      error_handler(s_pc);
      break;
    }
    case 0x97e8: {
      CYCLES(0x97e8, 3);
      /* $97E8 JMP */ s_pc = 0x98cb;
      branchTarget = true;
      break;
    }
    case 0x97eb: {
      CYCLES(0x97eb, 7);
      /* $97EB DEC */ tmp16 = 0x6b, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $97ED BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x97f8) : 0x97ef;
      branchTarget = true;
      break;
    }
    case 0x97ef: {
      CYCLES(0x97ef, 4);
      /* $97EF CPY */ update_nz_inv_c(s_y - 0x0a);
      /* $97F1 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9831) : 0x97f3;
      branchTarget = true;
      break;
    }
    case 0x97f3: {
      CYCLES(0x97f3, 0);
      /* $97F3 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x97f3);
                      error_handler(s_pc);
      break;
    }
    case 0x97f8: {
      CYCLES(0x97f8, 0);
      /* $97F8 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x97f8);
                      error_handler(s_pc);
      break;
    }
    case 0x97fb: {
      CYCLES(0x97fb, 0);
      /* $97FB ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x97fb);
                      error_handler(s_pc);
      break;
    }
    case 0x980b: {
      CYCLES(0x980b, 13);
      /* $980B INC */ tmp16 = 0x6b, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $980D LDA */ s_a = update_nz(peek_zpg(0x6b));
      /* $980F CMP */ update_nz_inv_c(s_a - peek_zpg(0xc2));
      /* $9811 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x981b) : 0x9813;
      branchTarget = true;
      break;
    }
    case 0x9813: {
      CYCLES(0x9813, 4);
      /* $9813 CPY */ update_nz_inv_c(s_y - 0x0a);
      /* $9815 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x984f) : 0x9817;
      branchTarget = true;
      break;
    }
    case 0x9817: {
      CYCLES(0x9817, 0);
      /* $9817 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9817);
                      error_handler(s_pc);
      break;
    }
    case 0x981b: {
      CYCLES(0x981b, 0);
      /* $981B ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x981b);
                      error_handler(s_pc);
      break;
    }
    case 0x981e: {
      CYCLES(0x981e, 0);
      /* $981E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x981e);
                      error_handler(s_pc);
      break;
    }
    case 0x9831: {
      CYCLES(0x9831, 3);
      /* $9831 LDY */ s_y = update_nz(peek_zpg(0x66));
      s_pc = 0x9833;
      break;
    }
    case 0x9833: {
      CYCLES(0x9833, 25);
      s_io_owed = 21; /* $9833 LDA */ s_a = update_nz(peek(0x9772 + s_y));
      /* $9836 STA */ poke_zpg(0x66, s_a);
      /* $9838 TAY */ s_y = update_nz(s_a);
      /* $9839 ASL */ s_a = update_nzc(s_a << 1);
      /* $983A ASL */ s_a = update_nzc(s_a << 1);
      /* $983B ASL */ s_a = update_nzc(s_a << 1);
      /* $983C TAX */ s_x = update_nz(s_a);
      s_io_owed = 4; /* $983D LDA */ s_a = update_nz(peek(0x9703 + s_x));
      /* $9840 CMP */ update_nz_inv_c(s_a - 0xff);
      /* $9842 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9833) : 0x9844;
      branchTarget = true;
      break;
    }
    case 0x9844: {
      CYCLES(0x9844, 13);
      s_io_owed = 9; /* $9844 LDA */ s_a = update_nz(peek(0x9702 + s_x));
      /* $9847 STA */ poke_zpg(0x67, s_a);
      /* $9849 JSR */ push16(0x984b), s_pc = 0x9a54;
      branchTarget = true;
      break;
    }
    case 0x984c: {
      CYCLES(0x984c, 3);
      /* $984C JMP */ s_pc = 0x988e;
      branchTarget = true;
      break;
    }
    case 0x984f: {
      CYCLES(0x984f, 3);
      /* $984F LDY */ s_y = update_nz(peek_zpg(0x66));
      s_pc = 0x9851;
      break;
    }
    case 0x9851: {
      CYCLES(0x9851, 25);
      s_io_owed = 21; /* $9851 LDA */ s_a = update_nz(peek(0x977d + s_y));
      /* $9854 STA */ poke_zpg(0x66, s_a);
      /* $9856 TAY */ s_y = update_nz(s_a);
      /* $9857 ASL */ s_a = update_nzc(s_a << 1);
      /* $9858 ASL */ s_a = update_nzc(s_a << 1);
      /* $9859 ASL */ s_a = update_nzc(s_a << 1);
      /* $985A TAX */ s_x = update_nz(s_a);
      s_io_owed = 4; /* $985B LDA */ s_a = update_nz(peek(0x9703 + s_x));
      /* $985E CMP */ update_nz_inv_c(s_a - 0xff);
      /* $9860 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9851) : 0x9862;
      branchTarget = true;
      break;
    }
    case 0x9862: {
      CYCLES(0x9862, 11);
      /* $9862 LDA */ s_a = update_nz(0x00);
      /* $9864 STA */ poke_zpg(0x67, s_a);
      /* $9866 JSR */ push16(0x9868), s_pc = 0x9a54;
      branchTarget = true;
      break;
    }
    case 0x9869: {
      CYCLES(0x9869, 3);
      /* $9869 JMP */ s_pc = 0x988e;
      branchTarget = true;
      break;
    }
    case 0x988e: {
      CYCLES(0x988e, 37);
      /* $988E LDA */ s_a = update_nz(peek_zpg(0x6b));
      /* $9890 ASL */ s_a = update_nzc(s_a << 1);
      /* $9891 ASL */ s_a = update_nzc(s_a << 1);
      /* $9892 ASL */ s_a = update_nzc(s_a << 1);
      /* $9893 ASL */ s_a = update_nzc(s_a << 1);
      /* $9894 ORA */ s_a = update_nz(s_a | peek_zpg(0x6a));
      /* $9896 STA */ poke_zpg(0x67, s_a);
      /* $9898 LDA */ s_a = update_nz(peek_zpg(0x66));
      /* $989A ASL */ s_a = update_nzc(s_a << 1);
      /* $989B ASL */ s_a = update_nzc(s_a << 1);
      /* $989C ASL */ s_a = update_nzc(s_a << 1);
      /* $989D TAX */ s_x = update_nz(s_a);
      s_io_owed = 5; /* $989E LDA */ s_a = update_nz(peek(0x96fc + s_x));
      /* $98A1 LDY */ s_y = update_nz(peek_zpg(0x6b));
      /* $98A3 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x98ac) : 0x98a5;
      branchTarget = true;
      break;
    }
    case 0x98a5: {
      CYCLES(0x98a5, 0);
      /* $98A5 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x98a5);
                      error_handler(s_pc);
      break;
    }
    case 0x98ac: {
      CYCLES(0x98ac, 15);
      /* $98AC STA */ poke_zpg(0xc0, s_a);
      // WARNING: performs self modification.
      /* $98AE STA */ poke_zpg(0x00, s_a);
      s_io_owed = 5; /* $98B0 LDA */ s_a = update_nz(peek(0x96fd + s_x));
      /* $98B3 LDY */ s_y = update_nz(peek_zpg(0x6a));
      /* $98B5 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x98be) : 0x98b7;
      branchTarget = true;
      break;
    }
    case 0x98b7: {
      CYCLES(0x98b7, 10);
      /* $98B7 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 4; /* $98B8 ADC */ tmp = peek(0x9701 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $98BB DEY */ s_y = update_nz(s_y - 1);
      /* $98BC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x98b7) : 0x98be;
      branchTarget = true;
      break;
    }
    case 0x98be: {
      CYCLES(0x98be, 9);
      /* $98BE STA */ poke_zpg(0xc1, s_a);
      // WARNING: performs self modification.
      /* $98C0 STA */ poke_zpg(0x02, s_a);
      /* $98C2 JMP */ s_pc = 0x9998;
      branchTarget = true;
      break;
    }
    case 0x98c5: {
      CYCLES(0x98c5, 7);
      /* $98C5 LDA */ s_a = update_nz(peek_zpg(0x03));
      /* $98C7 CMP */ update_nz_inv_c(s_a - 0x80);
      /* $98C9 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x98fa) : 0x98cb;
      branchTarget = true;
      break;
    }
    case 0x98cb: {
      CYCLES(0x98cb, 6);
      /* $98CB JSR */ push16(0x98cd), s_pc = 0x9a40;
      branchTarget = true;
      break;
    }
    case 0x98ce: {
      CYCLES(0x98ce, 5);
      /* $98CE LDA */ s_a = update_nz(peek_zpg(0x66));
      /* $98D0 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x98fa) : 0x98d2;
      branchTarget = true;
      break;
    }
    case 0x98d2: {
      CYCLES(0x98d2, 4);
      /* $98D2 CMP */ update_nz_inv_c(s_a - 0x0a);
      /* $98D4 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x98e3) : 0x98d6;
      branchTarget = true;
      break;
    }
    case 0x98d6: {
      CYCLES(0x98d6, 5);
      /* $98D6 LDX */ s_x = update_nz(peek_zpg(0x20));
      /* $98D8 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x98e3) : 0x98da;
      branchTarget = true;
      break;
    }
    case 0x98da: {
      CYCLES(0x98da, 0);
      /* $98DA ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x98da);
                      error_handler(s_pc);
      break;
    }
    case 0x98e3: {
      CYCLES(0x98e3, 22);
      /* $98E3 ASL */ s_a = update_nzc(s_a << 1);
      /* $98E4 ASL */ s_a = update_nzc(s_a << 1);
      /* $98E5 ASL */ s_a = update_nzc(s_a << 1);
      /* $98E6 TAX */ s_x = update_nz(s_a);
      s_io_owed = 10; /* $98E7 LDA */ s_a = update_nz(peek(0x9703 + s_x));
      // WARNING: performs self modification.
      s_io_owed = 6; /* $98EA STA */ poke(0x98f4, s_a);
      /* $98ED JSR */ push16(0x98ef), s_pc = 0x99bd;
      branchTarget = true;
      break;
    }
    case 0x98f0: {
      CYCLES(0x98f0, 6);
      /* $98F0 JSR */ push16(0x98f2), s_pc = 0x9a54;
      branchTarget = true;
      break;
    }
    case 0x98f3: {
      CYCLES(0x98f3, 7);
      // WARNING: operand self modification.
      /* $98F3 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x98f3);
                      push16(0x98f5);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x98f5: {
      CYCLES(0x98f5, 0);
      /* $98F5 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x98f5);
                      error_handler(s_pc);
      break;
    }
    case 0x98f7: {
      CYCLES(0x98f7, 3);
      /* $98F7 JMP */ s_pc = 0x975c;
      branchTarget = true;
      break;
    }
    case 0x98fa: {
      CYCLES(0x98fa, 43);
      /* $98FA LDA */ s_a = update_nz(peek_zpg(0x00));
      s_io_owed = 36; /* $98FC STA */ poke(0x9a20, s_a);
      /* $98FF CLC */ s_status &= ~STATUS_C;
      /* $9900 ADC */ tmp = 0x07, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 28; /* $9902 STA */ poke(0x9a23, s_a);
      /* $9905 LDA */ s_a = update_nz(0x00);
      /* $9907 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 20; /* $9909 STA */ poke(0x9a24, s_a);
      /* $990C LDA */ s_a = update_nz(peek_zpg(0x02));
      s_io_owed = 13; /* $990E STA */ poke(0x9a22, s_a);
      /* $9911 CLC */ s_status &= ~STATUS_C;
      /* $9912 ADC */ tmp = 0x07, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 5; /* $9914 STA */ poke(0x9a25, s_a);
      /* $9917 LDA */ s_a = update_nz(0x0b);
      /* $9919 STA */ poke_zpg(0x66, s_a);
      s_pc = 0x991b;
      break;
    }
    case 0x991b: {
      CYCLES(0x991b, 19);
      /* $991B LDA */ s_a = update_nz(peek_zpg(0x66));
      /* $991D ASL */ s_a = update_nzc(s_a << 1);
      /* $991E ASL */ s_a = update_nzc(s_a << 1);
      /* $991F ASL */ s_a = update_nzc(s_a << 1);
      /* $9920 TAX */ s_x = update_nz(s_a);
      s_io_owed = 4; /* $9921 LDA */ s_a = update_nz(peek(0x9703 + s_x));
      /* $9924 CMP */ update_nz_inv_c(s_a - 0xff);
      /* $9926 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9988) : 0x9928;
      branchTarget = true;
      break;
    }
    case 0x9928: {
      CYCLES(0x9928, 27);
      s_io_owed = 23; /* $9928 LDA */ s_a = update_nz(peek(0x96fc + s_x));
      /* $992B STA */ poke_zpg(0xc0, s_a);
      s_io_owed = 16; /* $992D LDA */ s_a = update_nz(peek(0x96fd + s_x));
      /* $9930 STA */ poke_zpg(0xc1, s_a);
      s_io_owed = 9; /* $9932 LDA */ s_a = update_nz(peek(0x9702 + s_x));
      /* $9935 STA */ poke_zpg(0x67, s_a);
      /* $9937 JSR */ push16(0x9939), s_pc = 0x9a54;
      branchTarget = true;
      break;
    }
    case 0x993a: {
      CYCLES(0x993a, 8);
      /* $993A LDA */ s_a = update_nz(0x00);
      /* $993C STA */ poke_zpg(0xc3, s_a);
      /* $993E STA */ poke_zpg(0xc2, s_a);
      s_pc = 0x9940;
      break;
    }
    case 0x9940: {
      CYCLES(0x9940, 8);
      /* $9940 LDA */ s_a = update_nz(peek_zpg(0x00));
      /* $9942 CMP */ update_nz_inv_c(s_a - peek_zpg(0xc0));
      /* $9944 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x9988) : 0x9946;
      branchTarget = true;
      break;
    }
    case 0x9946: {
      CYCLES(0x9946, 11);
      /* $9946 CLC */ s_status &= ~STATUS_C;
      /* $9947 LDA */ s_a = update_nz(peek_zpg(0xc0));
      s_io_owed = 2; /* $9949 ADC */ tmp = peek(0x96fe + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $994C BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x9965) : 0x994e;
      branchTarget = true;
      break;
    }
    case 0x994e: {
      CYCLES(0x994e, 5);
      /* $994E CMP */ update_nz_inv_c(s_a - peek_zpg(0x00));
      /* $9950 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x9965) : 0x9952;
      branchTarget = true;
      break;
    }
    case 0x9952: {
      CYCLES(0x9952, 13);
      /* $9952 LDA */ s_a = update_nz(peek_zpg(0xc2));
      /* $9954 INC */ tmp16 = 0xc2, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $9956 CMP */ update_nz_inv_c(s_a - peek_zpg(0x6b));
      /* $9958 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9988) : 0x995a;
      branchTarget = true;
      break;
    }
    case 0x995a: {
      CYCLES(0x995a, 15);
      /* $995A CLC */ s_status &= ~STATUS_C;
      /* $995B LDA */ s_a = update_nz(peek_zpg(0xc0));
      s_io_owed = 6; /* $995D ADC */ tmp = peek(0x9700 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9960 STA */ poke_zpg(0xc0, s_a);
      /* $9962 JMP */ s_pc = 0x9940;
      branchTarget = true;
      break;
    }
    case 0x9965: {
      CYCLES(0x9965, 8);
      /* $9965 LDA */ s_a = update_nz(peek_zpg(0x02));
      /* $9967 CMP */ update_nz_inv_c(s_a - peek_zpg(0xc1));
      /* $9969 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x9988) : 0x996b;
      branchTarget = true;
      break;
    }
    case 0x996b: {
      CYCLES(0x996b, 14);
      /* $996B CLC */ s_status &= ~STATUS_C;
      /* $996C LDA */ s_a = update_nz(peek_zpg(0xc1));
      s_io_owed = 5; /* $996E ADC */ tmp = peek(0x96ff + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9971 CMP */ update_nz_inv_c(s_a - peek_zpg(0x02));
      /* $9973 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x998e) : 0x9975;
      branchTarget = true;
      break;
    }
    case 0x9975: {
      CYCLES(0x9975, 13);
      /* $9975 LDA */ s_a = update_nz(peek_zpg(0xc3));
      /* $9977 INC */ tmp16 = 0xc3, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $9979 CMP */ update_nz_inv_c(s_a - peek_zpg(0x6a));
      /* $997B BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9988) : 0x997d;
      branchTarget = true;
      break;
    }
    case 0x997d: {
      CYCLES(0x997d, 15);
      /* $997D CLC */ s_status &= ~STATUS_C;
      /* $997E LDA */ s_a = update_nz(peek_zpg(0xc1));
      s_io_owed = 6; /* $9980 ADC */ tmp = peek(0x9701 + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9983 STA */ poke_zpg(0xc1, s_a);
      /* $9985 JMP */ s_pc = 0x9965;
      branchTarget = true;
      break;
    }
    case 0x9988: {
      CYCLES(0x9988, 7);
      /* $9988 DEC */ tmp16 = 0x66, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $998A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x991b) : 0x998c;
      branchTarget = true;
      break;
    }
    case 0x998c: {
      CYCLES(0x998c, 0);
      /* $998C ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x998c);
                      error_handler(s_pc);
      break;
    }
    case 0x998e: {
      CYCLES(0x998e, 17);
      /* $998E LDA */ s_a = update_nz(peek_zpg(0xc2));
      /* $9990 ASL */ s_a = update_nzc(s_a << 1);
      /* $9991 ASL */ s_a = update_nzc(s_a << 1);
      /* $9992 ASL */ s_a = update_nzc(s_a << 1);
      /* $9993 ASL */ s_a = update_nzc(s_a << 1);
      /* $9994 ORA */ s_a = update_nz(s_a | peek_zpg(0xc3));
      /* $9996 STA */ poke_zpg(0x67, s_a);
      s_pc = 0x9998;
      break;
    }
    case 0x9998: {
      CYCLES(0x9998, 48);
      /* $9998 LDA */ s_a = update_nz(peek_zpg(0xc0));
      s_io_owed = 41; /* $999A STA */ poke(0x9a20, s_a);
      /* $999D CLC */ s_status &= ~STATUS_C;
      s_io_owed = 35; /* $999E ADC */ tmp = peek(0x96fe + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 31; /* $99A1 STA */ poke(0x9a23, s_a);
      /* $99A4 LDA */ s_a = update_nz(0x00);
      /* $99A6 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 23; /* $99A8 STA */ poke(0x9a24, s_a);
      /* $99AB LDA */ s_a = update_nz(peek_zpg(0xc1));
      s_io_owed = 16; /* $99AD STA */ poke(0x9a22, s_a);
      /* $99B0 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 10; /* $99B1 ADC */ tmp = peek(0x96ff + s_x), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 6; /* $99B4 STA */ poke(0x9a25, s_a);
      /* $99B7 JSR */ push16(0x99b9), s_pc = 0x99d4;
      branchTarget = true;
      break;
    }
    case 0x99ba: {
      CYCLES(0x99ba, 3);
      /* $99BA JMP */ s_pc = 0x975c;
      branchTarget = true;
      break;
    }
    case 0x99bd: {
      CYCLES(0x99bd, 7);
      // WARNING: operand self modification.
      /* $99BD BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x99bd);
                      push16(0x99bf);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x99bf: {
      CYCLES(0x99bf, 0);
      /* $99BF ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x99bf);
                      error_handler(s_pc);
      break;
    }
    case 0x99c6: {
      CYCLES(0x99c6, 2);
      /* $99C6 LDX */ s_x = update_nz(0x06);
      s_pc = 0x99c8;
      break;
    }
    case 0x99c8: {
      CYCLES(0x99c8, 13);
      s_io_owed = 9; /* $99C8 LDA */ s_a = update_nz(peek(0x99be + s_x));
      // WARNING: performs self modification.
      s_io_owed = 4; /* $99CB STA */ poke(0x9a18 + s_x, s_a);
      /* $99CE DEX */ s_x = update_nz(s_x - 1);
      /* $99CF BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x99c8) : 0x99d1;
      branchTarget = true;
      break;
    }
    case 0x99d1: {
      CYCLES(0x99d1, 8);
      /* $99D1 LDY */ s_y = update_nz(0x01);
      /* $99D3 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x99d4: {
      CYCLES(0x99d4, 2);
      /* $99D4 LDX */ s_x = update_nz(0x06);
      s_pc = 0x99d6;
      break;
    }
    case 0x99d6: {
      CYCLES(0x99d6, 10);
      s_io_owed = 6; /* $99D6 LDA */ s_a = update_nz(peek(0x9a1f + s_x));
      s_io_owed = 2; /* $99D9 CMP */ update_nz_inv_c(s_a - peek(0x9a18 + s_x));
      /* $99DC BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a14) : 0x99de;
      branchTarget = true;
      break;
    }
    case 0x99de: {
      CYCLES(0x99de, 4);
      /* $99DE DEX */ s_x = update_nz(s_x - 1);
      /* $99DF BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x99d6) : 0x99e1;
      branchTarget = true;
      break;
    }
    case 0x99e1: {
      CYCLES(0x99e1, 5);
      /* $99E1 LDA */ s_a = update_nz(peek_zpg(0x04));
      /* $99E3 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9a10) : 0x99e5;
      branchTarget = true;
      break;
    }
    case 0x99e5: {
      CYCLES(0x99e5, 5);
      /* $99E5 LDA */ s_a = update_nz(peek_zpg(0x14));
      /* $99E7 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x99f8) : 0x99e9;
      branchTarget = true;
      break;
    }
    case 0x99e9: {
      CYCLES(0x99e9, 5);
      /* $99E9 LDA */ s_a = update_nz(peek_zpg(0x20));
      /* $99EB BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a40) : 0x99ed;
      branchTarget = true;
      break;
    }
    case 0x99ed: {
      CYCLES(0x99ed, 5);
      /* $99ED LDA */ s_a = update_nz(peek_zpg(0x2b));
      /* $99EF BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x99f9) : 0x99f1;
      branchTarget = true;
      break;
    }
    case 0x99f1: {
      CYCLES(0x99f1, 5);
      /* $99F1 LDA */ s_a = update_nz(peek_zpg(0x2a));
      /* $99F3 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x99f9) : 0x99f5;
      branchTarget = true;
      break;
    }
    case 0x99f5: {
      CYCLES(0x99f5, 0);
      /* $99F5 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x99f5);
                      error_handler(s_pc);
      break;
    }
    case 0x99f8: {
      CYCLES(0x99f8, 6);
      /* $99F8 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x99f9: {
      CYCLES(0x99f9, 20);
      /* $99F9 SEC */ s_status |= STATUS_C;
      /* $99FA LDA */ s_a = update_nz(peek_zpg(0x2b));
      /* $99FC SBC */ tmp = 0x01, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $99FE STA */ poke_zpg(0x2b, s_a);
      /* $9A00 LDA */ s_a = update_nz(peek_zpg(0x2a));
      /* $9A02 SBC */ tmp = 0x00, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $9A04 STA */ poke_zpg(0x2a, s_a);
      /* $9A06 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a0f) : 0x9a08;
      branchTarget = true;
      break;
    }
    case 0x9a08: {
      CYCLES(0x9a08, 0);
      /* $9A08 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9a08);
                      error_handler(s_pc);
      break;
    }
    case 0x9a0f: {
      CYCLES(0x9a0f, 6);
      /* $9A0F RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9a10: {
      CYCLES(0x9a10, 6);
      /* $9A10 JSR */ push16(0x9a12), s_pc = 0x4314;
      branchTarget = true;
      break;
    }
    case 0x9a13: {
      CYCLES(0x9a13, 6);
      /* $9A13 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9a14: {
      CYCLES(0x9a14, 6);
      /* $9A14 JSR */ push16(0x9a16), s_pc = 0x9a40;
      branchTarget = true;
      break;
    }
    case 0x9a17: {
      CYCLES(0x9a17, 7);
      // WARNING: operand self modification.
      /* $9A17 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9a17);
                      push16(0x9a19);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9a19: {
      CYCLES(0x9a19, 0);
      /* $9A19 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9a19);
                      error_handler(s_pc);
      break;
    }
    case 0x9a27: {
      CYCLES(0x9a27, 2);
      /* $9A27 LDX */ s_x = update_nz(0x06);
      s_pc = 0x9a29;
      break;
    }
    case 0x9a29: {
      CYCLES(0x9a29, 18);
      s_io_owed = 14; /* $9A29 LDA */ s_a = update_nz(peek(0x9a1f + s_x));
      // WARNING: performs self modification.
      s_io_owed = 9; /* $9A2C STA */ poke(0x9a18 + s_x, s_a);
      // WARNING: performs self modification.
      s_io_owed = 4; /* $9A2F STA */ poke(0x99be + s_x, s_a);
      /* $9A32 DEX */ s_x = update_nz(s_x - 1);
      /* $9A33 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a29) : 0x9a35;
      branchTarget = true;
      break;
    }
    case 0x9a35: {
      CYCLES(0x9a35, 4);
      /* $9A35 LDX */ s_x = update_nz(0x00);
      /* $9A37 LDY */ s_y = update_nz(0x30);
      s_pc = 0x9a39;
      break;
    }
    case 0x9a39: {
      CYCLES(0x9a39, 4);
      /* $9A39 DEX */ s_x = update_nz(s_x - 1);
      /* $9A3A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a39) : 0x9a3c;
      branchTarget = true;
      break;
    }
    case 0x9a3c: {
      CYCLES(0x9a3c, 4);
      /* $9A3C DEY */ s_y = update_nz(s_y - 1);
      /* $9A3D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a39) : 0x9a3f;
      branchTarget = true;
      break;
    }
    case 0x9a3f: {
      CYCLES(0x9a3f, 6);
      /* $9A3F RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9a40: {
      CYCLES(0x9a40, 5);
      /* $9A40 LDA */ s_a = update_nz(peek_zpg(0x2b));
      /* $9A42 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a4b) : 0x9a44;
      branchTarget = true;
      break;
    }
    case 0x9a44: {
      CYCLES(0x9a44, 0);
      /* $9A44 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9a44);
                      error_handler(s_pc);
      break;
    }
    case 0x9a4b: {
      CYCLES(0x9a4b, 16);
      /* $9A4B LDA */ s_a = update_nz(0x05);
      /* $9A4D STA */ poke_zpg(0x2a, s_a);
      /* $9A4F LDA */ s_a = update_nz(0xff);
      /* $9A51 STA */ poke_zpg(0x2b, s_a);
      /* $9A53 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9a54: {
      CYCLES(0x9a54, 28);
      /* $9A54 LDA */ s_a = update_nz(peek_zpg(0x67));
      /* $9A56 AND */ s_a = update_nz(s_a & 0x0f);
      /* $9A58 STA */ poke_zpg(0x6a, s_a);
      /* $9A5A LDA */ s_a = update_nz(peek_zpg(0x67));
      /* $9A5C LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9A5D LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9A5E LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9A5F LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9A60 STA */ poke_zpg(0x6b, s_a);
      /* $9A62 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9a63: {
      CYCLES(0x9a63, 15);
      s_io_owed = 10; /* $9A63 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9A65 ASL */ s_a = update_nzc(s_a << 1);
      /* $9A66 ASL */ s_a = update_nzc(s_a << 1);
      /* $9A67 ASL */ s_a = update_nzc(s_a << 1);
      /* $9A68 TAX */ s_x = update_nz(s_a);
      /* $9A69 INY */ s_y = update_nz(s_y + 1);
      s_pc = 0x9a6a;
      break;
    }
    case 0x9a6a: {
      CYCLES(0x9a6a, 18);
      s_io_owed = 13; /* $9A6A LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 8; /* $9A6C STA */ poke(0x96fc + s_x, s_a);
      /* $9A6F INX */ s_x = update_nz(s_x + 1);
      /* $9A70 INY */ s_y = update_nz(s_y + 1);
      /* $9A71 CPY */ update_nz_inv_c(s_y - 0x0a);
      /* $9A73 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a6a) : 0x9a75;
      branchTarget = true;
      break;
    }
    case 0x9a75: {
      CYCLES(0x9a75, 6);
      /* $9A75 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9a76: {
      CYCLES(0x9a76, 21);
      s_io_owed = 16; /* $9A76 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      // WARNING: performs self modification.
      s_io_owed = 11; /* $9A78 STA */ poke(0x99be + s_y, s_a);
      s_io_owed = 6; /* $9A7B STA */ poke(0x9794 + s_y, s_a);
      /* $9A7E INY */ s_y = update_nz(s_y + 1);
      /* $9A7F CPY */ update_nz_inv_c(s_y - 0x07);
      /* $9A81 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9a76) : 0x9a83;
      branchTarget = true;
      break;
    }
    case 0x9a83: {
      CYCLES(0x9a83, 56);
      s_io_owed = 51; /* $9A83 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9A85 STA */ poke_zpg(0x66, s_a);
      s_io_owed = 44; /* $9A87 STA */ poke(0x979b, s_a);
      /* $9A8A INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 37; /* $9A8B LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9A8D STA */ poke_zpg(0x67, s_a);
      s_io_owed = 30; /* $9A8F STA */ poke(0x979c, s_a);
      /* $9A92 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 24; /* $9A93 LDA */ s_a = update_nz(peek(0x99bf));
      /* $9A96 ADC */ tmp = 0x04, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: performs self modification.
      /* $9A98 STA */ poke_zpg(0x00, s_a);
      /* $9A9A CLC */ s_status &= ~STATUS_C;
      s_io_owed = 13; /* $9A9B LDA */ s_a = update_nz(peek(0x99c1));
      /* $9A9E ADC */ tmp = 0x04, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: performs self modification.
      /* $9AA0 STA */ poke_zpg(0x02, s_a);
      /* $9AA2 LDY */ s_y = update_nz(0x09);
      /* $9AA4 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9aa5: {
      CYCLES(0x9aa5, 34);
      /* $9AA5 LDA */ s_a = update_nz(0x04);
      /* $9AA7 STA */ poke_zpg(0x44, s_a);
      /* $9AA9 LDA */ s_a = update_nz(0x5e);
      /* $9AAB STA */ poke_zpg(0x46, s_a);
      /* $9AAD LDA */ s_a = update_nz(0x00);
      // WARNING: performs self modification.
      /* $9AAF STA */ poke_zpg(0x45, s_a);
      /* $9AB1 STA */ poke_zpg(0x47, s_a);
      /* $9AB3 LDA */ s_a = update_nz(0x0f);
      /* $9AB5 STA */ poke_zpg(0x49, s_a);
      /* $9AB7 LDA */ s_a = update_nz(0xba);
      /* $9AB9 STA */ poke_zpg(0x4a, s_a);
      /* $9ABB JSR */ push16(0x9abd), s_pc = 0x9525;
      branchTarget = true;
      break;
    }
    case 0x9abe: {
      CYCLES(0x9abe, 11);
      /* $9ABE LDA */ s_a = update_nz(0x00);
      /* $9AC0 STA */ poke_zpg(0x14, s_a);
      /* $9AC2 JSR */ push16(0x9ac4), s_pc = 0x9a40;
      branchTarget = true;
      break;
    }
    case 0x9ac5: {
      CYCLES(0x9ac5, 14);
      /* $9AC5 LDA */ s_a = update_nz(0xff);
      s_io_owed = 8; /* $9AC7 STA */ poke(0x9753, s_a);
      /* $9ACA LDY */ s_y = update_nz(0x01);
      /* $9ACC RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9acd: {
      CYCLES(0x9acd, 34);
      /* $9ACD LDA */ s_a = update_nz(0x63);
      /* $9ACF STA */ poke_zpg(0x44, s_a);
      /* $9AD1 LDA */ s_a = update_nz(0x88);
      /* $9AD3 STA */ poke_zpg(0x46, s_a);
      /* $9AD5 LDA */ s_a = update_nz(0x01);
      // WARNING: performs self modification.
      /* $9AD7 STA */ poke_zpg(0x45, s_a);
      /* $9AD9 STA */ poke_zpg(0x47, s_a);
      /* $9ADB LDA */ s_a = update_nz(0x0d);
      /* $9ADD STA */ poke_zpg(0x49, s_a);
      /* $9ADF LDA */ s_a = update_nz(0xbc);
      /* $9AE1 STA */ poke_zpg(0x4a, s_a);
      /* $9AE3 JSR */ push16(0x9ae5), s_pc = 0x9525;
      branchTarget = true;
      break;
    }
    case 0x9ae6: {
      CYCLES(0x9ae6, 22);
      /* $9AE6 LDA */ s_a = update_nz(0xff);
      s_io_owed = 16; /* $9AE8 STA */ poke(0x973b, s_a);
      s_io_owed = 12; /* $9AEB STA */ poke(0x9743, s_a);
      s_io_owed = 8; /* $9AEE STA */ poke(0x974b, s_a);
      /* $9AF1 LDY */ s_y = update_nz(0x01);
      /* $9AF3 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9bb3: {
      CYCLES(0x9bb3, 12);
      s_io_owed = 7; /* $9BB3 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9BB5 STA */ poke_zpg(0x3e, s_a);
      s_io_owed = 0; /* $9BB7 BIT */ tmp = peek(0xc0e9), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      s_pc = 0x9bba;
      break;
    }
    case 0x9bba: {
      CYCLES(0x9bba, 13);
      /* $9BBA LDY */ s_y = update_nz(0x02);
      s_io_owed = 6; /* $9BBC LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9BBE JSR */ push16(0x9bc0), s_pc = 0xbc03;
      branchTarget = true;
      break;
    }
    case 0x9bc1: {
      CYCLES(0x9bc1, 2);
      /* $9BC1 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9bba) : 0x9bc3;
      branchTarget = true;
      break;
    }
    case 0x9bc3: {
      CYCLES(0x9bc3, 12);
      s_io_owed = 8; /* $9BC3 BIT */ tmp = peek(0xc0e8), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $9BC6 LDY */ s_y = update_nz(0x03);
      /* $9BC8 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9bca: {
      CYCLES(0x9bca, 16);
      s_io_owed = 11; /* $9BCA LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 6; /* $9BCC STA */ poke(0x0b00 + s_y, s_a);
      /* $9BCF INY */ s_y = update_nz(s_y + 1);
      /* $9BD0 CPY */ update_nz_inv_c(s_y - 0x04);
      /* $9BD2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9bca) : 0x9bd4;
      branchTarget = true;
      break;
    }
    case 0x9bd4: {
      CYCLES(0x9bd4, 24);
      s_io_owed = 19; /* $9BD4 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 15; /* $9BD6 STA */ poke(0x9bc9, s_a);
      /* $9BD9 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 8; /* $9BDA LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9BDC STA */ poke_zpg(0x51, s_a);
      /* $9BDE LDA */ s_a = update_nz(0x00);
      /* $9BE0 STA */ poke_zpg(0x50, s_a);
      s_pc = 0x9be2;
      break;
    }
    case 0x9be2: {
      CYCLES(0x9be2, 6);
      /* $9BE2 JSR */ push16(0x9be4), s_pc = 0x0b04;
      branchTarget = true;
      break;
    }
    case 0x9be5: {
      CYCLES(0x9be5, 2);
      /* $9BE5 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x9be2) : 0x9be7;
      branchTarget = true;
      break;
    }
    case 0x9be7: {
      CYCLES(0x9be7, 19);
      /* $9BE7 INC */ tmp16 = 0x51, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_io_owed = 8; /* $9BE9 INC */ tmp16 = 0x0b02, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 4; /* $9BEC LDA */ s_a = update_nz(peek(0x0b02));
      /* $9BEF CMP */ update_nz_inv_c(s_a - 0x10);
      /* $9BF1 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9bfb) : 0x9bf3;
      branchTarget = true;
      break;
    }
    case 0x9bf3: {
      CYCLES(0x9bf3, 12);
      s_io_owed = 6; /* $9BF3 INC */ tmp16 = 0x0b01, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $9BF6 LDA */ s_a = update_nz(0x00);
      s_io_owed = 0; /* $9BF8 STA */ poke(0x0b02, s_a);
      s_pc = 0x9bfb;
      break;
    }
    case 0x9bfb: {
      CYCLES(0x9bfb, 8);
      s_io_owed = 2; /* $9BFB DEC */ tmp16 = 0x9bc9, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $9BFE BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9be2) : 0x9c00;
      branchTarget = true;
      break;
    }
    case 0x9c00: {
      CYCLES(0x9c00, 8);
      /* $9C00 LDY */ s_y = update_nz(0x06);
      /* $9C02 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9c03: {
      CYCLES(0x9c03, 35);
      s_io_owed = 30; /* $9C03 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 26; /* $9C05 STA */ poke(0x9c29, s_a);
      /* $9C08 AND */ s_a = update_nz(s_a & 0x07);
      s_io_owed = 20; /* $9C0A STA */ poke(0x9c2c, s_a);
      s_io_owed = 15; /* $9C0D LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9C0F LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9C10 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9C11 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      s_io_owed = 5; /* $9C12 STA */ poke(0x9c23, s_a);
      /* $9C15 CMP */ update_nz_inv_c(s_a - peek_zpg(0x3c));
      /* $9C17 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9c26) : 0x9c19;
      branchTarget = true;
      break;
    }
    case 0x9c19: {
      CYCLES(0x9c19, 0);
      /* $9C19 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9c19);
                      error_handler(s_pc);
      break;
    }
    case 0x9c26: {
      CYCLES(0x9c26, 7);
      /* $9C26 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9c26);
                      push16(0x9c28);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9c28: {
      CYCLES(0x9c28, 0);
      /* $9C28 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9c28);
                      error_handler(s_pc);
      break;
    }
    case 0x9c2e: {
      CYCLES(0x9c2e, 8);
      /* $9C2E LDY */ s_y = update_nz(0x02);
      /* $9C30 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9c31: {
      CYCLES(0x9c31, 33);
      s_io_owed = 28; /* $9C31 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9C33 STA */ poke_zpg(0x3c, s_a);
      /* $9C35 TAX */ s_x = update_nz(s_a);
      /* $9C36 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 16; /* $9C37 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 12; /* $9C39 STA */ poke(0x9c60, s_a);
      /* $9C3C LDA */ s_a = update_nz(0x03);
      // WARNING: performs self modification.
      s_io_owed = 6; /* $9C3E STA */ poke(0x9c5e, s_a);
      /* $9C41 LDA */ s_a = update_nz(0x0c);
      s_io_owed = 0; /* $9C43 STA */ poke(0x9c5f, s_a);
      s_pc = 0x9c46;
      break;
    }
    case 0x9c46: {
      CYCLES(0x9c46, 20);
      /* $9C46 CLC */ s_status &= ~STATUS_C;
      s_io_owed = 14; /* $9C47 LDA */ s_a = update_nz(peek(0x9c5f));
      /* $9C4A ADC */ tmp = 0x0a, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9C4C TAY */ s_y = update_nz(s_a);
      /* $9C4D AND */ s_a = update_nz(s_a & 0x0f);
      s_io_owed = 4; /* $9C4F STA */ poke(0x9c5f, s_a);
      /* $9C52 CPY */ update_nz_inv_c(s_y - 0x10);
      /* $9C54 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x9c59) : 0x9c56;
      branchTarget = true;
      break;
    }
    case 0x9c56: {
      CYCLES(0x9c56, 6);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $9C56 INC */ tmp16 = 0x9c5e, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_pc = 0x9c59;
      break;
    }
    case 0x9c59: {
      CYCLES(0x9c59, 4);
      /* $9C59 DEX */ s_x = update_nz(s_x - 1);
      /* $9C5A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9c46) : 0x9c5c;
      branchTarget = true;
      break;
    }
    case 0x9c5c: {
      CYCLES(0x9c5c, 7);
      /* $9C5C BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9c5c);
                      push16(0x9c5e);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9c5e: {
      CYCLES(0x9c5e, 0);
      // WARNING: opcode self modification.
      /* $9C5E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9c5e);
                      error_handler(s_pc);
      break;
    }
    case 0x9c64: {
      CYCLES(0x9c64, 8);
      /* $9C64 LDY */ s_y = update_nz(0x03);
      /* $9C66 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9c67: {
      CYCLES(0x9c67, 14);
      s_io_owed = 9; /* $9C67 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9C69 STA */ poke_zpg(0x11, s_a);
      /* $9C6B JSR */ push16(0x9c6d), s_pc = 0x9e40;
      branchTarget = true;
      break;
    }
    case 0x9c6e: {
      CYCLES(0x9c6e, 21);
      /* $9C6E LDA */ s_a = update_nz(peek_zpg(0x22));
      // WARNING: performs self modification.
      s_io_owed = 14; /* $9C70 STA */ poke(0x9c7a, s_a);
      /* $9C73 LDA */ s_a = update_nz(peek_zpg(0x23));
      s_io_owed = 7; /* $9C75 STA */ poke(0x9c7b, s_a);
      /* $9C78 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9c78);
                      push16(0x9c7a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9c7a: {
      CYCLES(0x9c7a, 0);
      // WARNING: opcode self modification.
      /* $9C7A ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9c7a);
                      error_handler(s_pc);
      break;
    }
    case 0x9c81: {
      CYCLES(0x9c81, 3);
      /* $9C81 JMP */ s_pc = 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9c84: {
      CYCLES(0x9c84, 14);
      s_io_owed = 9; /* $9C84 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9C86 STA */ poke_zpg(0x0b, s_a);
      /* $9C88 JSR */ push16(0x9c8a), s_pc = 0x9e4c;
      branchTarget = true;
      break;
    }
    case 0x9c8b: {
      CYCLES(0x9c8b, 2);
      /* $9C8B LDY */ s_y = update_nz(0x3f);
      s_pc = 0x9c8d;
      break;
    }
    case 0x9c8d: {
      CYCLES(0x9c8d, 14);
      s_io_owed = 9; /* $9C8D LDA */ s_a = update_nz(peek(peek16_zpg(0x22) + s_y));
      s_io_owed = 4; /* $9C8F STA */ poke(0xf3c0 + s_y, s_a);
      /* $9C92 DEY */ s_y = update_nz(s_y - 1);
      /* $9C93 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9c8d) : 0x9c95;
      branchTarget = true;
      break;
    }
    case 0x9c95: {
      CYCLES(0x9c95, 3);
      /* $9C95 JMP */ s_pc = 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9c98: {
      CYCLES(0x9c98, 14);
      s_io_owed = 9; /* $9C98 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9C9A STA */ poke_zpg(0x0d, s_a);
      /* $9C9C JSR */ push16(0x9c9e), s_pc = 0x9e7e;
      branchTarget = true;
      break;
    }
    case 0x9c9f: {
      CYCLES(0x9c9f, 2);
      /* $9C9F LDY */ s_y = update_nz(0x3f);
      s_pc = 0x9ca1;
      break;
    }
    case 0x9ca1: {
      CYCLES(0x9ca1, 14);
      s_io_owed = 9; /* $9CA1 LDA */ s_a = update_nz(peek(peek16_zpg(0x22) + s_y));
      s_io_owed = 4; /* $9CA3 STA */ poke(0xf400 + s_y, s_a);
      /* $9CA6 DEY */ s_y = update_nz(s_y - 1);
      /* $9CA7 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9ca1) : 0x9ca9;
      branchTarget = true;
      break;
    }
    case 0x9ca9: {
      CYCLES(0x9ca9, 3);
      /* $9CA9 JMP */ s_pc = 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9cac: {
      CYCLES(0x9cac, 14);
      s_io_owed = 9; /* $9CAC LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9CAE STA */ poke_zpg(0x10, s_a);
      /* $9CB0 JSR */ push16(0x9cb2), s_pc = 0x9e9b;
      branchTarget = true;
      break;
    }
    case 0x9cb3: {
      CYCLES(0x9cb3, 2);
      /* $9CB3 LDY */ s_y = update_nz(0x0f);
      s_pc = 0x9cb5;
      break;
    }
    case 0x9cb5: {
      CYCLES(0x9cb5, 14);
      s_io_owed = 9; /* $9CB5 LDA */ s_a = update_nz(peek(peek16_zpg(0x22) + s_y));
      s_io_owed = 4; /* $9CB7 STA */ poke(0xf440 + s_y, s_a);
      /* $9CBA DEY */ s_y = update_nz(s_y - 1);
      /* $9CBB BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9cb5) : 0x9cbd;
      branchTarget = true;
      break;
    }
    case 0x9cbd: {
      CYCLES(0x9cbd, 3);
      /* $9CBD JMP */ s_pc = 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9cc0: {
      CYCLES(0x9cc0, 14);
      s_io_owed = 9; /* $9CC0 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9CC2 STA */ poke_zpg(0x0f, s_a);
      /* $9CC4 JSR */ push16(0x9cc6), s_pc = 0x9eb0;
      branchTarget = true;
      break;
    }
    case 0x9cc7: {
      CYCLES(0x9cc7, 2);
      /* $9CC7 LDY */ s_y = update_nz(0x0f);
      s_pc = 0x9cc9;
      break;
    }
    case 0x9cc9: {
      CYCLES(0x9cc9, 14);
      s_io_owed = 9; /* $9CC9 LDA */ s_a = update_nz(peek(peek16_zpg(0x22) + s_y));
      s_io_owed = 4; /* $9CCB STA */ poke(0xf450 + s_y, s_a);
      /* $9CCE DEY */ s_y = update_nz(s_y - 1);
      /* $9CCF BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9cc9) : 0x9cd1;
      branchTarget = true;
      break;
    }
    case 0x9cd1: {
      CYCLES(0x9cd1, 3);
      /* $9CD1 JMP */ s_pc = 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9cd4: {
      CYCLES(0x9cd4, 11);
      s_io_owed = 6; /* $9CD4 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9CD6 INY */ s_y = update_nz(s_y + 1);
      /* $9CD7 TAX */ s_x = update_nz(s_a);
      /* $9CD8 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9c67) : 0x9cda;
      branchTarget = true;
      break;
    }
    case 0x9cda: {
      CYCLES(0x9cda, 4);
      /* $9CDA DEX */ s_x = update_nz(s_x - 1);
      /* $9CDB BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9c84) : 0x9cdd;
      branchTarget = true;
      break;
    }
    case 0x9cdd: {
      CYCLES(0x9cdd, 4);
      /* $9CDD DEX */ s_x = update_nz(s_x - 1);
      /* $9CDE BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9cf1) : 0x9ce0;
      branchTarget = true;
      break;
    }
    case 0x9ce0: {
      CYCLES(0x9ce0, 4);
      /* $9CE0 DEX */ s_x = update_nz(s_x - 1);
      /* $9CE1 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9c98) : 0x9ce3;
      branchTarget = true;
      break;
    }
    case 0x9ce3: {
      CYCLES(0x9ce3, 4);
      /* $9CE3 DEX */ s_x = update_nz(s_x - 1);
      /* $9CE4 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9cac) : 0x9ce6;
      branchTarget = true;
      break;
    }
    case 0x9ce6: {
      CYCLES(0x9ce6, 4);
      /* $9CE6 DEX */ s_x = update_nz(s_x - 1);
      /* $9CE7 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9cc0) : 0x9ce9;
      branchTarget = true;
      break;
    }
    case 0x9ce9: {
      CYCLES(0x9ce9, 4);
      /* $9CE9 DEX */ s_x = update_nz(s_x - 1);
      /* $9CEA BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9d05) : 0x9cec;
      branchTarget = true;
      break;
    }
    case 0x9cec: {
      CYCLES(0x9cec, 4);
      /* $9CEC DEX */ s_x = update_nz(s_x - 1);
      /* $9CED BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9d3f) : 0x9cef;
      branchTarget = true;
      break;
    }
    case 0x9cef: {
      CYCLES(0x9cef, 2);
      /* $9CEF BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9d22) : 0x9cf1;
      branchTarget = true;
      break;
    }
    case 0x9cf1: {
      CYCLES(0x9cf1, 14);
      s_io_owed = 9; /* $9CF1 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9CF3 STA */ poke_zpg(0x0e, s_a);
      /* $9CF5 JSR */ push16(0x9cf7), s_pc = 0x9e69;
      branchTarget = true;
      break;
    }
    case 0x9cf8: {
      CYCLES(0x9cf8, 2);
      /* $9CF8 LDY */ s_y = update_nz(0x03);
      s_pc = 0x9cfa;
      break;
    }
    case 0x9cfa: {
      CYCLES(0x9cfa, 14);
      s_io_owed = 9; /* $9CFA LDA */ s_a = update_nz(peek(peek16_zpg(0x22) + s_y));
      s_io_owed = 4; /* $9CFC STA */ poke(0xf47c + s_y, s_a);
      /* $9CFF DEY */ s_y = update_nz(s_y - 1);
      /* $9D00 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9cfa) : 0x9d02;
      branchTarget = true;
      break;
    }
    case 0x9d02: {
      CYCLES(0x9d02, 3);
      /* $9D02 JMP */ s_pc = 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9d05: {
      CYCLES(0x9d05, 14);
      s_io_owed = 9; /* $9D05 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9D07 STA */ poke_zpg(0x05, s_a);
      /* $9D09 JSR */ push16(0x9d0b), s_pc = 0x9ed3;
      branchTarget = true;
      break;
    }
    case 0x9d0c: {
      CYCLES(0x9d0c, 21);
      /* $9D0C LDA */ s_a = update_nz(peek_zpg(0x22));
      // WARNING: performs self modification.
      s_io_owed = 14; /* $9D0E STA */ poke(0x9d18, s_a);
      /* $9D11 LDA */ s_a = update_nz(peek_zpg(0x23));
      s_io_owed = 7; /* $9D13 STA */ poke(0x9d19, s_a);
      /* $9D16 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9d16);
                      push16(0x9d18);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9d18: {
      CYCLES(0x9d18, 0);
      // WARNING: opcode self modification.
      /* $9D18 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9d18);
                      error_handler(s_pc);
      break;
    }
    case 0x9d1f: {
      CYCLES(0x9d1f, 3);
      /* $9D1F JMP */ s_pc = 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9d22: {
      CYCLES(0x9d22, 14);
      s_io_owed = 9; /* $9D22 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9D24 STA */ poke_zpg(0x07, s_a);
      /* $9D26 JSR */ push16(0x9d28), s_pc = 0x9ee2;
      branchTarget = true;
      break;
    }
    case 0x9d29: {
      CYCLES(0x9d29, 21);
      /* $9D29 LDA */ s_a = update_nz(peek_zpg(0x22));
      // WARNING: performs self modification.
      s_io_owed = 14; /* $9D2B STA */ poke(0x9d35, s_a);
      /* $9D2E LDA */ s_a = update_nz(peek_zpg(0x23));
      s_io_owed = 7; /* $9D30 STA */ poke(0x9d36, s_a);
      /* $9D33 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9d33);
                      push16(0x9d35);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9d35: {
      CYCLES(0x9d35, 0);
      // WARNING: opcode self modification.
      /* $9D35 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9d35);
                      error_handler(s_pc);
      break;
    }
    case 0x9d3c: {
      CYCLES(0x9d3c, 3);
      /* $9D3C JMP */ s_pc = 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9d3f: {
      CYCLES(0x9d3f, 14);
      s_io_owed = 9; /* $9D3F LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9D41 STA */ poke_zpg(0x06, s_a);
      /* $9D43 JSR */ push16(0x9d45), s_pc = 0x9efd;
      branchTarget = true;
      break;
    }
    case 0x9d46: {
      CYCLES(0x9d46, 2);
      /* $9D46 LDY */ s_y = update_nz(0x13);
      s_pc = 0x9d48;
      break;
    }
    case 0x9d48: {
      CYCLES(0x9d48, 14);
      s_io_owed = 9; /* $9D48 LDA */ s_a = update_nz(peek(peek16_zpg(0x22) + s_y));
      s_io_owed = 4; /* $9D4A STA */ poke(0xf460 + s_y, s_a);
      /* $9D4D DEY */ s_y = update_nz(s_y - 1);
      /* $9D4E BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9d48) : 0x9d50;
      branchTarget = true;
      break;
    }
    case 0x9d50: {
      CYCLES(0x9d50, 2);
      /* $9D50 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9d60) : 0x9d52;
      branchTarget = true;
      break;
    }
    case 0x9d52: {
      CYCLES(0x9d52, 2);
      /* $9D52 LDY */ s_y = update_nz(0x00);
      s_pc = 0x9d54;
      break;
    }
    case 0x9d54: {
      CYCLES(0x9d54, 17);
      s_io_owed = 13; /* $9D54 LDA */ s_a = update_nz(peek(0xef00 + s_y));
      s_io_owed = 9; /* $9D57 EOR */ s_a = update_nz(s_a ^ peek(0xba00 + s_y));
      s_io_owed = 4; /* $9D5A STA */ poke(0xef00 + s_y, s_a);
      /* $9D5D DEY */ s_y = update_nz(s_y - 1);
      /* $9D5E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9d54) : 0x9d60;
      branchTarget = true;
      break;
    }
    case 0x9d60: {
      CYCLES(0x9d60, 8);
      /* $9D60 LDY */ s_y = update_nz(0x03);
      /* $9D62 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9d63: {
      CYCLES(0x9d63, 0);
      /* $9D63 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9d63);
                      error_handler(s_pc);
      break;
    }
    case 0x9d80: {
      CYCLES(0x9d80, 5);
      /* $9D80 LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $9D82 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9d91) : 0x9d84;
      branchTarget = true;
      break;
    }
    case 0x9d84: {
      CYCLES(0x9d84, 6);
      /* $9D84 JSR */ push16(0x9d86), s_pc = 0x9e4c;
      branchTarget = true;
      break;
    }
    case 0x9d87: {
      CYCLES(0x9d87, 2);
      /* $9D87 LDY */ s_y = update_nz(0x3f);
      s_pc = 0x9d89;
      break;
    }
    case 0x9d89: {
      CYCLES(0x9d89, 14);
      s_io_owed = 10; /* $9D89 LDA */ s_a = update_nz(peek(0xf3c0 + s_y));
      s_io_owed = 4; /* $9D8C STA */ poke(peek16_zpg(0x22) + s_y, s_a);
      /* $9D8E DEY */ s_y = update_nz(s_y - 1);
      /* $9D8F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9d89) : 0x9d91;
      branchTarget = true;
      break;
    }
    case 0x9d91: {
      CYCLES(0x9d91, 3);
      /* $9D91 JMP */ s_pc = 0x9e3d;
      branchTarget = true;
      break;
    }
    case 0x9d94: {
      CYCLES(0x9d94, 5);
      /* $9D94 LDA */ s_a = update_nz(peek_zpg(0x0d));
      /* $9D96 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9da5) : 0x9d98;
      branchTarget = true;
      break;
    }
    case 0x9d98: {
      CYCLES(0x9d98, 6);
      /* $9D98 JSR */ push16(0x9d9a), s_pc = 0x9e7e;
      branchTarget = true;
      break;
    }
    case 0x9d9b: {
      CYCLES(0x9d9b, 2);
      /* $9D9B LDY */ s_y = update_nz(0x3f);
      s_pc = 0x9d9d;
      break;
    }
    case 0x9d9d: {
      CYCLES(0x9d9d, 14);
      s_io_owed = 10; /* $9D9D LDA */ s_a = update_nz(peek(0xf400 + s_y));
      s_io_owed = 4; /* $9DA0 STA */ poke(peek16_zpg(0x22) + s_y, s_a);
      /* $9DA2 DEY */ s_y = update_nz(s_y - 1);
      /* $9DA3 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9d9d) : 0x9da5;
      branchTarget = true;
      break;
    }
    case 0x9da5: {
      CYCLES(0x9da5, 3);
      /* $9DA5 JMP */ s_pc = 0x9e3d;
      branchTarget = true;
      break;
    }
    case 0x9da8: {
      CYCLES(0x9da8, 6);
      /* $9DA8 JSR */ push16(0x9daa), s_pc = 0x9e9b;
      branchTarget = true;
      break;
    }
    case 0x9dab: {
      CYCLES(0x9dab, 2);
      /* $9DAB LDY */ s_y = update_nz(0x0f);
      s_pc = 0x9dad;
      break;
    }
    case 0x9dad: {
      CYCLES(0x9dad, 14);
      s_io_owed = 10; /* $9DAD LDA */ s_a = update_nz(peek(0xf440 + s_y));
      s_io_owed = 4; /* $9DB0 STA */ poke(peek16_zpg(0x22) + s_y, s_a);
      /* $9DB2 DEY */ s_y = update_nz(s_y - 1);
      /* $9DB3 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9dad) : 0x9db5;
      branchTarget = true;
      break;
    }
    case 0x9db5: {
      CYCLES(0x9db5, 3);
      /* $9DB5 JMP */ s_pc = 0x9e3d;
      branchTarget = true;
      break;
    }
    case 0x9db8: {
      CYCLES(0x9db8, 0);
      /* $9DB8 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9db8);
                      error_handler(s_pc);
      break;
    }
    case 0x9dc8: {
      CYCLES(0x9dc8, 11);
      s_io_owed = 6; /* $9DC8 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9DCA INY */ s_y = update_nz(s_y + 1);
      /* $9DCB TAX */ s_x = update_nz(s_a);
      /* $9DCC BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9d63) : 0x9dce;
      branchTarget = true;
      break;
    }
    case 0x9dce: {
      CYCLES(0x9dce, 4);
      /* $9DCE DEX */ s_x = update_nz(s_x - 1);
      /* $9DCF BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9d80) : 0x9dd1;
      branchTarget = true;
      break;
    }
    case 0x9dd1: {
      CYCLES(0x9dd1, 4);
      /* $9DD1 DEX */ s_x = update_nz(s_x - 1);
      /* $9DD2 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9de5) : 0x9dd4;
      branchTarget = true;
      break;
    }
    case 0x9dd4: {
      CYCLES(0x9dd4, 4);
      /* $9DD4 DEX */ s_x = update_nz(s_x - 1);
      /* $9DD5 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9d94) : 0x9dd7;
      branchTarget = true;
      break;
    }
    case 0x9dd7: {
      CYCLES(0x9dd7, 4);
      /* $9DD7 DEX */ s_x = update_nz(s_x - 1);
      /* $9DD8 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9da8) : 0x9dda;
      branchTarget = true;
      break;
    }
    case 0x9dda: {
      CYCLES(0x9dda, 4);
      /* $9DDA DEX */ s_x = update_nz(s_x - 1);
      /* $9DDB BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9db8) : 0x9ddd;
      branchTarget = true;
      break;
    }
    case 0x9ddd: {
      CYCLES(0x9ddd, 4);
      /* $9DDD DEX */ s_x = update_nz(s_x - 1);
      /* $9DDE BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9df5) : 0x9de0;
      branchTarget = true;
      break;
    }
    case 0x9de0: {
      CYCLES(0x9de0, 4);
      /* $9DE0 DEX */ s_x = update_nz(s_x - 1);
      /* $9DE1 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9e2c) : 0x9de3;
      branchTarget = true;
      break;
    }
    case 0x9de3: {
      CYCLES(0x9de3, 2);
      /* $9DE3 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9e12) : 0x9de5;
      branchTarget = true;
      break;
    }
    case 0x9de5: {
      CYCLES(0x9de5, 6);
      /* $9DE5 JSR */ push16(0x9de7), s_pc = 0x9e69;
      branchTarget = true;
      break;
    }
    case 0x9de8: {
      CYCLES(0x9de8, 2);
      /* $9DE8 LDY */ s_y = update_nz(0x03);
      s_pc = 0x9dea;
      break;
    }
    case 0x9dea: {
      CYCLES(0x9dea, 14);
      s_io_owed = 10; /* $9DEA LDA */ s_a = update_nz(peek(0xf47c + s_y));
      s_io_owed = 4; /* $9DED STA */ poke(peek16_zpg(0x22) + s_y, s_a);
      /* $9DEF DEY */ s_y = update_nz(s_y - 1);
      /* $9DF0 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9dea) : 0x9df2;
      branchTarget = true;
      break;
    }
    case 0x9df2: {
      CYCLES(0x9df2, 3);
      /* $9DF2 JMP */ s_pc = 0x9e3d;
      branchTarget = true;
      break;
    }
    case 0x9df5: {
      CYCLES(0x9df5, 5);
      /* $9DF5 LDA */ s_a = update_nz(peek_zpg(0x05));
      /* $9DF7 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9e3d) : 0x9df9;
      branchTarget = true;
      break;
    }
    case 0x9df9: {
      CYCLES(0x9df9, 6);
      /* $9DF9 JSR */ push16(0x9dfb), s_pc = 0x9ed3;
      branchTarget = true;
      break;
    }
    case 0x9dfc: {
      CYCLES(0x9dfc, 21);
      /* $9DFC LDA */ s_a = update_nz(peek_zpg(0x22));
      s_io_owed = 14; /* $9DFE STA */ poke(0x9e0a, s_a);
      /* $9E01 LDA */ s_a = update_nz(peek_zpg(0x23));
      s_io_owed = 7; /* $9E03 STA */ poke(0x9e0b, s_a);
      /* $9E06 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9e06);
                      push16(0x9e08);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9e08: {
      CYCLES(0x9e08, 0);
      /* $9E08 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9e08);
                      error_handler(s_pc);
      break;
    }
    case 0x9e0f: {
      CYCLES(0x9e0f, 3);
      /* $9E0F JMP */ s_pc = 0x9e3d;
      branchTarget = true;
      break;
    }
    case 0x9e12: {
      CYCLES(0x9e12, 5);
      /* $9E12 LDA */ s_a = update_nz(peek_zpg(0x07));
      /* $9E14 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9e3d) : 0x9e16;
      branchTarget = true;
      break;
    }
    case 0x9e16: {
      CYCLES(0x9e16, 6);
      /* $9E16 JSR */ push16(0x9e18), s_pc = 0x9ee2;
      branchTarget = true;
      break;
    }
    case 0x9e19: {
      CYCLES(0x9e19, 21);
      /* $9E19 LDA */ s_a = update_nz(peek_zpg(0x22));
      s_io_owed = 14; /* $9E1B STA */ poke(0x9e27, s_a);
      /* $9E1E LDA */ s_a = update_nz(peek_zpg(0x23));
      s_io_owed = 7; /* $9E20 STA */ poke(0x9e28, s_a);
      /* $9E23 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0x9e23);
                      push16(0x9e25);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0x9e25: {
      CYCLES(0x9e25, 0);
      /* $9E25 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0x9e25);
                      error_handler(s_pc);
      break;
    }
    case 0x9e2c: {
      CYCLES(0x9e2c, 5);
      /* $9E2C LDA */ s_a = update_nz(peek_zpg(0x06));
      /* $9E2E BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9e3d) : 0x9e30;
      branchTarget = true;
      break;
    }
    case 0x9e30: {
      CYCLES(0x9e30, 6);
      /* $9E30 JSR */ push16(0x9e32), s_pc = 0x9efd;
      branchTarget = true;
      break;
    }
    case 0x9e33: {
      CYCLES(0x9e33, 2);
      /* $9E33 LDY */ s_y = update_nz(0x13);
      s_pc = 0x9e35;
      break;
    }
    case 0x9e35: {
      CYCLES(0x9e35, 14);
      s_io_owed = 10; /* $9E35 LDA */ s_a = update_nz(peek(0xf460 + s_y));
      s_io_owed = 4; /* $9E38 STA */ poke(peek16_zpg(0x22) + s_y, s_a);
      /* $9E3A DEY */ s_y = update_nz(s_y - 1);
      /* $9E3B BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9e35) : 0x9e3d;
      branchTarget = true;
      break;
    }
    case 0x9e3d: {
      CYCLES(0x9e3d, 8);
      /* $9E3D LDY */ s_y = update_nz(0x02);
      /* $9E3F RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9e40: {
      CYCLES(0x9e40, 21);
      /* $9E40 LDA */ s_a = update_nz(peek_zpg(0x11));
      /* $9E42 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E43 ADC */ tmp = 0x40, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9E45 STA */ poke_zpg(0x23, s_a);
      /* $9E47 LDA */ s_a = update_nz(0x00);
      /* $9E49 STA */ poke_zpg(0x22, s_a);
      /* $9E4B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9e4c: {
      CYCLES(0x9e4c, 57);
      /* $9E4C LDA */ s_a = update_nz(0x00);
      /* $9E4E STA */ poke_zpg(0x23, s_a);
      /* $9E50 LDA */ s_a = update_nz(peek_zpg(0x0b));
      /* $9E52 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E53 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E54 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E55 ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E57 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E58 ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E5A ASL */ s_a = update_nzc(s_a << 1);
      /* $9E5B ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E5D ASL */ s_a = update_nzc(s_a << 1);
      /* $9E5E ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E60 STA */ poke_zpg(0x22, s_a);
      /* $9E62 LDA */ s_a = update_nz(peek_zpg(0x23));
      /* $9E64 ADC */ tmp = 0x54, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9E66 STA */ poke_zpg(0x23, s_a);
      /* $9E68 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9e69: {
      CYCLES(0x9e69, 39);
      /* $9E69 LDA */ s_a = update_nz(0x00);
      /* $9E6B STA */ poke_zpg(0x23, s_a);
      /* $9E6D LDA */ s_a = update_nz(peek_zpg(0x0e));
      /* $9E6F ASL */ s_a = update_nzc(s_a << 1);
      /* $9E70 ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E72 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E73 ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E75 STA */ poke_zpg(0x22, s_a);
      /* $9E77 LDA */ s_a = update_nz(peek_zpg(0x23));
      /* $9E79 ADC */ tmp = 0x5e, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9E7B STA */ poke_zpg(0x23, s_a);
      /* $9E7D RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9e7e: {
      CYCLES(0x9e7e, 57);
      /* $9E7E LDA */ s_a = update_nz(0x00);
      /* $9E80 STA */ poke_zpg(0x23, s_a);
      /* $9E82 LDA */ s_a = update_nz(peek_zpg(0x0d));
      /* $9E84 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E85 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E86 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E87 ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E89 ASL */ s_a = update_nzc(s_a << 1);
      /* $9E8A ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E8C ASL */ s_a = update_nzc(s_a << 1);
      /* $9E8D ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E8F ASL */ s_a = update_nzc(s_a << 1);
      /* $9E90 ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9E92 STA */ poke_zpg(0x22, s_a);
      /* $9E94 LDA */ s_a = update_nz(peek_zpg(0x23));
      /* $9E96 ADC */ tmp = 0x62, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9E98 STA */ poke_zpg(0x23, s_a);
      /* $9E9A RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9e9b: {
      CYCLES(0x9e9b, 38);
      /* $9E9B LDA */ s_a = update_nz(0x00);
      /* $9E9D STA */ poke_zpg(0x23, s_a);
      /* $9E9F LDA */ s_a = update_nz(peek_zpg(0x10));
      /* $9EA1 ASL */ s_a = update_nzc(s_a << 1);
      /* $9EA2 ASL */ s_a = update_nzc(s_a << 1);
      /* $9EA3 ASL */ s_a = update_nzc(s_a << 1);
      /* $9EA4 ASL */ s_a = update_nzc(s_a << 1);
      /* $9EA5 ROL */ tmp16 = 0x23, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9EA7 STA */ poke_zpg(0x22, s_a);
      /* $9EA9 LDA */ s_a = update_nz(peek_zpg(0x23));
      /* $9EAB ADC */ tmp = 0x66, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9EAD STA */ poke_zpg(0x23, s_a);
      /* $9EAF RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9eb0: {
      CYCLES(0x9eb0, 13);
      /* $9EB0 LDX */ s_x = update_nz(peek_zpg(0x0f));
      /* $9EB2 LDA */ s_a = update_nz(0xec);
      /* $9EB4 STA */ poke_zpg(0x22, s_a);
      /* $9EB6 LDA */ s_a = update_nz(0x67);
      /* $9EB8 STA */ poke_zpg(0x23, s_a);
      s_pc = 0x9eba;
      break;
    }
    case 0x9eba: {
      CYCLES(0x9eba, 22);
      /* $9EBA CLC */ s_status &= ~STATUS_C;
      /* $9EBB LDA */ s_a = update_nz(peek_zpg(0x22));
      /* $9EBD ADC */ tmp = 0x14, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9EBF STA */ poke_zpg(0x22, s_a);
      /* $9EC1 LDA */ s_a = update_nz(peek_zpg(0x23));
      /* $9EC3 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9EC5 STA */ poke_zpg(0x23, s_a);
      /* $9EC7 DEX */ s_x = update_nz(s_x - 1);
      /* $9EC8 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9eba) : 0x9eca;
      branchTarget = true;
      break;
    }
    case 0x9eca: {
      CYCLES(0x9eca, 6);
      /* $9ECA RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9ed3: {
      CYCLES(0x9ed3, 27);
      /* $9ED3 LDA */ s_a = update_nz(peek_zpg(0x05));
      /* $9ED5 ASL */ s_a = update_nzc(s_a << 1);
      /* $9ED6 TAX */ s_x = update_nz(s_a);
      s_io_owed = 16; /* $9ED7 LDA */ s_a = update_nz(peek(0x9ecb + s_x));
      /* $9EDA STA */ poke_zpg(0x22, s_a);
      s_io_owed = 9; /* $9EDC LDA */ s_a = update_nz(peek(0x9ecc + s_x));
      /* $9EDF STA */ poke_zpg(0x23, s_a);
      /* $9EE1 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9ee2: {
      CYCLES(0x9ee2, 13);
      /* $9EE2 LDX */ s_x = update_nz(peek_zpg(0x07));
      /* $9EE4 LDA */ s_a = update_nz(0xc0);
      /* $9EE6 STA */ poke_zpg(0x22, s_a);
      /* $9EE8 LDA */ s_a = update_nz(0x84);
      /* $9EEA STA */ poke_zpg(0x23, s_a);
      s_pc = 0x9eec;
      break;
    }
    case 0x9eec: {
      CYCLES(0x9eec, 22);
      /* $9EEC CLC */ s_status &= ~STATUS_C;
      /* $9EED LDA */ s_a = update_nz(peek_zpg(0x22));
      /* $9EEF ADC */ tmp = 0x40, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9EF1 STA */ poke_zpg(0x22, s_a);
      /* $9EF3 LDA */ s_a = update_nz(peek_zpg(0x23));
      /* $9EF5 ADC */ tmp = 0x01, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9EF7 STA */ poke_zpg(0x23, s_a);
      /* $9EF9 DEX */ s_x = update_nz(s_x - 1);
      /* $9EFA BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9eec) : 0x9efc;
      branchTarget = true;
      break;
    }
    case 0x9efc: {
      CYCLES(0x9efc, 6);
      /* $9EFC RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9efd: {
      CYCLES(0x9efd, 13);
      /* $9EFD LDX */ s_x = update_nz(peek_zpg(0x06));
      /* $9EFF LDA */ s_a = update_nz(0xec);
      /* $9F01 STA */ poke_zpg(0x22, s_a);
      /* $9F03 LDA */ s_a = update_nz(0x7b);
      /* $9F05 STA */ poke_zpg(0x23, s_a);
      s_pc = 0x9f07;
      break;
    }
    case 0x9f07: {
      CYCLES(0x9f07, 22);
      /* $9F07 CLC */ s_status &= ~STATUS_C;
      /* $9F08 LDA */ s_a = update_nz(peek_zpg(0x22));
      /* $9F0A ADC */ tmp = 0x14, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9F0C STA */ poke_zpg(0x22, s_a);
      /* $9F0E LDA */ s_a = update_nz(peek_zpg(0x23));
      /* $9F10 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9F12 STA */ poke_zpg(0x23, s_a);
      /* $9F14 DEX */ s_x = update_nz(s_x - 1);
      /* $9F15 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9f07) : 0x9f17;
      branchTarget = true;
      break;
    }
    case 0x9f17: {
      CYCLES(0x9f17, 6);
      /* $9F17 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9f28: {
      CYCLES(0x9f28, 34);
      s_io_owed = 29; /* $9F28 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9F2A ASL */ s_a = update_nzc(s_a << 1);
      /* $9F2B TAX */ s_x = update_nz(s_a);
      s_io_owed = 21; /* $9F2C LDA */ s_a = update_nz(peek(0x9f18 + s_x));
      /* $9F2F STA */ poke_zpg(0xc2, s_a);
      s_io_owed = 14; /* $9F31 LDA */ s_a = update_nz(peek(0x9f19 + s_x));
      /* $9F34 STA */ poke_zpg(0xc3, s_a);
      /* $9F36 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 4; /* $9F37 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9F39 TAX */ s_x = update_nz(s_a);
      /* $9F3A LDY */ s_y = update_nz(0x00);
      s_pc = 0x9f3c;
      break;
    }
    case 0x9f3c: {
      CYCLES(0x9f3c, 4);
      /* $9F3C DEX */ s_x = update_nz(s_x - 1);
      /* $9F3D BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0x9f4d) : 0x9f3f;
      branchTarget = true;
      break;
    }
    case 0x9f3f: {
      CYCLES(0x9f3f, 12);
      s_io_owed = 7; /* $9F3F LDA */ s_a = update_nz(peek(peek16_zpg(0xc2) + s_y));
      /* $9F41 INC */ tmp16 = 0xc2, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $9F43 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9f47) : 0x9f45;
      branchTarget = true;
      break;
    }
    case 0x9f45: {
      CYCLES(0x9f45, 5);
      /* $9F45 INC */ tmp16 = 0xc3, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0x9f47;
      break;
    }
    case 0x9f47: {
      CYCLES(0x9f47, 4);
      /* $9F47 CMP */ update_nz_inv_c(s_a - 0x2a);
      /* $9F49 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9f3f) : 0x9f4b;
      branchTarget = true;
      break;
    }
    case 0x9f4b: {
      CYCLES(0x9f4b, 2);
      /* $9F4B BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9f3c) : 0x9f4d;
      branchTarget = true;
      break;
    }
    case 0x9f4d: {
      CYCLES(0x9f4d, 6);
      s_io_owed = 2; /* $9F4D STY */ poke(0x0fc0, s_y);
      /* $9F50 LDX */ s_x = update_nz(0x01);
      s_pc = 0x9f52;
      break;
    }
    case 0x9f52: {
      CYCLES(0x9f52, 9);
      s_io_owed = 4; /* $9F52 LDA */ s_a = update_nz(peek(peek16_zpg(0xc2) + s_y));
      /* $9F54 CMP */ update_nz_inv_c(s_a - 0x2a);
      /* $9F56 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9f62) : 0x9f58;
      branchTarget = true;
      break;
    }
    case 0x9f58: {
      CYCLES(0x9f58, 17);
      s_io_owed = 12; /* $9F58 STA */ poke(0x0fc0 + s_x, s_a);
      s_io_owed = 6; /* $9F5B INC */ tmp16 = 0x0fc0, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $9F5E INX */ s_x = update_nz(s_x + 1);
      /* $9F5F INY */ s_y = update_nz(s_y + 1);
      /* $9F60 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9f52) : 0x9f62;
      branchTarget = true;
      break;
    }
    case 0x9f62: {
      CYCLES(0x9f62, 8);
      /* $9F62 LDY */ s_y = update_nz(0x03);
      /* $9F64 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9f65: {
      CYCLES(0x9f65, 16);
      /* $9F65 LDA */ s_a = update_nz(0xc0);
      /* $9F67 STA */ poke_zpg(0x58, s_a);
      /* $9F69 LDA */ s_a = update_nz(0x0f);
      /* $9F6B STA */ poke_zpg(0x59, s_a);
      /* $9F6D JSR */ push16(0x9f6f), s_pc = 0x9fa4;
      branchTarget = true;
      break;
    }
    case 0x9f70: {
      CYCLES(0x9f70, 8);
      /* $9F70 LDY */ s_y = update_nz(0x01);
      /* $9F72 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9f73: {
      CYCLES(0x9f73, 33);
      s_io_owed = 28; /* $9F73 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9F75 STA */ poke_zpg(0x5a, s_a);
      /* $9F77 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 18; /* $9F78 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9F7A LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9F7B ROR */ tmp16 = 0x5a, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp >> 1) | ((s_status & STATUS_C) << 7))), set_c_to_bit0(tmp);
      /* $9F7D ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      /* $9F7E STA */ poke_zpg(0x5b, s_a);
      /* $9F80 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9f81: {
      CYCLES(0x9f81, 6);
      /* $9F81 JSR */ push16(0x9f83), s_pc = 0x9f73;
      branchTarget = true;
      break;
    }
    case 0x9f84: {
      CYCLES(0x9f84, 18);
      /* $9F84 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 11; /* $9F85 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9F87 STA */ poke_zpg(0x5c, s_a);
      /* $9F89 LDY */ s_y = update_nz(0x04);
      /* $9F8B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9f8c: {
      CYCLES(0x9f8c, 6);
      /* $9F8C JSR */ push16(0x9f8e), s_pc = 0x9f73;
      branchTarget = true;
      break;
    }
    case 0x9f8f: {
      CYCLES(0x9f8f, 23);
      /* $9F8F INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 16; /* $9F90 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9F92 CLC */ s_status &= ~STATUS_C;
      /* $9F93 ADC */ tmp = peek_zpg(0x5c), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9F95 STA */ poke_zpg(0x5c, s_a);
      /* $9F97 LDY */ s_y = update_nz(0x04);
      /* $9F99 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9f9a: {
      CYCLES(0x9f9a, 20);
      s_io_owed = 15; /* $9F9A LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9F9C STA */ poke_zpg(0x58, s_a);
      /* $9F9E INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 5; /* $9F9F LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $9FA1 STA */ poke_zpg(0x59, s_a);
      /* $9FA3 DEY */ s_y = update_nz(s_y - 1);
      s_pc = 0x9fa4;
      break;
    }
    case 0x9fa4: {
      CYCLES(0x9fa4, 15);
      /* $9FA4 STY */ poke_zpg(0x5e, s_y);
      /* $9FA6 DEY */ s_y = update_nz(s_y - 1);
      s_io_owed = 5; /* $9FA7 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $9FA9 CMP */ update_nz_inv_c(s_a - peek_zpg(0x5d));
      /* $9FAB BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0x9faf) : 0x9fad;
      branchTarget = true;
      break;
    }
    case 0x9fad: {
      CYCLES(0x9fad, 3);
      /* $9FAD STA */ poke_zpg(0x5d, s_a);
      s_pc = 0x9faf;
      break;
    }
    case 0x9faf: {
      CYCLES(0x9faf, 30);
      /* $9FAF LDA */ s_a = update_nz(0x00);
      /* $9FB1 STA */ poke_zpg(0x57, s_a);
      /* $9FB3 LDY */ s_y = update_nz(peek_zpg(0x5e));
      s_io_owed = 17; /* $9FB5 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $9FB7 TAX */ s_x = update_nz(s_a);
      s_io_owed = 11; /* $9FB8 LDA */ s_a = update_nz(peek(0xfc80 + s_x));
      /* $9FBB STA */ poke_zpg(0x5f, s_a);
      s_io_owed = 4; /* $9FBD LDA */ s_a = update_nz(peek(0xfc00 + s_x));
      /* $9FC0 CMP */ update_nz_inv_c(s_a - 0xff);
      /* $9FC2 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0x9fd6) : 0x9fc4;
      branchTarget = true;
      break;
    }
    case 0x9fc4: {
      CYCLES(0x9fc4, 33);
      /* $9FC4 ASL */ s_a = update_nzc(s_a << 1);
      /* $9FC5 ASL */ s_a = update_nzc(s_a << 1);
      /* $9FC6 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9FC8 ASL */ s_a = update_nzc(s_a << 1);
      /* $9FC9 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $9FCB STA */ poke_zpg(0x56, s_a);
      /* $9FCD LDA */ s_a = update_nz(peek_zpg(0x57));
      /* $9FCF ADC */ tmp = 0xfd, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9FD1 STA */ poke_zpg(0x57, s_a);
      /* $9FD3 JSR */ push16(0x9fd5), s_pc = 0x9ff9;
      branchTarget = true;
      break;
    }
    case 0x9fd6: {
      CYCLES(0x9fd6, 9);
      /* $9FD6 LDA */ s_a = update_nz(peek_zpg(0x5f));
      /* $9FD8 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $9FD9 TAX */ s_x = update_nz(s_a);
      /* $9FDA BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0x9fe6) : 0x9fdc;
      branchTarget = true;
      break;
    }
    case 0x9fdc: {
      CYCLES(0x9fdc, 10);
      /* $9FDC LDA */ s_a = update_nz(peek_zpg(0x5b));
      /* $9FDE EOR */ s_a = update_nz(s_a ^ 0x01);
      /* $9FE0 STA */ poke_zpg(0x5b, s_a);
      /* $9FE2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9fe6) : 0x9fe4;
      branchTarget = true;
      break;
    }
    case 0x9fe4: {
      CYCLES(0x9fe4, 5);
      /* $9FE4 INC */ tmp16 = 0x5a, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0x9fe6;
      break;
    }
    case 0x9fe6: {
      CYCLES(0x9fe6, 22);
      /* $9FE6 CLC */ s_status &= ~STATUS_C;
      /* $9FE7 TXA */ s_a = update_nz(s_x);
      /* $9FE8 ADC */ tmp = peek_zpg(0x5a), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $9FEA STA */ poke_zpg(0x5a, s_a);
      /* $9FEC INC */ tmp16 = 0x5e, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $9FEE DEC */ tmp16 = 0x5d, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $9FF0 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0x9faf) : 0x9ff2;
      branchTarget = true;
      break;
    }
    case 0x9ff2: {
      CYCLES(0x9ff2, 13);
      /* $9FF2 LDA */ s_a = update_nz(0xff);
      /* $9FF4 STA */ poke_zpg(0x5d, s_a);
      /* $9FF6 LDY */ s_y = update_nz(0x03);
      /* $9FF8 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0x9ff9: {
      CYCLES(0x9ff9, 2);
      /* $9FF9 LDY */ s_y = update_nz(0x07);
      s_pc = 0x9ffb;
      break;
    }
    case 0x9ffb: {
      CYCLES(0x9ffb, 14);
      s_io_owed = 9; /* $9FFB LDA */ s_a = update_nz(peek(peek16_zpg(0x56) + s_y));
      s_io_owed = 4; /* $9FFD STA */ poke(0x00d8 + s_y, s_a);
      /* $A000 DEY */ s_y = update_nz(s_y - 1);
      /* $A001 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0x9ffb) : 0xa003;
      branchTarget = true;
      break;
    }
    case 0xa003: {
      CYCLES(0xa003, 11);
      /* $A003 LDX */ s_x = update_nz(0x00);
      /* $A005 STX */ poke_zpg(0xd6, s_x);
      /* $A007 LDY */ s_y = update_nz(peek_zpg(0x5c));
      /* $A009 STY */ poke_zpg(0x48, s_y);
      s_pc = 0xa00b;
      break;
    }
    case 0xa00b: {
      CYCLES(0xa00b, 21);
      /* $A00B LDA */ s_a = update_nz(peek_zpg(0x5a));
      /* $A00D STA */ poke_zpg(0x42, s_a);
      /* $A00F LDA */ s_a = update_nz(peek_zpg(0x5b));
      /* $A011 STA */ poke_zpg(0x43, s_a);
      /* $A013 LDY */ s_y = update_nz(peek_zpg(0x48));
      /* $A015 JSR */ push16(0xa017), s_pc = 0x0f80;
      branchTarget = true;
      break;
    }
    case 0xa018: {
      CYCLES(0xa018, 5);
      /* $A018 LDA */ s_a = update_nz(0x07);
      /* $A01A STA */ poke_zpg(0xd7, s_a);
      s_pc = 0xa01c;
      break;
    }
    case 0xa01c: {
      CYCLES(0xa01c, 11);
      /* $A01C LDX */ s_x = update_nz(peek_zpg(0xd6));
      /* $A01E ASL */ tmp16 = (uint8_t)(0xd8 + s_x), poke_zpg(tmp16, update_nzc(peek_zpg(tmp16) << 1));
      /* $A020 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xa025) : 0xa022;
      branchTarget = true;
      break;
    }
    case 0xa022: {
      CYCLES(0xa022, 6);
      /* $A022 JSR */ push16(0xa024), s_pc = 0x0f94;
      branchTarget = true;
      break;
    }
    case 0xa025: {
      CYCLES(0xa025, 10);
      /* $A025 LDA */ s_a = update_nz(peek_zpg(0x43));
      /* $A027 EOR */ s_a = update_nz(s_a ^ 0x01);
      /* $A029 STA */ poke_zpg(0x43, s_a);
      /* $A02B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa02f) : 0xa02d;
      branchTarget = true;
      break;
    }
    case 0xa02d: {
      CYCLES(0xa02d, 5);
      /* $A02D INC */ tmp16 = 0x42, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xa02f;
      break;
    }
    case 0xa02f: {
      CYCLES(0xa02f, 7);
      /* $A02F DEC */ tmp16 = 0xd7, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $A031 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa01c) : 0xa033;
      branchTarget = true;
      break;
    }
    case 0xa033: {
      CYCLES(0xa033, 17);
      /* $A033 INC */ tmp16 = 0x48, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A035 INC */ tmp16 = 0xd6, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A037 LDA */ s_a = update_nz(peek_zpg(0xd6));
      /* $A039 CMP */ update_nz_inv_c(s_a - 0x08);
      /* $A03B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa00b) : 0xa03d;
      branchTarget = true;
      break;
    }
    case 0xa03d: {
      CYCLES(0xa03d, 6);
      /* $A03D RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa03e: {
      CYCLES(0xa03e, 6);
      /* $A03E JSR */ push16(0xa040), s_pc = 0xa0db;
      branchTarget = true;
      break;
    }
    case 0xa041: {
      CYCLES(0xa041, 6);
      /* $A041 JSR */ push16(0xa043), s_pc = 0xa10d;
      branchTarget = true;
      break;
    }
    case 0xa044: {
      CYCLES(0xa044, 5);
      /* $A044 LDY */ s_y = update_nz(0x01);
      /* $A046 JMP */ s_pc = 0x9f9a;
      branchTarget = true;
      break;
    }
    case 0xa049: {
      CYCLES(0xa049, 6);
      /* $A049 JSR */ push16(0xa04b), s_pc = 0xa0db;
      branchTarget = true;
      break;
    }
    case 0xa04c: {
      CYCLES(0xa04c, 11);
      /* $A04C LSR */ tmp16 = 0x5f, tmp = peek_zpg(tmp16), set_c_to_bit0(tmp), poke_zpg(tmp16, update_nz(tmp >> 1));
      /* $A04E JSR */ push16(0xa050), s_pc = 0xa10d;
      branchTarget = true;
      break;
    }
    case 0xa051: {
      CYCLES(0xa051, 5);
      /* $A051 LDY */ s_y = update_nz(0x01);
      /* $A053 JMP */ s_pc = 0x9f9a;
      branchTarget = true;
      break;
    }
    case 0xa056: {
      CYCLES(0xa056, 34);
      s_io_owed = 29; /* $A056 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A058 ASL */ s_a = update_nzc(s_a << 1);
      /* $A059 TAX */ s_x = update_nz(s_a);
      s_io_owed = 21; /* $A05A LDA */ s_a = update_nz(peek(0x9f18 + s_x));
      /* $A05D STA */ poke_zpg(0xc2, s_a);
      s_io_owed = 14; /* $A05F LDA */ s_a = update_nz(peek(0x9f19 + s_x));
      /* $A062 STA */ poke_zpg(0xc3, s_a);
      /* $A064 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 4; /* $A065 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A067 TAX */ s_x = update_nz(s_a);
      /* $A068 LDY */ s_y = update_nz(0x00);
      s_pc = 0xa06a;
      break;
    }
    case 0xa06a: {
      CYCLES(0xa06a, 4);
      /* $A06A DEX */ s_x = update_nz(s_x - 1);
      /* $A06B BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xa07b) : 0xa06d;
      branchTarget = true;
      break;
    }
    case 0xa06d: {
      CYCLES(0xa06d, 12);
      s_io_owed = 7; /* $A06D LDA */ s_a = update_nz(peek(peek16_zpg(0xc2) + s_y));
      /* $A06F INC */ tmp16 = 0xc2, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A071 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa075) : 0xa073;
      branchTarget = true;
      break;
    }
    case 0xa073: {
      CYCLES(0xa073, 5);
      /* $A073 INC */ tmp16 = 0xc3, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xa075;
      break;
    }
    case 0xa075: {
      CYCLES(0xa075, 4);
      /* $A075 CMP */ update_nz_inv_c(s_a - 0x2a);
      /* $A077 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa06d) : 0xa079;
      branchTarget = true;
      break;
    }
    case 0xa079: {
      CYCLES(0xa079, 2);
      /* $A079 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xa06a) : 0xa07b;
      branchTarget = true;
      break;
    }
    case 0xa07b: {
      CYCLES(0xa07b, 8);
      /* $A07B LDY */ s_y = update_nz(0x00);
      s_io_owed = 2; /* $A07D STY */ poke(0x0fc0, s_y);
      /* $A080 LDX */ s_x = update_nz(0x01);
      s_pc = 0xa082;
      break;
    }
    case 0xa082: {
      CYCLES(0xa082, 9);
      s_io_owed = 4; /* $A082 LDA */ s_a = update_nz(peek(peek16_zpg(0xc2) + s_y));
      /* $A084 CMP */ update_nz_inv_c(s_a - 0x2a);
      /* $A086 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xa09f) : 0xa088;
      branchTarget = true;
      break;
    }
    case 0xa088: {
      CYCLES(0xa088, 20);
      s_io_owed = 15; /* $A088 STA */ poke(0x0fc0 + s_x, s_a);
      s_io_owed = 9; /* $A08B INC */ tmp16 = 0x0fc0, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $A08E INX */ s_x = update_nz(s_x + 1);
      /* $A08F INC */ tmp16 = 0xc2, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A091 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa095) : 0xa093;
      branchTarget = true;
      break;
    }
    case 0xa093: {
      CYCLES(0xa093, 5);
      /* $A093 INC */ tmp16 = 0xc3, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xa095;
      break;
    }
    case 0xa095: {
      CYCLES(0xa095, 4);
      /* $A095 CMP */ update_nz_inv_c(s_a - 0x20);
      /* $A097 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa082) : 0xa099;
      branchTarget = true;
      break;
    }
    case 0xa099: {
      CYCLES(0xa099, 6);
      /* $A099 JSR */ push16(0xa09b), s_pc = 0xa0b4;
      branchTarget = true;
      break;
    }
    case 0xa09c: {
      CYCLES(0xa09c, 3);
      /* $A09C JMP */ s_pc = 0xa07b;
      branchTarget = true;
      break;
    }
    case 0xa09f: {
      CYCLES(0xa09f, 6);
      /* $A09F JSR */ push16(0xa0a1), s_pc = 0xa0b4;
      branchTarget = true;
      break;
    }
    case 0xa0a2: {
      CYCLES(0xa0a2, 8);
      /* $A0A2 LDY */ s_y = update_nz(0x03);
      /* $A0A4 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa0a5: {
      CYCLES(0xa0a5, 24);
      s_io_owed = 19; /* $A0A5 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A0A7 STA */ poke_zpg(0x58, s_a);
      /* $A0A9 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 9; /* $A0AA LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A0AC STA */ poke_zpg(0x59, s_a);
      /* $A0AE JSR */ push16(0xa0b0), s_pc = 0xa0c1;
      branchTarget = true;
      break;
    }
    case 0xa0b1: {
      CYCLES(0xa0b1, 8);
      /* $A0B1 LDY */ s_y = update_nz(0x03);
      /* $A0B3 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa0b4: {
      CYCLES(0xa0b4, 6);
      s_io_owed = 2; /* $A0B4 LDA */ s_a = update_nz(peek(0x0fc0));
      /* $A0B7 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xa0d9) : 0xa0b9;
      branchTarget = true;
      break;
    }
    case 0xa0b9: {
      CYCLES(0xa0b9, 10);
      /* $A0B9 LDA */ s_a = update_nz(0xc0);
      /* $A0BB STA */ poke_zpg(0x58, s_a);
      /* $A0BD LDA */ s_a = update_nz(0x0f);
      /* $A0BF STA */ poke_zpg(0x59, s_a);
      s_pc = 0xa0c1;
      break;
    }
    case 0xa0c1: {
      CYCLES(0xa0c1, 6);
      /* $A0C1 JSR */ push16(0xa0c3), s_pc = 0xa0e4;
      branchTarget = true;
      break;
    }
    case 0xa0c4: {
      CYCLES(0xa0c4, 14);
      /* $A0C4 LDA */ s_a = update_nz(peek_zpg(0x5f));
      /* $A0C6 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A0C7 CLC */ s_status &= ~STATUS_C;
      /* $A0C8 ADC */ tmp = peek_zpg(0x5a), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A0CA CMP */ update_nz_inv_c(s_a - 0x5c);
      /* $A0CC BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xa0d4) : 0xa0ce;
      branchTarget = true;
      break;
    }
    case 0xa0ce: {
      CYCLES(0xa0ce, 7);
      /* $A0CE BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xa0ce);
                      push16(0xa0d0);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xa0d0: {
      CYCLES(0xa0d0, 0);
      /* $A0D0 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xa0d0);
                      error_handler(s_pc);
      break;
    }
    case 0xa0d4: {
      CYCLES(0xa0d4, 8);
      /* $A0D4 LDY */ s_y = update_nz(0x01);
      /* $A0D6 JSR */ push16(0xa0d8), s_pc = 0x9fa4;
      branchTarget = true;
      break;
    }
    case 0xa0d9: {
      CYCLES(0xa0d9, 6);
      /* $A0D9 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa0db: {
      CYCLES(0xa0db, 18);
      s_io_owed = 13; /* $A0DB LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A0DD STA */ poke_zpg(0x58, s_a);
      /* $A0DF INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 3; /* $A0E0 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A0E2 STA */ poke_zpg(0x59, s_a);
      s_pc = 0xa0e4;
      break;
    }
    case 0xa0e4: {
      CYCLES(0xa0e4, 22);
      /* $A0E4 LDY */ s_y = update_nz(0x00);
      /* $A0E6 STY */ poke_zpg(0x5f, s_y);
      /* $A0E8 LDA */ s_a = update_nz(peek_zpg(0x5d));
      s_io_owed = 10; /* $A0EA STA */ poke(0xa0da, s_a);
      s_io_owed = 5; /* $A0ED LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A0EF CMP */ update_nz_inv_c(s_a - peek_zpg(0x5d));
      /* $A0F1 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xa0f5) : 0xa0f3;
      branchTarget = true;
      break;
    }
    case 0xa0f3: {
      CYCLES(0xa0f3, 3);
      /* $A0F3 STA */ poke_zpg(0x5d, s_a);
      s_pc = 0xa0f5;
      break;
    }
    case 0xa0f5: {
      CYCLES(0xa0f5, 28);
      /* $A0F5 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 21; /* $A0F6 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A0F8 TAX */ s_x = update_nz(s_a);
      s_io_owed = 15; /* $A0F9 LDA */ s_a = update_nz(peek(0xfc80 + s_x));
      /* $A0FC CLC */ s_status &= ~STATUS_C;
      /* $A0FD ADC */ tmp = peek_zpg(0x5f), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A0FF STA */ poke_zpg(0x5f, s_a);
      /* $A101 DEC */ tmp16 = 0x5d, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $A103 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa0f5) : 0xa105;
      branchTarget = true;
      break;
    }
    case 0xa105: {
      CYCLES(0xa105, 18);
      /* $A105 DEC */ tmp16 = 0x5f, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      s_io_owed = 9; /* $A107 LDA */ s_a = update_nz(peek(0xa0da));
      /* $A10A STA */ poke_zpg(0x5d, s_a);
      /* $A10C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa10d: {
      CYCLES(0xa10d, 10);
      /* $A10D LDA */ s_a = update_nz(peek_zpg(0x5f));
      /* $A10F LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A110 STA */ poke_zpg(0x5f, s_a);
      /* $A112 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xa11e) : 0xa114;
      branchTarget = true;
      break;
    }
    case 0xa114: {
      CYCLES(0xa114, 0);
      /* $A114 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xa114);
                      error_handler(s_pc);
      break;
    }
    case 0xa11e: {
      CYCLES(0xa11e, 17);
      /* $A11E LDA */ s_a = update_nz(peek_zpg(0x5a));
      /* $A120 SEC */ s_status |= STATUS_C;
      /* $A121 SBC */ tmp = peek_zpg(0x5f), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $A123 STA */ poke_zpg(0x5a, s_a);
      /* $A125 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa135: {
      CYCLES(0xa135, 6);
      /* $A135 JSR */ push16(0xa137), s_pc = 0xa1b8;
      branchTarget = true;
      break;
    }
    case 0xa138: {
      CYCLES(0xa138, 23);
      /* $A138 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 16; /* $A139 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 12; /* $A13B STA */ poke(0xa126, s_a);
      /* $A13E LDA */ s_a = update_nz(0x00);
      s_io_owed = 6; /* $A140 STA */ poke(0xa128, s_a);
      /* $A143 JSR */ push16(0xa145), s_pc = 0xa325;
      branchTarget = true;
      break;
    }
    case 0xa146: {
      CYCLES(0xa146, 6);
      /* $A146 JSR */ push16(0xa148), s_pc = 0xa1e4;
      branchTarget = true;
      break;
    }
    case 0xa149: {
      CYCLES(0xa149, 6);
      /* $A149 JSR */ push16(0xa14b), s_pc = 0xa1c2;
      branchTarget = true;
      break;
    }
    case 0xa14c: {
      CYCLES(0xa14c, 8);
      /* $A14C LDY */ s_y = update_nz(0x04);
      /* $A14E RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa14f: {
      CYCLES(0xa14f, 6);
      /* $A14F JSR */ push16(0xa151), s_pc = 0xa1b8;
      branchTarget = true;
      break;
    }
    case 0xa152: {
      CYCLES(0xa152, 18);
      /* $A152 LDA */ s_a = update_nz(0x03);
      s_io_owed = 12; /* $A154 STA */ poke(0xa126, s_a);
      /* $A157 LDA */ s_a = update_nz(0x01);
      s_io_owed = 6; /* $A159 STA */ poke(0xa128, s_a);
      /* $A15C JSR */ push16(0xa15e), s_pc = 0xa325;
      branchTarget = true;
      break;
    }
    case 0xa15f: {
      CYCLES(0xa15f, 6);
      /* $A15F JSR */ push16(0xa161), s_pc = 0xa1e4;
      branchTarget = true;
      break;
    }
    case 0xa162: {
      CYCLES(0xa162, 6);
      /* $A162 JSR */ push16(0xa164), s_pc = 0xa1c2;
      branchTarget = true;
      break;
    }
    case 0xa165: {
      CYCLES(0xa165, 8);
      /* $A165 LDY */ s_y = update_nz(0x03);
      /* $A167 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa184: {
      CYCLES(0xa184, 6);
      /* $A184 JSR */ push16(0xa186), s_pc = 0xa1b8;
      branchTarget = true;
      break;
    }
    case 0xa187: {
      CYCLES(0xa187, 18);
      /* $A187 LDA */ s_a = update_nz(0x03);
      s_io_owed = 12; /* $A189 STA */ poke(0xa126, s_a);
      /* $A18C LDA */ s_a = update_nz(0x01);
      s_io_owed = 6; /* $A18E STA */ poke(0xa128, s_a);
      /* $A191 JSR */ push16(0xa193), s_pc = 0xa325;
      branchTarget = true;
      break;
    }
    case 0xa194: {
      CYCLES(0xa194, 6);
      /* $A194 JSR */ push16(0xa196), s_pc = 0xa1e4;
      branchTarget = true;
      break;
    }
    case 0xa197: {
      CYCLES(0xa197, 7);
      /* $A197 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xa197);
                      push16(0xa199);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xa199: {
      CYCLES(0xa199, 0);
      /* $A199 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xa199);
                      error_handler(s_pc);
      break;
    }
    case 0xa19c: {
      CYCLES(0xa19c, 8);
      /* $A19C LDY */ s_y = update_nz(0x03);
      /* $A19E RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa1b8: {
      CYCLES(0xa1b8, 24);
      s_io_owed = 19; /* $A1B8 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A1BA STA */ poke_zpg(0x58, s_a);
      /* $A1BC INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 9; /* $A1BD LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A1BF STA */ poke_zpg(0x59, s_a);
      /* $A1C1 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa1c2: {
      CYCLES(0xa1c2, 24);
      s_io_owed = 18; /* $A1C2 INC */ tmp16 = 0xa129, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $A1C5 LDA */ s_a = update_nz(0x20);
      s_io_owed = 12; /* $A1C7 LDX */ s_x = update_nz(peek(0xa129));
      s_io_owed = 7; /* $A1CA STA */ poke(0xa129 + s_x, s_a);
      /* $A1CD BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xa1cd);
                      push16(0xa1cf);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xa1cf: {
      CYCLES(0xa1cf, 0);
      /* $A1CF ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xa1cf);
                      error_handler(s_pc);
      break;
    }
    case 0xa1d2: {
      CYCLES(0xa1d2, 6);
      /* $A1D2 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa1e4: {
      CYCLES(0xa1e4, 12);
      /* $A1E4 LDA */ s_a = update_nz(0x00);
      s_io_owed = 6; /* $A1E6 STA */ poke(0xa127, s_a);
      s_io_owed = 2; /* $A1E9 STA */ poke(0xa129, s_a);
      /* $A1EC TAY */ s_y = update_nz(s_a);
      s_pc = 0xa1ed;
      break;
    }
    case 0xa1ed: {
      CYCLES(0xa1ed, 18);
      s_io_owed = 14; /* $A1ED LDA */ s_a = update_nz(peek(0x00f4 + s_y));
      /* $A1F0 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A1F1 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A1F2 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A1F3 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A1F4 JSR */ push16(0xa1f6), s_pc = 0xa22a;
      branchTarget = true;
      break;
    }
    case 0xa1f7: {
      CYCLES(0xa1f7, 4);
      /* $A1F7 CPY */ update_nz_inv_c(s_y - 0x03);
      /* $A1F9 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa21c) : 0xa1fb;
      branchTarget = true;
      break;
    }
    case 0xa1fb: {
      CYCLES(0xa1fb, 6);
      s_io_owed = 2; /* $A1FB LDA */ s_a = update_nz(peek(0xa128));
      /* $A1FE BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa208) : 0xa200;
      branchTarget = true;
      break;
    }
    case 0xa200: {
      CYCLES(0xa200, 9);
      /* $A200 LDA */ s_a = update_nz(0x01);
      s_io_owed = 3; /* $A202 STA */ poke(0xa127, s_a);
      /* $A205 JMP */ s_pc = 0xa21c;
      branchTarget = true;
      break;
    }
    case 0xa208: {
      CYCLES(0xa208, 6);
      s_io_owed = 2; /* $A208 LDA */ s_a = update_nz(peek(0xa127));
      /* $A20B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa217) : 0xa20d;
      branchTarget = true;
      break;
    }
    case 0xa20d: {
      CYCLES(0xa20d, 14);
      /* $A20D LDA */ s_a = update_nz(0x01);
      s_io_owed = 8; /* $A20F STA */ poke(0xa127, s_a);
      /* $A212 LDA */ s_a = update_nz(0x00);
      /* $A214 JSR */ push16(0xa216), s_pc = 0xa22a;
      branchTarget = true;
      break;
    }
    case 0xa217: {
      CYCLES(0xa217, 8);
      /* $A217 LDA */ s_a = update_nz(0xfe);
      /* $A219 JSR */ push16(0xa21b), s_pc = 0xa22a;
      branchTarget = true;
      break;
    }
    case 0xa21c: {
      CYCLES(0xa21c, 12);
      s_io_owed = 8; /* $A21C LDA */ s_a = update_nz(peek(0x00f4 + s_y));
      /* $A21F AND */ s_a = update_nz(s_a & 0x0f);
      /* $A221 JSR */ push16(0xa223), s_pc = 0xa22a;
      branchTarget = true;
      break;
    }
    case 0xa224: {
      CYCLES(0xa224, 6);
      /* $A224 INY */ s_y = update_nz(s_y + 1);
      /* $A225 CPY */ update_nz_inv_c(s_y - 0x04);
      /* $A227 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa1ed) : 0xa229;
      branchTarget = true;
      break;
    }
    case 0xa229: {
      CYCLES(0xa229, 6);
      /* $A229 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa22a: {
      CYCLES(0xa22a, 4);
      /* $A22A CMP */ update_nz_inv_c(s_a - 0x00);
      /* $A22C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa233) : 0xa22e;
      branchTarget = true;
      break;
    }
    case 0xa22e: {
      CYCLES(0xa22e, 6);
      s_io_owed = 2; /* $A22E LDX */ s_x = update_nz(peek(0xa127));
      /* $A231 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xa244) : 0xa233;
      branchTarget = true;
      break;
    }
    case 0xa233: {
      CYCLES(0xa233, 25);
      s_io_owed = 19; /* $A233 INC */ tmp16 = 0xa129, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $A236 CLC */ s_status &= ~STATUS_C;
      /* $A237 ADC */ tmp = 0x30, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 11; /* $A239 LDX */ s_x = update_nz(peek(0xa129));
      s_io_owed = 6; /* $A23C STA */ poke(0xa129 + s_x, s_a);
      /* $A23F LDA */ s_a = update_nz(0x01);
      s_io_owed = 0; /* $A241 STA */ poke(0xa127, s_a);
      s_pc = 0xa244;
      break;
    }
    case 0xa244: {
      CYCLES(0xa244, 6);
      /* $A244 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa325: {
      CYCLES(0xa325, 4);
      /* $A325 LDX */ s_x = update_nz(0x07);
      /* $A327 LDA */ s_a = update_nz(0x00);
      s_pc = 0xa329;
      break;
    }
    case 0xa329: {
      CYCLES(0xa329, 8);
      /* $A329 STA */ poke_zpg((uint8_t)(0xf4 + s_x), s_a);
      /* $A32B DEX */ s_x = update_nz(s_x - 1);
      /* $A32C BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa329) : 0xa32e;
      branchTarget = true;
      break;
    }
    case 0xa32e: {
      CYCLES(0xa32e, 57);
      s_io_owed = 53; /* $A32E LDY */ s_y = update_nz(peek(0xa126));
      s_io_owed = 48; /* $A331 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A333 AND */ s_a = update_nz(s_a & 0x0f);
      /* $A335 TAX */ s_x = update_nz(s_a);
      s_io_owed = 40; /* $A336 LDA */ s_a = update_nz(peek(0xa245 + s_x));
      /* $A339 STA */ poke_zpg(0xf7, s_a);
      s_io_owed = 32; /* $A33B LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A33D LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A33E LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A33F LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A340 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A341 TAX */ s_x = update_nz(s_a);
      s_io_owed = 18; /* $A342 LDA */ s_a = update_nz(peek(0xa255 + s_x));
      /* $A345 STA */ poke_zpg(0xfb, s_a);
      s_io_owed = 11; /* $A347 LDA */ s_a = update_nz(peek(0xa265 + s_x));
      /* $A34A STA */ poke_zpg(0xfa, s_a);
      /* $A34C SED */ s_status |= STATUS_D;
      /* $A34D JSR */ push16(0xa34f), s_pc = 0xa881;
      branchTarget = true;
      break;
    }
    case 0xa350: {
      CYCLES(0xa350, 10);
      /* $A350 CLD */ s_status &= ~STATUS_D;
      s_io_owed = 2; /* $A351 DEC */ tmp16 = 0xa126, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $A354 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xa3cf) : 0xa356;
      branchTarget = true;
      break;
    }
    case 0xa356: {
      CYCLES(0xa356, 35);
      s_io_owed = 31; /* $A356 LDY */ s_y = update_nz(peek(0xa126));
      s_io_owed = 26; /* $A359 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A35B AND */ s_a = update_nz(s_a & 0x0f);
      /* $A35D TAX */ s_x = update_nz(s_a);
      s_io_owed = 18; /* $A35E LDA */ s_a = update_nz(peek(0xa275 + s_x));
      /* $A361 STA */ poke_zpg(0xfb, s_a);
      s_io_owed = 11; /* $A363 LDA */ s_a = update_nz(peek(0xa285 + s_x));
      /* $A366 STA */ poke_zpg(0xfa, s_a);
      /* $A368 SED */ s_status |= STATUS_D;
      /* $A369 JSR */ push16(0xa36b), s_pc = 0xa881;
      branchTarget = true;
      break;
    }
    case 0xa36c: {
      CYCLES(0xa36c, 50);
      /* $A36C CLD */ s_status &= ~STATUS_D;
      s_io_owed = 44; /* $A36D LDY */ s_y = update_nz(peek(0xa126));
      s_io_owed = 39; /* $A370 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A372 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A373 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A374 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A375 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A376 TAX */ s_x = update_nz(s_a);
      s_io_owed = 25; /* $A377 LDA */ s_a = update_nz(peek(0xa295 + s_x));
      /* $A37A STA */ poke_zpg(0xfb, s_a);
      s_io_owed = 18; /* $A37C LDA */ s_a = update_nz(peek(0xa2a5 + s_x));
      /* $A37F STA */ poke_zpg(0xfa, s_a);
      s_io_owed = 11; /* $A381 LDA */ s_a = update_nz(peek(0xa2b5 + s_x));
      /* $A384 STA */ poke_zpg(0xf9, s_a);
      /* $A386 SED */ s_status |= STATUS_D;
      /* $A387 JSR */ push16(0xa389), s_pc = 0xa881;
      branchTarget = true;
      break;
    }
    case 0xa38a: {
      CYCLES(0xa38a, 10);
      /* $A38A CLD */ s_status &= ~STATUS_D;
      s_io_owed = 2; /* $A38B DEC */ tmp16 = 0xa126, poke(tmp16, update_nz(peek(tmp16) - 1));
      /* $A38E BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xa3cf) : 0xa390;
      branchTarget = true;
      break;
    }
    case 0xa390: {
      CYCLES(0xa390, 42);
      s_io_owed = 38; /* $A390 LDY */ s_y = update_nz(peek(0xa126));
      s_io_owed = 33; /* $A393 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A395 AND */ s_a = update_nz(s_a & 0x0f);
      /* $A397 TAX */ s_x = update_nz(s_a);
      s_io_owed = 25; /* $A398 LDA */ s_a = update_nz(peek(0xa2c5 + s_x));
      /* $A39B STA */ poke_zpg(0xfb, s_a);
      s_io_owed = 18; /* $A39D LDA */ s_a = update_nz(peek(0xa2d5 + s_x));
      /* $A3A0 STA */ poke_zpg(0xfa, s_a);
      s_io_owed = 11; /* $A3A2 LDA */ s_a = update_nz(peek(0xa2e5 + s_x));
      /* $A3A5 STA */ poke_zpg(0xf9, s_a);
      /* $A3A7 SED */ s_status |= STATUS_D;
      /* $A3A8 JSR */ push16(0xa3aa), s_pc = 0xa881;
      branchTarget = true;
      break;
    }
    case 0xa3ab: {
      CYCLES(0xa3ab, 57);
      /* $A3AB CLD */ s_status &= ~STATUS_D;
      s_io_owed = 51; /* $A3AC LDY */ s_y = update_nz(peek(0xa126));
      s_io_owed = 46; /* $A3AF LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A3B1 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A3B2 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A3B3 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A3B4 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A3B5 TAX */ s_x = update_nz(s_a);
      s_io_owed = 32; /* $A3B6 LDA */ s_a = update_nz(peek(0xa2f5 + s_x));
      /* $A3B9 STA */ poke_zpg(0xfb, s_a);
      s_io_owed = 25; /* $A3BB LDA */ s_a = update_nz(peek(0xa305 + s_x));
      /* $A3BE STA */ poke_zpg(0xfa, s_a);
      s_io_owed = 18; /* $A3C0 LDA */ s_a = update_nz(peek(0xa315 + s_x));
      /* $A3C3 STA */ poke_zpg(0xf9, s_a);
      s_io_owed = 11; /* $A3C5 LDA */ s_a = update_nz(peek(0xa245 + s_x));
      // WARNING: performs self modification.
      /* $A3C8 STA */ poke_zpg(0xf8, s_a);
      /* $A3CA SED */ s_status |= STATUS_D;
      /* $A3CB JSR */ push16(0xa3cd), s_pc = 0xa881;
      branchTarget = true;
      break;
    }
    case 0xa3ce: {
      CYCLES(0xa3ce, 2);
      /* $A3CE CLD */ s_status &= ~STATUS_D;
      s_pc = 0xa3cf;
      break;
    }
    case 0xa3cf: {
      CYCLES(0xa3cf, 6);
      /* $A3CF RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa3d0: {
      CYCLES(0xa3d0, 20);
      /* $A3D0 LDA */ s_a = update_nz(0x00);
      /* $A3D2 STA */ poke_zpg(0x57, s_a);
      s_io_owed = 10; /* $A3D4 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A3D6 TAX */ s_x = update_nz(s_a);
      s_io_owed = 4; /* $A3D7 LDA */ s_a = update_nz(peek(0xf480 + s_x));
      /* $A3DA CMP */ update_nz_inv_c(s_a - 0xff);
      /* $A3DC BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xa439) : 0xa3de;
      branchTarget = true;
      break;
    }
    case 0xa3de: {
      CYCLES(0xa3de, 38);
      /* $A3DE ASL */ s_a = update_nzc(s_a << 1);
      /* $A3DF ASL */ s_a = update_nzc(s_a << 1);
      /* $A3E0 ASL */ s_a = update_nzc(s_a << 1);
      /* $A3E1 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A3E3 ASL */ s_a = update_nzc(s_a << 1);
      /* $A3E4 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A3E6 ASL */ s_a = update_nzc(s_a << 1);
      /* $A3E7 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A3E9 STA */ poke_zpg(0x56, s_a);
      /* $A3EB LDA */ s_a = update_nz(peek_zpg(0x57));
      /* $A3ED ADC */ tmp = 0xf7, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A3EF STA */ poke_zpg(0x57, s_a);
      /* $A3F1 LDY */ s_y = update_nz(0x1b);
      s_pc = 0xa3f3;
      break;
    }
    case 0xa3f3: {
      CYCLES(0xa3f3, 14);
      s_io_owed = 9; /* $A3F3 LDA */ s_a = update_nz(peek(peek16_zpg(0x56) + s_y));
      s_io_owed = 4; /* $A3F5 STA */ poke(0x00c4 + s_y, s_a);
      /* $A3F8 DEY */ s_y = update_nz(s_y - 1);
      /* $A3F9 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa3f3) : 0xa3fb;
      branchTarget = true;
      break;
    }
    case 0xa3fb: {
      CYCLES(0xa3fb, 11);
      /* $A3FB LDX */ s_x = update_nz(0x00);
      /* $A3FD STX */ poke_zpg(0xc0, s_x);
      /* $A3FF LDY */ s_y = update_nz(peek_zpg(0x5c));
      /* $A401 STY */ poke_zpg(0x48, s_y);
      s_pc = 0xa403;
      break;
    }
    case 0xa403: {
      CYCLES(0xa403, 21);
      /* $A403 LDA */ s_a = update_nz(peek_zpg(0x5a));
      /* $A405 STA */ poke_zpg(0x42, s_a);
      /* $A407 LDA */ s_a = update_nz(peek_zpg(0x5b));
      /* $A409 STA */ poke_zpg(0x43, s_a);
      /* $A40B LDY */ s_y = update_nz(peek_zpg(0x48));
      /* $A40D JSR */ push16(0xa40f), s_pc = 0x0f80;
      branchTarget = true;
      break;
    }
    case 0xa410: {
      CYCLES(0xa410, 5);
      /* $A410 LDA */ s_a = update_nz(0x0d);
      /* $A412 STA */ poke_zpg(0xc1, s_a);
      s_pc = 0xa414;
      break;
    }
    case 0xa414: {
      CYCLES(0xa414, 17);
      /* $A414 LDX */ s_x = update_nz(peek_zpg(0xc0));
      /* $A416 ASL */ tmp16 = (uint8_t)(0xc5 + s_x), poke_zpg(tmp16, update_nzc(peek_zpg(tmp16) << 1));
      /* $A418 ROL */ tmp16 = (uint8_t)(0xc4 + s_x), tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A41A BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xa41f) : 0xa41c;
      branchTarget = true;
      break;
    }
    case 0xa41c: {
      CYCLES(0xa41c, 6);
      /* $A41C JSR */ push16(0xa41e), s_pc = 0x0f94;
      branchTarget = true;
      break;
    }
    case 0xa41f: {
      CYCLES(0xa41f, 10);
      /* $A41F LDA */ s_a = update_nz(peek_zpg(0x43));
      /* $A421 EOR */ s_a = update_nz(s_a ^ 0x01);
      /* $A423 STA */ poke_zpg(0x43, s_a);
      /* $A425 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa429) : 0xa427;
      branchTarget = true;
      break;
    }
    case 0xa427: {
      CYCLES(0xa427, 5);
      /* $A427 INC */ tmp16 = 0x42, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xa429;
      break;
    }
    case 0xa429: {
      CYCLES(0xa429, 7);
      /* $A429 DEC */ tmp16 = 0xc1, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $A42B BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa414) : 0xa42d;
      branchTarget = true;
      break;
    }
    case 0xa42d: {
      CYCLES(0xa42d, 22);
      /* $A42D INC */ tmp16 = 0x48, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A42F INC */ tmp16 = 0xc0, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A431 INC */ tmp16 = 0xc0, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A433 LDA */ s_a = update_nz(peek_zpg(0xc0));
      /* $A435 CMP */ update_nz_inv_c(s_a - 0x1c);
      /* $A437 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa403) : 0xa439;
      branchTarget = true;
      break;
    }
    case 0xa439: {
      CYCLES(0xa439, 8);
      /* $A439 LDY */ s_y = update_nz(0x02);
      /* $A43B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa48e: {
      CYCLES(0xa48e, 112);
      /* $A48E LDA */ s_a = update_nz(0x00);
      /* $A490 STA */ poke_zpg(0x59, s_a);
      s_io_owed = 102; /* $A492 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A494 ASL */ s_a = update_nzc(s_a << 1);
      /* $A495 ASL */ s_a = update_nzc(s_a << 1);
      /* $A496 ASL */ s_a = update_nzc(s_a << 1);
      /* $A497 ROL */ tmp16 = 0x59, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A499 ASL */ s_a = update_nzc(s_a << 1);
      /* $A49A ROL */ tmp16 = 0x59, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A49C ASL */ s_a = update_nzc(s_a << 1);
      /* $A49D ROL */ tmp16 = 0x59, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A49F ASL */ s_a = update_nzc(s_a << 1);
      /* $A4A0 ROL */ tmp16 = 0x59, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A4A2 ADC */ tmp = 0x30, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A4A4 STA */ poke_zpg(0x58, s_a);
      /* $A4A6 LDA */ s_a = update_nz(peek_zpg(0x59));
      /* $A4A8 ADC */ tmp = 0x54, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A4AA STA */ poke_zpg(0x59, s_a);
      /* $A4AC LDA */ s_a = update_nz(0x0f);
      /* $A4AE STA */ poke_zpg(0xc0, s_a);
      /* $A4B0 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 45; /* $A4B1 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A4B3 ASL */ s_a = update_nzc(s_a << 1);
      /* $A4B4 TAX */ s_x = update_nz(s_a);
      /* $A4B5 ASL */ s_a = update_nzc(s_a << 1);
      /* $A4B6 ASL */ s_a = update_nzc(s_a << 1);
      /* $A4B7 ASL */ s_a = update_nzc(s_a << 1);
      /* $A4B8 ORA */ s_a = update_nz(s_a | 0x0f);
      /* $A4BA STA */ poke_zpg(0xc1, s_a);
      s_io_owed = 26; /* $A4BC LDA */ s_a = update_nz(peek(0xa484 + s_x));
      s_io_owed = 22; /* $A4BF STA */ poke(0xa48c, s_a);
      s_io_owed = 18; /* $A4C2 LDA */ s_a = update_nz(peek(0xa485 + s_x));
      s_io_owed = 14; /* $A4C5 STA */ poke(0xa48d, s_a);
      s_io_owed = 9; /* $A4C8 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A4CA AND */ s_a = update_nz(s_a & 0x01);
      /* $A4CC STA */ poke_zpg(0xc2, s_a);
      /* $A4CE LDA */ s_a = update_nz(0x00);
      /* $A4D0 TAX */ s_x = update_nz(s_a);
      s_pc = 0xa4d1;
      break;
    }
    case 0xa4d1: {
      CYCLES(0xa4d1, 9);
      s_io_owed = 4; /* $A4D1 STA */ poke(0x0680 + s_x, s_a);
      /* $A4D4 DEX */ s_x = update_nz(s_x - 1);
      /* $A4D5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa4d1) : 0xa4d7;
      branchTarget = true;
      break;
    }
    case 0xa4d7: {
      CYCLES(0xa4d7, 2);
      /* $A4D7 LDX */ s_x = update_nz(0xc0);
      s_pc = 0xa4d9;
      break;
    }
    case 0xa4d9: {
      CYCLES(0xa4d9, 9);
      s_io_owed = 4; /* $A4D9 STA */ poke(0x077f + s_x, s_a);
      /* $A4DC DEX */ s_x = update_nz(s_x - 1);
      /* $A4DD BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa4d9) : 0xa4df;
      branchTarget = true;
      break;
    }
    case 0xa4df: {
      CYCLES(0xa4df, 23);
      /* $A4DF LDA */ s_a = update_nz(0x00);
      /* $A4E1 STA */ poke_zpg(0x57, s_a);
      /* $A4E3 LDY */ s_y = update_nz(peek_zpg(0xc0));
      s_io_owed = 10; /* $A4E5 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A4E7 TAX */ s_x = update_nz(s_a);
      s_io_owed = 4; /* $A4E8 LDA */ s_a = update_nz(peek(0x1000 + s_x));
      /* $A4EB CMP */ update_nz_inv_c(s_a - 0xff);
      /* $A4ED BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xa546) : 0xa4ef;
      branchTarget = true;
      break;
    }
    case 0xa4ef: {
      CYCLES(0xa4ef, 53);
      /* $A4EF ASL */ s_a = update_nzc(s_a << 1);
      /* $A4F0 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A4F2 ASL */ s_a = update_nzc(s_a << 1);
      /* $A4F3 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A4F5 ASL */ s_a = update_nzc(s_a << 1);
      /* $A4F6 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A4F8 ASL */ s_a = update_nzc(s_a << 1);
      /* $A4F9 ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A4FB ASL */ s_a = update_nzc(s_a << 1);
      /* $A4FC ROL */ tmp16 = 0x57, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A4FE STA */ poke_zpg(0x56, s_a);
      /* $A500 LDA */ s_a = update_nz(peek_zpg(0x57));
      /* $A502 ADC */ tmp = 0x11, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A504 STA */ poke_zpg(0x57, s_a);
      /* $A506 LDY */ s_y = update_nz(0x1b);
      /* $A508 LDA */ s_a = update_nz(peek_zpg(0xc2));
      /* $A50A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa517) : 0xa50c;
      branchTarget = true;
      break;
    }
    case 0xa50c: {
      CYCLES(0xa50c, 14);
      s_io_owed = 9; /* $A50C LDA */ s_a = update_nz(peek(peek16_zpg(0x56) + s_y));
      s_io_owed = 4; /* $A50E STA */ poke(0x00c4 + s_y, s_a);
      /* $A511 DEY */ s_y = update_nz(s_y - 1);
      /* $A512 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa50c) : 0xa514;
      branchTarget = true;
      break;
    }
    case 0xa514: {
      CYCLES(0xa514, 3);
      /* $A514 JMP */ s_pc = 0xa520;
      branchTarget = true;
      break;
    }
    case 0xa517: {
      CYCLES(0xa517, 0);
      /* $A517 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xa517);
                      error_handler(s_pc);
      break;
    }
    case 0xa520: {
      CYCLES(0xa520, 56);
      /* $A520 LDX */ s_x = update_nz(peek_zpg(0xc1));
      s_io_owed = 49; /* $A522 LDA */ s_a = update_nz(peek(0xa43c + s_x));
      /* $A525 TAY */ s_y = update_nz(s_a);
      /* $A526 AND */ s_a = update_nz(s_a & 0x0c);
      /* $A528 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A529 TAX */ s_x = update_nz(s_a);
      s_io_owed = 37; /* $A52A LDA */ s_a = update_nz(peek(0xa47c + s_x));
      /* $A52D STA */ poke_zpg(0x40, s_a);
      s_io_owed = 30; /* $A52F LDA */ s_a = update_nz(peek(0xa47d + s_x));
      /* $A532 STA */ poke_zpg(0x41, s_a);
      /* $A534 CLC */ s_status &= ~STATUS_C;
      /* $A535 TYA */ s_a = update_nz(s_y);
      /* $A536 AND */ s_a = update_nz(s_a & 0x03);
      /* $A538 ASL */ s_a = update_nzc(s_a << 1);
      /* $A539 ADC */ tmp = peek_zpg(0x40), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A53B STA */ poke_zpg(0x40, s_a);
      /* $A53D LDA */ s_a = update_nz(peek_zpg(0x41));
      /* $A53F ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A541 STA */ poke_zpg(0x41, s_a);
      /* $A543 JMP */ s_pc = peek16(0xa48c);
      branchTarget = true;
      break;
    }
    case 0xa546: {
      CYCLES(0xa546, 12);
      /* $A546 DEC */ tmp16 = 0xc1, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $A548 DEC */ tmp16 = 0xc0, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $A54A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa4df) : 0xa54c;
      branchTarget = true;
      break;
    }
    case 0xa54c: {
      CYCLES(0xa54c, 10);
      s_io_owed = 6; /* $A54C LDY */ s_y = update_nz(peek(0x9209));
      /* $A54F RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa550: {
      CYCLES(0xa550, 4);
      /* $A550 LDX */ s_x = update_nz(0x1b);
      /* $A552 LDY */ s_y = update_nz(0x69);
      s_pc = 0xa554;
      break;
    }
    case 0xa554: {
      CYCLES(0xa554, 36);
      /* $A554 LDA */ s_a = update_nz(peek_zpg((uint8_t)(0xc4 + s_x)));
      s_io_owed = 26; /* $A556 STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $A558 DEX */ s_x = update_nz(s_x - 1);
      /* $A559 DEY */ s_y = update_nz(s_y - 1);
      /* $A55A LDA */ s_a = update_nz(peek_zpg((uint8_t)(0xc4 + s_x)));
      s_io_owed = 12; /* $A55C STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $A55E TYA */ s_a = update_nz(s_y);
      /* $A55F SEC */ s_status |= STATUS_C;
      /* $A560 SBC */ tmp = 0x07, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $A562 TAY */ s_y = update_nz(s_a);
      /* $A563 DEX */ s_x = update_nz(s_x - 1);
      /* $A564 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa554) : 0xa566;
      branchTarget = true;
      break;
    }
    case 0xa566: {
      CYCLES(0xa566, 3);
      /* $A566 JMP */ s_pc = 0xa546;
      branchTarget = true;
      break;
    }
    case 0xa6b3: {
      CYCLES(0xa6b3, 20);
      s_io_owed = 15; /* $A6B3 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A6B5 STA */ poke_zpg(0x4e, s_a);
      /* $A6B7 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 5; /* $A6B8 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A6BA STA */ poke_zpg(0x48, s_a);
      /* $A6BC LDX */ s_x = update_nz(0x00);
      s_pc = 0xa6be;
      break;
    }
    case 0xa6be: {
      CYCLES(0xa6be, 9);
      /* $A6BE LDY */ s_y = update_nz(peek_zpg(0x48));
      /* $A6C0 JSR */ push16(0xa6c2), s_pc = 0x0f80;
      branchTarget = true;
      break;
    }
    case 0xa6c3: {
      CYCLES(0xa6c3, 8);
      /* $A6C3 LDY */ s_y = update_nz(0x07);
      /* $A6C5 STY */ poke_zpg(0x4f, s_y);
      /* $A6C7 LDY */ s_y = update_nz(peek_zpg(0x4e));
      s_pc = 0xa6c9;
      break;
    }
    case 0xa6c9: {
      CYCLES(0xa6c9, 23);
      s_io_owed = 19; /* $A6C9 LDA */ s_a = update_nz(peek(0x0680 + s_x));
      /* $A6CC ORA */ s_a = update_nz(s_a | 0x80);
      /* $A6CE INX */ s_x = update_nz(s_x + 1);
      s_io_owed = 9; /* $A6CF STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $A6D1 INY */ s_y = update_nz(s_y + 1);
      /* $A6D2 DEC */ tmp16 = 0x4f, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $A6D4 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa6c9) : 0xa6d6;
      branchTarget = true;
      break;
    }
    case 0xa6d6: {
      CYCLES(0xa6d6, 9);
      /* $A6D6 INC */ tmp16 = 0x48, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A6D8 CPX */ update_nz_inv_c(s_x - 0x00);
      /* $A6DA BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa6be) : 0xa6dc;
      branchTarget = true;
      break;
    }
    case 0xa6dc: {
      CYCLES(0xa6dc, 9);
      /* $A6DC LDY */ s_y = update_nz(peek_zpg(0x48));
      /* $A6DE JSR */ push16(0xa6e0), s_pc = 0x0f80;
      branchTarget = true;
      break;
    }
    case 0xa6e1: {
      CYCLES(0xa6e1, 8);
      /* $A6E1 LDY */ s_y = update_nz(0x07);
      /* $A6E3 STY */ poke_zpg(0x4f, s_y);
      /* $A6E5 LDY */ s_y = update_nz(peek_zpg(0x4e));
      s_pc = 0xa6e7;
      break;
    }
    case 0xa6e7: {
      CYCLES(0xa6e7, 23);
      s_io_owed = 19; /* $A6E7 LDA */ s_a = update_nz(peek(0x0780 + s_x));
      /* $A6EA ORA */ s_a = update_nz(s_a | 0x80);
      /* $A6EC INX */ s_x = update_nz(s_x + 1);
      s_io_owed = 9; /* $A6ED STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      /* $A6EF INY */ s_y = update_nz(s_y + 1);
      /* $A6F0 DEC */ tmp16 = 0x4f, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $A6F2 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa6e7) : 0xa6f4;
      branchTarget = true;
      break;
    }
    case 0xa6f4: {
      CYCLES(0xa6f4, 9);
      /* $A6F4 INC */ tmp16 = 0x48, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A6F6 CPX */ update_nz_inv_c(s_x - 0xc0);
      /* $A6F8 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa6dc) : 0xa6fa;
      branchTarget = true;
      break;
    }
    case 0xa6fa: {
      CYCLES(0xa6fa, 8);
      /* $A6FA LDY */ s_y = update_nz(0x03);
      /* $A6FC RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa7ae: {
      CYCLES(0xa7ae, 45);
      s_io_owed = 40; /* $A7AE LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A7B0 AND */ s_a = update_nz(s_a & 0x03);
      /* $A7B2 CLC */ s_status &= ~STATUS_C;
      /* $A7B3 ADC */ tmp = 0x50, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 30; /* $A7B5 STA */ poke(0xa7c7, s_a);
      s_io_owed = 25; /* $A7B8 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A7BA LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $A7BB LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      s_io_owed = 17; /* $A7BC STA */ poke(0xa7a9, s_a);
      /* $A7BF INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 10; /* $A7C0 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A7C2 STA */ poke_zpg(0x5d, s_a);
      /* $A7C4 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xa7c4);
                      push16(0xa7c6);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xa7c6: {
      CYCLES(0xa7c6, 0);
      /* $A7C6 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xa7c6);
                      error_handler(s_pc);
      break;
    }
    case 0xa7db: {
      CYCLES(0xa7db, 8);
      /* $A7DB LDY */ s_y = update_nz(0x03);
      /* $A7DD RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa7e1: {
      CYCLES(0xa7e1, 61);
      s_io_owed = 56; /* $A7E1 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 52; /* $A7E3 STA */ poke(0xa7de, s_a);
      /* $A7E6 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 45; /* $A7E7 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A7E9 STA */ poke_zpg(0x48, s_a);
      /* $A7EB INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 35; /* $A7EC LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 31; /* $A7EE STA */ poke(0xa7df, s_a);
      /* $A7F1 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 24; /* $A7F2 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 20; /* $A7F4 STA */ poke(0xa7e0, s_a);
      /* $A7F7 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 13; /* $A7F8 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A7FA STA */ poke_zpg(0x58, s_a);
      /* $A7FC INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 3; /* $A7FD LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A7FF STA */ poke_zpg(0x59, s_a);
      s_pc = 0xa801;
      break;
    }
    case 0xa801: {
      CYCLES(0xa801, 9);
      /* $A801 LDY */ s_y = update_nz(peek_zpg(0x48));
      /* $A803 JSR */ push16(0xa805), s_pc = 0x0f80;
      branchTarget = true;
      break;
    }
    case 0xa806: {
      switch (select_variant(s_sites_a806, 1, s_values_a806, s_bodies_a806, 2)) {
      case 830:
      CYCLES(0xa806, 5);
      // WARNING: operand self modification.
      /* $A806 LDY */ s_y = update_nz(peek(0xa807));
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      /* $A808 STY */ poke_zpg(peek(0xa809), s_y);
      s_pc = 0xa80a;
      break;
      case 1328:
      CYCLES(0xa806, 11);
      // WARNING: operand self modification.
      s_io_owed = 7; /* $A806 LDA */ s_a = update_nz(peek(peek16(0xa807)));
      /* $A809 STA */ poke_zpg(0x4e, s_a);
      s_io_owed = 0; /* $A80B LDA */ s_a = update_nz(peek(0xa7df));
      s_pc = 0xa80e;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa80a: {
      CYCLES(0xa80a, 2);
      /* $A80A LDA */ s_a = update_nz(0x20);
      s_pc = 0xa80c;
      break;
    }
    case 0xa80c: {
      CYCLES(0xa80c, 3);
      /* $A80C STA */ poke_zpg(0x4d, s_a);
      s_pc = 0xa80e;
      break;
    }
    case 0xa80e: {
      switch (select_variant(s_sites_a80e, 1, s_values_a80e, s_bodies_a80e, 2)) {
      case 1329:
      CYCLES(0xa80e, 3);
      // WARNING: operand self modification.
      /* $A80E STA */ poke_zpg(peek(0xa80f), s_a);
      s_pc = 0xa810;
      break;
      case 833:
      CYCLES(0xa80e, 2);
      // WARNING: operand self modification.
      /* $A80E LDA */ s_a = update_nz(peek(0xa80f));
      s_pc = 0xa810;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa810: {
      switch (select_variant(s_sites_a810, 1, s_values_a810, s_bodies_a810, 2)) {
      case 834:
      CYCLES(0xa810, 6);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $A810 STA */ poke(peek16_zpg(peek(0xa811)) + s_y, s_a);
      s_pc = 0xa812;
      break;
      case 1330:
      CYCLES(0xa810, 16);
      // WARNING: operand self modification.
      /* $A810 LDY */ s_y = update_nz(peek(0xa811));
      s_io_owed = 9; /* $A812 LDA */ s_a = update_nz(peek(peek16_zpg(0x58) + s_y));
      /* $A814 LDY */ s_y = update_nz(peek_zpg(0x4e));
      s_io_owed = 0; /* $A816 STA */ poke(peek16_zpg(0x40) + s_y, s_a);
      s_pc = 0xa818;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa812: {
      CYCLES(0xa812, 4);
      /* $A812 INY */ s_y = update_nz(s_y + 1);
      // WARNING: operand self modification.
      /* $A813 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xa815 + (int8_t)peek(0xa814))) : 0xa815;
      branchTarget = true;
      break;
    }
    case 0xa815: {
      CYCLES(0xa815, 5);
      /* $A815 INC */ tmp16 = 0x4d, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xa817;
      break;
    }
    case 0xa817: {
      CYCLES(0xa817, 2);
      /* $A817 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa810) : 0xa819;
      branchTarget = true;
      break;
    }
    case 0xa818: {
      CYCLES(0xa818, 7);
      /* $A818 INC */ tmp16 = 0x58, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A81A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa81e) : 0xa81c;
      branchTarget = true;
      break;
    }
    case 0xa819: {
      CYCLES(0xa819, 2);
      /* $A819 LDX */ s_x = update_nz(0x00);
      s_pc = 0xa81b;
      break;
    }
    case 0xa81b: {
      CYCLES(0xa81b, 6);
      /* $A81B JSR */ push16(0xa81d), s_pc = 0xa83a;
      branchTarget = true;
      break;
    }
    case 0xa81c: {
      CYCLES(0xa81c, 5);
      /* $A81C INC */ tmp16 = 0x59, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xa81e;
      break;
    }
    case 0xa81d: {
      CYCLES(0xa81d, 7);
      /* $A81D BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xa81d);
                      push16(0xa81f);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xa81e: {
      switch (select_variant(s_sites_a81e, 1, s_values_a81e, s_bodies_a81e, 2)) {
      case 1333:
      CYCLES(0xa81e, 12);
      /* $A81E INC */ tmp16 = 0x4e, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $A820 DEC */ tmp16 = 0x4f, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $A822 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa810) : 0xa824;
      branchTarget = true;
      break;
      case 841:
      CYCLES(0xa81e, 2);
      /* $A81E INX */ s_x = update_nz(s_x + 1);
      s_pc = 0xa81f;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa81f: {
      CYCLES(0xa81f, 4);
      // WARNING: operand self modification.
      /* $A81F CPX */ update_nz_inv_c(s_x - peek(0xa820));
      /* $A821 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa81b) : 0xa823;
      branchTarget = true;
      break;
    }
    case 0xa823: {
      CYCLES(0xa823, 2);
      /* $A823 LDX */ s_x = update_nz(0x80);
      s_pc = 0xa825;
      break;
    }
    case 0xa824: {
      CYCLES(0xa824, 11);
      /* $A824 INC */ tmp16 = 0x48, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_io_owed = 0; /* $A826 DEC */ tmp16 = 0xa7e0, poke(tmp16, update_nz(peek(tmp16) - 1));
      s_pc = 0xa829;
      break;
    }
    case 0xa825: {
      CYCLES(0xa825, 6);
      /* $A825 JSR */ push16(0xa827), s_pc = 0xa83a;
      branchTarget = true;
      break;
    }
    case 0xa827: {
      CYCLES(0xa827, 7);
      /* $A827 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xa827);
                      push16(0xa829);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xa828: {
      CYCLES(0xa828, 2);
      /* $A828 INX */ s_x = update_nz(s_x + 1);
      s_pc = 0xa829;
      break;
    }
    case 0xa829: {
      switch (select_variant(s_sites_a829, 1, s_values_a829, s_bodies_a829, 2)) {
      case 1335:
      CYCLES(0xa829, 2);
      // WARNING: operand self modification.
      /* $A829 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xa82b + (int8_t)peek(0xa82a))) : 0xa82b;
      branchTarget = true;
      break;
      case 847:
      CYCLES(0xa829, 2);
      // WARNING: operand self modification.
      /* $A829 CPX */ update_nz_inv_c(s_x - peek(0xa82a));
      s_pc = 0xa82b;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa82a: {
      CYCLES(0xa82a, 4);
      /* $A82A LDY */ s_y = update_nz(0xd0);
      /* $A82C SED */ s_status |= STATUS_D;
      s_pc = 0xa82d;
      break;
    }
    case 0xa82b: {
      switch (select_variant(s_sites_a82b, 1, s_values_a82b, s_bodies_a82b, 2)) {
      case 1337:
      CYCLES(0xa82b, 2);
      // WARNING: operand self modification.
      /* $A82B LDY */ s_y = update_nz(peek(0xa82c));
      s_pc = 0xa82d;
      break;
      case 848:
      CYCLES(0xa82b, 2);
      // WARNING: operand self modification.
      /* $A82B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xa82d + (int8_t)peek(0xa82c))) : 0xa82d;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa82d: {
      switch (select_variant(s_sites_a82d, 1, s_values_a82d, s_bodies_a82d, 2)) {
      case 1338:
      CYCLES(0xa82d, 6);
      // WARNING: operand self modification.
      /* $A82D RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 850:
      CYCLES(0xa82d, 14);
      // WARNING: operand self modification.
      s_io_owed = 8; /* $A82D INC */ tmp16 = peek16(0xa82e), poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 4; /* $A830 LDA */ s_a = update_nz(peek(0xa83f));
      /* $A833 CMP */ update_nz_inv_c(s_a - 0x40);
      /* $A835 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa819) : 0xa837;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa837: {
      CYCLES(0xa837, 3);
      /* $A837 JMP */ s_pc = 0xa849;
      branchTarget = true;
      break;
    }
    case 0xa83a: {
      CYCLES(0xa83a, 17);
      // WARNING: operand self modification.
      s_io_owed = 13; /* $A83A LDA */ s_a = update_nz(peek(peek16(0xa83b)));
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 8; /* $A83D STA */ poke(peek16(0xa83e) + s_x, s_a);
      // WARNING: performs self modification.
      s_io_owed = 2; /* $A840 INC */ tmp16 = 0xa83b, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $A843 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa848) : 0xa845;
      branchTarget = true;
      break;
    }
    case 0xa845: {
      CYCLES(0xa845, 6);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $A845 INC */ tmp16 = 0xa83c, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_pc = 0xa848;
      break;
    }
    case 0xa848: {
      CYCLES(0xa848, 6);
      /* $A848 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa849: {
      CYCLES(0xa849, 8);
      /* $A849 LDX */ s_x = update_nz(0x30);
      /* $A84B JSR */ push16(0xa84d), s_pc = 0xaa35;
      branchTarget = true;
      break;
    }
    case 0xa84e: {
      CYCLES(0xa84e, 0);
      /* $A84E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xa84e);
                      error_handler(s_pc);
      break;
    }
    case 0xa868: {
      CYCLES(0xa868, 20);
      /* $A868 LDA */ s_a = update_nz(0x00);
      /* $A86A STA */ poke_zpg(0xff, s_a);
      /* $A86C STA */ poke_zpg(0xfe, s_a);
      /* $A86E STA */ poke_zpg(0xfd, s_a);
      /* $A870 STA */ poke_zpg(0xfc, s_a);
      /* $A872 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa873: {
      CYCLES(0xa873, 2);
      /* $A873 LDY */ s_y = update_nz(0x04);
      s_pc = 0xa875;
      break;
    }
    case 0xa875: {
      CYCLES(0xa875, 14);
      s_io_owed = 9; /* $A875 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      s_io_owed = 4; /* $A877 STA */ poke(0x00f7 + s_y, s_a);
      /* $A87A DEY */ s_y = update_nz(s_y - 1);
      /* $A87B BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xa875) : 0xa87d;
      branchTarget = true;
      break;
    }
    case 0xa87d: {
      CYCLES(0xa87d, 6);
      /* $A87D RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa87e: {
      CYCLES(0xa87e, 6);
      /* $A87E JSR */ push16(0xa880), s_pc = 0xa873;
      branchTarget = true;
      break;
    }
    case 0xa881: {
      CYCLES(0xa881, 35);
      /* $A881 CLC */ s_status &= ~STATUS_C;
      /* $A882 LDA */ s_a = update_nz(peek_zpg(0xf7));
      /* $A884 ADC */ tmp = peek_zpg(0xfb), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A886 STA */ poke_zpg(0xf7, s_a);
      /* $A888 LDA */ s_a = update_nz(peek_zpg(0xf6));
      /* $A88A ADC */ tmp = peek_zpg(0xfa), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A88C STA */ poke_zpg(0xf6, s_a);
      /* $A88E LDA */ s_a = update_nz(peek_zpg(0xf5));
      /* $A890 ADC */ tmp = peek_zpg(0xf9), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A892 STA */ poke_zpg(0xf5, s_a);
      /* $A894 LDA */ s_a = update_nz(peek_zpg(0xf4));
      /* $A896 ADC */ tmp = peek_zpg(0xf8), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0xa898;
      break;
    }
    case 0xa898: {
      switch (select_variant(s_sites_a898, 1, s_values_a898, s_bodies_a898, 2)) {
      case 1361:
      CYCLES(0xa898, 3);
      // WARNING: operand self modification.
      /* $A898 STA */ poke_zpg(peek(0xa899), s_a);
      s_pc = 0xa89a;
      break;
      case 860:
      CYCLES(0xa898, 5);
      // WARNING: operand self modification.
      /* $A898 LDA */ s_a = update_nz(peek(0xa899));
      // WARNING: operand self modification.
      /* $A89A STA */ poke_zpg(peek(0xa89b), s_a);
      s_pc = 0xa89c;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa89a: {
      CYCLES(0xa89a, 8);
      // WARNING: operand self modification.
      /* $A89A LDY */ s_y = update_nz(peek(0xa89b));
      // WARNING: operand self modification.
      /* $A89C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa89c: {
      CYCLES(0xa89c, 5);
      // WARNING: operand self modification.
      /* $A89C LDA */ s_a = update_nz(peek(0xa89d));
      /* $A89E STA */ poke_zpg(0x4d, s_a);
      s_pc = 0xa8a0;
      break;
    }
    case 0xa89d: {
      CYCLES(0xa89d, 6);
      /* $A89D JSR */ push16(0xa89f), s_pc = 0xa873;
      branchTarget = true;
      break;
    }
    case 0xa89f: {
      CYCLES(0xa89f, 7);
      /* $A89F BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xa89f);
                      push16(0xa8a1);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xa8a0: {
      switch (select_variant(s_sites_a8a0, 1, s_values_a8a0, s_bodies_a8a0, 2)) {
      case 1339:
      CYCLES(0xa8a0, 2);
      // WARNING: operand self modification.
      /* $A8A0 SEC */ s_status |= STATUS_C;
      s_pc = 0xa8a1;
      break;
      case 864:
      CYCLES(0xa8a0, 2);
      // WARNING: operand self modification.
      /* $A8A0 LDY */ s_y = update_nz(peek(0xa8a1));
      s_pc = 0xa8a2;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa8a1: {
      CYCLES(0xa8a1, 3);
      /* $A8A1 LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_pc = 0xa8a3;
      break;
    }
    case 0xa8a2: {
      CYCLES(0xa8a2, 2);
      /* $A8A2 LDA */ s_a = update_nz(0x00);
      s_pc = 0xa8a4;
      break;
    }
    case 0xa8a3: {
      CYCLES(0xa8a3, 3);
      /* $A8A3 SBC */ tmp = peek_zpg(0xfb), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_pc = 0xa8a5;
      break;
    }
    case 0xa8a4: {
      CYCLES(0xa8a4, 6);
      s_io_owed = 0; /* $A8A4 STA */ poke(peek16_zpg(0x4c) + s_y, s_a);
      s_pc = 0xa8a6;
      break;
    }
    case 0xa8a5: {
      CYCLES(0xa8a5, 3);
      /* $A8A5 STA */ poke_zpg(0xf7, s_a);
      s_pc = 0xa8a7;
      break;
    }
    case 0xa8a6: {
      CYCLES(0xa8a6, 2);
      /* $A8A6 INY */ s_y = update_nz(s_y + 1);
      s_pc = 0xa8a7;
      break;
    }
    case 0xa8a7: {
      switch (select_variant(s_sites_a8a7, 1, s_values_a8a7, s_bodies_a8a7, 2)) {
      case 1343:
      CYCLES(0xa8a7, 3);
      // WARNING: operand self modification.
      /* $A8A7 LDA */ s_a = update_nz(peek_zpg(peek(0xa8a8)));
      s_pc = 0xa8a9;
      break;
      case 871:
      CYCLES(0xa8a7, 2);
      // WARNING: operand self modification.
      /* $A8A7 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xa8a9 + (int8_t)peek(0xa8a8))) : 0xa8a9;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa8a8: {
      CYCLES(0xa8a8, 11);
      s_io_owed = 7; /* $A8A8 SBC */ tmp = peek(0x4de6 + s_y), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      // WARNING: operand self modification.
      /* $A8AB LDA */ s_a = update_nz(peek_zpg(peek(0xa8ac)));
      // WARNING: operand self modification.
      /* $A8AD CMP */ update_nz_inv_c(s_a - peek(0xa8ae));
      // WARNING: operand self modification.
      /* $A8AF BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xa8b1 + (int8_t)peek(0xa8b0))) : 0xa8b1;
      branchTarget = true;
      break;
    }
    case 0xa8a9: {
      switch (select_variant(s_sites_a8a9, 1, s_values_a8a9, s_bodies_a8a9, 2)) {
      case 1344:
      CYCLES(0xa8a9, 6);
      // WARNING: operand self modification.
      /* $A8A9 SBC */ tmp = peek_zpg(peek(0xa8aa)), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      // WARNING: operand self modification.
      /* $A8AB STA */ poke_zpg(peek(0xa8ac), s_a);
      s_pc = 0xa8ad;
      break;
      case 873:
      CYCLES(0xa8a9, 5);
      // WARNING: operand self modification.
      /* $A8A9 INC */ tmp16 = peek(0xa8aa), poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xa8ab;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa8ab: {
      CYCLES(0xa8ab, 7);
      // WARNING: operand self modification.
      /* $A8AB LDA */ s_a = update_nz(peek_zpg(peek(0xa8ac)));
      // WARNING: operand self modification.
      /* $A8AD CMP */ update_nz_inv_c(s_a - peek(0xa8ae));
      // WARNING: operand self modification.
      /* $A8AF BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xa8b1 + (int8_t)peek(0xa8b0))) : 0xa8b1;
      branchTarget = true;
      break;
    }
    case 0xa8ad: {
      CYCLES(0xa8ad, 6);
      // WARNING: operand self modification.
      /* $A8AD LDA */ s_a = update_nz(peek_zpg(peek(0xa8ae)));
      // WARNING: operand self modification.
      /* $A8AF SBC */ tmp = peek_zpg(peek(0xa8b0)), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_pc = 0xa8b1;
      break;
    }
    case 0xa8b1: {
      switch (select_variant(s_sites_a8b1, 1, s_values_a8b1, s_bodies_a8b1, 2)) {
      case 875:
      CYCLES(0xa8b1, 6);
      /* $A8B1 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 1346:
      CYCLES(0xa8b1, 20);
      /* $A8B1 STA */ poke_zpg(0xf5, s_a);
      /* $A8B3 LDA */ s_a = update_nz(peek_zpg(0xf4));
      /* $A8B5 SBC */ tmp = peek_zpg(0xf8), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $A8B7 STA */ poke_zpg(0xf4, s_a);
      /* $A8B9 LDY */ s_y = update_nz(0x05);
      /* $A8BB RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa8bc: {
      CYCLES(0xa8bc, 6);
      /* $A8BC JSR */ push16(0xa8be), s_pc = 0xa873;
      branchTarget = true;
      break;
    }
    case 0xa8bf: {
      CYCLES(0xa8bf, 6);
      /* $A8BF JSR */ push16(0xa8c1), s_pc = 0xa868;
      branchTarget = true;
      break;
    }
    case 0xa8c2: {
      CYCLES(0xa8c2, 2);
      /* $A8C2 LDY */ s_y = update_nz(0x1f);
      s_pc = 0xa8c4;
      break;
    }
    case 0xa8c4: {
      CYCLES(0xa8c4, 22);
      // WARNING: performs self modification.
      /* $A8C4 LSR */ tmp16 = 0xf8, tmp = peek_zpg(tmp16), set_c_to_bit0(tmp), poke_zpg(tmp16, update_nz(tmp >> 1));
      /* $A8C6 ROR */ tmp16 = 0xf9, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp >> 1) | ((s_status & STATUS_C) << 7))), set_c_to_bit0(tmp);
      /* $A8C8 ROR */ tmp16 = 0xfa, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp >> 1) | ((s_status & STATUS_C) << 7))), set_c_to_bit0(tmp);
      /* $A8CA ROR */ tmp16 = 0xfb, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp >> 1) | ((s_status & STATUS_C) << 7))), set_c_to_bit0(tmp);
      /* $A8CC BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xa8e7) : 0xa8ce;
      branchTarget = true;
      break;
    }
    case 0xa8ce: {
      CYCLES(0xa8ce, 38);
      /* $A8CE CLC */ s_status &= ~STATUS_C;
      /* $A8CF LDA */ s_a = update_nz(peek_zpg(0xff));
      /* $A8D1 ADC */ tmp = peek_zpg(0xf7), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A8D3 STA */ poke_zpg(0xff, s_a);
      /* $A8D5 LDA */ s_a = update_nz(peek_zpg(0xfe));
      /* $A8D7 ADC */ tmp = peek_zpg(0xf6), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A8D9 STA */ poke_zpg(0xfe, s_a);
      /* $A8DB LDA */ s_a = update_nz(peek_zpg(0xfd));
      /* $A8DD ADC */ tmp = peek_zpg(0xf5), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A8DF STA */ poke_zpg(0xfd, s_a);
      /* $A8E1 LDA */ s_a = update_nz(peek_zpg(0xfc));
      /* $A8E3 ADC */ tmp = peek_zpg(0xf4), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $A8E5 STA */ poke_zpg(0xfc, s_a);
      s_pc = 0xa8e7;
      break;
    }
    case 0xa8e7: {
      CYCLES(0xa8e7, 24);
      /* $A8E7 ASL */ tmp16 = 0xf7, poke_zpg(tmp16, update_nzc(peek_zpg(tmp16) << 1));
      /* $A8E9 ROL */ tmp16 = 0xf6, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A8EB ROL */ tmp16 = 0xf5, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A8ED ROL */ tmp16 = 0xf4, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A8EF DEY */ s_y = update_nz(s_y - 1);
      /* $A8F0 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa8c4) : 0xa8f2;
      branchTarget = true;
      break;
    }
    case 0xa8f2: {
      CYCLES(0xa8f2, 2);
      /* $A8F2 LDX */ s_x = update_nz(0x03);
      s_pc = 0xa8f4;
      break;
    }
    case 0xa8f4: {
      CYCLES(0xa8f4, 12);
      /* $A8F4 LDA */ s_a = update_nz(peek_zpg((uint8_t)(0xfc + s_x)));
      /* $A8F6 STA */ poke_zpg((uint8_t)(0xf4 + s_x), s_a);
      /* $A8F8 DEX */ s_x = update_nz(s_x - 1);
      /* $A8F9 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa8f4) : 0xa8fb;
      branchTarget = true;
      break;
    }
    case 0xa8fb: {
      CYCLES(0xa8fb, 8);
      /* $A8FB LDY */ s_y = update_nz(0x05);
      /* $A8FD RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa8fe: {
      CYCLES(0xa8fe, 6);
      /* $A8FE JSR */ push16(0xa900), s_pc = 0xa873;
      branchTarget = true;
      break;
    }
    case 0xa901: {
      CYCLES(0xa901, 6);
      /* $A901 JSR */ push16(0xa903), s_pc = 0xa868;
      branchTarget = true;
      break;
    }
    case 0xa904: {
      CYCLES(0xa904, 4);
      /* $A904 LDY */ s_y = update_nz(0x20);
      /* $A906 CLC */ s_status &= ~STATUS_C;
      s_pc = 0xa907;
      break;
    }
    case 0xa907: {
      CYCLES(0xa907, 24);
      /* $A907 ROL */ tmp16 = 0xf7, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A909 ROL */ tmp16 = 0xf6, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A90B ROL */ tmp16 = 0xf5, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A90D ROL */ tmp16 = 0xf4, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A90F DEY */ s_y = update_nz(s_y - 1);
      /* $A910 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xa948) : 0xa912;
      branchTarget = true;
      break;
    }
    case 0xa912: {
      CYCLES(0xa912, 60);
      /* $A912 ROL */ tmp16 = 0xff, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A914 ROL */ tmp16 = 0xfe, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A916 ROL */ tmp16 = 0xfd, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A918 ROL */ tmp16 = 0xfc, tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      /* $A91A SEC */ s_status |= STATUS_C;
      /* $A91B LDA */ s_a = update_nz(peek_zpg(0xff));
      /* $A91D SBC */ tmp = peek_zpg(0xfb), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $A91F STA */ poke_zpg(0xdf, s_a);
      /* $A921 LDA */ s_a = update_nz(peek_zpg(0xfe));
      /* $A923 SBC */ tmp = peek_zpg(0xfa), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $A925 STA */ poke_zpg(0xde, s_a);
      /* $A927 LDA */ s_a = update_nz(peek_zpg(0xfd));
      /* $A929 SBC */ tmp = peek_zpg(0xf9), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $A92B STA */ poke_zpg(0xdd, s_a);
      /* $A92D LDA */ s_a = update_nz(peek_zpg(0xfc));
      /* $A92F SBC */ tmp = peek_zpg(0xf8), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $A931 STA */ poke_zpg(0xdc, s_a);
      /* $A933 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xa907) : 0xa935;
      branchTarget = true;
      break;
    }
    case 0xa935: {
      CYCLES(0xa935, 28);
      /* $A935 LDA */ s_a = update_nz(peek_zpg(0xdf));
      /* $A937 STA */ poke_zpg(0xff, s_a);
      /* $A939 LDA */ s_a = update_nz(peek_zpg(0xde));
      /* $A93B STA */ poke_zpg(0xfe, s_a);
      /* $A93D LDA */ s_a = update_nz(peek_zpg(0xdd));
      /* $A93F STA */ poke_zpg(0xfd, s_a);
      /* $A941 LDA */ s_a = update_nz(peek_zpg(0xdc));
      /* $A943 STA */ poke_zpg(0xfc, s_a);
      /* $A945 SEC */ s_status |= STATUS_C;
      /* $A946 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xa907) : 0xa948;
      branchTarget = true;
      break;
    }
    case 0xa948: {
      CYCLES(0xa948, 8);
      /* $A948 LDY */ s_y = update_nz(0x05);
      /* $A94A RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa955: {
      CYCLES(0xa955, 35);
      s_io_owed = 30; /* $A955 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A957 STA */ poke_zpg(0xc0, s_a);
      /* $A959 INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 20; /* $A95A LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A95C STA */ poke_zpg(0xc1, s_a);
      /* $A95E INY */ s_y = update_nz(s_y + 1);
      s_io_owed = 10; /* $A95F LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A961 TAY */ s_y = update_nz(s_a);
      /* $A962 LDX */ s_x = update_nz(0x03);
      /* $A964 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa965: {
      CYCLES(0xa965, 4);
      /* $A965 LDX */ s_x = update_nz(0x03);
      /* $A967 LDA */ s_a = update_nz(0x00);
      s_pc = 0xa969;
      break;
    }
    case 0xa969: {
      CYCLES(0xa969, 8);
      /* $A969 STA */ poke_zpg((uint8_t)(0xf4 + s_x), s_a);
      /* $A96B DEX */ s_x = update_nz(s_x - 1);
      /* $A96C BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa969) : 0xa96e;
      branchTarget = true;
      break;
    }
    case 0xa96e: {
      CYCLES(0xa96e, 6);
      // WARNING: operand self modification.
      /* $A96E JSR */ push16(0xa970), s_pc = peek16(0xa96f);
      branchTarget = true;
      break;
    }
    case 0xa970: {
      switch (select_variant(s_sites_a970, 1, s_values_a970, s_bodies_a970, 2)) {
      case 1347:
      CYCLES(0xa970, 2);
      /* $A970 LDA */ s_a = update_nz(0xb1);
      s_pc = 0xa972;
      break;
      case 1321:
      CYCLES(0xa970, 6);
      s_io_owed = 0; /* $A970 INC */ tmp16 = 0xac60, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_pc = 0xa973;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa971: {
      switch (select_variant(s_sites_a971, 1, s_values_a971, s_bodies_a971, 2)) {
      case 1322:
      CYCLES(0xa971, 6);
      /* $A971 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
      case 1350:
      CYCLES(0xa971, 5);
      s_io_owed = 0; /* $A971 LDA */ s_a = update_nz(peek(peek16_zpg(0xc0) + s_y));
      s_pc = 0xa973;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa972: {
      switch (select_variant(s_sites_a972, 1, s_values_a972, s_bodies_a972, 2)) {
      case 898:
      CYCLES(0xa972, 7);
      /* $A972 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xa972);
                      push16(0xa974);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 1348:
      CYCLES(0xa972, 2);
      /* $A972 CPY */ update_nz_inv_c(s_y - 0x95);
      s_pc = 0xa974;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa973: {
      switch (select_variant(s_sites_a973, 1, s_values_a973, s_bodies_a973, 2)) {
      case 1351:
      CYCLES(0xa973, 4);
      // WARNING: operand self modification.
      /* $A973 STA */ poke_zpg((uint8_t)(peek(0xa974) + s_x), s_a);
      s_pc = 0xa975;
      break;
      case 899:
      CYCLES(0xa973, 8);
      // WARNING: operand self modification.
      s_io_owed = 4; /* $A973 LDA */ s_a = update_nz(peek(peek16(0xa974)));
      // WARNING: operand self modification.
      s_io_owed = 0; /* $A976 CMP */ update_nz_inv_c(s_a - peek(peek16(0xa977)));
      s_pc = 0xa979;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa974: {
      CYCLES(0xa974, 6);
      /* $A974 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa975: {
      CYCLES(0xa975, 6);
      /* $A975 DEX */ s_x = update_nz(s_x - 1);
      // WARNING: operand self modification.
      /* $A976 DEY */ s_y = update_nz(s_y - 1);
      /* $A977 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa971) : 0xa979;
      branchTarget = true;
      break;
    }
    case 0xa979: {
      switch (select_variant(s_sites_a979, 1, s_values_a979, s_bodies_a979, 2)) {
      case 1353:
      CYCLES(0xa979, 2);
      // WARNING: operand self modification.
      /* $A979 LDY */ s_y = update_nz(peek(0xa97a));
      s_pc = 0xa97b;
      break;
      case 900:
      CYCLES(0xa979, 2);
      // WARNING: operand self modification.
      /* $A979 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xa97b + (int8_t)peek(0xa97a))) : 0xa97b;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa97b: {
      CYCLES(0xa97b, 6);
      /* $A97B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa97c: {
      switch (select_variant(s_sites_a97c, 1, s_values_a97c, s_bodies_a97c, 2)) {
      case 1354:
      CYCLES(0xa97c, 4);
      // WARNING: operand self modification.
      /* $A97C LDX */ s_x = update_nz(peek(0xa97d));
      // WARNING: operand self modification.
      /* $A97E LDA */ s_a = update_nz(peek(0xa97f));
      s_pc = 0xa980;
      break;
      case 903:
      CYCLES(0xa97c, 6);
      // WARNING: operand self modification.
      /* $A97C LDA */ s_a = update_nz(peek(0xa97d));
      // WARNING: operand self modification.
      s_io_owed = 0; /* $A97E STA */ poke(peek16(0xa97f), s_a);
      s_pc = 0xa981;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xa980: {
      CYCLES(0xa980, 6);
      /* $A980 STA */ poke_zpg((uint8_t)(0xf8 + s_x), s_a);
      /* $A982 DEX */ s_x = update_nz(s_x - 1);
      s_pc = 0xa983;
      break;
    }
    case 0xa981: {
      CYCLES(0xa981, 12);
      s_io_owed = 6; /* $A981 INC */ tmp16 = 0xac61, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $A984 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa983: {
      CYCLES(0xa983, 2);
      /* $A983 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa980) : 0xa985;
      branchTarget = true;
      break;
    }
    case 0xa985: {
      CYCLES(0xa985, 6);
      /* $A985 JSR */ push16(0xa987), s_pc = 0xa955;
      branchTarget = true;
      break;
    }
    case 0xa988: {
      CYCLES(0xa988, 15);
      s_io_owed = 10; /* $A988 LDA */ s_a = update_nz(peek(peek16_zpg(0xc0) + s_y));
      // WARNING: performs self modification.
      /* $A98A STA */ poke_zpg((uint8_t)(0xf8 + s_x), s_a);
      /* $A98C DEX */ s_x = update_nz(s_x - 1);
      /* $A98D DEY */ s_y = update_nz(s_y - 1);
      /* $A98E BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa988) : 0xa990;
      branchTarget = true;
      break;
    }
    case 0xa990: {
      CYCLES(0xa990, 33);
      /* $A990 LDY */ s_y = update_nz(0x04);
      s_io_owed = 26; /* $A992 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $A994 ASL */ s_a = update_nzc(s_a << 1);
      /* $A995 TAX */ s_x = update_nz(s_a);
      s_io_owed = 18; /* $A996 LDA */ s_a = update_nz(peek(0xa94d + s_x));
      s_io_owed = 14; /* $A999 STA */ poke(0xa94b, s_a);
      s_io_owed = 10; /* $A99C LDA */ s_a = update_nz(peek(0xa94e + s_x));
      s_io_owed = 6; /* $A99F STA */ poke(0xa94c, s_a);
      /* $A9A2 JSR */ push16(0xa9a4), s_pc = 0xa9a8;
      branchTarget = true;
      break;
    }
    case 0xa9a5: {
      CYCLES(0xa9a5, 8);
      /* $A9A5 LDY */ s_y = update_nz(0x05);
      /* $A9A7 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa9a8: {
      CYCLES(0xa9a8, 5);
      /* $A9A8 JMP */ s_pc = peek16(0xa94b);
      branchTarget = true;
      break;
    }
    case 0xa9ab: {
      CYCLES(0xa9ab, 6);
      /* $A9AB JSR */ push16(0xa9ad), s_pc = 0xa955;
      branchTarget = true;
      break;
    }
    case 0xa9ae: {
      CYCLES(0xa9ae, 16);
      /* $A9AE LDA */ s_a = update_nz(peek_zpg((uint8_t)(0xf4 + s_x)));
      s_io_owed = 6; /* $A9B0 STA */ poke(peek16_zpg(0xc0) + s_y, s_a);
      /* $A9B2 DEX */ s_x = update_nz(s_x - 1);
      /* $A9B3 DEY */ s_y = update_nz(s_y - 1);
      /* $A9B4 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xa9ae) : 0xa9b6;
      branchTarget = true;
      break;
    }
    case 0xa9b6: {
      CYCLES(0xa9b6, 8);
      /* $A9B6 LDY */ s_y = update_nz(0x04);
      /* $A9B8 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xa9c5: {
      CYCLES(0xa9c5, 93);
      s_io_owed = 87; /* $A9C5 INC */ tmp16 = 0xa9bd, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 83; /* $A9C8 LDA */ s_a = update_nz(peek(0xa9ba));
      s_io_owed = 79; /* $A9CB STA */ poke(0xa9be, s_a);
      s_io_owed = 75; /* $A9CE LDA */ s_a = update_nz(peek(0xa9bb));
      s_io_owed = 71; /* $A9D1 STA */ poke(0xa9bf, s_a);
      s_io_owed = 67; /* $A9D4 LDA */ s_a = update_nz(peek(0xa9bc));
      s_io_owed = 63; /* $A9D7 STA */ poke(0xa9c0, s_a);
      s_io_owed = 59; /* $A9DA LDA */ s_a = update_nz(peek(0xa9bc));
      /* $A9DD ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      s_io_owed = 53; /* $A9DE EOR */ s_a = update_nz(s_a ^ peek(0xa9bd));
      s_io_owed = 49; /* $A9E1 STA */ poke(0xa9bc, s_a);
      s_io_owed = 45; /* $A9E4 LDA */ s_a = update_nz(peek(0xa9bb));
      /* $A9E7 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      s_io_owed = 39; /* $A9E8 SBC */ tmp = peek(0xa9c0), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      s_io_owed = 35; /* $A9EB STA */ poke(0xa9bb, s_a);
      s_io_owed = 31; /* $A9EE LDA */ s_a = update_nz(peek(0xa9ba));
      /* $A9F1 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      s_io_owed = 25; /* $A9F2 EOR */ s_a = update_nz(s_a ^ peek(0xa9bf));
      s_io_owed = 21; /* $A9F5 STA */ poke(0xa9ba, s_a);
      s_io_owed = 17; /* $A9F8 LDA */ s_a = update_nz(peek(0xa9b9));
      /* $A9FB ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      s_io_owed = 11; /* $A9FC ADC */ tmp = peek(0xa9be), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 7; /* $A9FF STA */ poke(0xa9b9, s_a);
      /* $AA02 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xaa02);
                      push16(0xaa04);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xaa04: {
      CYCLES(0xaa04, 0);
      /* $AA04 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaa04);
                      error_handler(s_pc);
      break;
    }
    case 0xaa1f: {
      CYCLES(0xaa1f, 6);
      /* $AA1F JSR */ push16(0xaa21), s_pc = 0xa8bc;
      branchTarget = true;
      break;
    }
    case 0xaa22: {
      CYCLES(0xaa22, 7);
      /* $AA22 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xaa22);
                      push16(0xaa24);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xaa24: {
      CYCLES(0xaa24, 0);
      /* $AA24 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaa24);
                      error_handler(s_pc);
      break;
    }
    case 0xaa29: {
      CYCLES(0xaa29, 8);
      /* $AA29 LDY */ s_y = update_nz(0x05);
      /* $AA2B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xaa2c: {
      CYCLES(0xaa2c, 7);
      s_io_owed = 2; /* $AA2C LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $AA2E BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xaa33) : 0xaa30;
      branchTarget = true;
      break;
    }
    case 0xaa30: {
      CYCLES(0xaa30, 3);
      /* $AA30 JMP */ s_pc = 0xabff;
      branchTarget = true;
      break;
    }
    case 0xaa33: {
      CYCLES(0xaa33, 7);
      /* $AA33 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xaa33);
                      push16(0xaa35);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xaa35: {
      CYCLES(0xaa35, 17);
      /* $AA35 LDA */ s_a = update_nz(peek_zpg(0x48));
      /* $AA37 PHA */ push8(s_a);
      /* $AA38 TYA */ s_a = update_nz(s_y);
      /* $AA39 PHA */ push8(s_a);
      /* $AA3A JSR */ push16(0xaa3c), s_pc = 0xaa99;
      branchTarget = true;
      break;
    }
    case 0xaa3d: {
      CYCLES(0xaa3d, 16);
      /* $AA3D PLA */ s_a = update_nz(pop8());
      /* $AA3E STA */ poke_zpg(0x46, s_a);
      /* $AA40 PLA */ s_a = update_nz(pop8());
      /* $AA41 STA */ poke_zpg(0x47, s_a);
      /* $AA43 LDY */ s_y = update_nz(0x04);
      s_pc = 0xaa45;
      break;
    }
    case 0xaa45: {
      CYCLES(0xaa45, 9);
      s_io_owed = 4; /* $AA45 LDA */ s_a = update_nz(peek(peek16_zpg(0x46) + s_y));
      /* $AA47 INY */ s_y = update_nz(s_y + 1);
      /* $AA48 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xaa4c) : 0xaa4a;
      branchTarget = true;
      break;
    }
    case 0xaa4a: {
      CYCLES(0xaa4a, 0);
      /* $AA4A ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaa4a);
                      error_handler(s_pc);
      break;
    }
    case 0xaa4c: {
      CYCLES(0xaa4c, 25);
      /* $AA4C TAX */ s_x = update_nz(s_a);
      s_io_owed = 19; /* $AA4D LDA */ s_a = update_nz(peek(0xaa60 + s_x));
      /* $AA50 CLC */ s_status &= ~STATUS_C;
      /* $AA51 ADC */ tmp = 0x72, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: performs self modification.
      s_io_owed = 11; /* $AA53 STA */ poke(0xaa5e, s_a);
      /* $AA56 LDA */ s_a = update_nz(0xaa);
      /* $AA58 ADC */ tmp = 0x00, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      // WARNING: performs self modification.
      s_io_owed = 3; /* $AA5A STA */ poke(0xaa5f, s_a);
      // WARNING: operand self modification.
      /* $AA5D JMP */ s_pc = peek16(0xaa5e);
      branchTarget = true;
      break;
    }
    case 0xaa6e: {
      CYCLES(0xaa6e, 0);
      /* $AA6E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaa6e);
                      error_handler(s_pc);
      break;
    }
    case 0xaa72: {
      CYCLES(0xaa72, 6);
      /* $AA72 JSR */ push16(0xaa74), s_pc = 0xaa82;
      branchTarget = true;
      break;
    }
    case 0xaa75: {
      CYCLES(0xaa75, 17);
      /* $AA75 LDA */ s_a = update_nz(peek_zpg(0x42));
      /* $AA77 STA */ poke_zpg(0x46, s_a);
      /* $AA79 LDA */ s_a = update_nz(peek_zpg(0x43));
      /* $AA7B STA */ poke_zpg(0x47, s_a);
      /* $AA7D LDY */ s_y = update_nz(0x00);
      /* $AA7F JMP */ s_pc = 0xaa45;
      branchTarget = true;
      break;
    }
    case 0xaa82: {
      CYCLES(0xaa82, 11);
      s_io_owed = 6; /* $AA82 LDA */ s_a = update_nz(peek(peek16_zpg(0x46) + s_y));
      /* $AA84 EOR */ s_a = update_nz(s_a ^ 0x03);
      /* $AA86 INY */ s_y = update_nz(s_y + 1);
      /* $AA87 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xaa8b) : 0xaa89;
      branchTarget = true;
      break;
    }
    case 0xaa89: {
      CYCLES(0xaa89, 0);
      /* $AA89 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaa89);
                      error_handler(s_pc);
      break;
    }
    case 0xaa8b: {
      CYCLES(0xaa8b, 12);
      /* $AA8B STA */ poke_zpg(0x42, s_a);
      s_io_owed = 4; /* $AA8D LDA */ s_a = update_nz(peek(peek16_zpg(0x46) + s_y));
      /* $AA8F INY */ s_y = update_nz(s_y + 1);
      /* $AA90 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xaa94) : 0xaa92;
      branchTarget = true;
      break;
    }
    case 0xaa92: {
      CYCLES(0xaa92, 0);
      /* $AA92 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaa92);
                      error_handler(s_pc);
      break;
    }
    case 0xaa94: {
      CYCLES(0xaa94, 11);
      /* $AA94 EOR */ s_a = update_nz(s_a ^ 0xd9);
      /* $AA96 STA */ poke_zpg(0x43, s_a);
      /* $AA98 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xaa99: {
      CYCLES(0xaa99, 35);
      /* $AA99 PLA */ s_a = update_nz(pop8());
      /* $AA9A STA */ poke_zpg(0x42, s_a);
      /* $AA9C PLA */ s_a = update_nz(pop8());
      /* $AA9D STA */ poke_zpg(0x43, s_a);
      /* $AA9F PLA */ s_a = update_nz(pop8());
      /* $AAA0 STA */ poke_zpg(0x46, s_a);
      /* $AAA2 PLA */ s_a = update_nz(pop8());
      /* $AAA3 STA */ poke_zpg(0x46, s_a);
      /* $AAA5 INC */ tmp16 = 0x42, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $AAA7 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xaaab) : 0xaaa9;
      branchTarget = true;
      break;
    }
    case 0xaaa9: {
      CYCLES(0xaaa9, 0);
      /* $AAA9 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaaa9);
                      error_handler(s_pc);
      break;
    }
    case 0xaaab: {
      CYCLES(0xaaab, 5);
      /* $AAAB JMP */ s_pc = peek16(0x0042);
      branchTarget = true;
      break;
    }
    case 0xaaae: {
      CYCLES(0xaaae, 6);
      // WARNING: operand self modification.
      /* $AAAE JSR */ push16(0xaab0), s_pc = peek16(0xaaaf);
      branchTarget = true;
      break;
    }
    case 0xaaaf: {
      CYCLES(0xaaaf, 2);
      /* $AAAF LDX */ s_x = update_nz(0x03);
      s_pc = 0xaab1;
      break;
    }
    case 0xaab1: {
      switch (select_variant(s_sites_aab1, 1, s_values_aab1, s_bodies_aab1, 2)) {
      case 940:
      CYCLES(0xaab1, 14);
      /* $AAB1 TYA */ s_a = update_nz(s_y);
      /* $AAB2 PHA */ push8(s_a);
      // WARNING: operand self modification.
      /* $AAB3 LDA */ s_a = update_nz(peek_zpg(peek(0xaab4)));
      // WARNING: operand self modification.
      /* $AAB5 JSR */ push16(0xaab7), s_pc = peek16(0xaab6);
      branchTarget = true;
      break;
      case 1367:
      CYCLES(0xaab1, 7);
      /* $AAB1 LDY */ s_y = update_nz(0x3a);
      // WARNING: operand self modification.
      /* $AAB3 LDA */ s_a = update_nz(peek_zpg(peek(0xaab4)));
      // WARNING: operand self modification.
      /* $AAB5 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xaab7 + (int8_t)peek(0xaab6))) : 0xaab7;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaab7: {
      CYCLES(0xaab7, 2);
      /* $AAB7 TAX */ s_x = update_nz(s_a);
      s_pc = 0xaab8;
      break;
    }
    case 0xaab8: {
      CYCLES(0xaab8, 3);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      /* $AAB8 STA */ poke_zpg(peek(0xaab9), s_a);
      s_pc = 0xaaba;
      break;
    }
    case 0xaab9: {
      switch (select_variant(s_sites_aab9, 1, s_values_aab9, s_bodies_aab9, 2)) {
      case 1294:
      CYCLES(0xaab9, 7);
      /* $AAB9 PHA */ push8(s_a);
      /* $AABA PLA */ s_a = update_nz(pop8());
      s_pc = 0xaabb;
      break;
      case 1372:
      CYCLES(0xaab9, 4);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $AAB9 STX */ poke(0xaac8, s_x);
      s_pc = 0xaabc;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaaba: {
      switch (select_variant(s_sites_aaba, 1, s_values_aaba, s_bodies_aaba, 2)) {
      case 1292:
      CYCLES(0xaaba, 4);
      /* $AABA PLA */ s_a = update_nz(pop8());
      s_pc = 0xaabb;
      break;
      case 1369:
      CYCLES(0xaaba, 2);
      /* $AABA INY */ s_y = update_nz(s_y + 1);
      s_pc = 0xaabb;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaabb: {
      switch (select_variant(s_sites_aabb, 1, s_values_aabb, s_bodies_aabb, 2)) {
      case 1293:
      CYCLES(0xaabb, 2);
      /* $AABB TAY */ s_y = update_nz(s_a);
      s_pc = 0xaabc;
      break;
      case 1370:
      CYCLES(0xaabb, 2);
      /* $AABB TAX */ s_x = update_nz(s_a);
      s_pc = 0xaabc;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaabc: {
      switch (select_variant(s_sites_aabc, 1, s_values_aabc, s_bodies_aabc, 2)) {
      case 945:
      CYCLES(0xaabc, 3);
      // WARNING: operand self modification.
      /* $AABC JMP */ s_pc = peek16(0xaabd);
      branchTarget = true;
      break;
      case 1371:
      CYCLES(0xaabc, 4);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $AABC STY */ poke(peek16(0xaabd), s_y);
      s_pc = 0xaabf;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaabd: {
      CYCLES(0xaabd, 3);
      /* $AABD EOR */ s_a = update_nz(s_a ^ peek_zpg(0xaa));
      s_pc = 0xaabf;
      break;
    }
    case 0xaabf: {
      switch (select_variant(s_sites_aabf, 1, s_values_aabf, s_bodies_aabf, 2)) {
      case 1373:
      CYCLES(0xaabf, 7);
      // WARNING: operand self modification.
      /* $AABF BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xaabf);
                      push16(0xaac1);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 947:
      CYCLES(0xaabf, 6);
      // WARNING: operand self modification.
      /* $AABF JSR */ push16(0xaac1), s_pc = peek16(0xaac0);
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaac1: {
      CYCLES(0xaac1, 2);
      /* $AAC1 TAX */ s_x = update_nz(s_a);
      s_pc = 0xaac2;
      break;
    }
    case 0xaac2: {
      CYCLES(0xaac2, 5);
      /* $AAC2 JMP */ s_pc = peek16(0x0042);
      branchTarget = true;
      break;
    }
    case 0xaac5: {
      CYCLES(0xaac5, 6);
      /* $AAC5 JSR */ push16(0xaac7), s_pc = 0xaa82;
      branchTarget = true;
      break;
    }
    case 0xaac8: {
      CYCLES(0xaac8, 5);
      /* $AAC8 LDA */ s_a = update_nz(peek_zpg(0x48));
      // WARNING: operand self modification.
      /* $AACA BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xaacc + (int8_t)peek(0xaacb))) : 0xaacc;
      branchTarget = true;
      break;
    }
    case 0xaacb: {
      switch (select_variant(s_sites_aacb, 1, s_values_aacb, s_bodies_aacb, 2)) {
      case 1375:
      CYCLES(0xaacb, 2);
      /* $AACB LDX */ s_x = update_nz(0x36);
      s_pc = 0xaacd;
      break;
      case 1295:
      CYCLES(0xaacb, 2);
      /* $AACB LDA */ s_a = update_nz(0x4c);
      s_pc = 0xaacd;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaacc: {
      switch (select_variant(s_sites_aacc, 1, s_values_aacc, s_bodies_aacc, 2)) {
      case 1376:
      CYCLES(0xaacc, 6);
      /* $AACC ROL */ tmp16 = (uint8_t)(0x8e + s_x), tmp = peek_zpg(tmp16), poke_zpg(tmp16, update_nz((tmp << 1) | (s_status & STATUS_C))), set_c_to_bit0(tmp >> 7);
      s_pc = 0xaace;
      break;
      case 1297:
      CYCLES(0xaacc, 3);
      /* $AACC JMP */ s_pc = 0xaa45;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaacd: {
      switch (select_variant(s_sites_aacd, 1, s_values_aacd, s_bodies_aacd, 2)) {
      case 1296:
      CYCLES(0xaacd, 3);
      /* $AACD EOR */ s_a = update_nz(s_a ^ peek_zpg(0xaa));
      s_pc = 0xaacf;
      break;
      case 1379:
      CYCLES(0xaacd, 4);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $AACD STX */ poke(0xaad5, s_x);
      s_pc = 0xaad0;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaace: {
      switch (select_variant(s_sites_aace, 1, s_values_aace, s_bodies_aace, 2)) {
      case 954:
      CYCLES(0xaace, 7);
      /* $AACE BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xaace);
                      push16(0xaad0);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 1377:
      CYCLES(0xaace, 4);
      /* $AACE CMP */ update_nz_inv_c(s_a - peek_zpg((uint8_t)(0xaa + s_x)));
      s_pc = 0xaad0;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaacf: {
      switch (select_variant(s_sites_aacf, 1, s_values_aacf, s_bodies_aacf, 2)) {
      case 1380:
      CYCLES(0xaacf, 2);
      /* $AACF TAX */ s_x = update_nz(s_a);
      s_pc = 0xaad0;
      break;
      case 1298:
      CYCLES(0xaacf, 5);
      s_io_owed = 0; /* $AACF LDA */ s_a = update_nz(peek(peek16_zpg(0x46) + s_y));
      s_pc = 0xaad1;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaad0: {
      CYCLES(0xaad0, 4);
      s_io_owed = 0; /* $AAD0 STX */ poke(0xaadc, s_x);
      s_pc = 0xaad3;
      break;
    }
    case 0xaad1: {
      CYCLES(0xaad1, 2);
      /* $AAD1 INY */ s_y = update_nz(s_y + 1);
      s_pc = 0xaad2;
      break;
    }
    case 0xaad2: {
      CYCLES(0xaad2, 2);
      /* $AAD2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xaad6) : 0xaad4;
      branchTarget = true;
      break;
    }
    case 0xaad3: {
      CYCLES(0xaad3, 7);
      /* $AAD3 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xaad3);
                      push16(0xaad5);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xaad4: {
      CYCLES(0xaad4, 0);
      /* $AAD4 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaad4);
                      error_handler(s_pc);
      break;
    }
    case 0xaad5: {
      CYCLES(0xaad5, 0);
      /* $AAD5 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaad5);
                      error_handler(s_pc);
      break;
    }
    case 0xaad6: {
      CYCLES(0xaad6, 8);
      /* $AAD6 EOR */ s_a = update_nz(s_a ^ 0x4c);
      /* $AAD8 STA */ poke_zpg(0x48, s_a);
      /* $AADA JMP */ s_pc = 0xaa45;
      branchTarget = true;
      break;
    }
    case 0xaadd: {
      CYCLES(0xaadd, 6);
      /* $AADD JSR */ push16(0xaadf), s_pc = 0xaa82;
      branchTarget = true;
      break;
    }
    case 0xaae0: {
      if (s_ram[0xaae0] != 0xa2) {
        fprintf(stderr, "Unsupported local generation at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      switch (select_variant(s_sites_aae0, 1, s_values_aae0, s_bodies_aae0, 2)) {
      case 963:
      CYCLES(0xaae0, 11);
      /* $AAE0 LDX */ s_x = update_nz(0x00);
      // WARNING: operand self modification.
      s_io_owed = 3; /* $AAE2 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xaae3) + s_x)));
      // WARNING: operand self modification.
      /* $AAE4 STA */ poke_zpg(peek(0xaae5), s_a);
      s_pc = 0xaae6;
      break;
      case 1381:
      CYCLES(0xaae0, 14);
      /* $AAE0 LDX */ s_x = update_nz(0x00);
      // WARNING: operand self modification.
      s_io_owed = 6; /* $AAE2 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xaae3) + s_x)));
      // WARNING: operand self modification.
      s_io_owed = 2; /* $AAE4 CPX */ update_nz_inv_c(s_x - peek(peek16(0xaae5)));
      /* $AAE7 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xaacd) : 0xaae9;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaae3: {
      CYCLES(0xaae3, 8);
      /* $AAE3 INX */ s_x = update_nz(s_x + 1);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $AAE4 CPX */ update_nz_inv_c(s_x - peek(peek16(0xaae5)));
      /* $AAE7 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xaacd) : 0xaae9;
      branchTarget = true;
      break;
    }
    case 0xaae5: {
      CYCLES(0xaae5, 6);
      /* $AAE5 PHA */ push8(s_a);
      // WARNING: operand self modification.
      /* $AAE6 JMP */ s_pc = peek16(0xaae7);
      branchTarget = true;
      break;
    }
    case 0xaae6: {
      CYCLES(0xaae6, 3);
      // WARNING: operand self modification.
      /* $AAE6 JMP */ s_pc = peek16(0xaae7);
      branchTarget = true;
      break;
    }
    case 0xaae9: {
      switch (select_variant(s_sites_aae9, 1, s_values_aae9, s_bodies_aae9, 2)) {
      case 967:
      CYCLES(0xaae9, 6);
      // WARNING: operand self modification.
      /* $AAE9 JSR */ push16(0xaaeb), s_pc = peek16(0xaaea);
      branchTarget = true;
      break;
      case 1383:
      CYCLES(0xaae9, 9);
      // WARNING: operand self modification.
      /* $AAE9 LDA */ s_a = update_nz(peek_zpg(peek(0xaaea)));
      /* $AAEB AND */ s_a = update_nz(s_a & 0xf0);
      /* $AAED CMP */ update_nz_inv_c(s_a - 0x40);
      // WARNING: operand self modification.
      /* $AAEF BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xaaf1 + (int8_t)peek(0xaaf0))) : 0xaaf1;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaaec: {
      switch (select_variant(s_sites_aaec, 1, s_values_aaec, s_bodies_aaec, 2)) {
      case 1303:
      CYCLES(0xaaec, 3);
      /* $AAEC LDA */ s_a = update_nz(peek_zpg(0x48));
      s_pc = 0xaaee;
      break;
      case 1384:
      CYCLES(0xaaec, 2);
      /* $AAEC BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xaab7) : 0xaaee;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaaee: {
      switch (select_variant(s_sites_aaee, 1, s_values_aaee, s_bodies_aaee, 2)) {
      case 1304:
      CYCLES(0xaaee, 5);
      /* $AAEE CLC */ s_status &= ~STATUS_C;
      // WARNING: operand self modification.
      /* $AAEF ADC */ tmp = peek_zpg(peek(0xaaf0)), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0xaaf1;
      break;
      case 1385:
      CYCLES(0xaaee, 6);
      /* $AAEE RTI */ s_status = pop8() & ~STATUS_B, s_pc = pop16();
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaaf0: {
      CYCLES(0xaaf0, 0);
      /* $AAF0 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xaaf0);
                      error_handler(s_pc);
      break;
    }
    case 0xaaf1: {
      switch (select_variant(s_sites_aaf1, 1, s_values_aaf1, s_bodies_aaf1, 2)) {
      case 1386:
      CYCLES(0xaaf1, 7);
      // WARNING: operand self modification.
      /* $AAF1 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xaaf1);
                      push16(0xaaf3);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 1305:
      CYCLES(0xaaf1, 3);
      // WARNING: operand self modification.
      /* $AAF1 STA */ poke_zpg(peek(0xaaf2), s_a);
      s_pc = 0xaaf3;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xaaf3: {
      CYCLES(0xaaf3, 2);
      /* $AAF3 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xaaf7) : 0xaaf5;
      branchTarget = true;
      break;
    }
    case 0xaaf5: {
      CYCLES(0xaaf5, 5);
      /* $AAF5 INC */ tmp16 = 0x43, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xaaf7;
      break;
    }
    case 0xaaf7: {
      CYCLES(0xaaf7, 3);
      /* $AAF7 JMP */ s_pc = 0xaae0;
      branchTarget = true;
      break;
    }
    case 0xaafa: {
      CYCLES(0xaafa, 6);
      /* $AAFA JSR */ push16(0xaafc), s_pc = 0xaa82;
      branchTarget = true;
      break;
    }
    case 0xaafd: {
      switch (select_variant(s_sites_aafd, 1, s_values_aafd, s_bodies_aafd, 2)) {
      case 1387:
      CYCLES(0xaafd, 3);
      /* $AAFD JMP */ s_pc = 0xabc8;
      branchTarget = true;
      break;
      case 1309:
      CYCLES(0xaafd, 10);
      /* $AAFD TYA */ s_a = update_nz(s_y);
      /* $AAFE CLC */ s_status &= ~STATUS_C;
      // WARNING: operand self modification.
      /* $AAFF ADC */ tmp = peek_zpg(peek(0xab00)), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      /* $AB01 STA */ poke_zpg(0x46, s_a);
      s_pc = 0xab03;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab00: {
      CYCLES(0xab00, 4);
      s_io_owed = 0; /* $AB00 LDX */ s_x = update_nz(peek(0xf46a));
      s_pc = 0xab03;
      break;
    }
    case 0xab03: {
      switch (select_variant(s_sites_ab03, 1, s_values_ab03, s_bodies_ab03, 2)) {
      case 973:
      CYCLES(0xab03, 2);
      // WARNING: operand self modification.
      /* $AB03 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xab05 + (int8_t)peek(0xab04))) : 0xab05;
      branchTarget = true;
      break;
      case 1391:
      CYCLES(0xab03, 8);
      // WARNING: operand self modification.
      s_io_owed = 4; /* $AB03 LDA */ s_a = update_nz(peek(peek16(0xab04) + s_x));
      s_io_owed = 0; /* $AB06 STA */ poke(0xab0f, s_a);
      s_pc = 0xab09;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab05: {
      CYCLES(0xab05, 0);
      /* $AB05 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xab05);
                      error_handler(s_pc);
      break;
    }
    case 0xab07: {
      CYCLES(0xab07, 3);
      /* $AB07 LDA */ s_a = update_nz(peek_zpg(0x46));
      s_pc = 0xab09;
      break;
    }
    case 0xab09: {
      switch (select_variant(s_sites_ab09, 1, s_values_ab09, s_bodies_ab09, 2)) {
      case 1392:
      CYCLES(0xab09, 7);
      /* $AB09 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xab09);
                      push16(0xab0b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 976:
      CYCLES(0xab09, 14);
      /* $AB09 PHA */ push8(s_a);
      /* $AB0A LDA */ s_a = update_nz(peek_zpg(0x47));
      /* $AB0C PHA */ push8(s_a);
      /* $AB0D LDY */ s_y = update_nz(0x00);
      /* $AB0F JMP */ s_pc = 0xaa75;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab0b: {
      CYCLES(0xab0b, 0);
      /* $AB0B ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xab0b);
                      error_handler(s_pc);
      break;
    }
    case 0xab12: {
      CYCLES(0xab12, 19);
      /* $AB12 PLA */ s_a = update_nz(pop8());
      /* $AB13 STA */ poke_zpg(0x47, s_a);
      /* $AB15 PLA */ s_a = update_nz(pop8());
      /* $AB16 STA */ poke_zpg(0x46, s_a);
      /* $AB18 LDY */ s_y = update_nz(0x00);
      // WARNING: operand self modification.
      /* $AB1A JMP */ s_pc = peek16(0xab1b);
      branchTarget = true;
      break;
    }
    case 0xab17: {
      CYCLES(0xab17, 12);
      /* $AB17 LSR */ tmp16 = 0xa0, tmp = peek_zpg(tmp16), set_c_to_bit0(tmp), poke_zpg(tmp16, update_nz(tmp >> 1));
      /* $AB19 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xab19);
                      push16(0xab1b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xab1b: {
      CYCLES(0xab1b, 3);
      // WARNING: operand self modification.
      /* $AB1B EOR */ s_a = update_nz(s_a ^ peek_zpg(peek(0xab1c)));
      s_pc = 0xab1d;
      break;
    }
    case 0xab1c: {
      switch (select_variant(s_sites_ab1c, 1, s_values_ab1c, s_bodies_ab1c, 2)) {
      case 1394:
      CYCLES(0xab1c, 2);
      /* $AB1C CLC */ s_status &= ~STATUS_C;
      s_pc = 0xab1d;
      break;
      case 1311:
      CYCLES(0xab1c, 2);
      /* $AB1C TAX */ s_x = update_nz(s_a);
      s_pc = 0xab1d;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab1d: {
      switch (select_variant(s_sites_ab1d, 1, s_values_ab1d, s_bodies_ab1d, 2)) {
      case 981:
      CYCLES(0xab1d, 6);
      // WARNING: operand self modification.
      /* $AB1D JSR */ push16(0xab1f), s_pc = peek16(0xab1e);
      branchTarget = true;
      break;
      case 1395:
      CYCLES(0xab1d, 4);
      // WARNING: operand self modification.
      s_io_owed = 0; /* $AB1D LDA */ s_a = update_nz(peek(peek16(0xab1e)));
      s_pc = 0xab20;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab1e: {
      CYCLES(0xab1e, 0);
      /* $AB1E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xab1e);
                      error_handler(s_pc);
      break;
    }
    case 0xab20: {
      switch (select_variant(s_sites_ab20, 1, s_values_ab20, s_bodies_ab20, 2)) {
      case 1396:
      CYCLES(0xab20, 8);
      // WARNING: operand self modification.
      s_io_owed = 4; /* $AB20 ADC */ tmp = peek(peek16(0xab21)), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 0; /* $AB23 ADC */ tmp = peek(0xf292), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_pc = 0xab26;
      break;
      case 1312:
      CYCLES(0xab20, 11);
      // WARNING: operand self modification.
      /* $AB20 LDA */ s_a = update_nz(peek_zpg(peek(0xab21)));
      /* $AB22 LDX */ s_x = update_nz(0x00);
      s_io_owed = 0; /* $AB24 STA */ poke(peek16_zpg(0x42 + s_x), s_a);
      s_pc = 0xab26;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab26: {
      switch (select_variant(s_sites_ab26, 1, s_values_ab26, s_bodies_ab26, 2)) {
      case 984:
      CYCLES(0xab26, 3);
      // WARNING: operand self modification.
      /* $AB26 JMP */ s_pc = peek16(0xab27);
      branchTarget = true;
      break;
      case 1397:
      CYCLES(0xab26, 14);
      // WARNING: operand self modification.
      s_io_owed = 10; /* $AB26 ADC */ tmp = peek(peek16(0xab27)), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 6; /* $AB29 STA */ poke(0xabfd, s_a);
      s_io_owed = 2; /* $AB2C LDX */ s_x = update_nz(peek(0xf46a));
      /* $AB2F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xab35) : 0xab31;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab2e: {
      CYCLES(0xab2e, 5);
      s_io_owed = 0; /* $AB2E LDA */ s_a = update_nz(peek(peek16_zpg(0x46) + s_y));
      s_pc = 0xab30;
      break;
    }
    case 0xab30: {
      CYCLES(0xab30, 2);
      /* $AB30 INY */ s_y = update_nz(s_y + 1);
      s_pc = 0xab31;
      break;
    }
    case 0xab31: {
      CYCLES(0xab31, 2);
      /* $AB31 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xab35) : 0xab33;
      branchTarget = true;
      break;
    }
    case 0xab32: {
      CYCLES(0xab32, 0);
      /* $AB32 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xab32);
                      error_handler(s_pc);
      break;
    }
    case 0xab33: {
      CYCLES(0xab33, 0);
      /* $AB33 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xab33);
                      error_handler(s_pc);
      break;
    }
    case 0xab35: {
      switch (select_variant(s_sites_ab35, 1, s_values_ab35, s_bodies_ab35, 2)) {
      case 1317:
      CYCLES(0xab35, 10);
      // WARNING: operand self modification.
      /* $AB35 EOR */ s_a = update_nz(s_a ^ peek(0xab36));
      /* $AB37 STA */ poke_zpg(0x42, s_a);
      /* $AB39 LDA */ s_a = update_nz(peek_zpg(0x48));
      /* $AB3B SEC */ s_status |= STATUS_C;
      s_pc = 0xab3c;
      break;
      case 1399:
      CYCLES(0xab35, 8);
      // WARNING: operand self modification.
      s_io_owed = 4; /* $AB35 LDX */ s_x = update_nz(peek(peek16(0xab36)));
      /* $AB38 CPX */ update_nz_inv_c(s_x - 0x02);
      /* $AB3A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xab86) : 0xab3c;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab3c: {
      switch (select_variant(s_sites_ab3c, 1, s_values_ab3c, s_bodies_ab3c, 2)) {
      case 1400:
      CYCLES(0xab3c, 6);
      // WARNING: operand self modification.
      s_io_owed = 2; /* $AB3C LDX */ s_x = update_nz(peek(peek16(0xab3d)));
      /* $AB3F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xab86) : 0xab41;
      branchTarget = true;
      break;
      case 1318:
      CYCLES(0xab3c, 9);
      // WARNING: operand self modification.
      /* $AB3C SBC */ tmp = peek_zpg(peek(0xab3d)), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $AB3E STA */ poke_zpg(0x48, s_a);
      /* $AB40 JMP */ s_pc = 0xaa45;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab41: {
      CYCLES(0xab41, 2);
      /* $AB41 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xab7e) : 0xab43;
      branchTarget = true;
      break;
    }
    case 0xab43: {
      CYCLES(0xab43, 3);
      /* $AB43 JMP */ s_pc = 0xab7b;
      branchTarget = true;
      break;
    }
    case 0xab49: {
      CYCLES(0xab49, 3);
      /* $AB49 JMP */ s_pc = 0xab55;
      branchTarget = true;
      break;
    }
    case 0xab4c: {
      CYCLES(0xab4c, 3);
      /* $AB4C JMP */ s_pc = 0xab6e;
      branchTarget = true;
      break;
    }
    case 0xab4f: {
      CYCLES(0xab4f, 3);
      /* $AB4F JMP */ s_pc = 0xab9b;
      branchTarget = true;
      break;
    }
    case 0xab52: {
      CYCLES(0xab52, 3);
      /* $AB52 JMP */ s_pc = 0xabaa;
      branchTarget = true;
      break;
    }
    case 0xab55: {
      CYCLES(0xab55, 29);
      /* $AB55 LDX */ s_x = update_nz(0x00);
      s_io_owed = 21; /* $AB57 LDA */ s_a = update_nz(peek(peek16_zpg(0x4c + s_x)));
      /* $AB59 EOR */ s_a = update_nz(s_a ^ peek_zpg(0x48));
      s_io_owed = 12; /* $AB5B STA */ poke(peek16_zpg(0x4c + s_x), s_a);
      /* $AB5D INC */ tmp16 = 0x4c, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $AB5F INC */ tmp16 = 0x4c, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $AB61 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xab65) : 0xab63;
      branchTarget = true;
      break;
    }
    case 0xab63: {
      CYCLES(0xab63, 5);
      /* $AB63 INC */ tmp16 = 0x4d, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xab65;
      break;
    }
    case 0xab65: {
      CYCLES(0xab65, 11);
      /* $AB65 LDA */ s_a = update_nz(peek_zpg(0x4d));
      /* $AB67 EOR */ s_a = update_nz(s_a ^ 0x68);
      /* $AB69 STA */ poke_zpg(0x48, s_a);
      /* $AB6B JMP */ s_pc = 0xaa45;
      branchTarget = true;
      break;
    }
    case 0xab6e: {
      CYCLES(0xab6e, 6);
      /* $AB6E JSR */ push16(0xab70), s_pc = 0xaa82;
      branchTarget = true;
      break;
    }
    case 0xab71: {
      CYCLES(0xab71, 5);
      /* $AB71 LDA */ s_a = update_nz(peek_zpg(0x48));
      /* $AB73 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xab78) : 0xab75;
      branchTarget = true;
      break;
    }
    case 0xab75: {
      CYCLES(0xab75, 3);
      /* $AB75 JMP */ s_pc = 0xaa75;
      branchTarget = true;
      break;
    }
    case 0xab78: {
      CYCLES(0xab78, 3);
      /* $AB78 JMP */ s_pc = 0xaa45;
      branchTarget = true;
      break;
    }
    case 0xab7b: {
      CYCLES(0xab7b, 6);
      /* $AB7B JSR */ push16(0xab7d), s_pc = 0xaa82;
      branchTarget = true;
      break;
    }
    case 0xab7e: {
      switch (select_variant(s_sites_ab7e, 1, s_values_ab7e, s_bodies_ab7e, 2)) {
      case 1001:
      CYCLES(0xab7e, 8);
      // WARNING: operand self modification.
      /* $AB7E LDX */ s_x = update_nz(peek(0xab7f));
      // WARNING: operand self modification.
      s_io_owed = 0; /* $AB80 LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xab81) + s_x)));
      s_pc = 0xab82;
      break;
      case 1402:
      CYCLES(0xab7e, 4);
      // WARNING: operand self modification.
      /* $AB7E LDA */ s_a = update_nz(peek(0xab7f));
      // WARNING: operand self modification.
      /* $AB80 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xab82 + (int8_t)peek(0xab81))) : 0xab82;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xab82: {
      CYCLES(0xab82, 10);
      /* $AB82 CLC */ s_status &= ~STATUS_C;
      /* $AB83 ADC */ tmp = 0x01, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 0; /* $AB85 STA */ poke(peek16_zpg(0x42 + s_x), s_a);
      s_pc = 0xab87;
      break;
    }
    case 0xab86: {
      CYCLES(0xab86, 0);
      /* $AB86 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xab86);
                      error_handler(s_pc);
      break;
    }
    case 0xab87: {
      CYCLES(0xab87, 3);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      /* $AB87 STA */ poke_zpg(peek(0xab88), s_a);
      s_pc = 0xab89;
      break;
    }
    case 0xab88: {
      CYCLES(0xab88, 4);
      s_io_owed = 0; /* $AB88 STA */ poke(0xabfc, s_a);
      s_pc = 0xab8b;
      break;
    }
    case 0xab89: {
      CYCLES(0xab89, 3);
      /* $AB89 JMP */ s_pc = 0xaa45;
      branchTarget = true;
      break;
    }
    case 0xab8b: {
      CYCLES(0xab8b, 4);
      /* $AB8B TAX */ s_x = update_nz(s_a);
      /* $AB8C INX */ s_x = update_nz(s_x + 1);
      s_pc = 0xab8d;
      break;
    }
    case 0xab8d: {
      CYCLES(0xab8d, 6);
      s_io_owed = 2; /* $AB8D LDA */ s_a = update_nz(peek(0xabd4 + s_x));
      /* $AB90 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xabab) : 0xab92;
      branchTarget = true;
      break;
    }
    case 0xab92: {
      CYCLES(0xab92, 15);
      // WARNING: performs self modification.
      s_io_owed = 11; /* $AB92 STA */ poke(0xab9a, s_a);
      // WARNING: performs self modification.
      s_io_owed = 7; /* $AB95 STA */ poke(0xaba1, s_a);
      /* $AB98 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xab98);
                      push16(0xab9a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xab9a: {
      CYCLES(0xab9a, 0);
      // WARNING: opcode self modification.
      /* $AB9A ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xab9a);
                      error_handler(s_pc);
      break;
    }
    case 0xab9b: {
      CYCLES(0xab9b, 6);
      /* $AB9B JSR */ push16(0xab9d), s_pc = 0xaa82;
      branchTarget = true;
      break;
    }
    case 0xab9e: {
      CYCLES(0xab9e, 19);
      /* $AB9E LDX */ s_x = update_nz(0x00);
      // WARNING: operand self modification.
      /* $ABA0 LDA */ s_a = update_nz(peek_zpg(peek(0xaba1)));
      /* $ABA2 SEC */ s_status |= STATUS_C;
      s_io_owed = 6; /* $ABA3 SBC */ tmp = peek(peek16_zpg(0x42 + s_x)), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $ABA5 STA */ poke_zpg(0x48, s_a);
      // WARNING: operand self modification.
      /* $ABA7 JMP */ s_pc = peek16(0xaba8);
      branchTarget = true;
      break;
    }
    case 0xaba8: {
      switch (select_variant(s_sites_aba8, 1, s_values_aba8, s_bodies_aba8, 2)) {
      case 1324:
      CYCLES(0xaba8, 3);
      /* $ABA8 EOR */ s_a = update_nz(s_a ^ peek_zpg(0xaa));
      s_pc = 0xabaa;
      break;
      case 1406:
      CYCLES(0xaba8, 4);
      /* $ABA8 INX */ s_x = update_nz(s_x + 1);
      /* $ABA9 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xab8d) : 0xabab;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xabaa: {
      CYCLES(0xabaa, 2);
      /* $ABAA LDX */ s_x = update_nz(0x00);
      s_pc = 0xabac;
      break;
    }
    case 0xabab: {
      CYCLES(0xabab, 2);
      /* $ABAB DEX */ s_x = update_nz(s_x - 1);
      s_pc = 0xabac;
      break;
    }
    case 0xabac: {
      switch (select_variant(s_sites_abac, 1, s_values_abac, s_bodies_abac, 2)) {
      case 1409:
      CYCLES(0xabac, 2);
      // WARNING: operand self modification.
      /* $ABAC TXA */ s_a = update_nz(s_x);
      s_pc = 0xabad;
      break;
      case 1326:
      CYCLES(0xabac, 12);
      // WARNING: operand self modification.
      // WARNING: opcode self modification.
      s_io_owed = 6; /* $ABAC LDA */ s_a = update_nz(peek(peek16_zpg(peek(0xabad) + s_x)));
      s_io_owed = 0; /* $ABAE STA */ poke(peek16_zpg(0x4e + s_x), s_a);
      s_pc = 0xabb0;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xabad: {
      CYCLES(0xabad, 2);
      /* $ABAD AND */ s_a = update_nz(s_a & 0x03);
      s_pc = 0xabaf;
      break;
    }
    case 0xabaf: {
      CYCLES(0xabaf, 4);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $ABAF STA */ poke(0xabbb, s_a);
      s_pc = 0xabb2;
      break;
    }
    case 0xabb0: {
      CYCLES(0xabb0, 5);
      /* $ABB0 INC */ tmp16 = 0x4c, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xabb2;
      break;
    }
    case 0xabb1: {
      CYCLES(0xabb1, 7);
      /* $ABB1 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xabb1);
                      push16(0xabb3);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xabb2: {
      switch (select_variant(s_sites_abb2, 1, s_values_abb2, s_bodies_abb2, 2)) {
      case 1412:
      CYCLES(0xabb2, 7);
      // WARNING: operand self modification.
      /* $ABB2 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xabb2);
                      push16(0xabb4);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
      case 1019:
      CYCLES(0xabb2, 2);
      // WARNING: operand self modification.
      /* $ABB2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, (uint16_t)(0xabb4 + (int8_t)peek(0xabb3))) : 0xabb4;
      branchTarget = true;
      break;
      default:
        fprintf(stderr, "Invalid local code at $%04X\n", s_pc);
        error_handler(s_pc);
        return;
      }
      break;
    }
    case 0xabb3: {
      CYCLES(0xabb3, 0);
      /* $ABB3 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xabb3);
                      error_handler(s_pc);
      break;
    }
    case 0xabb4: {
      CYCLES(0xabb4, 5);
      /* $ABB4 INC */ tmp16 = 0x4d, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xabb6;
      break;
    }
    case 0xabb6: {
      CYCLES(0xabb6, 7);
      /* $ABB6 INC */ tmp16 = 0x4e, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $ABB8 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xabbc) : 0xabba;
      branchTarget = true;
      break;
    }
    case 0xabba: {
      CYCLES(0xabba, 5);
      // WARNING: operand self modification.
      /* $ABBA INC */ tmp16 = peek(0xabbb), poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      s_pc = 0xabbc;
      break;
    }
    case 0xabbc: {
      CYCLES(0xabbc, 3);
      /* $ABBC JMP */ s_pc = 0xaa45;
      branchTarget = true;
      break;
    }
    case 0xabc8: {
      CYCLES(0xabc8, 13);
      /* $ABC8 LDA */ s_a = update_nz(0x31);
      /* $ABCA STA */ poke_zpg(0x60, s_a);
      /* $ABCC LDY */ s_y = update_nz(0x02);
      /* $ABCE RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xabff: {
      CYCLES(0xabff, 5);
      // WARNING: operand self modification.
      /* $ABFF LDA */ s_a = update_nz(peek_zpg(peek(0xac00)));
      /* $AC01 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xac06) : 0xac03;
      branchTarget = true;
      break;
    }
    case 0xac03: {
      CYCLES(0xac03, 0);
      /* $AC03 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xac03);
                      error_handler(s_pc);
      break;
    }
    case 0xac06: {
      CYCLES(0xac06, 4);
      /* $AC06 CMP */ update_nz_inv_c(s_a - 0x07);
      /* $AC08 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xac18) : 0xac0a;
      branchTarget = true;
      break;
    }
    case 0xac0a: {
      CYCLES(0xac0a, 7);
      /* $AC0A BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xac0a);
                      push16(0xac0c);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xac0c: {
      CYCLES(0xac0c, 0);
      /* $AC0C ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xac0c);
                      error_handler(s_pc);
      break;
    }
    case 0xac15: {
      CYCLES(0xac15, 3);
      /* $AC15 JMP */ s_pc = 0xac46;
      branchTarget = true;
      break;
    }
    case 0xac18: {
      CYCLES(0xac18, 4);
      /* $AC18 CMP */ update_nz_inv_c(s_a - 0x08);
      /* $AC1A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xac2f) : 0xac1c;
      branchTarget = true;
      break;
    }
    case 0xac1c: {
      CYCLES(0xac1c, 18);
      /* $AC1C LDX */ s_x = update_nz(peek_zpg(0x67));
      s_io_owed = 11; /* $AC1E LDA */ s_a = update_nz(peek(0xabcf + s_x));
      s_io_owed = 7; /* $AC21 STA */ poke(0xac29, s_a);
      /* $AC24 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xac24);
                      push16(0xac26);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xac26: {
      CYCLES(0xac26, 0);
      /* $AC26 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xac26);
                      error_handler(s_pc);
      break;
    }
    case 0xac2c: {
      CYCLES(0xac2c, 3);
      /* $AC2C JMP */ s_pc = 0xac46;
      branchTarget = true;
      break;
    }
    case 0xac2f: {
      CYCLES(0xac2f, 0);
      /* $AC2F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xac2f);
                      error_handler(s_pc);
      break;
    }
    case 0xac46: {
      CYCLES(0xac46, 8);
      /* $AC46 LDY */ s_y = update_nz(0x02);
      /* $AC48 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xad0f: {
      CYCLES(0xad0f, 0);
      /* $AD0F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xad0f);
                      error_handler(s_pc);
      break;
    }
    case 0xb50e: {
      CYCLES(0xb50e, 7);
      s_io_owed = 2; /* $B50E LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $B510 BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xb53c) : 0xb512;
      branchTarget = true;
      break;
    }
    case 0xb512: {
      CYCLES(0xb512, 2);
      /* $B512 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xb54c) : 0xb514;
      branchTarget = true;
      break;
    }
    case 0xb514: {
      CYCLES(0xb514, 7);
      /* $B514 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb514);
                      push16(0xb516);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb516: {
      CYCLES(0xb516, 0);
      /* $B516 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb516);
                      error_handler(s_pc);
      break;
    }
    case 0xb528: {
      CYCLES(0xb528, 30);
      /* $B528 LDA */ s_a = update_nz(0xff);
      s_io_owed = 24; /* $B52A STA */ poke(0x9703, s_a);
      s_io_owed = 20; /* $B52D STA */ poke(0x970b, s_a);
      s_io_owed = 16; /* $B530 STA */ poke(0x9713, s_a);
      s_io_owed = 12; /* $B533 STA */ poke(0x971b, s_a);
      s_io_owed = 8; /* $B536 STA */ poke(0x9723, s_a);
      /* $B539 LDY */ s_y = update_nz(0x02);
      /* $B53B RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xb53c: {
      CYCLES(0xb53c, 0);
      /* $B53C ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb53c);
                      error_handler(s_pc);
      break;
    }
    case 0xb54c: {
      CYCLES(0xb54c, 7);
      /* $B54C BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb54c);
                      push16(0xb54e);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb54e: {
      CYCLES(0xb54e, 0);
      /* $B54E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb54e);
                      error_handler(s_pc);
      break;
    }
    case 0xb598: {
      CYCLES(0xb598, 4);
      /* $B598 CMP */ update_nz_inv_c(s_a - 0x01);
      /* $B59A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xb5b0) : 0xb59c;
      branchTarget = true;
      break;
    }
    case 0xb59c: {
      CYCLES(0xb59c, 0);
      /* $B59C ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb59c);
                      error_handler(s_pc);
      break;
    }
    case 0xb5b0: {
      CYCLES(0xb5b0, 8);
      /* $B5B0 LDY */ s_y = update_nz(0x02);
      /* $B5B2 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xb5b3: {
      CYCLES(0xb5b3, 7);
      s_io_owed = 2; /* $B5B3 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $B5B5 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xb5ba) : 0xb5b7;
      branchTarget = true;
      break;
    }
    case 0xb5b7: {
      CYCLES(0xb5b7, 3);
      /* $B5B7 JMP */ s_pc = 0xb638;
      branchTarget = true;
      break;
    }
    case 0xb5ba: {
      CYCLES(0xb5ba, 19);
      /* $B5BA LDA */ s_a = update_nz(0x3a);
      /* $B5BC STA */ poke_zpg(0x60, s_a);
      /* $B5BE LDA */ s_a = update_nz(peek_zpg(0x04));
      s_io_owed = 7; /* $B5C0 STA */ poke(0xb5d1, s_a);
      /* $B5C3 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb5c3);
                      push16(0xb5c5);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb5c5: {
      CYCLES(0xb5c5, 0);
      /* $B5C5 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb5c5);
                      error_handler(s_pc);
      break;
    }
    case 0xb5fc: {
      CYCLES(0xb5fc, 6);
      /* $B5FC LDX */ s_x = update_nz(0x00);
      s_io_owed = 0; /* $B5FE STX */ poke(0xb60a, s_x);
      s_pc = 0xb601;
      break;
    }
    case 0xb601: {
      CYCLES(0xb601, 7);
      /* $B601 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb601);
                      push16(0xb603);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb603: {
      CYCLES(0xb603, 0);
      /* $B603 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb603);
                      error_handler(s_pc);
      break;
    }
    case 0xb613: {
      CYCLES(0xb613, 14);
      s_io_owed = 8; /* $B613 INC */ tmp16 = 0xb60a, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 4; /* $B616 LDA */ s_a = update_nz(peek(0xb60a));
      /* $B619 CMP */ update_nz_inv_c(s_a - 0x04);
      /* $B61B BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xb601) : 0xb61d;
      branchTarget = true;
      break;
    }
    case 0xb61d: {
      CYCLES(0xb61d, 7);
      /* $B61D BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb61d);
                      push16(0xb61f);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb61f: {
      CYCLES(0xb61f, 0);
      /* $B61F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb61f);
                      error_handler(s_pc);
      break;
    }
    case 0xb635: {
      CYCLES(0xb635, 8);
      /* $B635 LDY */ s_y = update_nz(0x02);
      /* $B637 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xb638: {
      CYCLES(0xb638, 7);
      /* $B638 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb638);
                      push16(0xb63a);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb63a: {
      CYCLES(0xb63a, 0);
      /* $B63A ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb63a);
                      error_handler(s_pc);
      break;
    }
    case 0xb63e: {
      CYCLES(0xb63e, 7);
      /* $B63E LDA */ s_a = update_nz(peek_zpg(0x66));
      /* $B640 CMP */ update_nz_inv_c(s_a - 0x08);
      /* $B642 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xb672) : 0xb644;
      branchTarget = true;
      break;
    }
    case 0xb644: {
      CYCLES(0xb644, 14);
      /* $B644 LDA */ s_a = update_nz(peek_zpg(0x67));
      s_io_owed = 7; /* $B646 STA */ poke(0xb64c, s_a);
      /* $B649 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb649);
                      push16(0xb64b);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb64b: {
      CYCLES(0xb64b, 0);
      /* $B64B ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb64b);
                      error_handler(s_pc);
      break;
    }
    case 0xb64e: {
      CYCLES(0xb64e, 6);
      s_io_owed = 2; /* $B64E LDA */ s_a = update_nz(peek(0xf026));
      /* $B651 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xb659) : 0xb653;
      branchTarget = true;
      break;
    }
    case 0xb653: {
      CYCLES(0xb653, 7);
      /* $B653 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb653);
                      push16(0xb655);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb655: {
      CYCLES(0xb655, 0);
      /* $B655 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb655);
                      error_handler(s_pc);
      break;
    }
    case 0xb657: {
      CYCLES(0xb657, 2);
      /* $B657 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xb66f) : 0xb659;
      branchTarget = true;
      break;
    }
    case 0xb659: {
      CYCLES(0xb659, 0);
      /* $B659 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb659);
                      error_handler(s_pc);
      break;
    }
    case 0xb663: {
      CYCLES(0xb663, 12);
      /* $B663 LDA */ s_a = update_nz(0x3a);
      /* $B665 STA */ poke_zpg(0x60, s_a);
      /* $B667 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb667);
                      push16(0xb669);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb669: {
      CYCLES(0xb669, 0);
      /* $B669 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb669);
                      error_handler(s_pc);
      break;
    }
    case 0xb66f: {
      CYCLES(0xb66f, 8);
      /* $B66F LDY */ s_y = update_nz(0x02);
      /* $B671 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xb672: {
      CYCLES(0xb672, 6);
      /* $B672 LDA */ s_a = update_nz(0x00);
      // WARNING: performs self modification.
      s_io_owed = 0; /* $B674 STA */ poke(0xb679, s_a);
      s_pc = 0xb677;
      break;
    }
    case 0xb677: {
      CYCLES(0xb677, 7);
      /* $B677 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb677);
                      push16(0xb679);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb679: {
      CYCLES(0xb679, 0);
      // WARNING: opcode self modification.
      /* $B679 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb679);
                      error_handler(s_pc);
      break;
    }
    case 0xb67b: {
      CYCLES(0xb67b, 14);
      // WARNING: performs self modification.
      s_io_owed = 8; /* $B67B INC */ tmp16 = 0xb679, poke(tmp16, update_nz(peek(tmp16) + 1));
      s_io_owed = 4; /* $B67E LDA */ s_a = update_nz(peek(0xb679));
      /* $B681 CMP */ update_nz_inv_c(s_a - 0x04);
      /* $B683 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xb677) : 0xb685;
      branchTarget = true;
      break;
    }
    case 0xb685: {
      CYCLES(0xb685, 7);
      /* $B685 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb685);
                      push16(0xb687);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb687: {
      CYCLES(0xb687, 0);
      /* $B687 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb687);
                      error_handler(s_pc);
      break;
    }
    case 0xb689: {
      CYCLES(0xb689, 6);
      /* $B689 JSR */ push16(0xb68b), s_pc = 0xb74b;
      branchTarget = true;
      break;
    }
    case 0xb68c: {
      CYCLES(0xb68c, 11);
      /* $B68C LDX */ s_x = update_nz(peek_zpg(0x04));
      /* $B68E DEX */ s_x = update_nz(s_x - 1);
      s_io_owed = 2; /* $B68F CPX */ update_nz_inv_c(s_x - peek(0x4039));
      /* $B692 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xb69d) : 0xb694;
      branchTarget = true;
      break;
    }
    case 0xb694: {
      CYCLES(0xb694, 6);
      s_io_owed = 2; /* $B694 LDX */ s_x = update_nz(peek(0x4039));
      /* $B697 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xb6aa) : 0xb699;
      branchTarget = true;
      break;
    }
    case 0xb699: {
      CYCLES(0xb699, 0);
      /* $B699 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb699);
                      error_handler(s_pc);
      break;
    }
    case 0xb69d: {
      CYCLES(0xb69d, 0);
      /* $B69D ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb69d);
                      error_handler(s_pc);
      break;
    }
    case 0xb6aa: {
      CYCLES(0xb6aa, 7);
      /* $B6AA BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb6aa);
                      push16(0xb6ac);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb6ac: {
      CYCLES(0xb6ac, 0);
      /* $B6AC ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb6ac);
                      error_handler(s_pc);
      break;
    }
    case 0xb6b0: {
      CYCLES(0xb6b0, 8);
      /* $B6B0 LDY */ s_y = update_nz(0x02);
      /* $B6B2 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xb6b3: {
      CYCLES(0xb6b3, 7);
      s_io_owed = 2; /* $B6B3 LDA */ s_a = update_nz(peek(peek16_zpg(0xe0) + s_y));
      /* $B6B5 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xb701) : 0xb6b7;
      branchTarget = true;
      break;
    }
    case 0xb6b7: {
      CYCLES(0xb6b7, 7);
      /* $B6B7 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb6b7);
                      push16(0xb6b9);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb6b9: {
      CYCLES(0xb6b9, 0);
      /* $B6B9 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb6b9);
                      error_handler(s_pc);
      break;
    }
    case 0xb6ea: {
      CYCLES(0xb6ea, 8);
      /* $B6EA LDY */ s_y = update_nz(0x02);
      /* $B6EC RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xb701: {
      CYCLES(0xb701, 7);
      /* $B701 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb701);
                      push16(0xb703);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb703: {
      CYCLES(0xb703, 0);
      /* $B703 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb703);
                      error_handler(s_pc);
      break;
    }
    case 0xb707: {
      CYCLES(0xb707, 5);
      /* $B707 LDA */ s_a = update_nz(peek_zpg(0x67));
      /* $B709 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xb726) : 0xb70b;
      branchTarget = true;
      break;
    }
    case 0xb70b: {
      CYCLES(0xb70b, 19);
      /* $B70B LDA */ s_a = update_nz(0x01);
      s_io_owed = 13; /* $B70D STA */ poke(0xf026, s_a);
      /* $B710 LDA */ s_a = update_nz(peek_zpg(0x05));
      /* $B712 CLC */ s_status &= ~STATUS_C;
      /* $B713 ADC */ tmp = 0x31, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 2; /* $B715 STA */ poke(0xb6f5, s_a);
      /* $B718 LDX */ s_x = update_nz(0x08);
      s_pc = 0xb71a;
      break;
    }
    case 0xb71a: {
      CYCLES(0xb71a, 13);
      s_io_owed = 9; /* $B71A LDA */ s_a = update_nz(peek(0xb6ed + s_x));
      s_io_owed = 4; /* $B71D STA */ poke(0xf000 + s_x, s_a);
      /* $B720 DEX */ s_x = update_nz(s_x - 1);
      /* $B721 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xb71a) : 0xb723;
      branchTarget = true;
      break;
    }
    case 0xb723: {
      CYCLES(0xb723, 3);
      /* $B723 JMP */ s_pc = 0xb663;
      branchTarget = true;
      break;
    }
    case 0xb726: {
      CYCLES(0xb726, 0);
      /* $B726 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb726);
                      error_handler(s_pc);
      break;
    }
    case 0xb74b: {
      CYCLES(0xb74b, 17);
      /* $B74B LDA */ s_a = update_nz(0x00);
      /* $B74D STA */ poke_zpg(0x12, s_a);
      s_io_owed = 8; /* $B74F STA */ poke(0xb745, s_a);
      /* $B752 LDA */ s_a = update_nz(0x01);
      s_io_owed = 2; /* $B754 STA */ poke(0xb746, s_a);
      /* $B757 LDX */ s_x = update_nz(0x03);
      s_pc = 0xb759;
      break;
    }
    case 0xb759: {
      CYCLES(0xb759, 11);
      s_io_owed = 7; /* $B759 STX */ poke(0xb75f, s_x);
      /* $B75C BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb75c);
                      push16(0xb75e);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb75e: {
      CYCLES(0xb75e, 0);
      /* $B75E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb75e);
                      error_handler(s_pc);
      break;
    }
    case 0xb76a: {
      CYCLES(0xb76a, 5);
      /* $B76A LDA */ s_a = update_nz(peek_zpg(0xf4));
      /* $B76C BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xb7b4) : 0xb76e;
      branchTarget = true;
      break;
    }
    case 0xb76e: {
      CYCLES(0xb76e, 7);
      /* $B76E BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb76e);
                      push16(0xb770);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb770: {
      CYCLES(0xb770, 0);
      /* $B770 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb770);
                      error_handler(s_pc);
      break;
    }
    case 0xb779: {
      CYCLES(0xb779, 5);
      /* $B779 LDA */ s_a = update_nz(peek_zpg(0xf4));
      /* $B77B BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xb7b4) : 0xb77d;
      branchTarget = true;
      break;
    }
    case 0xb77d: {
      CYCLES(0xb77d, 7);
      /* $B77D BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb77d);
                      push16(0xb77f);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb77f: {
      CYCLES(0xb77f, 0);
      /* $B77F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb77f);
                      error_handler(s_pc);
      break;
    }
    case 0xb78d: {
      CYCLES(0xb78d, 5);
      /* $B78D LDA */ s_a = update_nz(peek_zpg(0xf4));
      /* $B78F BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xb7b4) : 0xb791;
      branchTarget = true;
      break;
    }
    case 0xb791: {
      CYCLES(0xb791, 0);
      /* $B791 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb791);
                      error_handler(s_pc);
      break;
    }
    case 0xb7b4: {
      CYCLES(0xb7b4, 4);
      /* $B7B4 DEX */ s_x = update_nz(s_x - 1);
      /* $B7B5 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xb759) : 0xb7b7;
      branchTarget = true;
      break;
    }
    case 0xb7b7: {
      CYCLES(0xb7b7, 6);
      /* $B7B7 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xb7b8: {
      CYCLES(0xb7b8, 7);
      /* $B7B8 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb7b8);
                      push16(0xb7ba);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb7ba: {
      CYCLES(0xb7ba, 0);
      /* $B7BA ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb7ba);
                      error_handler(s_pc);
      break;
    }
    case 0xb7d8: {
      CYCLES(0xb7d8, 7);
      /* $B7D8 LDA */ s_a = update_nz(peek_zpg(0x04));
      /* $B7DA LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $B7DB BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xb80b) : 0xb7dd;
      branchTarget = true;
      break;
    }
    case 0xb7dd: {
      CYCLES(0xb7dd, 18);
      /* $B7DD LDA */ s_a = update_nz(peek_zpg(0xf7));
      s_io_owed = 11; /* $B7DF STA */ poke(0xb7e8, s_a);
      s_io_owed = 7; /* $B7E2 STA */ poke(0xb806, s_a);
      /* $B7E5 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb7e5);
                      push16(0xb7e7);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb7e7: {
      CYCLES(0xb7e7, 0);
      /* $B7E7 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb7e7);
                      error_handler(s_pc);
      break;
    }
    case 0xb7ef: {
      CYCLES(0xb7ef, 6);
      s_io_owed = 2; /* $B7EF LDA */ s_a = update_nz(peek(0xf44f));
      /* $B7F2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xb80b) : 0xb7f4;
      branchTarget = true;
      break;
    }
    case 0xb7f4: {
      CYCLES(0xb7f4, 24);
      /* $B7F4 LDA */ s_a = update_nz(0x01);
      s_io_owed = 18; /* $B7F6 STA */ poke(0xf44f, s_a);
      /* $B7F9 CLC */ s_status &= ~STATUS_C;
      /* $B7FA LDA */ s_a = update_nz(peek_zpg(0xf7));
      /* $B7FC ADC */ tmp = 0x0a, s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 7; /* $B7FE STA */ poke(0xb807, s_a);
      /* $B801 BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb801);
                      push16(0xb803);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb803: {
      CYCLES(0xb803, 0);
      /* $B803 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb803);
                      error_handler(s_pc);
      break;
    }
    case 0xb80b: {
      CYCLES(0xb80b, 7);
      /* $B80B BRK */ fprintf(stderr, "Warning: BRK at $%04X\n", 0xb80b);
                      push16(0xb80d);
                      push8(s_status | STATUS_B);
                      s_pc = peek16(0xfffe);
      branchTarget = true;
      break;
    }
    case 0xb80d: {
      CYCLES(0xb80d, 0);
      /* $B80D ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xb80d);
                      error_handler(s_pc);
      break;
    }
    case 0xb818: {
      CYCLES(0xb818, 8);
      /* $B818 LDY */ s_y = update_nz(0x02);
      /* $B81A RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xbc00: {
      CYCLES(0xbc00, 3);
      /* $BC00 JMP */ s_pc = 0xbcd4;
      branchTarget = true;
      break;
    }
    case 0xbc03: {
      CYCLES(0xbc03, 3);
      /* $BC03 JMP */ s_pc = 0xbf00;
      branchTarget = true;
      break;
    }
    case 0xbc0e: {
      CYCLES(0xbc0e, 0);
      /* $BC0E ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xbc0e);
                      error_handler(s_pc);
      break;
    }
    case 0xbc10: {
      CYCLES(0xbc10, 19);
      /* $BC10 LDA */ s_a = update_nz(0x00);
      /* $BC12 LDY */ s_y = update_nz(peek_zpg(0x45));
      // WARNING: performs self modification.
      s_io_owed = 10; /* $BC14 STA */ poke(0xbcae, s_a);
      // WARNING: performs self modification.
      s_io_owed = 6; /* $BC17 STY */ poke(0xbcaf, s_y);
      /* $BC1A SEC */ s_status |= STATUS_C;
      /* $BC1B SBC */ tmp = 0x54, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $BC1D BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xbc21) : 0xbc1f;
      branchTarget = true;
      break;
    }
    case 0xbc1f: {
      CYCLES(0xbc1f, 4);
      /* $BC1F DEY */ s_y = update_nz(s_y - 1);
      /* $BC20 SEC */ s_status |= STATUS_C;
      s_pc = 0xbc21;
      break;
    }
    case 0xbc21: {
      CYCLES(0xbc21, 12);
      // WARNING: performs self modification.
      s_io_owed = 8; /* $BC21 STA */ poke(0xbc96, s_a);
      // WARNING: performs self modification.
      s_io_owed = 4; /* $BC24 STY */ poke(0xbc97, s_y);
      /* $BC27 SBC */ tmp = 0x57, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $BC29 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xbc2c) : 0xbc2b;
      branchTarget = true;
      break;
    }
    case 0xbc2b: {
      CYCLES(0xbc2b, 0);
      /* $BC2B ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xbc2b);
                      error_handler(s_pc);
      break;
    }
    case 0xbc2c: {
      CYCLES(0xbc2c, 10);
      // WARNING: performs self modification.
      s_io_owed = 6; /* $BC2C STA */ poke(0xbc6f, s_a);
      // WARNING: performs self modification.
      s_io_owed = 2; /* $BC2F STY */ poke(0xbc70, s_y);
      /* $BC32 LDY */ s_y = update_nz(0x20);
      s_pc = 0xbc34;
      break;
    }
    case 0xbc34: {
      CYCLES(0xbc34, 4);
      /* $BC34 DEY */ s_y = update_nz(s_y - 1);
      /* $BC35 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xbc0e) : 0xbc37;
      branchTarget = true;
      break;
    }
    case 0xbc37: {
      CYCLES(0xbc37, 6);
      s_io_owed = 2; /* $BC37 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BC3A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbc37) : 0xbc3c;
      branchTarget = true;
      break;
    }
    case 0xbc3c: {
      CYCLES(0xbc3c, 4);
      /* $BC3C EOR */ s_a = update_nz(s_a ^ 0xd5);
      /* $BC3E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbc34) : 0xbc40;
      branchTarget = true;
      break;
    }
    case 0xbc40: {
      CYCLES(0xbc40, 2);
      /* $BC40 NOP */ (void)0;
      s_pc = 0xbc41;
      break;
    }
    case 0xbc41: {
      CYCLES(0xbc41, 6);
      s_io_owed = 2; /* $BC41 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BC44 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbc41) : 0xbc46;
      branchTarget = true;
      break;
    }
    case 0xbc46: {
      CYCLES(0xbc46, 4);
      /* $BC46 CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $BC48 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbc3c) : 0xbc4a;
      branchTarget = true;
      break;
    }
    case 0xbc4a: {
      CYCLES(0xbc4a, 2);
      /* $BC4A NOP */ (void)0;
      s_pc = 0xbc4b;
      break;
    }
    case 0xbc4b: {
      CYCLES(0xbc4b, 6);
      s_io_owed = 2; /* $BC4B LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BC4E BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbc4b) : 0xbc50;
      branchTarget = true;
      break;
    }
    case 0xbc50: {
      CYCLES(0xbc50, 4);
      /* $BC50 CMP */ update_nz_inv_c(s_a - 0xad);
      /* $BC52 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbc3c) : 0xbc54;
      branchTarget = true;
      break;
    }
    case 0xbc54: {
      CYCLES(0xbc54, 4);
      /* $BC54 LDY */ s_y = update_nz(0xaa);
      /* $BC56 LDA */ s_a = update_nz(0x00);
      s_pc = 0xbc58;
      break;
    }
    case 0xbc58: {
      CYCLES(0xbc58, 3);
      /* $BC58 STA */ poke_zpg(0x4a, s_a);
      s_pc = 0xbc5a;
      break;
    }
    case 0xbc5a: {
      CYCLES(0xbc5a, 6);
      s_io_owed = 2; /* $BC5A LDX */ s_x = update_nz(peek(0xc0ec));
      /* $BC5D BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbc5a) : 0xbc5f;
      branchTarget = true;
      break;
    }
    case 0xbc5f: {
      CYCLES(0xbc5f, 16);
      s_io_owed = 12; /* $BC5F LDA */ s_a = update_nz(peek(0xbd00 + s_x));
      s_io_owed = 7; /* $BC62 STA */ poke(0x0200 + s_y, s_a);
      /* $BC65 EOR */ s_a = update_nz(s_a ^ peek_zpg(0x4a));
      /* $BC67 INY */ s_y = update_nz(s_y + 1);
      /* $BC68 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbc58) : 0xbc6a;
      branchTarget = true;
      break;
    }
    case 0xbc6a: {
      CYCLES(0xbc6a, 4);
      /* $BC6A LDY */ s_y = update_nz(0xaa);
      /* $BC6C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbc71) : 0xbc6e;
      branchTarget = true;
      break;
    }
    case 0xbc6e: {
      CYCLES(0xbc6e, 5);
      // WARNING: operand self modification.
      // WARNING: performs self modification.
      s_io_owed = 0; /* $BC6E STA */ poke(peek16(0xbc6f) + s_y, s_a);
      s_pc = 0xbc71;
      break;
    }
    case 0xbc71: {
      CYCLES(0xbc71, 6);
      s_io_owed = 2; /* $BC71 LDX */ s_x = update_nz(peek(0xc0ec));
      /* $BC74 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbc71) : 0xbc76;
      branchTarget = true;
      break;
    }
    case 0xbc76: {
      CYCLES(0xbc76, 16);
      s_io_owed = 12; /* $BC76 EOR */ s_a = update_nz(s_a ^ peek(0xbd00 + s_x));
      s_io_owed = 8; /* $BC79 LDX */ s_x = update_nz(peek(0x0200 + s_y));
      s_io_owed = 4; /* $BC7C EOR */ s_a = update_nz(s_a ^ peek(0xbe00 + s_x));
      /* $BC7F INY */ s_y = update_nz(s_y + 1);
      /* $BC80 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbc6e) : 0xbc82;
      branchTarget = true;
      break;
    }
    case 0xbc82: {
      CYCLES(0xbc82, 7);
      /* $BC82 PHA */ push8(s_a);
      /* $BC83 AND */ s_a = update_nz(s_a & 0xfc);
      /* $BC85 LDY */ s_y = update_nz(0xaa);
      s_pc = 0xbc87;
      break;
    }
    case 0xbc87: {
      CYCLES(0xbc87, 6);
      s_io_owed = 2; /* $BC87 LDX */ s_x = update_nz(peek(0xc0ec));
      /* $BC8A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbc87) : 0xbc8c;
      branchTarget = true;
      break;
    }
    case 0xbc8c: {
      CYCLES(0xbc8c, 21);
      s_io_owed = 17; /* $BC8C EOR */ s_a = update_nz(s_a ^ peek(0xbd00 + s_x));
      s_io_owed = 13; /* $BC8F LDX */ s_x = update_nz(peek(0x0200 + s_y));
      s_io_owed = 9; /* $BC92 EOR */ s_a = update_nz(s_a ^ peek(0xbe01 + s_x));
      // WARNING: operand self modification.
      s_io_owed = 4; /* $BC95 STA */ poke(peek16(0xbc96) + s_y, s_a);
      /* $BC98 INY */ s_y = update_nz(s_y + 1);
      /* $BC99 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbc87) : 0xbc9b;
      branchTarget = true;
      break;
    }
    case 0xbc9b: {
      CYCLES(0xbc9b, 6);
      s_io_owed = 2; /* $BC9B LDX */ s_x = update_nz(peek(0xc0ec));
      /* $BC9E BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbc9b) : 0xbca0;
      branchTarget = true;
      break;
    }
    case 0xbca0: {
      CYCLES(0xbca0, 4);
      /* $BCA0 AND */ s_a = update_nz(s_a & 0xfc);
      /* $BCA2 LDY */ s_y = update_nz(0xac);
      s_pc = 0xbca4;
      break;
    }
    case 0xbca4: {
      CYCLES(0xbca4, 17);
      s_io_owed = 13; /* $BCA4 EOR */ s_a = update_nz(s_a ^ peek(0xbd00 + s_x));
      s_io_owed = 9; /* $BCA7 LDX */ s_x = update_nz(peek(0x01fe + s_y));
      s_io_owed = 5; /* $BCAA EOR */ s_a = update_nz(s_a ^ peek(0xbe02 + s_x));
      // WARNING: operand self modification.
      s_io_owed = 0; /* $BCAD STA */ poke(peek16(0xbcae) + s_y, s_a);
      s_pc = 0xbcb0;
      break;
    }
    case 0xbcb0: {
      CYCLES(0xbcb0, 6);
      s_io_owed = 2; /* $BCB0 LDX */ s_x = update_nz(peek(0xc0ec));
      /* $BCB3 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbcb0) : 0xbcb5;
      branchTarget = true;
      break;
    }
    case 0xbcb5: {
      CYCLES(0xbcb5, 4);
      /* $BCB5 INY */ s_y = update_nz(s_y + 1);
      /* $BCB6 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbca4) : 0xbcb8;
      branchTarget = true;
      break;
    }
    case 0xbcb8: {
      CYCLES(0xbcb8, 12);
      /* $BCB8 AND */ s_a = update_nz(s_a & 0xfc);
      s_io_owed = 6; /* $BCBA EOR */ s_a = update_nz(s_a ^ peek(0xbd00 + s_x));
      /* $BCBD LDX */ s_x = update_nz(0x60);
      /* $BCBF TAY */ s_y = update_nz(s_a);
      /* $BCC0 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbccb) : 0xbcc2;
      branchTarget = true;
      break;
    }
    case 0xbcc2: {
      CYCLES(0xbcc2, 6);
      s_io_owed = 2; /* $BCC2 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BCC5 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbcc2) : 0xbcc7;
      branchTarget = true;
      break;
    }
    case 0xbcc7: {
      CYCLES(0xbcc7, 4);
      /* $BCC7 CMP */ update_nz_inv_c(s_a - 0xde);
      /* $BCC9 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xbccd) : 0xbccb;
      branchTarget = true;
      break;
    }
    case 0xbccb: {
      CYCLES(0xbccb, 0);
      /* $BCCB ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xbccb);
                      error_handler(s_pc);
      break;
    }
    case 0xbccd: {
      CYCLES(0xbccd, 20);
      /* $BCCD CLC */ s_status &= ~STATUS_C;
      /* $BCCE PLA */ s_a = update_nz(pop8());
      /* $BCCF LDY */ s_y = update_nz(0x55);
      s_io_owed = 6; /* $BCD1 STA */ poke(peek16_zpg(0x44) + s_y, s_a);
      /* $BCD3 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xbcd4: {
      CYCLES(0xbcd4, 5);
      /* $BCD4 ASL */ s_a = update_nzc(s_a << 1);
      /* $BCD5 STA */ poke_zpg(0x4a, s_a);
      s_pc = 0xbcd7;
      break;
    }
    case 0xbcd7: {
      CYCLES(0xbcd7, 14);
      s_io_owed = 10; /* $BCD7 LDA */ s_a = update_nz(peek(0xbc0c));
      /* $BCDA STA */ poke_zpg(0x4b, s_a);
      /* $BCDC SEC */ s_status |= STATUS_C;
      /* $BCDD SBC */ tmp = peek_zpg(0x4a), s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $BCDF BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xbd10) : 0xbce1;
      branchTarget = true;
      break;
    }
    case 0xbce1: {
      CYCLES(0xbce1, 2);
      /* $BCE1 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xbce8) : 0xbce3;
      branchTarget = true;
      break;
    }
    case 0xbce3: {
      CYCLES(0xbce3, 8);
      s_io_owed = 2; /* $BCE3 INC */ tmp16 = 0xbc0c, poke(tmp16, update_nz(peek(tmp16) + 1));
      /* $BCE6 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xbceb) : 0xbce8;
      branchTarget = true;
      break;
    }
    case 0xbce8: {
      CYCLES(0xbce8, 6);
      s_io_owed = 0; /* $BCE8 DEC */ tmp16 = 0xbc0c, poke(tmp16, update_nz(peek(tmp16) - 1));
      s_pc = 0xbceb;
      break;
    }
    case 0xbceb: {
      CYCLES(0xbceb, 6);
      /* $BCEB JSR */ push16(0xbced), s_pc = 0xbd04;
      branchTarget = true;
      break;
    }
    case 0xbcee: {
      CYCLES(0xbcee, 6);
      /* $BCEE JSR */ push16(0xbcf0), s_pc = 0xbd11;
      branchTarget = true;
      break;
    }
    case 0xbcf1: {
      CYCLES(0xbcf1, 21);
      /* $BCF1 LDA */ s_a = update_nz(peek_zpg(0x4b));
      /* $BCF3 AND */ s_a = update_nz(s_a & 0x03);
      /* $BCF5 ASL */ s_a = update_nzc(s_a << 1);
      /* $BCF6 ORA */ s_a = update_nz(s_a | 0x60);
      /* $BCF8 TAY */ s_y = update_nz(s_a);
      s_io_owed = 6; /* $BCF9 LDA */ s_a = update_nz(peek(0xc080 + s_y));
      /* $BCFC JSR */ push16(0xbcfe), s_pc = 0xbd11;
      branchTarget = true;
      break;
    }
    case 0xbcff: {
      CYCLES(0xbcff, 2);
      /* $BCFF BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xbcd7) : 0xbd01;
      branchTarget = true;
      break;
    }
    case 0xbd01: {
      CYCLES(0xbd01, 0);
      /* $BD01 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xbd01);
                      error_handler(s_pc);
      break;
    }
    case 0xbd04: {
      CYCLES(0xbd04, 16);
      s_io_owed = 12; /* $BD04 LDA */ s_a = update_nz(peek(0xbc0c));
      /* $BD07 AND */ s_a = update_nz(s_a & 0x03);
      /* $BD09 ASL */ s_a = update_nzc(s_a << 1);
      /* $BD0A ORA */ s_a = update_nz(s_a | 0x60);
      /* $BD0C TAY */ s_y = update_nz(s_a);
      s_io_owed = 0; /* $BD0D LDA */ s_a = update_nz(peek(0xc081 + s_y));
      s_pc = 0xbd10;
      break;
    }
    case 0xbd10: {
      CYCLES(0xbd10, 6);
      /* $BD10 RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xbd11: {
      CYCLES(0xbd11, 4);
      /* $BD11 LDA */ s_a = update_nz(0x28);
      /* $BD13 SEC */ s_status |= STATUS_C;
      s_pc = 0xbd14;
      break;
    }
    case 0xbd14: {
      CYCLES(0xbd14, 3);
      /* $BD14 PHA */ push8(s_a);
      s_pc = 0xbd15;
      break;
    }
    case 0xbd15: {
      CYCLES(0xbd15, 4);
      /* $BD15 SBC */ tmp = 0x01, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $BD17 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd15) : 0xbd19;
      branchTarget = true;
      break;
    }
    case 0xbd19: {
      CYCLES(0xbd19, 8);
      /* $BD19 PLA */ s_a = update_nz(pop8());
      /* $BD1A SBC */ tmp = 0x01, s_a = s_status & STATUS_D ? sbc_decimal(s_a, tmp) : update_nzv_inv_c(s_a - tmp - (~s_status & STATUS_C), s_a, ~tmp);
      /* $BD1C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd14) : 0xbd1e;
      branchTarget = true;
      break;
    }
    case 0xbd1e: {
      CYCLES(0xbd1e, 6);
      /* $BD1E RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xbd1f: {
      CYCLES(0xbd1f, 0);
      /* $BD1F ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xbd1f);
                      error_handler(s_pc);
      break;
    }
    case 0xbd21: {
      CYCLES(0xbd21, 5);
      /* $BD21 LDY */ s_y = update_nz(0xfc);
      /* $BD23 STY */ poke_zpg(0x4a, s_y);
      s_pc = 0xbd25;
      break;
    }
    case 0xbd25: {
      CYCLES(0xbd25, 4);
      /* $BD25 INY */ s_y = update_nz(s_y + 1);
      /* $BD26 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd2c) : 0xbd28;
      branchTarget = true;
      break;
    }
    case 0xbd28: {
      CYCLES(0xbd28, 7);
      /* $BD28 INC */ tmp16 = 0x4a, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $BD2A BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xbd1f) : 0xbd2c;
      branchTarget = true;
      break;
    }
    case 0xbd2c: {
      CYCLES(0xbd2c, 6);
      s_io_owed = 2; /* $BD2C LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BD2F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbd2c) : 0xbd31;
      branchTarget = true;
      break;
    }
    case 0xbd31: {
      CYCLES(0xbd31, 4);
      /* $BD31 CMP */ update_nz_inv_c(s_a - 0xd5);
      /* $BD33 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd25) : 0xbd35;
      branchTarget = true;
      break;
    }
    case 0xbd35: {
      CYCLES(0xbd35, 2);
      /* $BD35 NOP */ (void)0;
      s_pc = 0xbd36;
      break;
    }
    case 0xbd36: {
      CYCLES(0xbd36, 6);
      s_io_owed = 2; /* $BD36 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BD39 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbd36) : 0xbd3b;
      branchTarget = true;
      break;
    }
    case 0xbd3b: {
      CYCLES(0xbd3b, 4);
      /* $BD3B CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $BD3D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd31) : 0xbd3f;
      branchTarget = true;
      break;
    }
    case 0xbd3f: {
      CYCLES(0xbd3f, 2);
      /* $BD3F LDY */ s_y = update_nz(0x03);
      s_pc = 0xbd41;
      break;
    }
    case 0xbd41: {
      CYCLES(0xbd41, 6);
      s_io_owed = 2; /* $BD41 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BD44 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbd41) : 0xbd46;
      branchTarget = true;
      break;
    }
    case 0xbd46: {
      CYCLES(0xbd46, 4);
      /* $BD46 CMP */ update_nz_inv_c(s_a - 0x96);
      /* $BD48 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd31) : 0xbd4a;
      branchTarget = true;
      break;
    }
    case 0xbd4a: {
      CYCLES(0xbd4a, 2);
      /* $BD4A LDA */ s_a = update_nz(0x00);
      s_pc = 0xbd4c;
      break;
    }
    case 0xbd4c: {
      CYCLES(0xbd4c, 3);
      /* $BD4C STA */ poke_zpg(0x4b, s_a);
      s_pc = 0xbd4e;
      break;
    }
    case 0xbd4e: {
      CYCLES(0xbd4e, 6);
      s_io_owed = 2; /* $BD4E LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BD51 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbd4e) : 0xbd53;
      branchTarget = true;
      break;
    }
    case 0xbd53: {
      CYCLES(0xbd53, 5);
      /* $BD53 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      /* $BD54 STA */ poke_zpg(0x4a, s_a);
      s_pc = 0xbd56;
      break;
    }
    case 0xbd56: {
      CYCLES(0xbd56, 6);
      s_io_owed = 2; /* $BD56 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BD59 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbd56) : 0xbd5b;
      branchTarget = true;
      break;
    }
    case 0xbd5b: {
      CYCLES(0xbd5b, 15);
      /* $BD5B AND */ s_a = update_nz(s_a & peek_zpg(0x4a));
      s_io_owed = 7; /* $BD5D STA */ poke(0x0038 + s_y, s_a);
      /* $BD60 EOR */ s_a = update_nz(s_a ^ peek_zpg(0x4b));
      /* $BD62 DEY */ s_y = update_nz(s_y - 1);
      /* $BD63 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbd4c) : 0xbd65;
      branchTarget = true;
      break;
    }
    case 0xbd65: {
      CYCLES(0xbd65, 4);
      /* $BD65 TAY */ s_y = update_nz(s_a);
      /* $BD66 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd1f) : 0xbd68;
      branchTarget = true;
      break;
    }
    case 0xbd68: {
      CYCLES(0xbd68, 6);
      s_io_owed = 2; /* $BD68 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BD6B BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbd68) : 0xbd6d;
      branchTarget = true;
      break;
    }
    case 0xbd6d: {
      CYCLES(0xbd6d, 4);
      /* $BD6D CMP */ update_nz_inv_c(s_a - 0xde);
      /* $BD6F BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd1f) : 0xbd71;
      branchTarget = true;
      break;
    }
    case 0xbd71: {
      CYCLES(0xbd71, 2);
      /* $BD71 NOP */ (void)0;
      s_pc = 0xbd72;
      break;
    }
    case 0xbd72: {
      CYCLES(0xbd72, 6);
      s_io_owed = 2; /* $BD72 LDA */ s_a = update_nz(peek(0xc0ec));
      /* $BD75 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbd72) : 0xbd77;
      branchTarget = true;
      break;
    }
    case 0xbd77: {
      CYCLES(0xbd77, 4);
      /* $BD77 CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $BD79 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbd1f) : 0xbd7b;
      branchTarget = true;
      break;
    }
    case 0xbd7b: {
      CYCLES(0xbd7b, 8);
      /* $BD7B CLC */ s_status &= ~STATUS_C;
      /* $BD7C RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xbf00: {
      CYCLES(0xbf00, 19);
      /* $BF00 PHA */ push8(s_a);
      /* $BF01 LDA */ s_a = update_nz(0x00);
      s_io_owed = 10; /* $BF03 STA */ poke(0xbc0d, s_a);
      /* $BF06 PLA */ s_a = update_nz(pop8());
      /* $BF07 JSR */ push16(0xbf09), s_pc = 0xbf1c;
      branchTarget = true;
      break;
    }
    case 0xbf0a: {
      CYCLES(0xbf0a, 6);
      s_io_owed = 2; /* $BF0A LDA */ s_a = update_nz(peek(0xbc0d));
      /* $BF0D BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbf10) : 0xbf0f;
      branchTarget = true;
      break;
    }
    case 0xbf0f: {
      CYCLES(0xbf0f, 6);
      /* $BF0F RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xbf10: {
      CYCLES(0xbf10, 0);
      /* $BF10 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xbf10);
                      error_handler(s_pc);
      break;
    }
    case 0xbf1c: {
      CYCLES(0xbf1c, 6);
      /* $BF1C JSR */ push16(0xbf1e), s_pc = 0xbcd4;
      branchTarget = true;
      break;
    }
    case 0xbf1f: {
      CYCLES(0xbf1f, 2);
      /* $BF1F LDY */ s_y = update_nz(0x0f);
      s_pc = 0xbf21;
      break;
    }
    case 0xbf21: {
      CYCLES(0xbf21, 18);
      s_io_owed = 14; /* $BF21 LDA */ s_a = update_nz(peek(0xbf64 + s_y));
      /* $BF24 CLC */ s_status &= ~STATUS_C;
      /* $BF25 ADC */ tmp = peek_zpg(0x3e), s_a = s_status & STATUS_D ? adc_decimal(s_a, tmp) : update_nzvc(s_a + tmp + (s_status & STATUS_C), s_a, tmp);
      s_io_owed = 4; /* $BF27 STA */ poke(0xbf74 + s_y, s_a);
      /* $BF2A DEY */ s_y = update_nz(s_y - 1);
      /* $BF2B BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbf21) : 0xbf2d;
      branchTarget = true;
      break;
    }
    case 0xbf2d: {
      CYCLES(0xbf2d, 7);
      /* $BF2D LDX */ s_x = update_nz(0x60);
      /* $BF2F LDA */ s_a = update_nz(0x60);
      /* $BF31 STA */ poke_zpg(0x40, s_a);
      s_pc = 0xbf33;
      break;
    }
    case 0xbf33: {
      CYCLES(0xbf33, 7);
      /* $BF33 DEC */ tmp16 = 0x40, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) - 1));
      /* $BF35 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xbf60) : 0xbf37;
      branchTarget = true;
      break;
    }
    case 0xbf37: {
      CYCLES(0xbf37, 6);
      /* $BF37 JSR */ push16(0xbf39), s_pc = 0xbd21;
      branchTarget = true;
      break;
    }
    case 0xbf3a: {
      CYCLES(0xbf3a, 2);
      /* $BF3A BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xbf33) : 0xbf3c;
      branchTarget = true;
      break;
    }
    case 0xbf3c: {
      CYCLES(0xbf3c, 9);
      /* $BF3C LDY */ s_y = update_nz(peek_zpg(0x39));
      s_io_owed = 2; /* $BF3E LDA */ s_a = update_nz(peek(0xbf74 + s_y));
      /* $BF41 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xbf33) : 0xbf43;
      branchTarget = true;
      break;
    }
    case 0xbf43: {
      CYCLES(0xbf43, 14);
      // WARNING: performs self modification.
      /* $BF43 STA */ poke_zpg(0x45, s_a);
      /* $BF45 LDA */ s_a = update_nz(0x00);
      /* $BF47 STA */ poke_zpg(0x44, s_a);
      /* $BF49 JSR */ push16(0xbf4b), s_pc = 0xbc10;
      branchTarget = true;
      break;
    }
    case 0xbf4c: {
      CYCLES(0xbf4c, 2);
      /* $BF4C BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xbf33) : 0xbf4e;
      branchTarget = true;
      break;
    }
    case 0xbf4e: {
      CYCLES(0xbf4e, 12);
      /* $BF4E LDY */ s_y = update_nz(peek_zpg(0x39));
      /* $BF50 LDA */ s_a = update_nz(0x00);
      s_io_owed = 2; /* $BF52 STA */ poke(0xbf74 + s_y, s_a);
      /* $BF55 LDY */ s_y = update_nz(0x0f);
      s_pc = 0xbf57;
      break;
    }
    case 0xbf57: {
      CYCLES(0xbf57, 6);
      s_io_owed = 2; /* $BF57 LDA */ s_a = update_nz(peek(0xbf74 + s_y));
      /* $BF5A BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xbf33) : 0xbf5c;
      branchTarget = true;
      break;
    }
    case 0xbf5c: {
      CYCLES(0xbf5c, 4);
      /* $BF5C DEY */ s_y = update_nz(s_y - 1);
      /* $BF5D BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xbf57) : 0xbf5f;
      branchTarget = true;
      break;
    }
    case 0xbf5f: {
      CYCLES(0xbf5f, 6);
      /* $BF5F RTS */ s_pc = pop16() + 1;
      branchTarget = true;
      break;
    }
    case 0xbf60: {
      CYCLES(0xbf60, 0);
      /* $BF60 ??? */ fprintf(stderr, "Warning: INVALID at $%04X\n", 0xbf60);
                      error_handler(s_pc);
      break;
    }
    case 0xc600: {
      CYCLES(0xc600, 6);
      /* $C600 LDX */ s_x = update_nz(0x20);
      /* $C602 LDY */ s_y = update_nz(0x00);
      /* $C604 LDX */ s_x = update_nz(0x03);
      s_pc = 0xc606;
      break;
    }
    case 0xc606: {
      CYCLES(0xc606, 12);
      /* $C606 STX */ poke_zpg(0x3c, s_x);
      /* $C608 TXA */ s_a = update_nz(s_x);
      /* $C609 ASL */ s_a = update_nzc(s_a << 1);
      /* $C60A BIT */ tmp = peek_zpg(0x3c), s_status = (s_status & ~(0xC0 | STATUS_Z)) | (tmp & 0xC0) | (s_a & tmp ? 0 : STATUS_Z);
      /* $C60C BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xc61e) : 0xc60e;
      branchTarget = true;
      break;
    }
    case 0xc60e: {
      CYCLES(0xc60e, 7);
      /* $C60E ORA */ s_a = update_nz(s_a | peek_zpg(0x3c));
      /* $C610 EOR */ s_a = update_nz(s_a ^ 0xff);
      /* $C612 AND */ s_a = update_nz(s_a & 0x7e);
      s_pc = 0xc614;
      break;
    }
    case 0xc614: {
      CYCLES(0xc614, 2);
      /* $C614 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xc61e) : 0xc616;
      branchTarget = true;
      break;
    }
    case 0xc616: {
      CYCLES(0xc616, 4);
      /* $C616 LSR */ set_c_to_bit0(s_a), s_a = update_nz(s_a >> 1);
      /* $C617 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc614) : 0xc619;
      branchTarget = true;
      break;
    }
    case 0xc619: {
      CYCLES(0xc619, 9);
      /* $C619 TYA */ s_a = update_nz(s_y);
      s_io_owed = 2; /* $C61A STA */ poke(0x0356 + s_x, s_a);
      /* $C61D INY */ s_y = update_nz(s_y + 1);
      s_pc = 0xc61e;
      break;
    }
    case 0xc61e: {
      CYCLES(0xc61e, 4);
      /* $C61E INX */ s_x = update_nz(s_x + 1);
      /* $C61F BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc606) : 0xc621;
      branchTarget = true;
      break;
    }
    case 0xc621: {
      CYCLES(0xc621, 6);
      /* $C621 JSR */ push16(0xc623), s_pc = 0xff58;
      branchTarget = true;
      break;
    }
    case 0xc624: {
      CYCLES(0xc624, 37);
      /* $C624 TSX */ s_x = update_nz(s_sp);
      s_io_owed = 31; /* $C625 LDA */ s_a = update_nz(peek(0x0100 + s_x));
      /* $C628 ASL */ s_a = update_nzc(s_a << 1);
      /* $C629 ASL */ s_a = update_nzc(s_a << 1);
      /* $C62A ASL */ s_a = update_nzc(s_a << 1);
      /* $C62B ASL */ s_a = update_nzc(s_a << 1);
      /* $C62C STA */ poke_zpg(0x2b, s_a);
      /* $C62E TAX */ s_x = update_nz(s_a);
      s_io_owed = 14; /* $C62F LDA */ s_a = update_nz(peek(0xc08e + s_x));
      s_io_owed = 10; /* $C632 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      s_io_owed = 6; /* $C635 LDA */ s_a = update_nz(peek(0xc08a + s_x));
      s_io_owed = 2; /* $C638 LDA */ s_a = update_nz(peek(0xc089 + s_x));
      /* $C63B LDY */ s_y = update_nz(0x50);
      s_pc = 0xc63d;
      break;
    }
    case 0xc63d: {
      CYCLES(0xc63d, 27);
      s_io_owed = 23; /* $C63D LDA */ s_a = update_nz(peek(0xc080 + s_x));
      /* $C640 TYA */ s_a = update_nz(s_y);
      /* $C641 AND */ s_a = update_nz(s_a & 0x03);
      /* $C643 ASL */ s_a = update_nzc(s_a << 1);
      /* $C644 ORA */ s_a = update_nz(s_a | peek_zpg(0x2b));
      /* $C646 TAX */ s_x = update_nz(s_a);
      s_io_owed = 8; /* $C647 LDA */ s_a = update_nz(peek(0xc081 + s_x));
      /* $C64A LDA */ s_a = update_nz(0x56);
      /* $C64C JSR */ push16(0xc64e), s_pc = 0xfca8;
      branchTarget = true;
      break;
    }
    case 0xc64f: {
      CYCLES(0xc64f, 4);
      /* $C64F DEY */ s_y = update_nz(s_y - 1);
      /* $C650 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc63d) : 0xc652;
      branchTarget = true;
      break;
    }
    case 0xc652: {
      CYCLES(0xc652, 14);
      /* $C652 STA */ poke_zpg(0x26, s_a);
      /* $C654 STA */ poke_zpg(0x3d, s_a);
      /* $C656 STA */ poke_zpg(0x41, s_a);
      /* $C658 LDA */ s_a = update_nz(0x08);
      /* $C65A STA */ poke_zpg(0x27, s_a);
      s_pc = 0xc65c;
      break;
    }
    case 0xc65c: {
      CYCLES(0xc65c, 2);
      /* $C65C CLC */ s_status &= ~STATUS_C;
      s_pc = 0xc65d;
      break;
    }
    case 0xc65d: {
      CYCLES(0xc65d, 3);
      /* $C65D PHP */ push8(s_status | STATUS_B);
      s_pc = 0xc65e;
      break;
    }
    case 0xc65e: {
      CYCLES(0xc65e, 6);
      s_io_owed = 2; /* $C65E LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $C661 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc65e) : 0xc663;
      branchTarget = true;
      break;
    }
    case 0xc663: {
      CYCLES(0xc663, 4);
      /* $C663 EOR */ s_a = update_nz(s_a ^ 0xd5);
      /* $C665 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc65e) : 0xc667;
      branchTarget = true;
      break;
    }
    case 0xc667: {
      CYCLES(0xc667, 6);
      s_io_owed = 2; /* $C667 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $C66A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc667) : 0xc66c;
      branchTarget = true;
      break;
    }
    case 0xc66c: {
      CYCLES(0xc66c, 4);
      /* $C66C CMP */ update_nz_inv_c(s_a - 0xaa);
      /* $C66E BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc663) : 0xc670;
      branchTarget = true;
      break;
    }
    case 0xc670: {
      CYCLES(0xc670, 2);
      /* $C670 NOP */ (void)0;
      s_pc = 0xc671;
      break;
    }
    case 0xc671: {
      CYCLES(0xc671, 6);
      s_io_owed = 2; /* $C671 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $C674 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc671) : 0xc676;
      branchTarget = true;
      break;
    }
    case 0xc676: {
      CYCLES(0xc676, 4);
      /* $C676 CMP */ update_nz_inv_c(s_a - 0x96);
      /* $C678 BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xc683) : 0xc67a;
      branchTarget = true;
      break;
    }
    case 0xc67a: {
      CYCLES(0xc67a, 6);
      /* $C67A PLP */ s_status = pop8() & ~STATUS_B;
      /* $C67B BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xc65c) : 0xc67d;
      branchTarget = true;
      break;
    }
    case 0xc67d: {
      CYCLES(0xc67d, 4);
      /* $C67D EOR */ s_a = update_nz(s_a ^ 0xad);
      /* $C67F BEQ */ s_pc = s_status & STATUS_Z ? (s_cycles++, s_remaining_cycles--, 0xc6a6) : 0xc681;
      branchTarget = true;
      break;
    }
    case 0xc681: {
      CYCLES(0xc681, 2);
      /* $C681 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc65c) : 0xc683;
      branchTarget = true;
      break;
    }
    case 0xc683: {
      CYCLES(0xc683, 2);
      /* $C683 LDY */ s_y = update_nz(0x03);
      s_pc = 0xc685;
      break;
    }
    case 0xc685: {
      CYCLES(0xc685, 3);
      /* $C685 STA */ poke_zpg(0x40, s_a);
      s_pc = 0xc687;
      break;
    }
    case 0xc687: {
      CYCLES(0xc687, 6);
      s_io_owed = 2; /* $C687 LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $C68A BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc687) : 0xc68c;
      branchTarget = true;
      break;
    }
    case 0xc68c: {
      CYCLES(0xc68c, 5);
      /* $C68C ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      /* $C68D STA */ poke_zpg(0x3c, s_a);
      s_pc = 0xc68f;
      break;
    }
    case 0xc68f: {
      CYCLES(0xc68f, 6);
      s_io_owed = 2; /* $C68F LDA */ s_a = update_nz(peek(0xc08c + s_x));
      /* $C692 BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc68f) : 0xc694;
      branchTarget = true;
      break;
    }
    case 0xc694: {
      CYCLES(0xc694, 7);
      /* $C694 AND */ s_a = update_nz(s_a & peek_zpg(0x3c));
      /* $C696 DEY */ s_y = update_nz(s_y - 1);
      /* $C697 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc685) : 0xc699;
      branchTarget = true;
      break;
    }
    case 0xc699: {
      CYCLES(0xc699, 9);
      /* $C699 PLP */ s_status = pop8() & ~STATUS_B;
      /* $C69A CMP */ update_nz_inv_c(s_a - peek_zpg(0x3d));
      /* $C69C BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc65c) : 0xc69e;
      branchTarget = true;
      break;
    }
    case 0xc69e: {
      CYCLES(0xc69e, 8);
      /* $C69E LDA */ s_a = update_nz(peek_zpg(0x40));
      /* $C6A0 CMP */ update_nz_inv_c(s_a - peek_zpg(0x41));
      /* $C6A2 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc65c) : 0xc6a4;
      branchTarget = true;
      break;
    }
    case 0xc6a4: {
      CYCLES(0xc6a4, 2);
      /* $C6A4 BCS */ s_pc = s_status & STATUS_C ? (s_cycles++, s_remaining_cycles--, 0xc65d) : 0xc6a6;
      branchTarget = true;
      break;
    }
    case 0xc6a6: {
      CYCLES(0xc6a6, 2);
      /* $C6A6 LDY */ s_y = update_nz(0x56);
      s_pc = 0xc6a8;
      break;
    }
    case 0xc6a8: {
      CYCLES(0xc6a8, 3);
      /* $C6A8 STY */ poke_zpg(0x3c, s_y);
      s_pc = 0xc6aa;
      break;
    }
    case 0xc6aa: {
      CYCLES(0xc6aa, 6);
      s_io_owed = 2; /* $C6AA LDY */ s_y = update_nz(peek(0xc08c + s_x));
      /* $C6AD BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc6aa) : 0xc6af;
      branchTarget = true;
      break;
    }
    case 0xc6af: {
      CYCLES(0xc6af, 16);
      s_io_owed = 12; /* $C6AF EOR */ s_a = update_nz(s_a ^ peek(0x02d6 + s_y));
      /* $C6B2 LDY */ s_y = update_nz(peek_zpg(0x3c));
      /* $C6B4 DEY */ s_y = update_nz(s_y - 1);
      s_io_owed = 2; /* $C6B5 STA */ poke(0x0300 + s_y, s_a);
      /* $C6B8 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc6a8) : 0xc6ba;
      branchTarget = true;
      break;
    }
    case 0xc6ba: {
      CYCLES(0xc6ba, 3);
      /* $C6BA STY */ poke_zpg(0x3c, s_y);
      s_pc = 0xc6bc;
      break;
    }
    case 0xc6bc: {
      CYCLES(0xc6bc, 6);
      s_io_owed = 2; /* $C6BC LDY */ s_y = update_nz(peek(0xc08c + s_x));
      /* $C6BF BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc6bc) : 0xc6c1;
      branchTarget = true;
      break;
    }
    case 0xc6c1: {
      CYCLES(0xc6c1, 17);
      s_io_owed = 13; /* $C6C1 EOR */ s_a = update_nz(s_a ^ peek(0x02d6 + s_y));
      /* $C6C4 LDY */ s_y = update_nz(peek_zpg(0x3c));
      s_io_owed = 4; /* $C6C6 STA */ poke(peek16_zpg(0x26) + s_y, s_a);
      /* $C6C8 INY */ s_y = update_nz(s_y + 1);
      /* $C6C9 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc6ba) : 0xc6cb;
      branchTarget = true;
      break;
    }
    case 0xc6cb: {
      CYCLES(0xc6cb, 6);
      s_io_owed = 2; /* $C6CB LDY */ s_y = update_nz(peek(0xc08c + s_x));
      /* $C6CE BPL */ s_pc = !(s_status & STATUS_N) ? (s_cycles++, s_remaining_cycles--, 0xc6cb) : 0xc6d0;
      branchTarget = true;
      break;
    }
    case 0xc6d0: {
      CYCLES(0xc6d0, 4);
      s_io_owed = 0; /* $C6D0 EOR */ s_a = update_nz(s_a ^ peek(0x02d6 + s_y));
      s_pc = 0xc6d3;
      break;
    }
    case 0xc6d3: {
      CYCLES(0xc6d3, 2);
      /* $C6D3 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc65c) : 0xc6d5;
      branchTarget = true;
      break;
    }
    case 0xc6d5: {
      CYCLES(0xc6d5, 2);
      /* $C6D5 LDY */ s_y = update_nz(0x00);
      s_pc = 0xc6d7;
      break;
    }
    case 0xc6d7: {
      CYCLES(0xc6d7, 2);
      /* $C6D7 LDX */ s_x = update_nz(0x56);
      s_pc = 0xc6d9;
      break;
    }
    case 0xc6d9: {
      CYCLES(0xc6d9, 4);
      /* $C6D9 DEX */ s_x = update_nz(s_x - 1);
      /* $C6DA BMI */ s_pc = s_status & STATUS_N ? (s_cycles++, s_remaining_cycles--, 0xc6d7) : 0xc6dc;
      branchTarget = true;
      break;
    }
    case 0xc6dc: {
      CYCLES(0xc6dc, 33);
      s_io_owed = 28; /* $C6DC LDA */ s_a = update_nz(peek(peek16_zpg(0x26) + s_y));
      s_io_owed = 21; /* $C6DE LSR */ tmp16 = 0x0300 + s_x, tmp = peek(tmp16), set_c_to_bit0(tmp), poke(tmp16, update_nz(tmp >> 1));
      /* $C6E1 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      s_io_owed = 12; /* $C6E2 LSR */ tmp16 = 0x0300 + s_x, tmp = peek(tmp16), set_c_to_bit0(tmp), poke(tmp16, update_nz(tmp >> 1));
      /* $C6E5 ROL */ tmp = s_a, s_a = update_nz((tmp << 1) | (s_status & STATUS_C)), set_c_to_bit0(tmp >> 7);
      s_io_owed = 4; /* $C6E6 STA */ poke(peek16_zpg(0x26) + s_y, s_a);
      /* $C6E8 INY */ s_y = update_nz(s_y + 1);
      /* $C6E9 BNE */ s_pc = !(s_status & STATUS_Z) ? (s_cycles++, s_remaining_cycles--, 0xc6d9) : 0xc6eb;
      branchTarget = true;
      break;
    }
    case 0xc6eb: {
      CYCLES(0xc6eb, 22);
      /* $C6EB INC */ tmp16 = 0x27, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $C6ED INC */ tmp16 = 0x3d, poke_zpg(tmp16, update_nz(peek_zpg(tmp16) + 1));
      /* $C6EF LDA */ s_a = update_nz(peek_zpg(0x3d));
      s_io_owed = 5; /* $C6F1 CMP */ update_nz_inv_c(s_a - peek(0x0800));
      /* $C6F4 LDX */ s_x = update_nz(peek_zpg(0x2b));
      /* $C6F6 BCC */ s_pc = !(s_status & STATUS_C) ? (s_cycles++, s_remaining_cycles--, 0xc6d3) : 0xc6f8;
      branchTarget = true;
      break;
    }
    case 0xc6f8: {
      CYCLES(0xc6f8, 3);
      /* $C6F8 JMP */ s_pc = 0x0801;
      branchTarget = true;
      break;
    }
    default:
      if ((uint16_t)(s_pc - 0x0912) <= 0x02e6) {
        if (!region_0912())
          return;
        break;
      }
      if (s_pc >= 0xd000) {
        if (!upper_dispatch())
          return;
        break;
      }
      fprintf(stderr, "Unknown code address: $%04X\n", s_pc);
      error_handler(s_pc);
      return;
    }
  }
}
static const uint8_t s_mem_c600[0x0100] = {
  0xA2, 0x20, 0xA0, 0x00, 0xA2, 0x03, 0x86, 0x3C, 0x8A, 0x0A, 0x24, 0x3C, 0xF0, 0x10, 0x05, 0x3C,
  0x49, 0xFF, 0x29, 0x7E, 0xB0, 0x08, 0x4A, 0xD0, 0xFB, 0x98, 0x9D, 0x56, 0x03, 0xC8, 0xE8, 0x10,
  0xE5, 0x20, 0x58, 0xFF, 0xBA, 0xBD, 0x00, 0x01, 0x0A, 0x0A, 0x0A, 0x0A, 0x85, 0x2B, 0xAA, 0xBD,
  0x8E, 0xC0, 0xBD, 0x8C, 0xC0, 0xBD, 0x8A, 0xC0, 0xBD, 0x89, 0xC0, 0xA0, 0x50, 0xBD, 0x80, 0xC0,
  0x98, 0x29, 0x03, 0x0A, 0x05, 0x2B, 0xAA, 0xBD, 0x81, 0xC0, 0xA9, 0x56, 0x20, 0xA8, 0xFC, 0x88,
  0x10, 0xEB, 0x85, 0x26, 0x85, 0x3D, 0x85, 0x41, 0xA9, 0x08, 0x85, 0x27, 0x18, 0x08, 0xBD, 0x8C,
  0xC0, 0x10, 0xFB, 0x49, 0xD5, 0xD0, 0xF7, 0xBD, 0x8C, 0xC0, 0x10, 0xFB, 0xC9, 0xAA, 0xD0, 0xF3,
  0xEA, 0xBD, 0x8C, 0xC0, 0x10, 0xFB, 0xC9, 0x96, 0xF0, 0x09, 0x28, 0x90, 0xDF, 0x49, 0xAD, 0xF0,
  0x25, 0xD0, 0xD9, 0xA0, 0x03, 0x85, 0x40, 0xBD, 0x8C, 0xC0, 0x10, 0xFB, 0x2A, 0x85, 0x3C, 0xBD,
  0x8C, 0xC0, 0x10, 0xFB, 0x25, 0x3C, 0x88, 0xD0, 0xEC, 0x28, 0xC5, 0x3D, 0xD0, 0xBE, 0xA5, 0x40,
  0xC5, 0x41, 0xD0, 0xB8, 0xB0, 0xB7, 0xA0, 0x56, 0x84, 0x3C, 0xBC, 0x8C, 0xC0, 0x10, 0xFB, 0x59,
  0xD6, 0x02, 0xA4, 0x3C, 0x88, 0x99, 0x00, 0x03, 0xD0, 0xEE, 0x84, 0x3C, 0xBC, 0x8C, 0xC0, 0x10,
  0xFB, 0x59, 0xD6, 0x02, 0xA4, 0x3C, 0x91, 0x26, 0xC8, 0xD0, 0xEF, 0xBC, 0x8C, 0xC0, 0x10, 0xFB,
  0x59, 0xD6, 0x02, 0xD0, 0x87, 0xA0, 0x00, 0xA2, 0x56, 0xCA, 0x30, 0xFB, 0xB1, 0x26, 0x5E, 0x00,
  0x03, 0x2A, 0x5E, 0x00, 0x03, 0x2A, 0x91, 0x26, 0xC8, 0xD0, 0xEE, 0xE6, 0x27, 0xE6, 0x3D, 0xA5,
  0x3D, 0xCD, 0x00, 0x08, 0xA6, 0x2B, 0x90, 0xDB, 0x4C, 0x01, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00
};
static const uint8_t s_mem_d000[0x3000] = {
  0x6F, 0xD8, 0x65, 0xD7, 0xF8, 0xDC, 0x94, 0xD9, 0xB1, 0xDB, 0x30, 0xF3, 0xD8, 0xDF, 0xE1, 0xDB,
  0x8F, 0xF3, 0x98, 0xF3, 0xE4, 0xF1, 0xDD, 0xF1, 0xD4, 0xF1, 0x24, 0xF2, 0x31, 0xF2, 0x40, 0xF2,
  0xD7, 0xF3, 0xE1, 0xF3, 0xE8, 0xF6, 0xFD, 0xF6, 0x68, 0xF7, 0x6E, 0xF7, 0xE6, 0xF7, 0x57, 0xFC,
  0x20, 0xF7, 0x26, 0xF7, 0x74, 0xF7, 0x6C, 0xF2, 0x6E, 0xF2, 0x72, 0xF2, 0x76, 0xF2, 0x7F, 0xF2,
  0x4E, 0xF2, 0x6A, 0xD9, 0x55, 0xF2, 0x85, 0xF2, 0xA5, 0xF2, 0xCA, 0xF2, 0x17, 0xF3, 0xBB, 0xF3,
  0x9E, 0xF3, 0x61, 0xF2, 0x45, 0xDA, 0x3D, 0xD9, 0x11, 0xD9, 0xC8, 0xD9, 0x48, 0xD8, 0xF4, 0x03,
  0x20, 0xD9, 0x6A, 0xD9, 0xDB, 0xD9, 0x6D, 0xD8, 0xEB, 0xD9, 0x83, 0xE7, 0xC8, 0xD8, 0xAF, 0xD8,
  0x12, 0xE3, 0x7A, 0xE7, 0xD4, 0xDA, 0x95, 0xD8, 0xA4, 0xD6, 0x69, 0xD6, 0x9F, 0xDB, 0x48, 0xD6,
  0x90, 0xEB, 0x23, 0xEC, 0xAF, 0xEB, 0x0A, 0x00, 0xDE, 0xE2, 0x12, 0xD4, 0xCD, 0xDF, 0xFF, 0xE2,
  0x8D, 0xEE, 0xAE, 0xEF, 0x41, 0xE9, 0x09, 0xEF, 0xEA, 0xEF, 0xF1, 0xEF, 0x3A, 0xF0, 0x9E, 0xF0,
  0x64, 0xE7, 0xD6, 0xE6, 0xC5, 0xE3, 0x07, 0xE7, 0xE5, 0xE6, 0x46, 0xE6, 0x5A, 0xE6, 0x86, 0xE6,
  0x91, 0xE6, 0x79, 0xC0, 0xE7, 0x79, 0xA9, 0xE7, 0x7B, 0x81, 0xE9, 0x7B, 0x68, 0xEA, 0x7D, 0x96,
  0xEE, 0x50, 0x54, 0xDF, 0x46, 0x4E, 0xDF, 0x7F, 0xCF, 0xEE, 0x7F, 0x97, 0xDE, 0x64, 0x64, 0xDF,
  0x45, 0x4E, 0xC4, 0x46, 0x4F, 0xD2, 0x4E, 0x45, 0x58, 0xD4, 0x44, 0x41, 0x54, 0xC1, 0x49, 0x4E,
  0x50, 0x55, 0xD4, 0x44, 0x45, 0xCC, 0x44, 0x49, 0xCD, 0x52, 0x45, 0x41, 0xC4, 0x47, 0xD2, 0x54,
  0x45, 0x58, 0xD4, 0x50, 0x52, 0xA3, 0x49, 0x4E, 0xA3, 0x43, 0x41, 0x4C, 0xCC, 0x50, 0x4C, 0x4F,
  0xD4, 0x48, 0x4C, 0x49, 0xCE, 0x56, 0x4C, 0x49, 0xCE, 0x48, 0x47, 0x52, 0xB2, 0x48, 0x47, 0xD2,
  0x48, 0x43, 0x4F, 0x4C, 0x4F, 0x52, 0xBD, 0x48, 0x50, 0x4C, 0x4F, 0xD4, 0x44, 0x52, 0x41, 0xD7,
  0x58, 0x44, 0x52, 0x41, 0xD7, 0x48, 0x54, 0x41, 0xC2, 0x48, 0x4F, 0x4D, 0xC5, 0x52, 0x4F, 0x54,
  0xBD, 0x53, 0x43, 0x41, 0x4C, 0x45, 0xBD, 0x53, 0x48, 0x4C, 0x4F, 0x41, 0xC4, 0x54, 0x52, 0x41,
  0x43, 0xC5, 0x4E, 0x4F, 0x54, 0x52, 0x41, 0x43, 0xC5, 0x4E, 0x4F, 0x52, 0x4D, 0x41, 0xCC, 0x49,
  0x4E, 0x56, 0x45, 0x52, 0x53, 0xC5, 0x46, 0x4C, 0x41, 0x53, 0xC8, 0x43, 0x4F, 0x4C, 0x4F, 0x52,
  0xBD, 0x50, 0x4F, 0xD0, 0x56, 0x54, 0x41, 0xC2, 0x48, 0x49, 0x4D, 0x45, 0x4D, 0xBA, 0x4C, 0x4F,
  0x4D, 0x45, 0x4D, 0xBA, 0x4F, 0x4E, 0x45, 0x52, 0xD2, 0x52, 0x45, 0x53, 0x55, 0x4D, 0xC5, 0x52,
  0x45, 0x43, 0x41, 0x4C, 0xCC, 0x53, 0x54, 0x4F, 0x52, 0xC5, 0x53, 0x50, 0x45, 0x45, 0x44, 0xBD,
  0x4C, 0x45, 0xD4, 0x47, 0x4F, 0x54, 0xCF, 0x52, 0x55, 0xCE, 0x49, 0xC6, 0x52, 0x45, 0x53, 0x54,
  0x4F, 0x52, 0xC5, 0xA6, 0x47, 0x4F, 0x53, 0x55, 0xC2, 0x52, 0x45, 0x54, 0x55, 0x52, 0xCE, 0x52,
  0x45, 0xCD, 0x53, 0x54, 0x4F, 0xD0, 0x4F, 0xCE, 0x57, 0x41, 0x49, 0xD4, 0x4C, 0x4F, 0x41, 0xC4,
  0x53, 0x41, 0x56, 0xC5, 0x44, 0x45, 0xC6, 0x50, 0x4F, 0x4B, 0xC5, 0x50, 0x52, 0x49, 0x4E, 0xD4,
  0x43, 0x4F, 0x4E, 0xD4, 0x4C, 0x49, 0x53, 0xD4, 0x43, 0x4C, 0x45, 0x41, 0xD2, 0x47, 0x45, 0xD4,
  0x4E, 0x45, 0xD7, 0x54, 0x41, 0x42, 0xA8, 0x54, 0xCF, 0x46, 0xCE, 0x53, 0x50, 0x43, 0xA8, 0x54,
  0x48, 0x45, 0xCE, 0x41, 0xD4, 0x4E, 0x4F, 0xD4, 0x53, 0x54, 0x45, 0xD0, 0xAB, 0xAD, 0xAA, 0xAF,
  0xDE, 0x41, 0x4E, 0xC4, 0x4F, 0xD2, 0xBE, 0xBD, 0xBC, 0x53, 0x47, 0xCE, 0x49, 0x4E, 0xD4, 0x41,
  0x42, 0xD3, 0x55, 0x53, 0xD2, 0x46, 0x52, 0xC5, 0x53, 0x43, 0x52, 0x4E, 0xA8, 0x50, 0x44, 0xCC,
  0x50, 0x4F, 0xD3, 0x53, 0x51, 0xD2, 0x52, 0x4E, 0xC4, 0x4C, 0x4F, 0xC7, 0x45, 0x58, 0xD0, 0x43,
  0x4F, 0xD3, 0x53, 0x49, 0xCE, 0x54, 0x41, 0xCE, 0x41, 0x54, 0xCE, 0x50, 0x45, 0x45, 0xCB, 0x4C,
  0x45, 0xCE, 0x53, 0x54, 0x52, 0xA4, 0x56, 0x41, 0xCC, 0x41, 0x53, 0xC3, 0x43, 0x48, 0x52, 0xA4,
  0x4C, 0x45, 0x46, 0x54, 0xA4, 0x52, 0x49, 0x47, 0x48, 0x54, 0xA4, 0x4D, 0x49, 0x44, 0xA4, 0x00,
  0x4E, 0x45, 0x58, 0x54, 0x20, 0x57, 0x49, 0x54, 0x48, 0x4F, 0x55, 0x54, 0x20, 0x46, 0x4F, 0xD2,
  0x53, 0x59, 0x4E, 0x54, 0x41, 0xD8, 0x52, 0x45, 0x54, 0x55, 0x52, 0x4E, 0x20, 0x57, 0x49, 0x54,
  0x48, 0x4F, 0x55, 0x54, 0x20, 0x47, 0x4F, 0x53, 0x55, 0xC2, 0x4F, 0x55, 0x54, 0x20, 0x4F, 0x46,
  0x20, 0x44, 0x41, 0x54, 0xC1, 0x49, 0x4C, 0x4C, 0x45, 0x47, 0x41, 0x4C, 0x20, 0x51, 0x55, 0x41,
  0x4E, 0x54, 0x49, 0x54, 0xD9, 0x4F, 0x56, 0x45, 0x52, 0x46, 0x4C, 0x4F, 0xD7, 0x4F, 0x55, 0x54,
  0x20, 0x4F, 0x46, 0x20, 0x4D, 0x45, 0x4D, 0x4F, 0x52, 0xD9, 0x55, 0x4E, 0x44, 0x45, 0x46, 0x27,
  0x44, 0x20, 0x53, 0x54, 0x41, 0x54, 0x45, 0x4D, 0x45, 0x4E, 0xD4, 0x42, 0x41, 0x44, 0x20, 0x53,
  0x55, 0x42, 0x53, 0x43, 0x52, 0x49, 0x50, 0xD4, 0x52, 0x45, 0x44, 0x49, 0x4D, 0x27, 0x44, 0x20,
  0x41, 0x52, 0x52, 0x41, 0xD9, 0x44, 0x49, 0x56, 0x49, 0x53, 0x49, 0x4F, 0x4E, 0x20, 0x42, 0x59,
  0x20, 0x5A, 0x45, 0x52, 0xCF, 0x49, 0x4C, 0x4C, 0x45, 0x47, 0x41, 0x4C, 0x20, 0x44, 0x49, 0x52,
  0x45, 0x43, 0xD4, 0x54, 0x59, 0x50, 0x45, 0x20, 0x4D, 0x49, 0x53, 0x4D, 0x41, 0x54, 0x43, 0xC8,
  0x53, 0x54, 0x52, 0x49, 0x4E, 0x47, 0x20, 0x54, 0x4F, 0x4F, 0x20, 0x4C, 0x4F, 0x4E, 0xC7, 0x46,
  0x4F, 0x52, 0x4D, 0x55, 0x4C, 0x41, 0x20, 0x54, 0x4F, 0x4F, 0x20, 0x43, 0x4F, 0x4D, 0x50, 0x4C,
  0x45, 0xD8, 0x43, 0x41, 0x4E, 0x27, 0x54, 0x20, 0x43, 0x4F, 0x4E, 0x54, 0x49, 0x4E, 0x55, 0xC5,
  0x55, 0x4E, 0x44, 0x45, 0x46, 0x27, 0x44, 0x20, 0x46, 0x55, 0x4E, 0x43, 0x54, 0x49, 0x4F, 0xCE,
  0x20, 0x45, 0x52, 0x52, 0x4F, 0x52, 0x07, 0x00, 0x20, 0x49, 0x4E, 0x20, 0x00, 0x0D, 0x42, 0x52,
  0x45, 0x41, 0x4B, 0x07, 0x00, 0xBA, 0xE8, 0xE8, 0xE8, 0xE8, 0xBD, 0x01, 0x01, 0xC9, 0x81, 0xD0,
  0x21, 0xA5, 0x86, 0xD0, 0x0A, 0xBD, 0x02, 0x01, 0x85, 0x85, 0xBD, 0x03, 0x01, 0x85, 0x86, 0xDD,
  0x03, 0x01, 0xD0, 0x07, 0xA5, 0x85, 0xDD, 0x02, 0x01, 0xF0, 0x07, 0x8A, 0x18, 0x69, 0x12, 0xAA,
  0xD0, 0xD8, 0x60, 0x20, 0xE3, 0xD3, 0x85, 0x6D, 0x84, 0x6E, 0x38, 0xA5, 0x96, 0xE5, 0x9B, 0x85,
  0x5E, 0xA8, 0xA5, 0x97, 0xE5, 0x9C, 0xAA, 0xE8, 0x98, 0xF0, 0x23, 0xA5, 0x96, 0x38, 0xE5, 0x5E,
  0x85, 0x96, 0xB0, 0x03, 0xC6, 0x97, 0x38, 0xA5, 0x94, 0xE5, 0x5E, 0x85, 0x94, 0xB0, 0x08, 0xC6,
  0x95, 0x90, 0x04, 0xB1, 0x96, 0x91, 0x94, 0x88, 0xD0, 0xF9, 0xB1, 0x96, 0x91, 0x94, 0xC6, 0x97,
  0xC6, 0x95, 0xCA, 0xD0, 0xF2, 0x60, 0x0A, 0x69, 0x36, 0xB0, 0x35, 0x85, 0x5E, 0xBA, 0xE4, 0x5E,
  0x90, 0x2E, 0x60, 0xC4, 0x70, 0x90, 0x28, 0xD0, 0x04, 0xC5, 0x6F, 0x90, 0x22, 0x48, 0xA2, 0x09,
  0x98, 0x48, 0xB5, 0x93, 0xCA, 0x10, 0xFA, 0x20, 0x84, 0xE4, 0xA2, 0xF7, 0x68, 0x95, 0x9D, 0xE8,
  0x30, 0xFA, 0x68, 0xA8, 0x68, 0xC4, 0x70, 0x90, 0x06, 0xD0, 0x05, 0xC5, 0x6F, 0xB0, 0x01, 0x60,
  0xA2, 0x4D, 0x24, 0xD8, 0x10, 0x03, 0x4C, 0xE9, 0xF2, 0x20, 0xFB, 0xDA, 0x20, 0x5A, 0xDB, 0xBD,
  0x60, 0xD2, 0x48, 0x20, 0x5C, 0xDB, 0xE8, 0x68, 0x10, 0xF5, 0x20, 0x83, 0xD6, 0xA9, 0x50, 0xA0,
  0xD3, 0x20, 0x3A, 0xDB, 0xA4, 0x76, 0xC8, 0xF0, 0x03, 0x20, 0x19, 0xED, 0x20, 0xFB, 0xDA, 0xA2,
  0xDD, 0x20, 0x2E, 0xD5, 0x86, 0xB8, 0x84, 0xB9, 0x46, 0xD8, 0x20, 0xB1, 0x00, 0xAA, 0xF0, 0xEC,
  0xA2, 0xFF, 0x86, 0x76, 0x90, 0x06, 0x20, 0x59, 0xD5, 0x4C, 0x05, 0xD8, 0xA6, 0xAF, 0x86, 0x69,
  0xA6, 0xB0, 0x86, 0x6A, 0x20, 0x0C, 0xDA, 0x20, 0x59, 0xD5, 0x84, 0x0F, 0x20, 0x1A, 0xD6, 0x90,
  0x44, 0xA0, 0x01, 0xB1, 0x9B, 0x85, 0x5F, 0xA5, 0x69, 0x85, 0x5E, 0xA5, 0x9C, 0x85, 0x61, 0xA5,
  0x9B, 0x88, 0xF1, 0x9B, 0x18, 0x65, 0x69, 0x85, 0x69, 0x85, 0x60, 0xA5, 0x6A, 0x69, 0xFF, 0x85,
  0x6A, 0xE5, 0x9C, 0xAA, 0x38, 0xA5, 0x9B, 0xE5, 0x69, 0xA8, 0xB0, 0x03, 0xE8, 0xC6, 0x61, 0x18,
  0x65, 0x5E, 0x90, 0x03, 0xC6, 0x5F, 0x18, 0xB1, 0x5E, 0x91, 0x60, 0xC8, 0xD0, 0xF9, 0xE6, 0x5F,
  0xE6, 0x61, 0xCA, 0xD0, 0xF2, 0xAD, 0x00, 0x02, 0xF0, 0x38, 0xA5, 0x73, 0xA4, 0x74, 0x85, 0x6F,
  0x84, 0x70, 0xA5, 0x69, 0x85, 0x96, 0x65, 0x0F, 0x85, 0x94, 0xA4, 0x6A, 0x84, 0x97, 0x90, 0x01,
  0xC8, 0x84, 0x95, 0x20, 0x93, 0xD3, 0xA5, 0x50, 0xA4, 0x51, 0x8D, 0xFE, 0x01, 0x8C, 0xFF, 0x01,
  0xA5, 0x6D, 0xA4, 0x6E, 0x85, 0x69, 0x84, 0x6A, 0xA4, 0x0F, 0xB9, 0xFB, 0x01, 0x88, 0x91, 0x9B,
  0xD0, 0xF8, 0x20, 0x65, 0xD6, 0xA5, 0x67, 0xA4, 0x68, 0x85, 0x5E, 0x84, 0x5F, 0x18, 0xA0, 0x01,
  0xB1, 0x5E, 0xD0, 0x0B, 0xA5, 0x69, 0x85, 0xAF, 0xA5, 0x6A, 0x85, 0xB0, 0x4C, 0x3C, 0xD4, 0xA0,
  0x04, 0xC8, 0xB1, 0x5E, 0xD0, 0xFB, 0xC8, 0x98, 0x65, 0x5E, 0xAA, 0xA0, 0x00, 0x91, 0x5E, 0xA5,
  0x5F, 0x69, 0x00, 0xC8, 0x91, 0x5E, 0x86, 0x5E, 0x85, 0x5F, 0x90, 0xD2, 0xA2, 0x80, 0x86, 0x33,
  0x20, 0x6A, 0xFD, 0xE0, 0xEF, 0x90, 0x02, 0xA2, 0xEF, 0xA9, 0x00, 0x9D, 0x00, 0x02, 0x8A, 0xF0,
  0x0B, 0xBD, 0xFF, 0x01, 0x29, 0x7F, 0x9D, 0xFF, 0x01, 0xCA, 0xD0, 0xF5, 0xA9, 0x00, 0xA2, 0xFF,
  0xA0, 0x01, 0x60, 0x20, 0x0C, 0xFD, 0x29, 0x7F, 0x60, 0xA6, 0xB8, 0xCA, 0xA0, 0x04, 0x84, 0x13,
  0x24, 0xD6, 0x10, 0x08, 0x68, 0x68, 0x20, 0x65, 0xD6, 0x4C, 0xD2, 0xD7, 0xE8, 0xBD, 0x00, 0x02,
  0x24, 0x13, 0x70, 0x04, 0xC9, 0x20, 0xF0, 0xF4, 0x85, 0x0E, 0xC9, 0x22, 0xF0, 0x74, 0x70, 0x4D,
  0xC9, 0x3F, 0xD0, 0x04, 0xA9, 0xBA, 0xD0, 0x45, 0xC9, 0x30, 0x90, 0x04, 0xC9, 0x3C, 0x90, 0x3D,
  0x84, 0xAD, 0xA9, 0xD0, 0x85, 0x9D, 0xA9, 0xCF, 0x85, 0x9E, 0xA0, 0x00, 0x84, 0x0F, 0x88, 0x86,
  0xB8, 0xCA, 0xC8, 0xD0, 0x02, 0xE6, 0x9E, 0xE8, 0xBD, 0x00, 0x02, 0xC9, 0x20, 0xF0, 0xF8, 0x38,
  0xF1, 0x9D, 0xF0, 0xEE, 0xC9, 0x80, 0xD0, 0x41, 0x05, 0x0F, 0xC9, 0xC5, 0xD0, 0x0D, 0xBD, 0x01,
  0x02, 0xC9, 0x4E, 0xF0, 0x34, 0xC9, 0x4F, 0xF0, 0x30, 0xA9, 0xC5, 0xA4, 0xAD, 0xE8, 0xC8, 0x99,
  0xFB, 0x01, 0xB9, 0xFB, 0x01, 0xF0, 0x39, 0x38, 0xE9, 0x3A, 0xF0, 0x04, 0xC9, 0x49, 0xD0, 0x02,
  0x85, 0x13, 0x38, 0xE9, 0x78, 0xD0, 0x86, 0x85, 0x0E, 0xBD, 0x00, 0x02, 0xF0, 0xDF, 0xC5, 0x0E,
  0xF0, 0xDB, 0xC8, 0x99, 0xFB, 0x01, 0xE8, 0xD0, 0xF0, 0xA6, 0xB8, 0xE6, 0x0F, 0xB1, 0x9D, 0xC8,
  0xD0, 0x02, 0xE6, 0x9E, 0x0A, 0x90, 0xF6, 0xB1, 0x9D, 0xD0, 0x9D, 0xBD, 0x00, 0x02, 0x10, 0xBB,
  0x99, 0xFD, 0x01, 0xC6, 0xB9, 0xA9, 0xFF, 0x85, 0xB8, 0x60, 0xA5, 0x67, 0xA6, 0x68, 0xA0, 0x01,
  0x85, 0x9B, 0x86, 0x9C, 0xB1, 0x9B, 0xF0, 0x1F, 0xC8, 0xC8, 0xA5, 0x51, 0xD1, 0x9B, 0x90, 0x18,
  0xF0, 0x03, 0x88, 0xD0, 0x09, 0xA5, 0x50, 0x88, 0xD1, 0x9B, 0x90, 0x0C, 0xF0, 0x0A, 0x88, 0xB1,
  0x9B, 0xAA, 0x88, 0xB1, 0x9B, 0xB0, 0xD7, 0x18, 0x60, 0xD0, 0xFD, 0xA9, 0x00, 0x85, 0xD6, 0xA8,
  0x91, 0x67, 0xC8, 0x91, 0x67, 0xA5, 0x67, 0x69, 0x02, 0x85, 0x69, 0x85, 0xAF, 0xA5, 0x68, 0x69,
  0x00, 0x85, 0x6A, 0x85, 0xB0, 0x20, 0x97, 0xD6, 0xA9, 0x00, 0xD0, 0x2A, 0xA5, 0x73, 0xA4, 0x74,
  0x85, 0x6F, 0x84, 0x70, 0xA5, 0x69, 0xA4, 0x6A, 0x85, 0x6B, 0x84, 0x6C, 0x85, 0x6D, 0x84, 0x6E,
  0x20, 0x49, 0xD8, 0xA2, 0x55, 0x86, 0x52, 0x68, 0xA8, 0x68, 0xA2, 0xF8, 0x9A, 0x48, 0x98, 0x48,
  0xA9, 0x00, 0x85, 0x7A, 0x85, 0x14, 0x60, 0x18, 0xA5, 0x67, 0x69, 0xFF, 0x85, 0xB8, 0xA5, 0x68,
  0x69, 0xFF, 0x85, 0xB9, 0x60, 0x90, 0x0A, 0xF0, 0x08, 0xC9, 0xC9, 0xF0, 0x04, 0xC9, 0x2C, 0xD0,
  0xE5, 0x20, 0x0C, 0xDA, 0x20, 0x1A, 0xD6, 0x20, 0xB7, 0x00, 0xF0, 0x10, 0xC9, 0xC9, 0xF0, 0x04,
  0xC9, 0x2C, 0xD0, 0x84, 0x20, 0xB1, 0x00, 0x20, 0x0C, 0xDA, 0xD0, 0xCA, 0x68, 0x68, 0xA5, 0x50,
  0x05, 0x51, 0xD0, 0x06, 0xA9, 0xFF, 0x85, 0x50, 0x85, 0x51, 0xA0, 0x01, 0xB1, 0x9B, 0xF0, 0x44,
  0x20, 0x58, 0xD8, 0x20, 0xFB, 0xDA, 0xC8, 0xB1, 0x9B, 0xAA, 0xC8, 0xB1, 0x9B, 0xC5, 0x51, 0xD0,
  0x04, 0xE4, 0x50, 0xF0, 0x02, 0xB0, 0x2D, 0x84, 0x85, 0x20, 0x24, 0xED, 0xA9, 0x20, 0xA4, 0x85,
  0x29, 0x7F, 0x20, 0x5C, 0xDB, 0xA5, 0x24, 0xC9, 0x21, 0x90, 0x07, 0x20, 0xFB, 0xDA, 0xA9, 0x05,
  0x85, 0x24, 0xC8, 0xB1, 0x9B, 0xD0, 0x1D, 0xA8, 0xB1, 0x9B, 0xAA, 0xC8, 0xB1, 0x9B, 0x86, 0x9B,
  0x85, 0x9C, 0xD0, 0xB6, 0xA9, 0x0D, 0x20, 0x5C, 0xDB, 0x4C, 0xD2, 0xD7, 0xC8, 0xD0, 0x02, 0xE6,
  0x9E, 0xB1, 0x9D, 0x60, 0x10, 0xCC, 0x38, 0xE9, 0x7F, 0xAA, 0x84, 0x85, 0xA0, 0xD0, 0x84, 0x9D,
  0xA0, 0xCF, 0x84, 0x9E, 0xA0, 0xFF, 0xCA, 0xF0, 0x07, 0x20, 0x2C, 0xD7, 0x10, 0xFB, 0x30, 0xF6,
  0xA9, 0x20, 0x20, 0x5C, 0xDB, 0x20, 0x2C, 0xD7, 0x30, 0x05, 0x20, 0x5C, 0xDB, 0xD0, 0xF6, 0x20,
  0x5C, 0xDB, 0xA9, 0x20, 0xD0, 0x98, 0xA9, 0x80, 0x85, 0x14, 0x20, 0x46, 0xDA, 0x20, 0x65, 0xD3,
  0xD0, 0x05, 0x8A, 0x69, 0x0F, 0xAA, 0x9A, 0x68, 0x68, 0xA9, 0x09, 0x20, 0xD6, 0xD3, 0x20, 0xA3,
  0xD9, 0x18, 0x98, 0x65, 0xB8, 0x48, 0xA5, 0xB9, 0x69, 0x00, 0x48, 0xA5, 0x76, 0x48, 0xA5, 0x75,
  0x48, 0xA9, 0xC1, 0x20, 0xC0, 0xDE, 0x20, 0x6A, 0xDD, 0x20, 0x67, 0xDD, 0xA5, 0xA2, 0x09, 0x7F,
  0x25, 0x9E, 0x85, 0x9E, 0xA9, 0xAF, 0xA0, 0xD7, 0x85, 0x5E, 0x84, 0x5F, 0x4C, 0x20, 0xDE, 0xA9,
  0x13, 0xA0, 0xE9, 0x20, 0xF9, 0xEA, 0x20, 0xB7, 0x00, 0xC9, 0xC7, 0xD0, 0x06, 0x20, 0xB1, 0x00,
  0x20, 0x67, 0xDD, 0x20, 0x82, 0xEB, 0x20, 0x15, 0xDE, 0xA5, 0x86, 0x48, 0xA5, 0x85, 0x48, 0xA9,
  0x81, 0x48, 0xBA, 0x86, 0xF8, 0x20, 0x58, 0xD8, 0xA5, 0xB8, 0xA4, 0xB9, 0xA6, 0x76, 0xE8, 0xF0,
  0x04, 0x85, 0x79, 0x84, 0x7A, 0xA0, 0x00, 0xB1, 0xB8, 0xD0, 0x57, 0xA0, 0x02, 0xB1, 0xB8, 0x18,
  0xF0, 0x34, 0xC8, 0xB1, 0xB8, 0x85, 0x75, 0xC8, 0xB1, 0xB8, 0x85, 0x76, 0x98, 0x65, 0xB8, 0x85,
  0xB8, 0x90, 0x02, 0xE6, 0xB9, 0x24, 0xF2, 0x10, 0x14, 0xA6, 0x76, 0xE8, 0xF0, 0x0F, 0xA9, 0x23,
  0x20, 0x5C, 0xDB, 0xA6, 0x75, 0xA5, 0x76, 0x20, 0x24, 0xED, 0x20, 0x57, 0xDB, 0x20, 0xB1, 0x00,
  0x20, 0x28, 0xD8, 0x4C, 0xD2, 0xD7, 0xF0, 0x62, 0xF0, 0x2D, 0xE9, 0x80, 0x90, 0x11, 0xC9, 0x40,
  0xB0, 0x14, 0x0A, 0xA8, 0xB9, 0x01, 0xD0, 0x48, 0xB9, 0x00, 0xD0, 0x48, 0x4C, 0xB1, 0x00, 0x4C,
  0x46, 0xDA, 0xC9, 0x3A, 0xF0, 0xBF, 0x4C, 0xC9, 0xDE, 0x38, 0xA5, 0x67, 0xE9, 0x01, 0xA4, 0x68,
  0xB0, 0x01, 0x88, 0x85, 0x7D, 0x84, 0x7E, 0x60, 0xAD, 0x00, 0xC0, 0xC9, 0x83, 0xF0, 0x01, 0x60,
  0x20, 0x53, 0xD5, 0xA2, 0xFF, 0x24, 0xD8, 0x10, 0x03, 0x4C, 0xE9, 0xF2, 0xC9, 0x03, 0xB0, 0x01,
  0x18, 0xD0, 0x3C, 0xA5, 0xB8, 0xA4, 0xB9, 0xA6, 0x76, 0xE8, 0xF0, 0x0C, 0x85, 0x79, 0x84, 0x7A,
  0xA5, 0x75, 0xA4, 0x76, 0x85, 0x77, 0x84, 0x78, 0x68, 0x68, 0xA9, 0x5D, 0xA0, 0xD3, 0x90, 0x03,
  0x4C, 0x31, 0xD4, 0x4C, 0x3C, 0xD4, 0xD0, 0x17, 0xA2, 0xD2, 0xA4, 0x7A, 0xD0, 0x03, 0x4C, 0x12,
  0xD4, 0xA5, 0x79, 0x85, 0xB8, 0x84, 0xB9, 0xA5, 0x77, 0xA4, 0x78, 0x85, 0x75, 0x84, 0x76, 0x60,
  0x38, 0xA5, 0xAF, 0xE5, 0x67, 0x85, 0x50, 0xA5, 0xB0, 0xE5, 0x68, 0x85, 0x51, 0x20, 0xF0, 0xD8,
  0x20, 0xCD, 0xFE, 0x20, 0x01, 0xD9, 0x4C, 0xCD, 0xFE, 0x20, 0xF0, 0xD8, 0x20, 0xFD, 0xFE, 0x18,
  0xA5, 0x67, 0x65, 0x50, 0x85, 0x69, 0xA5, 0x68, 0x65, 0x51, 0x85, 0x6A, 0xA5, 0x52, 0x85, 0xD6,
  0x20, 0x01, 0xD9, 0x20, 0xFD, 0xFE, 0x24, 0xD6, 0x10, 0x03, 0x4C, 0x65, 0xD6, 0x4C, 0xF2, 0xD4,
  0xA9, 0x50, 0xA0, 0x00, 0x85, 0x3C, 0x84, 0x3D, 0xA9, 0x52, 0x85, 0x3E, 0x84, 0x3F, 0x84, 0xD6,
  0x60, 0xA5, 0x67, 0xA4, 0x68, 0x85, 0x3C, 0x84, 0x3D, 0xA5, 0x69, 0xA4, 0x6A, 0x85, 0x3E, 0x84,
  0x3F, 0x60, 0x08, 0xC6, 0x76, 0x28, 0xD0, 0x03, 0x4C, 0x65, 0xD6, 0x20, 0x6C, 0xD6, 0x4C, 0x35,
  0xD9, 0xA9, 0x03, 0x20, 0xD6, 0xD3, 0xA5, 0xB9, 0x48, 0xA5, 0xB8, 0x48, 0xA5, 0x76, 0x48, 0xA5,
  0x75, 0x48, 0xA9, 0xB0, 0x48, 0x20, 0xB7, 0x00, 0x20, 0x3E, 0xD9, 0x4C, 0xD2, 0xD7, 0x20, 0x0C,
  0xDA, 0x20, 0xA6, 0xD9, 0xA5, 0x76, 0xC5, 0x51, 0xB0, 0x0B, 0x98, 0x38, 0x65, 0xB8, 0xA6, 0xB9,
  0x90, 0x07, 0xE8, 0xB0, 0x04, 0xA5, 0x67, 0xA6, 0x68, 0x20, 0x1E, 0xD6, 0x90, 0x1E, 0xA5, 0x9B,
  0xE9, 0x01, 0x85, 0xB8, 0xA5, 0x9C, 0xE9, 0x00, 0x85, 0xB9, 0x60, 0xD0, 0xFD, 0xA9, 0xFF, 0x85,
  0x85, 0x20, 0x65, 0xD3, 0x9A, 0xC9, 0xB0, 0xF0, 0x0B, 0xA2, 0x16, 0x2C, 0xA2, 0x5A, 0x4C, 0x12,
  0xD4, 0x4C, 0xC9, 0xDE, 0x68, 0x68, 0xC0, 0x42, 0xF0, 0x3B, 0x85, 0x75, 0x68, 0x85, 0x76, 0x68,
  0x85, 0xB8, 0x68, 0x85, 0xB9, 0x20, 0xA3, 0xD9, 0x98, 0x18, 0x65, 0xB8, 0x85, 0xB8, 0x90, 0x02,
  0xE6, 0xB9, 0x60, 0xA2, 0x3A, 0x2C, 0xA2, 0x00, 0x86, 0x0D, 0xA0, 0x00, 0x84, 0x0E, 0xA5, 0x0E,
  0xA6, 0x0D, 0x85, 0x0D, 0x86, 0x0E, 0xB1, 0xB8, 0xF0, 0xE8, 0xC5, 0x0E, 0xF0, 0xE4, 0xC8, 0xC9,
  0x22, 0xD0, 0xF3, 0xF0, 0xE9, 0x68, 0x68, 0x68, 0x60, 0x20, 0x7B, 0xDD, 0x20, 0xB7, 0x00, 0xC9,
  0xAB, 0xF0, 0x05, 0xA9, 0xC4, 0x20, 0xC0, 0xDE, 0xA5, 0x9D, 0xD0, 0x05, 0x20, 0xA6, 0xD9, 0xF0,
  0xB7, 0x20, 0xB7, 0x00, 0xB0, 0x03, 0x4C, 0x3E, 0xD9, 0x4C, 0x28, 0xD8, 0x20, 0xF8, 0xE6, 0x48,
  0xC9, 0xB0, 0xF0, 0x04, 0xC9, 0xAB, 0xD0, 0x89, 0xC6, 0xA1, 0xD0, 0x04, 0x68, 0x4C, 0x2A, 0xD8,
  0x20, 0xB1, 0x00, 0x20, 0x0C, 0xDA, 0xC9, 0x2C, 0xF0, 0xEE, 0x68, 0x60, 0xA2, 0x00, 0x86, 0x50,
  0x86, 0x51, 0xB0, 0xF7, 0xE9, 0x2F, 0x85, 0x0D, 0xA5, 0x51, 0x85, 0x5E, 0xC9, 0x19, 0xB0, 0xD4,
  0xA5, 0x50, 0x0A, 0x26, 0x5E, 0x0A, 0x26, 0x5E, 0x65, 0x50, 0x85, 0x50, 0xA5, 0x5E, 0x65, 0x51,
  0x85, 0x51, 0x06, 0x50, 0x26, 0x51, 0xA5, 0x50, 0x65, 0x0D, 0x85, 0x50, 0x90, 0x02, 0xE6, 0x51,
  0x20, 0xB1, 0x00, 0x4C, 0x12, 0xDA, 0x20, 0xE3, 0xDF, 0x85, 0x85, 0x84, 0x86, 0xA9, 0xD0, 0x20,
  0xC0, 0xDE, 0xA5, 0x12, 0x48, 0xA5, 0x11, 0x48, 0x20, 0x7B, 0xDD, 0x68, 0x2A, 0x20, 0x6D, 0xDD,
  0xD0, 0x18, 0x68, 0x10, 0x12, 0x20, 0x72, 0xEB, 0x20, 0x0C, 0xE1, 0xA0, 0x00, 0xA5, 0xA0, 0x91,
  0x85, 0xC8, 0xA5, 0xA1, 0x91, 0x85, 0x60, 0x4C, 0x27, 0xEB, 0x68, 0xA0, 0x02, 0xB1, 0xA0, 0xC5,
  0x70, 0x90, 0x17, 0xD0, 0x07, 0x88, 0xB1, 0xA0, 0xC5, 0x6F, 0x90, 0x0E, 0xA4, 0xA1, 0xC4, 0x6A,
  0x90, 0x08, 0xD0, 0x0D, 0xA5, 0xA0, 0xC5, 0x69, 0xB0, 0x07, 0xA5, 0xA0, 0xA4, 0xA1, 0x4C, 0xB7,
  0xDA, 0xA0, 0x00, 0xB1, 0xA0, 0x20, 0xD5, 0xE3, 0xA5, 0x8C, 0xA4, 0x8D, 0x85, 0xAB, 0x84, 0xAC,
  0x20, 0xD4, 0xE5, 0xA9, 0x9D, 0xA0, 0x00, 0x85, 0x8C, 0x84, 0x8D, 0x20, 0x35, 0xE6, 0xA0, 0x00,
  0xB1, 0x8C, 0x91, 0x85, 0xC8, 0xB1, 0x8C, 0x91, 0x85, 0xC8, 0xB1, 0x8C, 0x91, 0x85, 0x60, 0x20,
  0x3D, 0xDB, 0x20, 0xB7, 0x00, 0xF0, 0x24, 0xF0, 0x29, 0xC9, 0xC0, 0xF0, 0x39, 0xC9, 0xC3, 0x18,
  0xF0, 0x34, 0xC9, 0x2C, 0x18, 0xF0, 0x1C, 0xC9, 0x3B, 0xF0, 0x44, 0x20, 0x7B, 0xDD, 0x24, 0x11,
  0x30, 0xDD, 0x20, 0x34, 0xED, 0x20, 0xE7, 0xE3, 0x4C, 0xCF, 0xDA, 0xA9, 0x0D, 0x20, 0x5C, 0xDB,
  0x49, 0xFF, 0x60, 0xA5, 0x24, 0xC9, 0x18, 0x90, 0x05, 0x20, 0xFB, 0xDA, 0xD0, 0x21, 0x69, 0x10,
  0x29, 0xF0, 0x85, 0x24, 0x90, 0x19, 0x08, 0x20, 0xF5, 0xE6, 0xC9, 0x29, 0xF0, 0x03, 0x4C, 0xC9,
  0xDE, 0x28, 0x90, 0x07, 0xCA, 0x8A, 0xE5, 0x24, 0x90, 0x05, 0xAA, 0xE8, 0xCA, 0xD0, 0x06, 0x20,
  0xB1, 0x00, 0x4C, 0xD7, 0xDA, 0x20, 0x57, 0xDB, 0xD0, 0xF2, 0x20, 0xE7, 0xE3, 0x20, 0x00, 0xE6,
  0xAA, 0xA0, 0x00, 0xE8, 0xCA, 0xF0, 0xBB, 0xB1, 0x5E, 0x20, 0x5C, 0xDB, 0xC8, 0xC9, 0x0D, 0xD0,
  0xF3, 0x20, 0x00, 0xDB, 0x4C, 0x44, 0xDB, 0xA9, 0x20, 0x2C, 0xA9, 0x3F, 0x09, 0x80, 0xC9, 0xA0,
  0x90, 0x02, 0x05, 0xF3, 0x20, 0xED, 0xFD, 0x29, 0x7F, 0x48, 0xA5, 0xF1, 0x20, 0xA8, 0xFC, 0x68,
  0x60, 0xA5, 0x15, 0xF0, 0x12, 0x30, 0x04, 0xA0, 0xFF, 0xD0, 0x04, 0xA5, 0x7B, 0xA4, 0x7C, 0x85,
  0x75, 0x84, 0x76, 0x4C, 0xC9, 0xDE, 0x68, 0x24, 0xD8, 0x10, 0x05, 0xA2, 0xFE, 0x4C, 0xE9, 0xF2,
  0xA9, 0xEF, 0xA0, 0xDC, 0x20, 0x3A, 0xDB, 0xA5, 0x79, 0xA4, 0x7A, 0x85, 0xB8, 0x84, 0xB9, 0x60,
  0x20, 0x06, 0xE3, 0xA2, 0x01, 0xA0, 0x02, 0xA9, 0x00, 0x8D, 0x01, 0x02, 0xA9, 0x40, 0x20, 0xEB,
  0xDB, 0x60, 0xC9, 0x22, 0xD0, 0x0E, 0x20, 0x81, 0xDE, 0xA9, 0x3B, 0x20, 0xC0, 0xDE, 0x20, 0x3D,
  0xDB, 0x4C, 0xC7, 0xDB, 0x20, 0x5A, 0xDB, 0x20, 0x06, 0xE3, 0xA9, 0x2C, 0x8D, 0xFF, 0x01, 0x20,
  0x2C, 0xD5, 0xAD, 0x00, 0x02, 0xC9, 0x03, 0xD0, 0x10, 0x4C, 0x63, 0xD8, 0x20, 0x5A, 0xDB, 0x4C,
  0x2C, 0xD5, 0xA6, 0x7D, 0xA4, 0x7E, 0xA9, 0x98, 0x2C, 0xA9, 0x00, 0x85, 0x15, 0x86, 0x7F, 0x84,
  0x80, 0x20, 0xE3, 0xDF, 0x85, 0x85, 0x84, 0x86, 0xA5, 0xB8, 0xA4, 0xB9, 0x85, 0x87, 0x84, 0x88,
  0xA6, 0x7F, 0xA4, 0x80, 0x86, 0xB8, 0x84, 0xB9, 0x20, 0xB7, 0x00, 0xD0, 0x1E, 0x24, 0x15, 0x50,
  0x0E, 0x20, 0x0C, 0xFD, 0x29, 0x7F, 0x8D, 0x00, 0x02, 0xA2, 0xFF, 0xA0, 0x01, 0xD0, 0x08, 0x30,
  0x7F, 0x20, 0x5A, 0xDB, 0x20, 0xDC, 0xDB, 0x86, 0xB8, 0x84, 0xB9, 0x20, 0xB1, 0x00, 0x24, 0x11,
  0x10, 0x31, 0x24, 0x15, 0x50, 0x09, 0xE8, 0x86, 0xB8, 0xA9, 0x00, 0x85, 0x0D, 0xF0, 0x0C, 0x85,
  0x0D, 0xC9, 0x22, 0xF0, 0x07, 0xA9, 0x3A, 0x85, 0x0D, 0xA9, 0x2C, 0x18, 0x85, 0x0E, 0xA5, 0xB8,
  0xA4, 0xB9, 0x69, 0x00, 0x90, 0x01, 0xC8, 0x20, 0xED, 0xE3, 0x20, 0x3D, 0xE7, 0x20, 0x7B, 0xDA,
  0x4C, 0x72, 0xDC, 0x48, 0xAD, 0x00, 0x02, 0xF0, 0x30, 0x68, 0x20, 0x4A, 0xEC, 0xA5, 0x12, 0x20,
  0x63, 0xDA, 0x20, 0xB7, 0x00, 0xF0, 0x07, 0xC9, 0x2C, 0xF0, 0x03, 0x4C, 0x71, 0xDB, 0xA5, 0xB8,
  0xA4, 0xB9, 0x85, 0x7F, 0x84, 0x80, 0xA5, 0x87, 0xA4, 0x88, 0x85, 0xB8, 0x84, 0xB9, 0x20, 0xB7,
  0x00, 0xF0, 0x33, 0x20, 0xBE, 0xDE, 0x4C, 0xF1, 0xDB, 0xA5, 0x15, 0xD0, 0xCC, 0x4C, 0x86, 0xDB,
  0x20, 0xA3, 0xD9, 0xC8, 0xAA, 0xD0, 0x12, 0xA2, 0x2A, 0xC8, 0xB1, 0xB8, 0xF0, 0x5F, 0xC8, 0xB1,
  0xB8, 0x85, 0x7B, 0xC8, 0xB1, 0xB8, 0xC8, 0x85, 0x7C, 0xB1, 0xB8, 0xAA, 0x20, 0x98, 0xD9, 0xE0,
  0x83, 0xD0, 0xDD, 0x4C, 0x2B, 0xDC, 0xA5, 0x7F, 0xA4, 0x80, 0xA6, 0x15, 0x10, 0x03, 0x4C, 0x53,
  0xD8, 0xA0, 0x00, 0xB1, 0x7F, 0xF0, 0x07, 0xA9, 0xDF, 0xA0, 0xDC, 0x4C, 0x3A, 0xDB, 0x60, 0x3F,
  0x45, 0x58, 0x54, 0x52, 0x41, 0x20, 0x49, 0x47, 0x4E, 0x4F, 0x52, 0x45, 0x44, 0x0D, 0x00, 0x3F,
  0x52, 0x45, 0x45, 0x4E, 0x54, 0x45, 0x52, 0x0D, 0x00, 0xD0, 0x04, 0xA0, 0x00, 0xF0, 0x03, 0x20,
  0xE3, 0xDF, 0x85, 0x85, 0x84, 0x86, 0x20, 0x65, 0xD3, 0xF0, 0x04, 0xA2, 0x00, 0xF0, 0x69, 0x9A,
  0xE8, 0xE8, 0xE8, 0xE8, 0x8A, 0xE8, 0xE8, 0xE8, 0xE8, 0xE8, 0xE8, 0x86, 0x60, 0xA0, 0x01, 0x20,
  0xF9, 0xEA, 0xBA, 0xBD, 0x09, 0x01, 0x85, 0xA2, 0xA5, 0x85, 0xA4, 0x86, 0x20, 0xBE, 0xE7, 0x20,
  0x27, 0xEB, 0xA0, 0x01, 0x20, 0xB4, 0xEB, 0xBA, 0x38, 0xFD, 0x09, 0x01, 0xF0, 0x17, 0xBD, 0x0F,
  0x01, 0x85, 0x75, 0xBD, 0x10, 0x01, 0x85, 0x76, 0xBD, 0x12, 0x01, 0x85, 0xB8, 0xBD, 0x11, 0x01,
  0x85, 0xB9, 0x4C, 0xD2, 0xD7, 0x8A, 0x69, 0x11, 0xAA, 0x9A, 0x20, 0xB7, 0x00, 0xC9, 0x2C, 0xD0,
  0xF1, 0x20, 0xB1, 0x00, 0x20, 0xFF, 0xDC, 0x20, 0x7B, 0xDD, 0x18, 0x24, 0x38, 0x24, 0x11, 0x30,
  0x03, 0xB0, 0x03, 0x60, 0xB0, 0xFD, 0xA2, 0xA3, 0x4C, 0x12, 0xD4, 0xA6, 0xB8, 0xD0, 0x02, 0xC6,
  0xB9, 0xC6, 0xB8, 0xA2, 0x00, 0x24, 0x48, 0x8A, 0x48, 0xA9, 0x01, 0x20, 0xD6, 0xD3, 0x20, 0x60,
  0xDE, 0xA9, 0x00, 0x85, 0x89, 0x20, 0xB7, 0x00, 0x38, 0xE9, 0xCF, 0x90, 0x17, 0xC9, 0x03, 0xB0,
  0x13, 0xC9, 0x01, 0x2A, 0x49, 0x01, 0x45, 0x89, 0xC5, 0x89, 0x90, 0x61, 0x85, 0x89, 0x20, 0xB1,
  0x00, 0x4C, 0x98, 0xDD, 0xA6, 0x89, 0xD0, 0x2C, 0xB0, 0x7B, 0x69, 0x07, 0x90, 0x77, 0x65, 0x11,
  0xD0, 0x03, 0x4C, 0x97, 0xE5, 0x69, 0xFF, 0x85, 0x5E, 0x0A, 0x65, 0x5E, 0xA8, 0x68, 0xD9, 0xB2,
  0xD0, 0xB0, 0x67, 0x20, 0x6A, 0xDD, 0x48, 0x20, 0xFD, 0xDD, 0x68, 0xA4, 0x87, 0x10, 0x17, 0xAA,
  0xF0, 0x56, 0xD0, 0x5F, 0x46, 0x11, 0x8A, 0x2A, 0xA6, 0xB8, 0xD0, 0x02, 0xC6, 0xB9, 0xC6, 0xB8,
  0xA0, 0x1B, 0x85, 0x89, 0xD0, 0xD7, 0xD9, 0xB2, 0xD0, 0xB0, 0x48, 0x90, 0xD9, 0xB9, 0xB4, 0xD0,
  0x48, 0xB9, 0xB3, 0xD0, 0x48, 0x20, 0x10, 0xDE, 0xA5, 0x89, 0x4C, 0x86, 0xDD, 0x4C, 0xC9, 0xDE,
  0xA5, 0xA2, 0xBE, 0xB2, 0xD0, 0xA8, 0x68, 0x85, 0x5E, 0xE6, 0x5E, 0x68, 0x85, 0x5F, 0x98, 0x48,
  0x20, 0x72, 0xEB, 0xA5, 0xA1, 0x48, 0xA5, 0xA0, 0x48, 0xA5, 0x9F, 0x48, 0xA5, 0x9E, 0x48, 0xA5,
  0x9D, 0x48, 0x6C, 0x5E, 0x00, 0xA0, 0xFF, 0x68, 0xF0, 0x23, 0xC9, 0x64, 0xF0, 0x03, 0x20, 0x6A,
  0xDD, 0x84, 0x87, 0x68, 0x4A, 0x85, 0x16, 0x68, 0x85, 0xA5, 0x68, 0x85, 0xA6, 0x68, 0x85, 0xA7,
  0x68, 0x85, 0xA8, 0x68, 0x85, 0xA9, 0x68, 0x85, 0xAA, 0x45, 0xA2, 0x85, 0xAB, 0xA5, 0x9D, 0x60,
  0xA9, 0x00, 0x85, 0x11, 0x20, 0xB1, 0x00, 0xB0, 0x03, 0x4C, 0x4A, 0xEC, 0x20, 0x7D, 0xE0, 0xB0,
  0x64, 0xC9, 0x2E, 0xF0, 0xF4, 0xC9, 0xC9, 0xF0, 0x55, 0xC9, 0xC8, 0xF0, 0xE7, 0xC9, 0x22, 0xD0,
  0x0F, 0xA5, 0xB8, 0xA4, 0xB9, 0x69, 0x00, 0x90, 0x01, 0xC8, 0x20, 0xE7, 0xE3, 0x4C, 0x3D, 0xE7,
  0xC9, 0xC6, 0xD0, 0x10, 0xA0, 0x18, 0xD0, 0x38, 0xA5, 0x9D, 0xD0, 0x03, 0xA0, 0x01, 0x2C, 0xA0,
  0x00, 0x4C, 0x01, 0xE3, 0xC9, 0xC2, 0xD0, 0x03, 0x4C, 0x54, 0xE3, 0xC9, 0xD2, 0x90, 0x03, 0x4C,
  0x0C, 0xDF, 0x20, 0xBB, 0xDE, 0x20, 0x7B, 0xDD, 0xA9, 0x29, 0x2C, 0xA9, 0x28, 0x2C, 0xA9, 0x2C,
  0xA0, 0x00, 0xD1, 0xB8, 0xD0, 0x03, 0x4C, 0xB1, 0x00, 0xA2, 0x10, 0x4C, 0x12, 0xD4, 0xA0, 0x15,
  0x68, 0x68, 0x4C, 0xD7, 0xDD, 0x20, 0xE3, 0xDF, 0x85, 0xA0, 0x84, 0xA1, 0xA6, 0x11, 0xF0, 0x05,
  0xA2, 0x00, 0x86, 0xAC, 0x60, 0xA6, 0x12, 0x10, 0x0D, 0xA0, 0x00, 0xB1, 0xA0, 0xAA, 0xC8, 0xB1,
  0xA0, 0xA8, 0x8A, 0x4C, 0xF2, 0xE2, 0x4C, 0xF9, 0xEA, 0x20, 0xB1, 0x00, 0x20, 0xEC, 0xF1, 0x8A,
  0xA4, 0xF0, 0x20, 0x71, 0xF8, 0xA8, 0x20, 0x01, 0xE3, 0x4C, 0xB8, 0xDE, 0xC9, 0xD7, 0xF0, 0xE9,
  0x0A, 0x48, 0xAA, 0x20, 0xB1, 0x00, 0xE0, 0xCF, 0x90, 0x20, 0x20, 0xBB, 0xDE, 0x20, 0x7B, 0xDD,
  0x20, 0xBE, 0xDE, 0x20, 0x6C, 0xDD, 0x68, 0xAA, 0xA5, 0xA1, 0x48, 0xA5, 0xA0, 0x48, 0x8A, 0x48,
  0x20, 0xF8, 0xE6, 0x68, 0xA8, 0x8A, 0x48, 0x4C, 0x3F, 0xDF, 0x20, 0xB2, 0xDE, 0x68, 0xA8, 0xB9,
  0xDC, 0xCF, 0x85, 0x91, 0xB9, 0xDD, 0xCF, 0x85, 0x92, 0x20, 0x90, 0x00, 0x4C, 0x6A, 0xDD, 0xA5,
  0xA5, 0x05, 0x9D, 0xD0, 0x0B, 0xA5, 0xA5, 0xF0, 0x04, 0xA5, 0x9D, 0xD0, 0x03, 0xA0, 0x00, 0x2C,
  0xA0, 0x01, 0x4C, 0x01, 0xE3, 0x20, 0x6D, 0xDD, 0xB0, 0x13, 0xA5, 0xAA, 0x09, 0x7F, 0x25, 0xA6,
  0x85, 0xA6, 0xA9, 0xA5, 0xA0, 0x00, 0x20, 0xB2, 0xEB, 0xAA, 0x4C, 0xB0, 0xDF, 0xA9, 0x00, 0x85,
  0x11, 0xC6, 0x89, 0x20, 0x00, 0xE6, 0x85, 0x9D, 0x86, 0x9E, 0x84, 0x9F, 0xA5, 0xA8, 0xA4, 0xA9,
  0x20, 0x04, 0xE6, 0x86, 0xA8, 0x84, 0xA9, 0xAA, 0x38, 0xE5, 0x9D, 0xF0, 0x08, 0xA9, 0x01, 0x90,
  0x04, 0xA6, 0x9D, 0xA9, 0xFF, 0x85, 0xA2, 0xA0, 0xFF, 0xE8, 0xC8, 0xCA, 0xD0, 0x07, 0xA6, 0xA2,
  0x30, 0x0F, 0x18, 0x90, 0x0C, 0xB1, 0xA8, 0xD1, 0x9E, 0xF0, 0xEF, 0xA2, 0xFF, 0xB0, 0x02, 0xA2,
  0x01, 0xE8, 0x8A, 0x2A, 0x25, 0x16, 0xF0, 0x02, 0xA9, 0x01, 0x4C, 0x93, 0xEB, 0x20, 0xFB, 0xE6,
  0x20, 0x1E, 0xFB, 0x4C, 0x01, 0xE3, 0x20, 0xBE, 0xDE, 0xAA, 0x20, 0xE8, 0xDF, 0x20, 0xB7, 0x00,
  0xD0, 0xF4, 0x60, 0xA2, 0x00, 0x20, 0xB7, 0x00, 0x86, 0x10, 0x85, 0x81, 0x20, 0xB7, 0x00, 0x20,
  0x7D, 0xE0, 0xB0, 0x03, 0x4C, 0xC9, 0xDE, 0xA2, 0x00, 0x86, 0x11, 0x86, 0x12, 0x4C, 0x07, 0xE0,
  0x4C, 0x28, 0xF1, 0x4C, 0x3C, 0xD4, 0x00, 0x20, 0xB1, 0x00, 0x90, 0x05, 0x20, 0x7D, 0xE0, 0x90,
  0x0B, 0xAA, 0x20, 0xB1, 0x00, 0x90, 0xFB, 0x20, 0x7D, 0xE0, 0xB0, 0xF6, 0xC9, 0x24, 0xD0, 0x06,
  0xA9, 0xFF, 0x85, 0x11, 0xD0, 0x10, 0xC9, 0x25, 0xD0, 0x13, 0xA5, 0x14, 0x30, 0xC6, 0xA9, 0x80,
  0x85, 0x12, 0x05, 0x81, 0x85, 0x81, 0x8A, 0x09, 0x80, 0xAA, 0x20, 0xB1, 0x00, 0x86, 0x82, 0x38,
  0x05, 0x14, 0xE9, 0x28, 0xD0, 0x03, 0x4C, 0x1E, 0xE1, 0x24, 0x14, 0x30, 0x02, 0x70, 0xF7, 0xA9,
  0x00, 0x85, 0x14, 0xA5, 0x69, 0xA6, 0x6A, 0xA0, 0x00, 0x86, 0x9C, 0x85, 0x9B, 0xE4, 0x6C, 0xD0,
  0x04, 0xC5, 0x6B, 0xF0, 0x22, 0xA5, 0x81, 0xD1, 0x9B, 0xD0, 0x08, 0xA5, 0x82, 0xC8, 0xD1, 0x9B,
  0xF0, 0x6C, 0x88, 0x18, 0xA5, 0x9B, 0x69, 0x07, 0x90, 0xE1, 0xE8, 0xD0, 0xDC, 0xC9, 0x41, 0x90,
  0x05, 0xE9, 0x5B, 0x38, 0xE9, 0xA5, 0x60, 0x68, 0x48, 0xC9, 0xD7, 0xD0, 0x0F, 0xBA, 0xBD, 0x02,
  0x01, 0xC9, 0xDE, 0xD0, 0x07, 0xA9, 0x9A, 0xA0, 0xE0, 0x60, 0x00, 0x00, 0xA5, 0x6B, 0xA4, 0x6C,
  0x85, 0x9B, 0x84, 0x9C, 0xA5, 0x6D, 0xA4, 0x6E, 0x85, 0x96, 0x84, 0x97, 0x18, 0x69, 0x07, 0x90,
  0x01, 0xC8, 0x85, 0x94, 0x84, 0x95, 0x20, 0x93, 0xD3, 0xA5, 0x94, 0xA4, 0x95, 0xC8, 0x85, 0x6B,
  0x84, 0x6C, 0xA0, 0x00, 0xA5, 0x81, 0x91, 0x9B, 0xC8, 0xA5, 0x82, 0x91, 0x9B, 0xA9, 0x00, 0xC8,
  0x91, 0x9B, 0xC8, 0x91, 0x9B, 0xC8, 0x91, 0x9B, 0xC8, 0x91, 0x9B, 0xC8, 0x91, 0x9B, 0xA5, 0x9B,
  0x18, 0x69, 0x02, 0xA4, 0x9C, 0x90, 0x01, 0xC8, 0x85, 0x83, 0x84, 0x84, 0x60, 0xA5, 0x0F, 0x0A,
  0x69, 0x05, 0x65, 0x9B, 0xA4, 0x9C, 0x90, 0x01, 0xC8, 0x85, 0x94, 0x84, 0x95, 0x60, 0x90, 0x80,
  0x00, 0x00, 0x20, 0xB1, 0x00, 0x20, 0x67, 0xDD, 0xA5, 0xA2, 0x30, 0x0D, 0xA5, 0x9D, 0xC9, 0x90,
  0x90, 0x09, 0xA9, 0xFE, 0xA0, 0xE0, 0x20, 0xB2, 0xEB, 0xD0, 0x7E, 0x4C, 0xF2, 0xEB, 0xA5, 0x14,
  0xD0, 0x47, 0xA5, 0x10, 0x05, 0x12, 0x48, 0xA5, 0x11, 0x48, 0xA0, 0x00, 0x98, 0x48, 0xA5, 0x82,
  0x48, 0xA5, 0x81, 0x48, 0x20, 0x02, 0xE1, 0x68, 0x85, 0x81, 0x68, 0x85, 0x82, 0x68, 0xA8, 0xBA,
  0xBD, 0x02, 0x01, 0x48, 0xBD, 0x01, 0x01, 0x48, 0xA5, 0xA0, 0x9D, 0x02, 0x01, 0xA5, 0xA1, 0x9D,
  0x01, 0x01, 0xC8, 0x20, 0xB7, 0x00, 0xC9, 0x2C, 0xF0, 0xD2, 0x84, 0x0F, 0x20, 0xB8, 0xDE, 0x68,
  0x85, 0x11, 0x68, 0x85, 0x12, 0x29, 0x7F, 0x85, 0x10, 0xA6, 0x6B, 0xA5, 0x6C, 0x86, 0x9B, 0x85,
  0x9C, 0xC5, 0x6E, 0xD0, 0x04, 0xE4, 0x6D, 0xF0, 0x3F, 0xA0, 0x00, 0xB1, 0x9B, 0xC8, 0xC5, 0x81,
  0xD0, 0x06, 0xA5, 0x82, 0xD1, 0x9B, 0xF0, 0x16, 0xC8, 0xB1, 0x9B, 0x18, 0x65, 0x9B, 0xAA, 0xC8,
  0xB1, 0x9B, 0x65, 0x9C, 0x90, 0xD7, 0xA2, 0x6B, 0x2C, 0xA2, 0x35, 0x4C, 0x12, 0xD4, 0xA2, 0x78,
  0xA5, 0x10, 0xD0, 0xF7, 0xA5, 0x14, 0xF0, 0x02, 0x38, 0x60, 0x20, 0xED, 0xE0, 0xA5, 0x0F, 0xA0,
  0x04, 0xD1, 0x9B, 0xD0, 0xE1, 0x4C, 0x4B, 0xE2, 0xA5, 0x14, 0xF0, 0x05, 0xA2, 0x2A, 0x4C, 0x12,
  0xD4, 0x20, 0xED, 0xE0, 0x20, 0xE3, 0xD3, 0xA9, 0x00, 0xA8, 0x85, 0xAE, 0xA2, 0x05, 0xA5, 0x81,
  0x91, 0x9B, 0x10, 0x01, 0xCA, 0xC8, 0xA5, 0x82, 0x91, 0x9B, 0x10, 0x02, 0xCA, 0xCA, 0x86, 0xAD,
  0xA5, 0x0F, 0xC8, 0xC8, 0xC8, 0x91, 0x9B, 0xA2, 0x0B, 0xA9, 0x00, 0x24, 0x10, 0x50, 0x08, 0x68,
  0x18, 0x69, 0x01, 0xAA, 0x68, 0x69, 0x00, 0xC8, 0x91, 0x9B, 0xC8, 0x8A, 0x91, 0x9B, 0x20, 0xAD,
  0xE2, 0x86, 0xAD, 0x85, 0xAE, 0xA4, 0x5E, 0xC6, 0x0F, 0xD0, 0xDC, 0x65, 0x95, 0xB0, 0x5D, 0x85,
  0x95, 0xA8, 0x8A, 0x65, 0x94, 0x90, 0x03, 0xC8, 0xF0, 0x52, 0x20, 0xE3, 0xD3, 0x85, 0x6D, 0x84,
  0x6E, 0xA9, 0x00, 0xE6, 0xAE, 0xA4, 0xAD, 0xF0, 0x05, 0x88, 0x91, 0x94, 0xD0, 0xFB, 0xC6, 0x95,
  0xC6, 0xAE, 0xD0, 0xF5, 0xE6, 0x95, 0x38, 0xA5, 0x6D, 0xE5, 0x9B, 0xA0, 0x02, 0x91, 0x9B, 0xA5,
  0x6E, 0xC8, 0xE5, 0x9C, 0x91, 0x9B, 0xA5, 0x10, 0xD0, 0x62, 0xC8, 0xB1, 0x9B, 0x85, 0x0F, 0xA9,
  0x00, 0x85, 0xAD, 0x85, 0xAE, 0xC8, 0x68, 0xAA, 0x85, 0xA0, 0x68, 0x85, 0xA1, 0xD1, 0x9B, 0x90,
  0x0E, 0xD0, 0x06, 0xC8, 0x8A, 0xD1, 0x9B, 0x90, 0x07, 0x4C, 0x96, 0xE1, 0x4C, 0x10, 0xD4, 0xC8,
  0xA5, 0xAE, 0x05, 0xAD, 0x18, 0xF0, 0x0A, 0x20, 0xAD, 0xE2, 0x8A, 0x65, 0xA0, 0xAA, 0x98, 0xA4,
  0x5E, 0x65, 0xA1, 0x86, 0xAD, 0xC6, 0x0F, 0xD0, 0xCA, 0x85, 0xAE, 0xA2, 0x05, 0xA5, 0x81, 0x10,
  0x01, 0xCA, 0xA5, 0x82, 0x10, 0x02, 0xCA, 0xCA, 0x86, 0x64, 0xA9, 0x00, 0x20, 0xB6, 0xE2, 0x8A,
  0x65, 0x94, 0x85, 0x83, 0x98, 0x65, 0x95, 0x85, 0x84, 0xA8, 0xA5, 0x83, 0x60, 0x84, 0x5E, 0xB1,
  0x9B, 0x85, 0x64, 0x88, 0xB1, 0x9B, 0x85, 0x65, 0xA9, 0x10, 0x85, 0x99, 0xA2, 0x00, 0xA0, 0x00,
  0x8A, 0x0A, 0xAA, 0x98, 0x2A, 0xA8, 0xB0, 0xA4, 0x06, 0xAD, 0x26, 0xAE, 0x90, 0x0B, 0x18, 0x8A,
  0x65, 0x64, 0xAA, 0x98, 0x65, 0x65, 0xA8, 0xB0, 0x93, 0xC6, 0x99, 0xD0, 0xE3, 0x60, 0xA5, 0x11,
  0xF0, 0x03, 0x20, 0x00, 0xE6, 0x20, 0x84, 0xE4, 0x38, 0xA5, 0x6F, 0xE5, 0x6D, 0xA8, 0xA5, 0x70,
  0xE5, 0x6E, 0xA2, 0x00, 0x86, 0x11, 0x85, 0x9E, 0x84, 0x9F, 0xA2, 0x90, 0x4C, 0x9B, 0xEB, 0xA4,
  0x24, 0xA9, 0x00, 0x38, 0xF0, 0xEC, 0xA6, 0x76, 0xE8, 0xD0, 0xA1, 0xA2, 0x95, 0x2C, 0xA2, 0xE0,
  0x4C, 0x12, 0xD4, 0x20, 0x41, 0xE3, 0x20, 0x06, 0xE3, 0x20, 0xBB, 0xDE, 0xA9, 0x80, 0x85, 0x14,
  0x20, 0xE3, 0xDF, 0x20, 0x6A, 0xDD, 0x20, 0xB8, 0xDE, 0xA9, 0xD0, 0x20, 0xC0, 0xDE, 0x48, 0xA5,
  0x84, 0x48, 0xA5, 0x83, 0x48, 0xA5, 0xB9, 0x48, 0xA5, 0xB8, 0x48, 0x20, 0x95, 0xD9, 0x4C, 0xAF,
  0xE3, 0xA9, 0xC2, 0x20, 0xC0, 0xDE, 0x09, 0x80, 0x85, 0x14, 0x20, 0xEA, 0xDF, 0x85, 0x8A, 0x84,
  0x8B, 0x4C, 0x6A, 0xDD, 0x20, 0x41, 0xE3, 0xA5, 0x8B, 0x48, 0xA5, 0x8A, 0x48, 0x20, 0xB2, 0xDE,
  0x20, 0x6A, 0xDD, 0x68, 0x85, 0x8A, 0x68, 0x85, 0x8B, 0xA0, 0x02, 0xB1, 0x8A, 0x85, 0x83, 0xAA,
  0xC8, 0xB1, 0x8A, 0xF0, 0x99, 0x85, 0x84, 0xC8, 0xB1, 0x83, 0x48, 0x88, 0x10, 0xFA, 0xA4, 0x84,
  0x20, 0x2B, 0xEB, 0xA5, 0xB9, 0x48, 0xA5, 0xB8, 0x48, 0xB1, 0x8A, 0x85, 0xB8, 0xC8, 0xB1, 0x8A,
  0x85, 0xB9, 0xA5, 0x84, 0x48, 0xA5, 0x83, 0x48, 0x20, 0x67, 0xDD, 0x68, 0x85, 0x8A, 0x68, 0x85,
  0x8B, 0x20, 0xB7, 0x00, 0xF0, 0x03, 0x4C, 0xC9, 0xDE, 0x68, 0x85, 0xB8, 0x68, 0x85, 0xB9, 0xA0,
  0x00, 0x68, 0x91, 0x8A, 0x68, 0xC8, 0x91, 0x8A, 0x68, 0xC8, 0x91, 0x8A, 0x68, 0xC8, 0x91, 0x8A,
  0x68, 0xC8, 0x91, 0x8A, 0x60, 0x20, 0x6A, 0xDD, 0xA0, 0x00, 0x20, 0x36, 0xED, 0x68, 0x68, 0xA9,
  0xFF, 0xA0, 0x00, 0xF0, 0x12, 0xA6, 0xA0, 0xA4, 0xA1, 0x86, 0x8C, 0x84, 0x8D, 0x20, 0x52, 0xE4,
  0x86, 0x9E, 0x84, 0x9F, 0x85, 0x9D, 0x60, 0xA2, 0x22, 0x86, 0x0D, 0x86, 0x0E, 0x85, 0xAB, 0x84,
  0xAC, 0x85, 0x9E, 0x84, 0x9F, 0xA0, 0xFF, 0xC8, 0xB1, 0xAB, 0xF0, 0x0C, 0xC5, 0x0D, 0xF0, 0x04,
  0xC5, 0x0E, 0xD0, 0xF3, 0xC9, 0x22, 0xF0, 0x01, 0x18, 0x84, 0x9D, 0x98, 0x65, 0xAB, 0x85, 0xAD,
  0xA6, 0xAC, 0x90, 0x01, 0xE8, 0x86, 0xAE, 0xA5, 0xAC, 0xF0, 0x04, 0xC9, 0x02, 0xD0, 0x0B, 0x98,
  0x20, 0xD5, 0xE3, 0xA6, 0xAB, 0xA4, 0xAC, 0x20, 0xE2, 0xE5, 0xA6, 0x52, 0xE0, 0x5E, 0xD0, 0x05,
  0xA2, 0xBF, 0x4C, 0x12, 0xD4, 0xA5, 0x9D, 0x95, 0x00, 0xA5, 0x9E, 0x95, 0x01, 0xA5, 0x9F, 0x95,
  0x02, 0xA0, 0x00, 0x86, 0xA0, 0x84, 0xA1, 0x88, 0x84, 0x11, 0x86, 0x53, 0xE8, 0xE8, 0xE8, 0x86,
  0x52, 0x60, 0x46, 0x13, 0x48, 0x49, 0xFF, 0x38, 0x65, 0x6F, 0xA4, 0x70, 0xB0, 0x01, 0x88, 0xC4,
  0x6E, 0x90, 0x11, 0xD0, 0x04, 0xC5, 0x6D, 0x90, 0x0B, 0x85, 0x6F, 0x84, 0x70, 0x85, 0x71, 0x84,
  0x72, 0xAA, 0x68, 0x60, 0xA2, 0x4D, 0xA5, 0x13, 0x30, 0xB8, 0x20, 0x84, 0xE4, 0xA9, 0x80, 0x85,
  0x13, 0x68, 0xD0, 0xD0, 0xA6, 0x73, 0xA5, 0x74, 0x86, 0x6F, 0x85, 0x70, 0xA0, 0x00, 0x84, 0x8B,
  0xA5, 0x6D, 0xA6, 0x6E, 0x85, 0x9B, 0x86, 0x9C, 0xA9, 0x55, 0xA2, 0x00, 0x85, 0x5E, 0x86, 0x5F,
  0xC5, 0x52, 0xF0, 0x05, 0x20, 0x23, 0xE5, 0xF0, 0xF7, 0xA9, 0x07, 0x85, 0x8F, 0xA5, 0x69, 0xA6,
  0x6A, 0x85, 0x5E, 0x86, 0x5F, 0xE4, 0x6C, 0xD0, 0x04, 0xC5, 0x6B, 0xF0, 0x05, 0x20, 0x19, 0xE5,
  0xF0, 0xF3, 0x85, 0x94, 0x86, 0x95, 0xA9, 0x03, 0x85, 0x8F, 0xA5, 0x94, 0xA6, 0x95, 0xE4, 0x6E,
  0xD0, 0x07, 0xC5, 0x6D, 0xD0, 0x03, 0x4C, 0x62, 0xE5, 0x85, 0x5E, 0x86, 0x5F, 0xA0, 0x00, 0xB1,
  0x5E, 0xAA, 0xC8, 0xB1, 0x5E, 0x08, 0xC8, 0xB1, 0x5E, 0x65, 0x94, 0x85, 0x94, 0xC8, 0xB1, 0x5E,
  0x65, 0x95, 0x85, 0x95, 0x28, 0x10, 0xD3, 0x8A, 0x30, 0xD0, 0xC8, 0xB1, 0x5E, 0xA0, 0x00, 0x0A,
  0x69, 0x05, 0x65, 0x5E, 0x85, 0x5E, 0x90, 0x02, 0xE6, 0x5F, 0xA6, 0x5F, 0xE4, 0x95, 0xD0, 0x04,
  0xC5, 0x94, 0xF0, 0xBA, 0x20, 0x23, 0xE5, 0xF0, 0xF3, 0xB1, 0x5E, 0x30, 0x35, 0xC8, 0xB1, 0x5E,
  0x10, 0x30, 0xC8, 0xB1, 0x5E, 0xF0, 0x2B, 0xC8, 0xB1, 0x5E, 0xAA, 0xC8, 0xB1, 0x5E, 0xC5, 0x70,
  0x90, 0x06, 0xD0, 0x1E, 0xE4, 0x6F, 0xB0, 0x1A, 0xC5, 0x9C, 0x90, 0x16, 0xD0, 0x04, 0xE4, 0x9B,
  0x90, 0x10, 0x86, 0x9B, 0x85, 0x9C, 0xA5, 0x5E, 0xA6, 0x5F, 0x85, 0x8A, 0x86, 0x8B, 0xA5, 0x8F,
  0x85, 0x91, 0xA5, 0x8F, 0x18, 0x65, 0x5E, 0x85, 0x5E, 0x90, 0x02, 0xE6, 0x5F, 0xA6, 0x5F, 0xA0,
  0x00, 0x60, 0xA6, 0x8B, 0xF0, 0xF7, 0xA5, 0x91, 0x29, 0x04, 0x4A, 0xA8, 0x85, 0x91, 0xB1, 0x8A,
  0x65, 0x9B, 0x85, 0x96, 0xA5, 0x9C, 0x69, 0x00, 0x85, 0x97, 0xA5, 0x6F, 0xA6, 0x70, 0x85, 0x94,
  0x86, 0x95, 0x20, 0x9A, 0xD3, 0xA4, 0x91, 0xC8, 0xA5, 0x94, 0x91, 0x8A, 0xAA, 0xE6, 0x95, 0xA5,
  0x95, 0xC8, 0x91, 0x8A, 0x4C, 0x88, 0xE4, 0xA5, 0xA1, 0x48, 0xA5, 0xA0, 0x48, 0x20, 0x60, 0xDE,
  0x20, 0x6C, 0xDD, 0x68, 0x85, 0xAB, 0x68, 0x85, 0xAC, 0xA0, 0x00, 0xB1, 0xAB, 0x18, 0x71, 0xA0,
  0x90, 0x05, 0xA2, 0xB0, 0x4C, 0x12, 0xD4, 0x20, 0xD5, 0xE3, 0x20, 0xD4, 0xE5, 0xA5, 0x8C, 0xA4,
  0x8D, 0x20, 0x04, 0xE6, 0x20, 0xE6, 0xE5, 0xA5, 0xAB, 0xA4, 0xAC, 0x20, 0x04, 0xE6, 0x20, 0x2A,
  0xE4, 0x4C, 0x95, 0xDD, 0xA0, 0x00, 0xB1, 0xAB, 0x48, 0xC8, 0xB1, 0xAB, 0xAA, 0xC8, 0xB1, 0xAB,
  0xA8, 0x68, 0x86, 0x5E, 0x84, 0x5F, 0xA8, 0xF0, 0x0A, 0x48, 0x88, 0xB1, 0x5E, 0x91, 0x71, 0x98,
  0xD0, 0xF8, 0x68, 0x18, 0x65, 0x71, 0x85, 0x71, 0x90, 0x02, 0xE6, 0x72, 0x60, 0x20, 0x6C, 0xDD,
  0xA5, 0xA0, 0xA4, 0xA1, 0x85, 0x5E, 0x84, 0x5F, 0x20, 0x35, 0xE6, 0x08, 0xA0, 0x00, 0xB1, 0x5E,
  0x48, 0xC8, 0xB1, 0x5E, 0xAA, 0xC8, 0xB1, 0x5E, 0xA8, 0x68, 0x28, 0xD0, 0x13, 0xC4, 0x70, 0xD0,
  0x0F, 0xE4, 0x6F, 0xD0, 0x0B, 0x48, 0x18, 0x65, 0x6F, 0x85, 0x6F, 0x90, 0x02, 0xE6, 0x70, 0x68,
  0x86, 0x5E, 0x84, 0x5F, 0x60, 0xC4, 0x54, 0xD0, 0x0C, 0xC5, 0x53, 0xD0, 0x08, 0x85, 0x52, 0xE9,
  0x03, 0x85, 0x53, 0xA0, 0x00, 0x60, 0x20, 0xFB, 0xE6, 0x8A, 0x48, 0xA9, 0x01, 0x20, 0xDD, 0xE3,
  0x68, 0xA0, 0x00, 0x91, 0x9E, 0x68, 0x68, 0x4C, 0x2A, 0xE4, 0x20, 0xB9, 0xE6, 0xD1, 0x8C, 0x98,
  0x90, 0x04, 0xB1, 0x8C, 0xAA, 0x98, 0x48, 0x8A, 0x48, 0x20, 0xDD, 0xE3, 0xA5, 0x8C, 0xA4, 0x8D,
  0x20, 0x04, 0xE6, 0x68, 0xA8, 0x68, 0x18, 0x65, 0x5E, 0x85, 0x5E, 0x90, 0x02, 0xE6, 0x5F, 0x98,
  0x20, 0xE6, 0xE5, 0x4C, 0x2A, 0xE4, 0x20, 0xB9, 0xE6, 0x18, 0xF1, 0x8C, 0x49, 0xFF, 0x4C, 0x60,
  0xE6, 0xA9, 0xFF, 0x85, 0xA1, 0x20, 0xB7, 0x00, 0xC9, 0x29, 0xF0, 0x06, 0x20, 0xBE, 0xDE, 0x20,
  0xF8, 0xE6, 0x20, 0xB9, 0xE6, 0xCA, 0x8A, 0x48, 0x18, 0xA2, 0x00, 0xF1, 0x8C, 0xB0, 0xB8, 0x49,
  0xFF, 0xC5, 0xA1, 0x90, 0xB3, 0xA5, 0xA1, 0xB0, 0xAF, 0x20, 0xB8, 0xDE, 0x68, 0xA8, 0x68, 0x85,
  0x91, 0x68, 0x68, 0x68, 0xAA, 0x68, 0x85, 0x8C, 0x68, 0x85, 0x8D, 0xA5, 0x91, 0x48, 0x98, 0x48,
  0xA0, 0x00, 0x8A, 0xF0, 0x1D, 0x60, 0x20, 0xDC, 0xE6, 0x4C, 0x01, 0xE3, 0x20, 0xFD, 0xE5, 0xA2,
  0x00, 0x86, 0x11, 0xA8, 0x60, 0x20, 0xDC, 0xE6, 0xF0, 0x08, 0xA0, 0x00, 0xB1, 0x5E, 0xA8, 0x4C,
  0x01, 0xE3, 0x4C, 0x99, 0xE1, 0x20, 0xB1, 0x00, 0x20, 0x67, 0xDD, 0x20, 0x08, 0xE1, 0xA6, 0xA0,
  0xD0, 0xF0, 0xA6, 0xA1, 0x4C, 0xB7, 0x00, 0x20, 0xDC, 0xE6, 0xD0, 0x03, 0x4C, 0x4E, 0xE8, 0xA6,
  0xB8, 0xA4, 0xB9, 0x86, 0xAD, 0x84, 0xAE, 0xA6, 0x5E, 0x86, 0xB8, 0x18, 0x65, 0x5E, 0x85, 0x60,
  0xA6, 0x5F, 0x86, 0xB9, 0x90, 0x01, 0xE8, 0x86, 0x61, 0xA0, 0x00, 0xB1, 0x60, 0x48, 0xA9, 0x00,
  0x91, 0x60, 0x20, 0xB7, 0x00, 0x20, 0x4A, 0xEC, 0x68, 0xA0, 0x00, 0x91, 0x60, 0xA6, 0xAD, 0xA4,
  0xAE, 0x86, 0xB8, 0x84, 0xB9, 0x60, 0x20, 0x67, 0xDD, 0x20, 0x52, 0xE7, 0x20, 0xBE, 0xDE, 0x4C,
  0xF8, 0xE6, 0xA5, 0x9D, 0xC9, 0x91, 0xB0, 0x9A, 0x20, 0xF2, 0xEB, 0xA5, 0xA0, 0xA4, 0xA1, 0x84,
  0x50, 0x85, 0x51, 0x60, 0xA5, 0x50, 0x48, 0xA5, 0x51, 0x48, 0x20, 0x52, 0xE7, 0xA0, 0x00, 0xB1,
  0x50, 0xA8, 0x68, 0x85, 0x51, 0x68, 0x85, 0x50, 0x4C, 0x01, 0xE3, 0x20, 0x46, 0xE7, 0x8A, 0xA0,
  0x00, 0x91, 0x50, 0x60, 0x20, 0x46, 0xE7, 0x86, 0x85, 0xA2, 0x00, 0x20, 0xB7, 0x00, 0xF0, 0x03,
  0x20, 0x4C, 0xE7, 0x86, 0x86, 0xA0, 0x00, 0xB1, 0x50, 0x45, 0x86, 0x25, 0x85, 0xF0, 0xF8, 0x60,
  0xA9, 0x64, 0xA0, 0xEE, 0x4C, 0xBE, 0xE7, 0x20, 0xE3, 0xE9, 0xA5, 0xA2, 0x49, 0xFF, 0x85, 0xA2,
  0x45, 0xAA, 0x85, 0xAB, 0xA5, 0x9D, 0x4C, 0xC1, 0xE7, 0x20, 0xF0, 0xE8, 0x90, 0x3C, 0x20, 0xE3,
  0xE9, 0xD0, 0x03, 0x4C, 0x53, 0xEB, 0xA6, 0xAC, 0x86, 0x92, 0xA2, 0xA5, 0xA5, 0xA5, 0xA8, 0xF0,
  0xCE, 0x38, 0xE5, 0x9D, 0xF0, 0x24, 0x90, 0x12, 0x84, 0x9D, 0xA4, 0xAA, 0x84, 0xA2, 0x49, 0xFF,
  0x69, 0x00, 0xA0, 0x00, 0x84, 0x92, 0xA2, 0x9D, 0xD0, 0x04, 0xA0, 0x00, 0x84, 0xAC, 0xC9, 0xF9,
  0x30, 0xC7, 0xA8, 0xA5, 0xAC, 0x56, 0x01, 0x20, 0x07, 0xE9, 0x24, 0xAB, 0x10, 0x57, 0xA0, 0x9D,
  0xE0, 0xA5, 0xF0, 0x02, 0xA0, 0xA5, 0x38, 0x49, 0xFF, 0x65, 0x92, 0x85, 0xAC, 0xB9, 0x04, 0x00,
  0xF5, 0x04, 0x85, 0xA1, 0xB9, 0x03, 0x00, 0xF5, 0x03, 0x85, 0xA0, 0xB9, 0x02, 0x00, 0xF5, 0x02,
  0x85, 0x9F, 0xB9, 0x01, 0x00, 0xF5, 0x01, 0x85, 0x9E, 0xB0, 0x03, 0x20, 0x9E, 0xE8, 0xA0, 0x00,
  0x98, 0x18, 0xA6, 0x9E, 0xD0, 0x4A, 0xA6, 0x9F, 0x86, 0x9E, 0xA6, 0xA0, 0x86, 0x9F, 0xA6, 0xA1,
  0x86, 0xA0, 0xA6, 0xAC, 0x86, 0xA1, 0x84, 0xAC, 0x69, 0x08, 0xC9, 0x20, 0xD0, 0xE4, 0xA9, 0x00,
  0x85, 0x9D, 0x85, 0xA2, 0x60, 0x65, 0x92, 0x85, 0xAC, 0xA5, 0xA1, 0x65, 0xA9, 0x85, 0xA1, 0xA5,
  0xA0, 0x65, 0xA8, 0x85, 0xA0, 0xA5, 0x9F, 0x65, 0xA7, 0x85, 0x9F, 0xA5, 0x9E, 0x65, 0xA6, 0x85,
  0x9E, 0x4C, 0x8D, 0xE8, 0x69, 0x01, 0x06, 0xAC, 0x26, 0xA1, 0x26, 0xA0, 0x26, 0x9F, 0x26, 0x9E,
  0x10, 0xF2, 0x38, 0xE5, 0x9D, 0xB0, 0xC7, 0x49, 0xFF, 0x69, 0x01, 0x85, 0x9D, 0x90, 0x0E, 0xE6,
  0x9D, 0xF0, 0x42, 0x66, 0x9E, 0x66, 0x9F, 0x66, 0xA0, 0x66, 0xA1, 0x66, 0xAC, 0x60, 0xA5, 0xA2,
  0x49, 0xFF, 0x85, 0xA2, 0xA5, 0x9E, 0x49, 0xFF, 0x85, 0x9E, 0xA5, 0x9F, 0x49, 0xFF, 0x85, 0x9F,
  0xA5, 0xA0, 0x49, 0xFF, 0x85, 0xA0, 0xA5, 0xA1, 0x49, 0xFF, 0x85, 0xA1, 0xA5, 0xAC, 0x49, 0xFF,
  0x85, 0xAC, 0xE6, 0xAC, 0xD0, 0x0E, 0xE6, 0xA1, 0xD0, 0x0A, 0xE6, 0xA0, 0xD0, 0x06, 0xE6, 0x9F,
  0xD0, 0x02, 0xE6, 0x9E, 0x60, 0xA2, 0x45, 0x4C, 0x12, 0xD4, 0xA2, 0x61, 0xB4, 0x04, 0x84, 0xAC,
  0xB4, 0x03, 0x94, 0x04, 0xB4, 0x02, 0x94, 0x03, 0xB4, 0x01, 0x94, 0x02, 0xA4, 0xA4, 0x94, 0x01,
  0x69, 0x08, 0x30, 0xE8, 0xF0, 0xE6, 0xE9, 0x08, 0xA8, 0xA5, 0xAC, 0xB0, 0x14, 0x16, 0x01, 0x90,
  0x02, 0xF6, 0x01, 0x76, 0x01, 0x76, 0x01, 0x76, 0x02, 0x76, 0x03, 0x76, 0x04, 0x6A, 0xC8, 0xD0,
  0xEC, 0x18, 0x60, 0x81, 0x00, 0x00, 0x00, 0x00, 0x03, 0x7F, 0x5E, 0x56, 0xCB, 0x79, 0x80, 0x13,
  0x9B, 0x0B, 0x64, 0x80, 0x76, 0x38, 0x93, 0x16, 0x82, 0x38, 0xAA, 0x3B, 0x20, 0x80, 0x35, 0x04,
  0xF3, 0x34, 0x81, 0x35, 0x04, 0xF3, 0x34, 0x80, 0x80, 0x00, 0x00, 0x00, 0x80, 0x31, 0x72, 0x17,
  0xF8, 0x20, 0x82, 0xEB, 0xF0, 0x02, 0x10, 0x03, 0x4C, 0x99, 0xE1, 0xA5, 0x9D, 0xE9, 0x7F, 0x48,
  0xA9, 0x80, 0x85, 0x9D, 0xA9, 0x2D, 0xA0, 0xE9, 0x20, 0xBE, 0xE7, 0xA9, 0x32, 0xA0, 0xE9, 0x20,
  0x66, 0xEA, 0xA9, 0x13, 0xA0, 0xE9, 0x20, 0xA7, 0xE7, 0xA9, 0x18, 0xA0, 0xE9, 0x20, 0x5C, 0xEF,
  0xA9, 0x37, 0xA0, 0xE9, 0x20, 0xBE, 0xE7, 0x68, 0x20, 0xD5, 0xEC, 0xA9, 0x3C, 0xA0, 0xE9, 0x20,
  0xE3, 0xE9, 0xD0, 0x03, 0x4C, 0xE2, 0xE9, 0x20, 0x0E, 0xEA, 0xA9, 0x00, 0x85, 0x62, 0x85, 0x63,
  0x85, 0x64, 0x85, 0x65, 0xA5, 0xAC, 0x20, 0xB0, 0xE9, 0xA5, 0xA1, 0x20, 0xB0, 0xE9, 0xA5, 0xA0,
  0x20, 0xB0, 0xE9, 0xA5, 0x9F, 0x20, 0xB0, 0xE9, 0xA5, 0x9E, 0x20, 0xB5, 0xE9, 0x4C, 0xE6, 0xEA,
  0xD0, 0x03, 0x4C, 0xDA, 0xE8, 0x4A, 0x09, 0x80, 0xA8, 0x90, 0x19, 0x18, 0xA5, 0x65, 0x65, 0xA9,
  0x85, 0x65, 0xA5, 0x64, 0x65, 0xA8, 0x85, 0x64, 0xA5, 0x63, 0x65, 0xA7, 0x85, 0x63, 0xA5, 0x62,
  0x65, 0xA6, 0x85, 0x62, 0x66, 0x62, 0x66, 0x63, 0x66, 0x64, 0x66, 0x65, 0x66, 0xAC, 0x98, 0x4A,
  0xD0, 0xD6, 0x60, 0x85, 0x5E, 0x84, 0x5F, 0xA0, 0x04, 0xB1, 0x5E, 0x85, 0xA9, 0x88, 0xB1, 0x5E,
  0x85, 0xA8, 0x88, 0xB1, 0x5E, 0x85, 0xA7, 0x88, 0xB1, 0x5E, 0x85, 0xAA, 0x45, 0xA2, 0x85, 0xAB,
  0xA5, 0xAA, 0x09, 0x80, 0x85, 0xA6, 0x88, 0xB1, 0x5E, 0x85, 0xA5, 0xA5, 0x9D, 0x60, 0xA5, 0xA5,
  0xF0, 0x1F, 0x18, 0x65, 0x9D, 0x90, 0x04, 0x30, 0x1D, 0x18, 0x2C, 0x10, 0x14, 0x69, 0x80, 0x85,
  0x9D, 0xD0, 0x03, 0x4C, 0x52, 0xE8, 0xA5, 0xAB, 0x85, 0xA2, 0x60, 0xA5, 0xA2, 0x49, 0xFF, 0x30,
  0x05, 0x68, 0x68, 0x4C, 0x4E, 0xE8, 0x4C, 0xD5, 0xE8, 0x20, 0x63, 0xEB, 0xAA, 0xF0, 0x10, 0x18,
  0x69, 0x02, 0xB0, 0xF2, 0xA2, 0x00, 0x86, 0xAB, 0x20, 0xCE, 0xE7, 0xE6, 0x9D, 0xF0, 0xE7, 0x60,
  0x84, 0x20, 0x00, 0x00, 0x00, 0x20, 0x63, 0xEB, 0xA9, 0x50, 0xA0, 0xEA, 0xA2, 0x00, 0x86, 0xAB,
  0x20, 0xF9, 0xEA, 0x4C, 0x69, 0xEA, 0x20, 0xE3, 0xE9, 0xF0, 0x76, 0x20, 0x72, 0xEB, 0xA9, 0x00,
  0x38, 0xE5, 0x9D, 0x85, 0x9D, 0x20, 0x0E, 0xEA, 0xE6, 0x9D, 0xF0, 0xBA, 0xA2, 0xFC, 0xA9, 0x01,
  0xA4, 0xA6, 0xC4, 0x9E, 0xD0, 0x10, 0xA4, 0xA7, 0xC4, 0x9F, 0xD0, 0x0A, 0xA4, 0xA8, 0xC4, 0xA0,
  0xD0, 0x04, 0xA4, 0xA9, 0xC4, 0xA1, 0x08, 0x2A, 0x90, 0x09, 0xE8, 0x95, 0x65, 0xF0, 0x32, 0x10,
  0x34, 0xA9, 0x01, 0x28, 0xB0, 0x0E, 0x06, 0xA9, 0x26, 0xA8, 0x26, 0xA7, 0x26, 0xA6, 0xB0, 0xE6,
  0x30, 0xCE, 0x10, 0xE2, 0xA8, 0xA5, 0xA9, 0xE5, 0xA1, 0x85, 0xA9, 0xA5, 0xA8, 0xE5, 0xA0, 0x85,
  0xA8, 0xA5, 0xA7, 0xE5, 0x9F, 0x85, 0xA7, 0xA5, 0xA6, 0xE5, 0x9E, 0x85, 0xA6, 0x98, 0x4C, 0xA6,
  0xEA, 0xA9, 0x40, 0xD0, 0xCE, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x85, 0xAC, 0x28, 0x4C, 0xE6,
  0xEA, 0xA2, 0x85, 0x4C, 0x12, 0xD4, 0xA5, 0x62, 0x85, 0x9E, 0xA5, 0x63, 0x85, 0x9F, 0xA5, 0x64,
  0x85, 0xA0, 0xA5, 0x65, 0x85, 0xA1, 0x4C, 0x2E, 0xE8, 0x85, 0x5E, 0x84, 0x5F, 0xA0, 0x04, 0xB1,
  0x5E, 0x85, 0xA1, 0x88, 0xB1, 0x5E, 0x85, 0xA0, 0x88, 0xB1, 0x5E, 0x85, 0x9F, 0x88, 0xB1, 0x5E,
  0x85, 0xA2, 0x09, 0x80, 0x85, 0x9E, 0x88, 0xB1, 0x5E, 0x85, 0x9D, 0x84, 0xAC, 0x60, 0xA2, 0x98,
  0x2C, 0xA2, 0x93, 0xA0, 0x00, 0xF0, 0x04, 0xA6, 0x85, 0xA4, 0x86, 0x20, 0x72, 0xEB, 0x86, 0x5E,
  0x84, 0x5F, 0xA0, 0x04, 0xA5, 0xA1, 0x91, 0x5E, 0x88, 0xA5, 0xA0, 0x91, 0x5E, 0x88, 0xA5, 0x9F,
  0x91, 0x5E, 0x88, 0xA5, 0xA2, 0x09, 0x7F, 0x25, 0x9E, 0x91, 0x5E, 0x88, 0xA5, 0x9D, 0x91, 0x5E,
  0x84, 0xAC, 0x60, 0xA5, 0xAA, 0x85, 0xA2, 0xA2, 0x05, 0xB5, 0xA4, 0x95, 0x9C, 0xCA, 0xD0, 0xF9,
  0x86, 0xAC, 0x60, 0x20, 0x72, 0xEB, 0xA2, 0x06, 0xB5, 0x9C, 0x95, 0xA4, 0xCA, 0xD0, 0xF9, 0x86,
  0xAC, 0x60, 0xA5, 0x9D, 0xF0, 0xFB, 0x06, 0xAC, 0x90, 0xF7, 0x20, 0xC6, 0xE8, 0xD0, 0xF2, 0x4C,
  0x8F, 0xE8, 0xA5, 0x9D, 0xF0, 0x09, 0xA5, 0xA2, 0x2A, 0xA9, 0xFF, 0xB0, 0x02, 0xA9, 0x01, 0x60,
  0x20, 0x82, 0xEB, 0x85, 0x9E, 0xA9, 0x00, 0x85, 0x9F, 0xA2, 0x88, 0xA5, 0x9E, 0x49, 0xFF, 0x2A,
  0xA9, 0x00, 0x85, 0xA1, 0x85, 0xA0, 0x86, 0x9D, 0x85, 0xAC, 0x85, 0xA2, 0x4C, 0x29, 0xE8, 0x46,
  0xA2, 0x60, 0x85, 0x60, 0x84, 0x61, 0xA0, 0x00, 0xB1, 0x60, 0xC8, 0xAA, 0xF0, 0xC4, 0xB1, 0x60,
  0x45, 0xA2, 0x30, 0xC2, 0xE4, 0x9D, 0xD0, 0x21, 0xB1, 0x60, 0x09, 0x80, 0xC5, 0x9E, 0xD0, 0x19,
  0xC8, 0xB1, 0x60, 0xC5, 0x9F, 0xD0, 0x12, 0xC8, 0xB1, 0x60, 0xC5, 0xA0, 0xD0, 0x0B, 0xC8, 0xA9,
  0x7F, 0xC5, 0xAC, 0xB1, 0x60, 0xE5, 0xA1, 0xF0, 0x28, 0xA5, 0xA2, 0x90, 0x02, 0x49, 0xFF, 0x4C,
  0x88, 0xEB, 0xA5, 0x9D, 0xF0, 0x4A, 0x38, 0xE9, 0xA0, 0x24, 0xA2, 0x10, 0x09, 0xAA, 0xA9, 0xFF,
  0x85, 0xA4, 0x20, 0xA4, 0xE8, 0x8A, 0xA2, 0x9D, 0xC9, 0xF9, 0x10, 0x06, 0x20, 0xF0, 0xE8, 0x84,
  0xA4, 0x60, 0xA8, 0xA5, 0xA2, 0x29, 0x80, 0x46, 0x9E, 0x05, 0x9E, 0x85, 0x9E, 0x20, 0x07, 0xE9,
  0x84, 0xA4, 0x60, 0xA5, 0x9D, 0xC9, 0xA0, 0xB0, 0x20, 0x20, 0xF2, 0xEB, 0x84, 0xAC, 0xA5, 0xA2,
  0x84, 0xA2, 0x49, 0x80, 0x2A, 0xA9, 0xA0, 0x85, 0x9D, 0xA5, 0xA1, 0x85, 0x0D, 0x4C, 0x29, 0xE8,
  0x85, 0x9E, 0x85, 0x9F, 0x85, 0xA0, 0x85, 0xA1, 0xA8, 0x60, 0xA0, 0x00, 0xA2, 0x0A, 0x94, 0x99,
  0xCA, 0x10, 0xFB, 0x90, 0x0F, 0xC9, 0x2D, 0xD0, 0x04, 0x86, 0xA3, 0xF0, 0x04, 0xC9, 0x2B, 0xD0,
  0x05, 0x20, 0xB1, 0x00, 0x90, 0x5B, 0xC9, 0x2E, 0xF0, 0x2E, 0xC9, 0x45, 0xD0, 0x30, 0x20, 0xB1,
  0x00, 0x90, 0x17, 0xC9, 0xC9, 0xF0, 0x0E, 0xC9, 0x2D, 0xF0, 0x0A, 0xC9, 0xC8, 0xF0, 0x08, 0xC9,
  0x2B, 0xF0, 0x04, 0xD0, 0x07, 0x66, 0x9C, 0x20, 0xB1, 0x00, 0x90, 0x5C, 0x24, 0x9C, 0x10, 0x0E,
  0xA9, 0x00, 0x38, 0xE5, 0x9A, 0x4C, 0xA0, 0xEC, 0x66, 0x9B, 0x24, 0x9B, 0x50, 0xC3, 0xA5, 0x9A,
  0x38, 0xE5, 0x99, 0x85, 0x9A, 0xF0, 0x12, 0x10, 0x09, 0x20, 0x55, 0xEA, 0xE6, 0x9A, 0xD0, 0xF9,
  0xF0, 0x07, 0x20, 0x39, 0xEA, 0xC6, 0x9A, 0xD0, 0xF9, 0xA5, 0xA3, 0x30, 0x01, 0x60, 0x4C, 0xD0,
  0xEE, 0x48, 0x24, 0x9B, 0x10, 0x02, 0xE6, 0x99, 0x20, 0x39, 0xEA, 0x68, 0x38, 0xE9, 0x30, 0x20,
  0xD5, 0xEC, 0x4C, 0x61, 0xEC, 0x48, 0x20, 0x63, 0xEB, 0x68, 0x20, 0x93, 0xEB, 0xA5, 0xAA, 0x45,
  0xA2, 0x85, 0xAB, 0xA6, 0x9D, 0x4C, 0xC1, 0xE7, 0xA5, 0x9A, 0xC9, 0x0A, 0x90, 0x09, 0xA9, 0x64,
  0x24, 0x9C, 0x30, 0x11, 0x4C, 0xD5, 0xE8, 0x0A, 0x0A, 0x18, 0x65, 0x9A, 0x0A, 0x18, 0xA0, 0x00,
  0x71, 0xB8, 0x38, 0xE9, 0x30, 0x85, 0x9A, 0x4C, 0x87, 0xEC, 0x9B, 0x3E, 0xBC, 0x1F, 0xFD, 0x9E,
  0x6E, 0x6B, 0x27, 0xFD, 0x9E, 0x6E, 0x6B, 0x28, 0x00, 0xA9, 0x58, 0xA0, 0xD3, 0x20, 0x31, 0xED,
  0xA5, 0x76, 0xA6, 0x75, 0x85, 0x9E, 0x86, 0x9F, 0xA2, 0x90, 0x38, 0x20, 0xA0, 0xEB, 0x20, 0x34,
  0xED, 0x4C, 0x3A, 0xDB, 0xA0, 0x01, 0xA9, 0x2D, 0x88, 0x24, 0xA2, 0x10, 0x04, 0xC8, 0x99, 0xFF,
  0x00, 0x85, 0xA2, 0x84, 0xAD, 0xC8, 0xA9, 0x30, 0xA6, 0x9D, 0xD0, 0x03, 0x4C, 0x57, 0xEE, 0xA9,
  0x00, 0xE0, 0x80, 0xF0, 0x02, 0xB0, 0x09, 0xA9, 0x14, 0xA0, 0xED, 0x20, 0x7F, 0xE9, 0xA9, 0xF7,
  0x85, 0x99, 0xA9, 0x0F, 0xA0, 0xED, 0x20, 0xB2, 0xEB, 0xF0, 0x1E, 0x10, 0x12, 0xA9, 0x0A, 0xA0,
  0xED, 0x20, 0xB2, 0xEB, 0xF0, 0x02, 0x10, 0x0E, 0x20, 0x39, 0xEA, 0xC6, 0x99, 0xD0, 0xEE, 0x20,
  0x55, 0xEA, 0xE6, 0x99, 0xD0, 0xDC, 0x20, 0xA0, 0xE7, 0x20, 0xF2, 0xEB, 0xA2, 0x01, 0xA5, 0x99,
  0x18, 0x69, 0x0A, 0x30, 0x09, 0xC9, 0x0B, 0xB0, 0x06, 0x69, 0xFF, 0xAA, 0xA9, 0x02, 0x38, 0xE9,
  0x02, 0x85, 0x9A, 0x86, 0x99, 0x8A, 0xF0, 0x02, 0x10, 0x13, 0xA4, 0xAD, 0xA9, 0x2E, 0xC8, 0x99,
  0xFF, 0x00, 0x8A, 0xF0, 0x06, 0xA9, 0x30, 0xC8, 0x99, 0xFF, 0x00, 0x84, 0xAD, 0xA0, 0x00, 0xA2,
  0x80, 0xA5, 0xA1, 0x18, 0x79, 0x6C, 0xEE, 0x85, 0xA1, 0xA5, 0xA0, 0x79, 0x6B, 0xEE, 0x85, 0xA0,
  0xA5, 0x9F, 0x79, 0x6A, 0xEE, 0x85, 0x9F, 0xA5, 0x9E, 0x79, 0x69, 0xEE, 0x85, 0x9E, 0xE8, 0xB0,
  0x04, 0x10, 0xDE, 0x30, 0x02, 0x30, 0xDA, 0x8A, 0x90, 0x04, 0x49, 0xFF, 0x69, 0x0A, 0x69, 0x2F,
  0xC8, 0xC8, 0xC8, 0xC8, 0x84, 0x83, 0xA4, 0xAD, 0xC8, 0xAA, 0x29, 0x7F, 0x99, 0xFF, 0x00, 0xC6,
  0x99, 0xD0, 0x06, 0xA9, 0x2E, 0xC8, 0x99, 0xFF, 0x00, 0x84, 0xAD, 0xA4, 0x83, 0x8A, 0x49, 0xFF,
  0x29, 0x80, 0xAA, 0xC0, 0x24, 0xD0, 0xAA, 0xA4, 0xAD, 0xB9, 0xFF, 0x00, 0x88, 0xC9, 0x30, 0xF0,
  0xF8, 0xC9, 0x2E, 0xF0, 0x01, 0xC8, 0xA9, 0x2B, 0xA6, 0x9A, 0xF0, 0x2E, 0x10, 0x08, 0xA9, 0x00,
  0x38, 0xE5, 0x9A, 0xAA, 0xA9, 0x2D, 0x99, 0x01, 0x01, 0xA9, 0x45, 0x99, 0x00, 0x01, 0x8A, 0xA2,
  0x2F, 0x38, 0xE8, 0xE9, 0x0A, 0xB0, 0xFB, 0x69, 0x3A, 0x99, 0x03, 0x01, 0x8A, 0x99, 0x02, 0x01,
  0xA9, 0x00, 0x99, 0x04, 0x01, 0xF0, 0x08, 0x99, 0xFF, 0x00, 0xA9, 0x00, 0x99, 0x00, 0x01, 0xA9,
  0x00, 0xA0, 0x01, 0x60, 0x80, 0x00, 0x00, 0x00, 0x00, 0xFA, 0x0A, 0x1F, 0x00, 0x00, 0x98, 0x96,
  0x80, 0xFF, 0xF0, 0xBD, 0xC0, 0x00, 0x01, 0x86, 0xA0, 0xFF, 0xFF, 0xD8, 0xF0, 0x00, 0x00, 0x03,
  0xE8, 0xFF, 0xFF, 0xFF, 0x9C, 0x00, 0x00, 0x00, 0x0A, 0xFF, 0xFF, 0xFF, 0xFF, 0x20, 0x63, 0xEB,
  0xA9, 0x64, 0xA0, 0xEE, 0x20, 0xF9, 0xEA, 0xF0, 0x70, 0xA5, 0xA5, 0xD0, 0x03, 0x4C, 0x50, 0xE8,
  0xA2, 0x8A, 0xA0, 0x00, 0x20, 0x2B, 0xEB, 0xA5, 0xAA, 0x10, 0x0F, 0x20, 0x23, 0xEC, 0xA9, 0x8A,
  0xA0, 0x00, 0x20, 0xB2, 0xEB, 0xD0, 0x03, 0x98, 0xA4, 0x0D, 0x20, 0x55, 0xEB, 0x98, 0x48, 0x20,
  0x41, 0xE9, 0xA9, 0x8A, 0xA0, 0x00, 0x20, 0x7F, 0xE9, 0x20, 0x09, 0xEF, 0x68, 0x4A, 0x90, 0x0A,
  0xA5, 0x9D, 0xF0, 0x06, 0xA5, 0xA2, 0x49, 0xFF, 0x85, 0xA2, 0x60, 0x81, 0x38, 0xAA, 0x3B, 0x29,
  0x07, 0x71, 0x34, 0x58, 0x3E, 0x56, 0x74, 0x16, 0x7E, 0xB3, 0x1B, 0x77, 0x2F, 0xEE, 0xE3, 0x85,
  0x7A, 0x1D, 0x84, 0x1C, 0x2A, 0x7C, 0x63, 0x59, 0x58, 0x0A, 0x7E, 0x75, 0xFD, 0xE7, 0xC6, 0x80,
  0x31, 0x72, 0x18, 0x10, 0x81, 0x00, 0x00, 0x00, 0x00, 0xA9, 0xDB, 0xA0, 0xEE, 0x20, 0x7F, 0xE9,
  0xA5, 0xAC, 0x69, 0x50, 0x90, 0x03, 0x20, 0x7A, 0xEB, 0x85, 0x92, 0x20, 0x66, 0xEB, 0xA5, 0x9D,
  0xC9, 0x88, 0x90, 0x03, 0x20, 0x2B, 0xEA, 0x20, 0x23, 0xEC, 0xA5, 0x0D, 0x18, 0x69, 0x81, 0xF0,
  0xF3, 0x38, 0xE9, 0x01, 0x48, 0xA2, 0x05, 0xB5, 0xA5, 0xB4, 0x9D, 0x95, 0x9D, 0x94, 0xA5, 0xCA,
  0x10, 0xF5, 0xA5, 0x92, 0x85, 0xAC, 0x20, 0xAA, 0xE7, 0x20, 0xD0, 0xEE, 0xA9, 0xE0, 0xA0, 0xEE,
  0x20, 0x72, 0xEF, 0xA9, 0x00, 0x85, 0xAB, 0x68, 0x20, 0x10, 0xEA, 0x60, 0x85, 0xAD, 0x84, 0xAE,
  0x20, 0x21, 0xEB, 0xA9, 0x93, 0x20, 0x7F, 0xE9, 0x20, 0x76, 0xEF, 0xA9, 0x93, 0xA0, 0x00, 0x4C,
  0x7F, 0xE9, 0x85, 0xAD, 0x84, 0xAE, 0x20, 0x1E, 0xEB, 0xB1, 0xAD, 0x85, 0xA3, 0xA4, 0xAD, 0xC8,
  0x98, 0xD0, 0x02, 0xE6, 0xAE, 0x85, 0xAD, 0xA4, 0xAE, 0x20, 0x7F, 0xE9, 0xA5, 0xAD, 0xA4, 0xAE,
  0x18, 0x69, 0x05, 0x90, 0x01, 0xC8, 0x85, 0xAD, 0x84, 0xAE, 0x20, 0xBE, 0xE7, 0xA9, 0x98, 0xA0,
  0x00, 0xC6, 0xA3, 0xD0, 0xE4, 0x60, 0x98, 0x35, 0x44, 0x7A, 0x68, 0x28, 0xB1, 0x46, 0x20, 0x82,
  0xEB, 0xAA, 0x30, 0x18, 0xA9, 0xC9, 0xA0, 0x00, 0x20, 0xF9, 0xEA, 0x8A, 0xF0, 0xE7, 0xA9, 0xA6,
  0xA0, 0xEF, 0x20, 0x7F, 0xE9, 0xA9, 0xAA, 0xA0, 0xEF, 0x20, 0xBE, 0xE7, 0xA6, 0xA1, 0xA5, 0x9E,
  0x85, 0xA1, 0x86, 0x9E, 0xA9, 0x00, 0x85, 0xA2, 0xA5, 0x9D, 0x85, 0xAC, 0xA9, 0x80, 0x85, 0x9D,
  0x20, 0x2E, 0xE8, 0xA2, 0xC9, 0xA0, 0x00, 0x4C, 0x2B, 0xEB, 0xA9, 0x66, 0xA0, 0xF0, 0x20, 0xBE,
  0xE7, 0x20, 0x63, 0xEB, 0xA9, 0x6B, 0xA0, 0xF0, 0xA6, 0xAA, 0x20, 0x5E, 0xEA, 0x20, 0x63, 0xEB,
  0x20, 0x23, 0xEC, 0xA9, 0x00, 0x85, 0xAB, 0x20, 0xAA, 0xE7, 0xA9, 0x70, 0xA0, 0xF0, 0x20, 0xA7,
  0xE7, 0xA5, 0xA2, 0x48, 0x10, 0x0D, 0x20, 0xA0, 0xE7, 0xA5, 0xA2, 0x30, 0x09, 0xA5, 0x16, 0x49,
  0xFF, 0x85, 0x16, 0x20, 0xD0, 0xEE, 0xA9, 0x70, 0xA0, 0xF0, 0x20, 0xBE, 0xE7, 0x68, 0x10, 0x03,
  0x20, 0xD0, 0xEE, 0xA9, 0x75, 0xA0, 0xF0, 0x4C, 0x5C, 0xEF, 0x20, 0x21, 0xEB, 0xA9, 0x00, 0x85,
  0x16, 0x20, 0xF1, 0xEF, 0xA2, 0x8A, 0xA0, 0x00, 0x20, 0xE7, 0xEF, 0xA9, 0x93, 0xA0, 0x00, 0x20,
  0xF9, 0xEA, 0xA9, 0x00, 0x85, 0xA2, 0xA5, 0x16, 0x20, 0x62, 0xF0, 0xA9, 0x8A, 0xA0, 0x00, 0x4C,
  0x66, 0xEA, 0x48, 0x4C, 0x23, 0xF0, 0x81, 0x49, 0x0F, 0xDA, 0xA2, 0x83, 0x49, 0x0F, 0xDA, 0xA2,
  0x7F, 0x00, 0x00, 0x00, 0x00, 0x05, 0x84, 0xE6, 0x1A, 0x2D, 0x1B, 0x86, 0x28, 0x07, 0xFB, 0xF8,
  0x87, 0x99, 0x68, 0x89, 0x01, 0x87, 0x23, 0x35, 0xDF, 0xE1, 0x86, 0xA5, 0x5D, 0xE7, 0x28, 0x83,
  0x49, 0x0F, 0xDA, 0xA2, 0xA6, 0xD3, 0xC1, 0xC8, 0xD4, 0xC8, 0xD5, 0xC4, 0xCE, 0xCA, 0xA5, 0xA2,
  0x48, 0x10, 0x03, 0x20, 0xD0, 0xEE, 0xA5, 0x9D, 0x48, 0xC9, 0x81, 0x90, 0x07, 0xA9, 0x13, 0xA0,
  0xE9, 0x20, 0x66, 0xEA, 0xA9, 0xCE, 0xA0, 0xF0, 0x20, 0x5C, 0xEF, 0x68, 0xC9, 0x81, 0x90, 0x07,
  0xA9, 0x66, 0xA0, 0xF0, 0x20, 0xA7, 0xE7, 0x68, 0x10, 0x03, 0x4C, 0xD0, 0xEE, 0x60, 0x0B, 0x76,
  0xB3, 0x83, 0xBD, 0xD3, 0x79, 0x1E, 0xF4, 0xA6, 0xF5, 0x7B, 0x83, 0xFC, 0xB0, 0x10, 0x7C, 0x0C,
  0x1F, 0x67, 0xCA, 0x7C, 0xDE, 0x53, 0xCB, 0xC1, 0x7D, 0x14, 0x64, 0x70, 0x4C, 0x7D, 0xB7, 0xEA,
  0x51, 0x7A, 0x7D, 0x63, 0x30, 0x88, 0x7E, 0x7E, 0x92, 0x44, 0x99, 0x3A, 0x7E, 0x4C, 0xCC, 0x91,
  0xC7, 0x7F, 0xAA, 0xAA, 0xAA, 0x13, 0x81, 0x00, 0x00, 0x00, 0x00, 0xE6, 0xB8, 0xD0, 0x02, 0xE6,
  0xB9, 0xAD, 0x60, 0xEA, 0xC9, 0x3A, 0xB0, 0x0A, 0xC9, 0x20, 0xF0, 0xEF, 0x38, 0xE9, 0x30, 0x38,
  0xE9, 0xD0, 0x60, 0x80, 0x4F, 0xC7, 0x52, 0x58, 0xA2, 0xFF, 0x86, 0x76, 0xA2, 0xFB, 0x9A, 0xA9,
  0x28, 0xA0, 0xF1, 0x85, 0x01, 0x84, 0x02, 0x85, 0x04, 0x84, 0x05, 0x20, 0x73, 0xF2, 0xA9, 0x4C,
  0x85, 0x00, 0x85, 0x03, 0x85, 0x90, 0x85, 0x0A, 0xA9, 0x99, 0xA0, 0xE1, 0x85, 0x0B, 0x84, 0x0C,
  0xA2, 0x1C, 0xBD, 0x0A, 0xF1, 0x95, 0xB0, 0x86, 0xF1, 0xCA, 0xD0, 0xF6, 0x86, 0xF2, 0x8A, 0x85,
  0xA4, 0x85, 0x54, 0x48, 0xA9, 0x03, 0x85, 0x8F, 0x20, 0xFB, 0xDA, 0xA9, 0x01, 0x8D, 0xFD, 0x01,
  0x8D, 0xFC, 0x01, 0xA2, 0x55, 0x86, 0x52, 0xA9, 0x00, 0xA0, 0x08, 0x85, 0x50, 0x84, 0x51, 0xA0,
  0x00, 0xE6, 0x51, 0xB1, 0x50, 0x49, 0xFF, 0x91, 0x50, 0xD1, 0x50, 0xD0, 0x08, 0x49, 0xFF, 0x91,
  0x50, 0xD1, 0x50, 0xF0, 0xEC, 0xA4, 0x50, 0xA5, 0x51, 0x29, 0xF0, 0x84, 0x73, 0x85, 0x74, 0x84,
  0x6F, 0x85, 0x70, 0xA2, 0x00, 0xA0, 0x08, 0x86, 0x67, 0x84, 0x68, 0xA0, 0x00, 0x84, 0xD6, 0x98,
  0x91, 0x67, 0xE6, 0x67, 0xD0, 0x02, 0xE6, 0x68, 0xA5, 0x67, 0xA4, 0x68, 0x20, 0xE3, 0xD3, 0x20,
  0x4B, 0xD6, 0xA9, 0x3A, 0xA0, 0xDB, 0x85, 0x04, 0x84, 0x05, 0xA9, 0x3C, 0xA0, 0xD4, 0x85, 0x01,
  0x84, 0x02, 0x6C, 0x01, 0x00, 0x20, 0x67, 0xDD, 0x20, 0x52, 0xE7, 0x6C, 0x50, 0x00, 0x20, 0xF8,
  0xE6, 0x8A, 0x4C, 0x8B, 0xFE, 0x20, 0xF8, 0xE6, 0x8A, 0x4C, 0x95, 0xFE, 0x20, 0xF8, 0xE6, 0xE0,
  0x30, 0xB0, 0x13, 0x86, 0xF0, 0xA9, 0x2C, 0x20, 0xC0, 0xDE, 0x20, 0xF8, 0xE6, 0xE0, 0x30, 0xB0,
  0x05, 0x86, 0x2C, 0x86, 0x2D, 0x60, 0x4C, 0x99, 0xE1, 0x20, 0xEC, 0xF1, 0xE4, 0xF0, 0xB0, 0x08,
  0xA5, 0xF0, 0x85, 0x2C, 0x85, 0x2D, 0x86, 0xF0, 0xA9, 0xC5, 0x20, 0xC0, 0xDE, 0x20, 0xF8, 0xE6,
  0xE0, 0x30, 0xB0, 0xE2, 0x60, 0x20, 0xEC, 0xF1, 0x8A, 0xA4, 0xF0, 0xC0, 0x28, 0xB0, 0xD7, 0x4C,
  0x00, 0xF8, 0x20, 0x09, 0xF2, 0x8A, 0xA4, 0x2C, 0xC0, 0x28, 0xB0, 0xCA, 0xA4, 0xF0, 0x4C, 0x19,
  0xF8, 0x20, 0x09, 0xF2, 0x8A, 0xA8, 0xC0, 0x28, 0xB0, 0xBC, 0xA5, 0xF0, 0x4C, 0x28, 0xF8, 0x20,
  0xF8, 0xE6, 0x8A, 0x4C, 0x64, 0xF8, 0x20, 0xF8, 0xE6, 0xCA, 0x8A, 0xC9, 0x18, 0xB0, 0xA7, 0x4C,
  0x5B, 0xFB, 0x20, 0xF8, 0xE6, 0x8A, 0x49, 0xFF, 0xAA, 0xE8, 0x86, 0xF1, 0x60, 0x38, 0x90, 0x18,
  0x66, 0xF2, 0x60, 0xA9, 0xFF, 0xD0, 0x02, 0xA9, 0x3F, 0xA2, 0x00, 0x85, 0x32, 0x86, 0xF3, 0x60,
  0xA9, 0x7F, 0xA2, 0x40, 0xD0, 0xF5, 0x20, 0x67, 0xDD, 0x20, 0x52, 0xE7, 0xA5, 0x50, 0xC5, 0x6D,
  0xA5, 0x51, 0xE5, 0x6E, 0xB0, 0x03, 0x4C, 0x10, 0xD4, 0xA5, 0x50, 0x85, 0x73, 0x85, 0x6F, 0xA5,
  0x51, 0x85, 0x74, 0x85, 0x70, 0x60, 0x20, 0x67, 0xDD, 0x20, 0x52, 0xE7, 0xA5, 0x50, 0xC5, 0x73,
  0xA5, 0x51, 0xE5, 0x74, 0xB0, 0xE0, 0xA5, 0x50, 0xC5, 0x69, 0xA5, 0x51, 0xE5, 0x6A, 0x90, 0xD6,
  0xA5, 0x50, 0x85, 0x69, 0xA5, 0x51, 0x85, 0x6A, 0x4C, 0x6C, 0xD6, 0xA9, 0xAB, 0x20, 0xC0, 0xDE,
  0xA5, 0xB8, 0x85, 0xF4, 0xA5, 0xB9, 0x85, 0xF5, 0x38, 0x66, 0xD8, 0xA5, 0x75, 0x85, 0xF6, 0xA5,
  0x76, 0x85, 0xF7, 0x20, 0xA6, 0xD9, 0x4C, 0x98, 0xD9, 0x86, 0xDE, 0xA6, 0xF8, 0x86, 0xDF, 0xA5,
  0x75, 0x85, 0xDA, 0xA5, 0x76, 0x85, 0xDB, 0xA5, 0x79, 0x85, 0xDC, 0xA5, 0x7A, 0x85, 0xDD, 0xA5,
  0xF4, 0x85, 0xB8, 0xA5, 0xF5, 0x85, 0xB9, 0xA5, 0xF6, 0x85, 0x75, 0xA5, 0xF7, 0x85, 0x76, 0x20,
  0xB7, 0x00, 0x20, 0x3E, 0xD9, 0x4C, 0xD2, 0xD7, 0xA5, 0xDA, 0x85, 0x75, 0xA5, 0xDB, 0x85, 0x76,
  0xA5, 0xDC, 0x85, 0xB8, 0xA5, 0xDD, 0x85, 0xB9, 0xA6, 0xDF, 0x9A, 0x4C, 0xD2, 0xD7, 0x4C, 0xC9,
  0xDE, 0xB0, 0xFB, 0xA6, 0xAF, 0x86, 0x69, 0xA6, 0xB0, 0x86, 0x6A, 0x20, 0x0C, 0xDA, 0x20, 0x1A,
  0xD6, 0xA5, 0x9B, 0x85, 0x60, 0xA5, 0x9C, 0x85, 0x61, 0xA9, 0x2C, 0x20, 0xC0, 0xDE, 0x20, 0x0C,
  0xDA, 0xE6, 0x50, 0xD0, 0x02, 0xE6, 0x51, 0x20, 0x1A, 0xD6, 0xA5, 0x9B, 0xC5, 0x60, 0xA5, 0x9C,
  0xE5, 0x61, 0xB0, 0x01, 0x60, 0xA0, 0x00, 0xB1, 0x9B, 0x91, 0x60, 0xE6, 0x9B, 0xD0, 0x02, 0xE6,
  0x9C, 0xE6, 0x60, 0xD0, 0x02, 0xE6, 0x61, 0xA5, 0x69, 0xC5, 0x9B, 0xA5, 0x6A, 0xE5, 0x9C, 0xB0,
  0xE6, 0xA6, 0x61, 0xA4, 0x60, 0xD0, 0x01, 0xCA, 0x88, 0x86, 0x6A, 0x84, 0x69, 0x4C, 0xF2, 0xD4,
  0xAD, 0x56, 0xC0, 0xAD, 0x53, 0xC0, 0x4C, 0x40, 0xFB, 0xAD, 0x54, 0xC0, 0x4C, 0x39, 0xFB, 0x20,
  0xD9, 0xF7, 0xA0, 0x03, 0xB1, 0x9B, 0xAA, 0x88, 0xB1, 0x9B, 0xE9, 0x01, 0xB0, 0x01, 0xCA, 0x85,
  0x50, 0x86, 0x51, 0x20, 0xCD, 0xFE, 0x20, 0xBC, 0xF7, 0x4C, 0xCD, 0xFE, 0x20, 0xD9, 0xF7, 0x20,
  0xFD, 0xFE, 0xA0, 0x02, 0xB1, 0x9B, 0xC5, 0x50, 0xC8, 0xB1, 0x9B, 0xE5, 0x51, 0xB0, 0x03, 0x4C,
  0x10, 0xD4, 0x20, 0xBC, 0xF7, 0x4C, 0xFD, 0xFE, 0x2C, 0x55, 0xC0, 0x2C, 0x52, 0xC0, 0xA9, 0x40,
  0xD0, 0x08, 0xA9, 0x20, 0x2C, 0x54, 0xC0, 0x2C, 0x53, 0xC0, 0x85, 0xE6, 0xAD, 0x57, 0xC0, 0xAD,
  0x50, 0xC0, 0xA9, 0x00, 0x85, 0x1C, 0xA5, 0xE6, 0x85, 0x1B, 0xA0, 0x00, 0x84, 0x1A, 0xA5, 0x1C,
  0x91, 0x1A, 0x20, 0x7E, 0xF4, 0xC8, 0xD0, 0xF6, 0xE6, 0x1B, 0xA5, 0x1B, 0x29, 0x1F, 0xD0, 0xEE,
  0x60, 0x85, 0xE2, 0x86, 0xE0, 0x84, 0xE1, 0x48, 0x29, 0xC0, 0x85, 0x26, 0x4A, 0x4A, 0x05, 0x26,
  0x85, 0x26, 0x68, 0x85, 0x27, 0x0A, 0x0A, 0x0A, 0x26, 0x27, 0x0A, 0x26, 0x27, 0x0A, 0x66, 0x26,
  0xA5, 0x27, 0x29, 0x1F, 0x05, 0xE6, 0x85, 0x27, 0x8A, 0xC0, 0x00, 0xF0, 0x05, 0xA0, 0x23, 0x69,
  0x04, 0xC8, 0xE9, 0x07, 0xB0, 0xFB, 0x84, 0xE5, 0xAA, 0xBD, 0xB9, 0xF4, 0x85, 0x30, 0x98, 0x4A,
  0xA5, 0xE4, 0x85, 0x1C, 0xB0, 0x28, 0x60, 0x20, 0x11, 0xF4, 0xA5, 0x1C, 0x51, 0x26, 0x25, 0x30,
  0x51, 0x26, 0x91, 0x26, 0x60, 0x10, 0x23, 0xA5, 0x30, 0x4A, 0xB0, 0x05, 0x49, 0xC0, 0x85, 0x30,
  0x60, 0x88, 0x10, 0x02, 0xA0, 0x27, 0xA9, 0xC0, 0x85, 0x30, 0x84, 0xE5, 0xA5, 0x1C, 0x0A, 0xC9,
  0xC0, 0x10, 0x06, 0xA5, 0x1C, 0x49, 0x7F, 0x85, 0x1C, 0x60, 0xA5, 0x30, 0x0A, 0x49, 0x80, 0x30,
  0xDD, 0xA9, 0x81, 0xC8, 0xC0, 0x28, 0x90, 0xE0, 0xA0, 0x00, 0xB0, 0xDC, 0x18, 0xA5, 0xD1, 0x29,
  0x04, 0xF0, 0x25, 0xA9, 0x7F, 0x25, 0x30, 0x31, 0x26, 0xD0, 0x19, 0xE6, 0xEA, 0xA9, 0x7F, 0x25,
  0x30, 0x10, 0x11, 0x18, 0xA5, 0xD1, 0x29, 0x04, 0xF0, 0x0E, 0xB1, 0x26, 0x45, 0x1C, 0x25, 0x30,
  0xD0, 0x02, 0xE6, 0xEA, 0x51, 0x26, 0x91, 0x26, 0xA5, 0xD1, 0x65, 0xD3, 0x29, 0x03, 0xC9, 0x02,
  0x6A, 0xB0, 0x92, 0x30, 0x30, 0x18, 0xA5, 0x27, 0x2C, 0xB9, 0xF5, 0xD0, 0x22, 0x06, 0x26, 0xB0,
  0x1A, 0x2C, 0xCD, 0xF4, 0xF0, 0x05, 0x69, 0x1F, 0x38, 0xB0, 0x12, 0x69, 0x23, 0x48, 0xA5, 0x26,
  0x69, 0xB0, 0xB0, 0x02, 0x69, 0xF0, 0x85, 0x26, 0x68, 0xB0, 0x02, 0x69, 0x1F, 0x66, 0x26, 0x69,
  0xFC, 0x85, 0x27, 0x60, 0x18, 0xA5, 0x27, 0x69, 0x04, 0x2C, 0xB9, 0xF5, 0xD0, 0xF3, 0x06, 0x26,
  0x90, 0x18, 0x69, 0xE0, 0x18, 0x2C, 0x08, 0xF5, 0xF0, 0x12, 0xA5, 0x26, 0x69, 0x50, 0x49, 0xF0,
  0xF0, 0x02, 0x49, 0xF0, 0x85, 0x26, 0xA5, 0xE6, 0x90, 0x02, 0x69, 0xE0, 0x66, 0x26, 0x90, 0xD1,
  0x48, 0xA9, 0x00, 0x85, 0xE0, 0x85, 0xE1, 0x85, 0xE2, 0x68, 0x48, 0x38, 0xE5, 0xE0, 0x48, 0x8A,
  0xE5, 0xE1, 0x85, 0xD3, 0xB0, 0x0A, 0x68, 0x49, 0xFF, 0x69, 0x01, 0x48, 0xA9, 0x00, 0xE5, 0xD3,
  0x85, 0xD1, 0x85, 0xD5, 0x68, 0x85, 0xD0, 0x85, 0xD4, 0x68, 0x85, 0xE0, 0x86, 0xE1, 0x98, 0x18,
  0xE5, 0xE2, 0x90, 0x04, 0x49, 0xFF, 0x69, 0xFE, 0x85, 0xD2, 0x84, 0xE2, 0x66, 0xD3, 0x38, 0xE5,
  0xD0, 0xAA, 0xA9, 0xFF, 0xE5, 0xD1, 0x85, 0x1D, 0xA4, 0xE5, 0xB0, 0x05, 0x0A, 0x20, 0x65, 0xF4,
  0x38, 0xA5, 0xD4, 0x65, 0xD2, 0x85, 0xD4, 0xA5, 0xD5, 0xE9, 0x00, 0x85, 0xD5, 0xB1, 0x26, 0x45,
  0x1C, 0x25, 0x30, 0x51, 0x26, 0x91, 0x26, 0xE8, 0xD0, 0x04, 0xE6, 0x1D, 0xF0, 0x62, 0xA5, 0xD3,
  0xB0, 0xDA, 0x20, 0xD3, 0xF4, 0x18, 0xA5, 0xD4, 0x65, 0xD0, 0x85, 0xD4, 0xA5, 0xD5, 0x65, 0xD1,
  0x50, 0xD9, 0x81, 0x82, 0x84, 0x88, 0x90, 0xA0, 0xC0, 0x1C, 0xFF, 0xFE, 0xFA, 0xF4, 0xEC, 0xE1,
  0xD4, 0xC5, 0xB4, 0xA1, 0x8D, 0x78, 0x61, 0x49, 0x31, 0x18, 0xFF, 0xA5, 0x26, 0x0A, 0xA5, 0x27,
  0x29, 0x03, 0x2A, 0x05, 0x26, 0x0A, 0x0A, 0x0A, 0x85, 0xE2, 0xA5, 0x27, 0x4A, 0x4A, 0x29, 0x07,
  0x05, 0xE2, 0x85, 0xE2, 0xA5, 0xE5, 0x0A, 0x65, 0xE5, 0x0A, 0xAA, 0xCA, 0xA5, 0x30, 0x29, 0x7F,
  0xE8, 0x4A, 0xD0, 0xFC, 0x85, 0xE1, 0x8A, 0x18, 0x65, 0xE5, 0x90, 0x02, 0xE6, 0xE1, 0x85, 0xE0,
  0x60, 0x86, 0x1A, 0x84, 0x1B, 0xAA, 0x4A, 0x4A, 0x4A, 0x4A, 0x85, 0xD3, 0x8A, 0x29, 0x0F, 0xAA,
  0xBC, 0xBA, 0xF5, 0x84, 0xD0, 0x49, 0x0F, 0xAA, 0xBC, 0xBB, 0xF5, 0xC8, 0x84, 0xD2, 0xA4, 0xE5,
  0xA2, 0x00, 0x86, 0xEA, 0xA1, 0x1A, 0x85, 0xD1, 0xA2, 0x80, 0x86, 0xD4, 0x86, 0xD5, 0xA6, 0xE7,
  0xA5, 0xD4, 0x38, 0x65, 0xD0, 0x85, 0xD4, 0x90, 0x04, 0x20, 0xB3, 0xF4, 0x18, 0xA5, 0xD5, 0x65,
  0xD2, 0x85, 0xD5, 0x90, 0x03, 0x20, 0xB4, 0xF4, 0xCA, 0xD0, 0xE5, 0xA5, 0xD1, 0x4A, 0x4A, 0x4A,
  0xD0, 0xD4, 0xE6, 0x1A, 0xD0, 0x02, 0xE6, 0x1B, 0xA1, 0x1A, 0xD0, 0xCA, 0x60, 0x86, 0x1A, 0x84,
  0x1B, 0xAA, 0x4A, 0x4A, 0x4A, 0x4A, 0x85, 0xD3, 0x8A, 0x29, 0x0F, 0xAA, 0xBC, 0xBA, 0xF5, 0x84,
  0xD0, 0x49, 0x0F, 0xAA, 0xBC, 0xBB, 0xF5, 0xC8, 0x84, 0xD2, 0xA4, 0xE5, 0xA2, 0x00, 0x86, 0xEA,
  0xA1, 0x1A, 0x85, 0xD1, 0xA2, 0x80, 0x86, 0xD4, 0x86, 0xD5, 0xA6, 0xE7, 0xA5, 0xD4, 0x38, 0x65,
  0xD0, 0x85, 0xD4, 0x90, 0x04, 0x20, 0x9C, 0xF4, 0x18, 0xA5, 0xD5, 0x65, 0xD2, 0x85, 0xD5, 0x90,
  0x03, 0x20, 0x9D, 0xF4, 0xCA, 0xD0, 0xE5, 0xA5, 0xD1, 0x4A, 0x4A, 0x4A, 0xD0, 0xD4, 0xE6, 0x1A,
  0xD0, 0x02, 0xE6, 0x1B, 0xA1, 0x1A, 0xD0, 0xCA, 0x60, 0x20, 0x67, 0xDD, 0x20, 0x52, 0xE7, 0xA4,
  0x51, 0xA6, 0x50, 0xC0, 0x01, 0x90, 0x06, 0xD0, 0x1D, 0xE0, 0x18, 0xB0, 0x19, 0x8A, 0x48, 0x98,
  0x48, 0xA9, 0x2C, 0x20, 0xC0, 0xDE, 0x20, 0xF8, 0xE6, 0xE0, 0xC0, 0xB0, 0x09, 0x86, 0x9D, 0x68,
  0xA8, 0x68, 0xAA, 0xA5, 0x9D, 0x60, 0x4C, 0x06, 0xF2, 0x20, 0xF8, 0xE6, 0xE0, 0x08, 0xB0, 0xF6,
  0xBD, 0xF6, 0xF6, 0x85, 0xE4, 0x60, 0x00, 0x2A, 0x55, 0x7F, 0x80, 0xAA, 0xD5, 0xFF, 0xC9, 0xC1,
  0xF0, 0x0D, 0x20, 0xB9, 0xF6, 0x20, 0x57, 0xF4, 0x20, 0xB7, 0x00, 0xC9, 0xC1, 0xD0, 0xE6, 0x20,
  0xC0, 0xDE, 0x20, 0xB9, 0xF6, 0x84, 0x9D, 0xA8, 0x8A, 0xA6, 0x9D, 0x20, 0x3A, 0xF5, 0x4C, 0x08,
  0xF7, 0x20, 0xF8, 0xE6, 0x86, 0xF9, 0x60, 0x20, 0xF8, 0xE6, 0x86, 0xE7, 0x60, 0x20, 0xF8, 0xE6,
  0xA5, 0xE8, 0x85, 0x1A, 0xA5, 0xE9, 0x85, 0x1B, 0x8A, 0xA2, 0x00, 0xC1, 0x1A, 0xF0, 0x02, 0xB0,
  0xA5, 0x0A, 0x90, 0x03, 0xE6, 0x1B, 0x18, 0xA8, 0xB1, 0x1A, 0x65, 0x1A, 0xAA, 0xC8, 0xB1, 0x1A,
  0x65, 0xE9, 0x85, 0x1B, 0x86, 0x1A, 0x20, 0xB7, 0x00, 0xC9, 0xC5, 0xD0, 0x09, 0x20, 0xC0, 0xDE,
  0x20, 0xB9, 0xF6, 0x20, 0x11, 0xF4, 0xA5, 0xF9, 0x60, 0x20, 0x2D, 0xF7, 0x4C, 0x05, 0xF6, 0x20,
  0x2D, 0xF7, 0x4C, 0x61, 0xF6, 0xA9, 0x00, 0x85, 0x3D, 0x85, 0x3F, 0xA0, 0x50, 0x84, 0x3C, 0xC8,
  0x84, 0x3E, 0x20, 0xFD, 0xFE, 0x18, 0xA5, 0x73, 0xAA, 0xCA, 0x86, 0x3E, 0xE5, 0x50, 0x48, 0xA5,
  0x74, 0xA8, 0xE8, 0xD0, 0x01, 0x88, 0x84, 0x3F, 0xE5, 0x51, 0xC5, 0x6E, 0x90, 0x02, 0xD0, 0x03,
  0x4C, 0x10, 0xD4, 0x85, 0x74, 0x85, 0x70, 0x85, 0x3D, 0x85, 0xE9, 0x68, 0x85, 0xE8, 0x85, 0x73,
  0x85, 0x6F, 0x85, 0x3C, 0x20, 0xFA, 0xFC, 0xA9, 0x03, 0x4C, 0x02, 0xFF, 0x18, 0xA5, 0x9B, 0x65,
  0x50, 0x85, 0x3E, 0xA5, 0x9C, 0x65, 0x51, 0x85, 0x3F, 0xA0, 0x04, 0xB1, 0x9B, 0x20, 0xEF, 0xE0,
  0xA5, 0x94, 0x85, 0x3C, 0xA5, 0x95, 0x85, 0x3D, 0x60, 0xA9, 0x40, 0x85, 0x14, 0x20, 0xE3, 0xDF,
  0xA9, 0x00, 0x85, 0x14, 0x4C, 0xF0, 0xD8, 0x20, 0xF8, 0xE6, 0xCA, 0x8A, 0xC9, 0x28, 0x90, 0x0A,
  0xE9, 0x28, 0x48, 0x20, 0xFB, 0xDA, 0x68, 0x4C, 0xEC, 0xF7, 0x85, 0x24, 0x60, 0xCB, 0xD2, 0xD7,
  0x4A, 0x08, 0x20, 0x47, 0xF8, 0x28, 0xA9, 0x0F, 0x90, 0x02, 0x69, 0xE0, 0x85, 0x2E, 0xB1, 0x26,
  0x45, 0x30, 0x25, 0x2E, 0x51, 0x26, 0x91, 0x26, 0x60, 0x20, 0x00, 0xF8, 0xC4, 0x2C, 0xB0, 0x11,
  0xC8, 0x20, 0x0E, 0xF8, 0x90, 0xF6, 0x69, 0x01, 0x48, 0x20, 0x00, 0xF8, 0x68, 0xC5, 0x2D, 0x90,
  0xF5, 0x60, 0xA0, 0x2F, 0xD0, 0x02, 0xA0, 0x27, 0x84, 0x2D, 0xA0, 0x27, 0xA9, 0x00, 0x85, 0x30,
  0x20, 0x28, 0xF8, 0x88, 0x10, 0xF6, 0x60, 0x48, 0x4A, 0x29, 0x03, 0x09, 0x04, 0x85, 0x27, 0x68,
  0x29, 0x18, 0x90, 0x02, 0x69, 0x7F, 0x85, 0x26, 0x0A, 0x0A, 0x05, 0x26, 0x85, 0x26, 0x60, 0xA5,
  0x30, 0x18, 0x69, 0x03, 0x29, 0x0F, 0x85, 0x30, 0x0A, 0x0A, 0x0A, 0x0A, 0x05, 0x30, 0x85, 0x30,
  0x60, 0x4A, 0x08, 0x20, 0x47, 0xF8, 0xB1, 0x26, 0x28, 0x90, 0x04, 0x4A, 0x4A, 0x4A, 0x4A, 0x29,
  0x0F, 0x60, 0xA6, 0x3A, 0xA4, 0x3B, 0x20, 0x96, 0xFD, 0x20, 0x48, 0xF9, 0xA1, 0x3A, 0xA8, 0x4A,
  0x90, 0x09, 0x6A, 0xB0, 0x10, 0xC9, 0xA2, 0xF0, 0x0C, 0x29, 0x87, 0x4A, 0xAA, 0xBD, 0x62, 0xF9,
  0x20, 0x79, 0xF8, 0xD0, 0x04, 0xA0, 0x80, 0xA9, 0x00, 0xAA, 0xBD, 0xA6, 0xF9, 0x85, 0x2E, 0x29,
  0x03, 0x85, 0x2F, 0x98, 0x29, 0x8F, 0xAA, 0x98, 0xA0, 0x03, 0xE0, 0x8A, 0xF0, 0x0B, 0x4A, 0x90,
  0x08, 0x4A, 0x4A, 0x09, 0x20, 0x88, 0xD0, 0xFA, 0xC8, 0x88, 0xD0, 0xF2, 0x60, 0xFF, 0xFF, 0xFF,
  0x20, 0x82, 0xF8, 0x48, 0xB1, 0x3A, 0x20, 0xDA, 0xFD, 0xA2, 0x01, 0x20, 0x4A, 0xF9, 0xC4, 0x2F,
  0xC8, 0x90, 0xF1, 0xA2, 0x03, 0xC0, 0x04, 0x90, 0xF2, 0x68, 0xA8, 0xB9, 0xC0, 0xF9, 0x85, 0x2C,
  0xB9, 0x00, 0xFA, 0x85, 0x2D, 0xA9, 0x00, 0xA0, 0x05, 0x06, 0x2D, 0x26, 0x2C, 0x2A, 0x88, 0xD0,
  0xF8, 0x69, 0xBF, 0x20, 0xED, 0xFD, 0xCA, 0xD0, 0xEC, 0x20, 0x48, 0xF9, 0xA4, 0x2F, 0xA2, 0x06,
  0xE0, 0x03, 0xF0, 0x1C, 0x06, 0x2E, 0x90, 0x0E, 0xBD, 0xB3, 0xF9, 0x20, 0xED, 0xFD, 0xBD, 0xB9,
  0xF9, 0xF0, 0x03, 0x20, 0xED, 0xFD, 0xCA, 0xD0, 0xE7, 0x60, 0x88, 0x30, 0xE7, 0x20, 0xDA, 0xFD,
  0xA5, 0x2E, 0xC9, 0xE8, 0xB1, 0x3A, 0x90, 0xF2, 0x20, 0x56, 0xF9, 0xAA, 0xE8, 0xD0, 0x01, 0xC8,
  0x98, 0x20, 0xDA, 0xFD, 0x8A, 0x4C, 0xDA, 0xFD, 0xA2, 0x03, 0xA9, 0xA0, 0x20, 0xED, 0xFD, 0xCA,
  0xD0, 0xF8, 0x60, 0x38, 0xA5, 0x2F, 0xA4, 0x3B, 0xAA, 0x10, 0x01, 0x88, 0x65, 0x3A, 0x90, 0x01,
  0xC8, 0x60, 0x04, 0x20, 0x54, 0x30, 0x0D, 0x80, 0x04, 0x90, 0x03, 0x22, 0x54, 0x33, 0x0D, 0x80,
  0x04, 0x90, 0x04, 0x20, 0x54, 0x33, 0x0D, 0x80, 0x04, 0x90, 0x04, 0x20, 0x54, 0x3B, 0x0D, 0x80,
  0x04, 0x90, 0x00, 0x22, 0x44, 0x33, 0x0D, 0xC8, 0x44, 0x00, 0x11, 0x22, 0x44, 0x33, 0x0D, 0xC8,
  0x44, 0xA9, 0x01, 0x22, 0x44, 0x33, 0x0D, 0x80, 0x04, 0x90, 0x01, 0x22, 0x44, 0x33, 0x0D, 0x80,
  0x04, 0x90, 0x26, 0x31, 0x87, 0x9A, 0x00, 0x21, 0x81, 0x82, 0x00, 0x00, 0x59, 0x4D, 0x91, 0x92,
  0x86, 0x4A, 0x85, 0x9D, 0xAC, 0xA9, 0xAC, 0xA3, 0xA8, 0xA4, 0xD9, 0x00, 0xD8, 0xA4, 0xA4, 0x00,
  0x1C, 0x8A, 0x1C, 0x23, 0x5D, 0x8B, 0x1B, 0xA1, 0x9D, 0x8A, 0x1D, 0x23, 0x9D, 0x8B, 0x1D, 0xA1,
  0x00, 0x29, 0x19, 0xAE, 0x69, 0xA8, 0x19, 0x23, 0x24, 0x53, 0x1B, 0x23, 0x24, 0x53, 0x19, 0xA1,
  0x00, 0x1A, 0x5B, 0x5B, 0xA5, 0x69, 0x24, 0x24, 0xAE, 0xAE, 0xA8, 0xAD, 0x29, 0x00, 0x7C, 0x00,
  0x15, 0x9C, 0x6D, 0x9C, 0xA5, 0x69, 0x29, 0x53, 0x84, 0x13, 0x34, 0x11, 0xA5, 0x69, 0x23, 0xA0,
  0xD8, 0x62, 0x5A, 0x48, 0x26, 0x62, 0x94, 0x88, 0x54, 0x44, 0xC8, 0x54, 0x68, 0x44, 0xE8, 0x94,
  0x00, 0xB4, 0x08, 0x84, 0x74, 0xB4, 0x28, 0x6E, 0x74, 0xF4, 0xCC, 0x4A, 0x72, 0xF2, 0xA4, 0x8A,
  0x00, 0xAA, 0xA2, 0xA2, 0x74, 0x74, 0x74, 0x72, 0x44, 0x68, 0xB2, 0x32, 0xB2, 0x00, 0x22, 0x00,
  0x1A, 0x1A, 0x26, 0x26, 0x72, 0x72, 0x88, 0xC8, 0xC4, 0xCA, 0x26, 0x48, 0x44, 0x44, 0xA2, 0xC8,
  0x85, 0x45, 0x68, 0x48, 0x0A, 0x0A, 0x0A, 0x30, 0x03, 0x6C, 0xFE, 0x03, 0x28, 0x20, 0x4C, 0xFF,
  0x68, 0x85, 0x3A, 0x68, 0x85, 0x3B, 0x6C, 0xF0, 0x03, 0x20, 0x82, 0xF8, 0x20, 0xDA, 0xFA, 0x4C,
  0x65, 0xFF, 0xD8, 0x20, 0x84, 0xFE, 0x20, 0x2F, 0xFB, 0x20, 0x93, 0xFE, 0x20, 0x89, 0xFE, 0xAD,
  0x58, 0xC0, 0xAD, 0x5A, 0xC0, 0xAD, 0x5D, 0xC0, 0xAD, 0x5F, 0xC0, 0xAD, 0xFF, 0xCF, 0x2C, 0x10,
  0xC0, 0xD8, 0x20, 0x3A, 0xFF, 0xAD, 0xF3, 0x03, 0x49, 0xA5, 0xCD, 0xF4, 0x03, 0xD0, 0x17, 0xAD,
  0xF2, 0x03, 0xD0, 0x0F, 0xA9, 0xE0, 0xCD, 0xF3, 0x03, 0xD0, 0x08, 0xA0, 0x03, 0x8C, 0xF2, 0x03,
  0x4C, 0x00, 0xE0, 0x6C, 0xF2, 0x03, 0x20, 0x60, 0xFB, 0xA2, 0x05, 0xBD, 0xFC, 0xFA, 0x9D, 0xEF,
  0x03, 0xCA, 0xD0, 0xF7, 0xA9, 0xC8, 0x86, 0x00, 0x85, 0x01, 0xA0, 0x07, 0xC6, 0x01, 0xA5, 0x01,
  0xC9, 0xC0, 0xF0, 0xD7, 0x8D, 0xF8, 0x07, 0xB1, 0x00, 0xD9, 0x01, 0xFB, 0xD0, 0xEC, 0x88, 0x88,
  0x10, 0xF5, 0x6C, 0x00, 0x00, 0xEA, 0xEA, 0x20, 0x8E, 0xFD, 0xA9, 0x45, 0x85, 0x40, 0xA9, 0x00,
  0x85, 0x41, 0xA2, 0xFB, 0xA9, 0xA0, 0x20, 0xED, 0xFD, 0xBD, 0x1E, 0xFA, 0x20, 0xED, 0xFD, 0xA9,
  0xBD, 0x20, 0xED, 0xFD, 0xB5, 0x4A, 0x20, 0xDA, 0xFD, 0xE8, 0x30, 0xE8, 0x60, 0x59, 0xFA, 0x00,
  0xE0, 0x45, 0x20, 0xFF, 0x00, 0xFF, 0x03, 0xFF, 0x3C, 0xC1, 0xD0, 0xD0, 0xCC, 0xC5, 0xA0, 0xDD,
  0xDB, 0xC4, 0xC2, 0xC1, 0xFF, 0xC3, 0xFF, 0xFF, 0xFF, 0xC1, 0xD8, 0xD9, 0xD0, 0xD3, 0xAD, 0x70,
  0xC0, 0xA0, 0x00, 0xEA, 0xEA, 0xBD, 0x64, 0xC0, 0x10, 0x04, 0xC8, 0xD0, 0xF8, 0x88, 0x60, 0xA9,
  0x00, 0x85, 0x48, 0xAD, 0x56, 0xC0, 0xAD, 0x54, 0xC0, 0xAD, 0x51, 0xC0, 0xA9, 0x00, 0xF0, 0x0B,
  0xAD, 0x50, 0xC0, 0xAD, 0x53, 0xC0, 0x20, 0x36, 0xF8, 0xA9, 0x14, 0x85, 0x22, 0xA9, 0x00, 0x85,
  0x20, 0xA9, 0x28, 0x85, 0x21, 0xA9, 0x18, 0x85, 0x23, 0xA9, 0x17, 0x85, 0x25, 0x4C, 0x22, 0xFC,
  0x20, 0x58, 0xFC, 0xA0, 0x08, 0xB9, 0x08, 0xFB, 0x99, 0x0E, 0x04, 0x88, 0xD0, 0xF7, 0x60, 0xAD,
  0xF3, 0x03, 0x49, 0xA5, 0x8D, 0xF4, 0x03, 0x60, 0xC9, 0x8D, 0xD0, 0x18, 0xAC, 0x00, 0xC0, 0x10,
  0x13, 0xC0, 0x93, 0xD0, 0x0F, 0x2C, 0x10, 0xC0, 0xAC, 0x00, 0xC0, 0x10, 0xFB, 0xC0, 0x83, 0xF0,
  0x03, 0x2C, 0x10, 0xC0, 0x4C, 0xFD, 0xFB, 0x38, 0x4C, 0x2C, 0xFC, 0xA8, 0xB9, 0x48, 0xFA, 0x20,
  0x97, 0xFB, 0x20, 0x0C, 0xFD, 0xC9, 0xCE, 0xB0, 0xEE, 0xC9, 0xC9, 0x90, 0xEA, 0xC9, 0xCC, 0xF0,
  0xE6, 0xD0, 0xE8, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA,
  0xEA, 0x48, 0x4A, 0x29, 0x03, 0x09, 0x04, 0x85, 0x29, 0x68, 0x29, 0x18, 0x90, 0x02, 0x69, 0x7F,
  0x85, 0x28, 0x0A, 0x0A, 0x05, 0x28, 0x85, 0x28, 0x60, 0xC9, 0x87, 0xD0, 0x12, 0xA9, 0x40, 0x20,
  0xA8, 0xFC, 0xA0, 0xC0, 0xA9, 0x0C, 0x20, 0xA8, 0xFC, 0xAD, 0x30, 0xC0, 0x88, 0xD0, 0xF5, 0x60,
  0xA4, 0x24, 0x91, 0x28, 0xE6, 0x24, 0xA5, 0x24, 0xC5, 0x21, 0xB0, 0x66, 0x60, 0xC9, 0xA0, 0xB0,
  0xEF, 0xA8, 0x10, 0xEC, 0xC9, 0x8D, 0xF0, 0x5A, 0xC9, 0x8A, 0xF0, 0x5A, 0xC9, 0x88, 0xD0, 0xC9,
  0xC6, 0x24, 0x10, 0xE8, 0xA5, 0x21, 0x85, 0x24, 0xC6, 0x24, 0xA5, 0x22, 0xC5, 0x25, 0xB0, 0x0B,
  0xC6, 0x25, 0xA5, 0x25, 0x20, 0xC1, 0xFB, 0x65, 0x20, 0x85, 0x28, 0x60, 0x49, 0xC0, 0xF0, 0x28,
  0x69, 0xFD, 0x90, 0xC0, 0xF0, 0xDA, 0x69, 0xFD, 0x90, 0x2C, 0xF0, 0xDE, 0x69, 0xFD, 0x90, 0x5C,
  0xD0, 0xE9, 0xA4, 0x24, 0xA5, 0x25, 0x48, 0x20, 0x24, 0xFC, 0x20, 0x9E, 0xFC, 0xA0, 0x00, 0x68,
  0x69, 0x00, 0xC5, 0x23, 0x90, 0xF0, 0xB0, 0xCA, 0xA5, 0x22, 0x85, 0x25, 0xA0, 0x00, 0x84, 0x24,
  0xF0, 0xE4, 0xA9, 0x00, 0x85, 0x24, 0xE6, 0x25, 0xA5, 0x25, 0xC5, 0x23, 0x90, 0xB6, 0xC6, 0x25,
  0xA5, 0x22, 0x48, 0x20, 0x24, 0xFC, 0xA5, 0x28, 0x85, 0x2A, 0xA5, 0x29, 0x85, 0x2B, 0xA4, 0x21,
  0x88, 0x68, 0x69, 0x01, 0xC5, 0x23, 0xB0, 0x0D, 0x48, 0x20, 0x24, 0xFC, 0xB1, 0x28, 0x91, 0x2A,
  0x88, 0x10, 0xF9, 0x30, 0xE1, 0xA0, 0x00, 0x20, 0x9E, 0xFC, 0xB0, 0x86, 0xA4, 0x24, 0xA9, 0xA0,
  0x91, 0x28, 0xC8, 0xC4, 0x21, 0x90, 0xF9, 0x60, 0x38, 0x48, 0xE9, 0x01, 0xD0, 0xFC, 0x68, 0xE9,
  0x01, 0xD0, 0xF6, 0x60, 0xE6, 0x42, 0xD0, 0x02, 0xE6, 0x43, 0xA5, 0x3C, 0xC5, 0x3E, 0xA5, 0x3D,
  0xE5, 0x3F, 0xE6, 0x3C, 0xD0, 0x02, 0xE6, 0x3D, 0x60, 0xA0, 0x4B, 0x20, 0xDB, 0xFC, 0xD0, 0xF9,
  0x69, 0xFE, 0xB0, 0xF5, 0xA0, 0x21, 0x20, 0xDB, 0xFC, 0xC8, 0xC8, 0x88, 0xD0, 0xFD, 0x90, 0x05,
  0xA0, 0x32, 0x88, 0xD0, 0xFD, 0xAC, 0x20, 0xC0, 0xA0, 0x2C, 0xCA, 0x60, 0xA2, 0x08, 0x48, 0x20,
  0xFA, 0xFC, 0x68, 0x2A, 0xA0, 0x3A, 0xCA, 0xD0, 0xF5, 0x60, 0x20, 0xFD, 0xFC, 0x88, 0xAD, 0x60,
  0xC0, 0x45, 0x2F, 0x10, 0xF8, 0x45, 0x2F, 0x85, 0x2F, 0xC0, 0x80, 0x60, 0xA4, 0x24, 0xB1, 0x28,
  0x48, 0x29, 0x3F, 0x09, 0x40, 0x91, 0x28, 0x68, 0x6C, 0x38, 0x00, 0xE6, 0x4E, 0xD0, 0x02, 0xE6,
  0x4F, 0x2C, 0x00, 0xC0, 0x10, 0xF5, 0x91, 0x28, 0xAD, 0x00, 0xC0, 0x2C, 0x10, 0xC0, 0x60, 0x20,
  0x0C, 0xFD, 0x20, 0xA5, 0xFB, 0x20, 0x0C, 0xFD, 0xC9, 0x9B, 0xF0, 0xF3, 0x60, 0xA5, 0x32, 0x48,
  0xA9, 0xFF, 0x85, 0x32, 0xBD, 0x00, 0x02, 0x20, 0xED, 0xFD, 0x68, 0x85, 0x32, 0xBD, 0x00, 0x02,
  0xC9, 0x88, 0xF0, 0x1D, 0xC9, 0x98, 0xF0, 0x0A, 0xE0, 0xF8, 0x90, 0x03, 0x20, 0x3A, 0xFF, 0xE8,
  0xD0, 0x13, 0xA9, 0xDC, 0x20, 0xED, 0xFD, 0x20, 0x8E, 0xFD, 0xA5, 0x33, 0x20, 0xED, 0xFD, 0xA2,
  0x01, 0x8A, 0xF0, 0xF3, 0xCA, 0x20, 0x35, 0xFD, 0xC9, 0x95, 0xD0, 0x02, 0xB1, 0x28, 0xC9, 0xE0,
  0x90, 0x02, 0x29, 0xDF, 0x9D, 0x00, 0x02, 0xC9, 0x8D, 0xD0, 0xB2, 0x20, 0x9C, 0xFC, 0xA9, 0x8D,
  0xD0, 0x5B, 0xA4, 0x3D, 0xA6, 0x3C, 0x20, 0x8E, 0xFD, 0x20, 0x40, 0xF9, 0xA0, 0x00, 0xA9, 0xAD,
  0x4C, 0xED, 0xFD, 0xA5, 0x3C, 0x09, 0x07, 0x85, 0x3E, 0xA5, 0x3D, 0x85, 0x3F, 0xA5, 0x3C, 0x29,
  0x07, 0xD0, 0x03, 0x20, 0x92, 0xFD, 0xA9, 0xA0, 0x20, 0xED, 0xFD, 0xB1, 0x3C, 0x20, 0xDA, 0xFD,
  0x20, 0xBA, 0xFC, 0x90, 0xE8, 0x60, 0x4A, 0x90, 0xEA, 0x4A, 0x4A, 0xA5, 0x3E, 0x90, 0x02, 0x49,
  0xFF, 0x65, 0x3C, 0x48, 0xA9, 0xBD, 0x20, 0xED, 0xFD, 0x68, 0x48, 0x4A, 0x4A, 0x4A, 0x4A, 0x20,
  0xE5, 0xFD, 0x68, 0x29, 0x0F, 0x09, 0xB0, 0xC9, 0xBA, 0x90, 0x02, 0x69, 0x06, 0x6C, 0x36, 0x00,
  0xC9, 0xA0, 0x90, 0x02, 0x25, 0x32, 0x84, 0x35, 0x48, 0x20, 0x78, 0xFB, 0x68, 0xA4, 0x35, 0x60,
  0xC6, 0x34, 0xF0, 0x9F, 0xCA, 0xD0, 0x16, 0xC9, 0xBA, 0xD0, 0xBB, 0x85, 0x31, 0xA5, 0x3E, 0x91,
  0x40, 0xE6, 0x40, 0xD0, 0x02, 0xE6, 0x41, 0x60, 0xA4, 0x34, 0xB9, 0xFF, 0x01, 0x85, 0x31, 0x60,
  0xA2, 0x01, 0xB5, 0x3E, 0x95, 0x42, 0x95, 0x44, 0xCA, 0x10, 0xF7, 0x60, 0xB1, 0x3C, 0x91, 0x42,
  0x20, 0xB4, 0xFC, 0x90, 0xF7, 0x60, 0xB1, 0x3C, 0xD1, 0x42, 0xF0, 0x1C, 0x20, 0x92, 0xFD, 0xB1,
  0x3C, 0x20, 0xDA, 0xFD, 0xA9, 0xA0, 0x20, 0xED, 0xFD, 0xA9, 0xA8, 0x20, 0xED, 0xFD, 0xB1, 0x42,
  0x20, 0xDA, 0xFD, 0xA9, 0xA9, 0x20, 0xED, 0xFD, 0x20, 0xB4, 0xFC, 0x90, 0xD9, 0x60, 0x20, 0x75,
  0xFE, 0xA9, 0x14, 0x48, 0x20, 0xD0, 0xF8, 0x20, 0x53, 0xF9, 0x85, 0x3A, 0x84, 0x3B, 0x68, 0x38,
  0xE9, 0x01, 0xD0, 0xEF, 0x60, 0x8A, 0xF0, 0x07, 0xB5, 0x3C, 0x95, 0x3A, 0xCA, 0x10, 0xF9, 0x60,
  0xA0, 0x3F, 0xD0, 0x02, 0xA0, 0xFF, 0x84, 0x32, 0x60, 0xA9, 0x00, 0x85, 0x3E, 0xA2, 0x38, 0xA0,
  0x1B, 0xD0, 0x08, 0xA9, 0x00, 0x85, 0x3E, 0xA2, 0x36, 0xA0, 0xF0, 0xA5, 0x3E, 0x29, 0x0F, 0xF0,
  0x06, 0x09, 0xC0, 0xA0, 0x00, 0xF0, 0x02, 0xA9, 0xFD, 0x94, 0x00, 0x95, 0x01, 0x60, 0xEA, 0xEA,
  0x4C, 0x00, 0xE0, 0x4C, 0x03, 0xE0, 0x20, 0x75, 0xFE, 0x20, 0x3F, 0xFF, 0x6C, 0x3A, 0x00, 0x4C,
  0xD7, 0xFA, 0x60, 0xEA, 0x60, 0xEA, 0xEA, 0xEA, 0xEA, 0xEA, 0x4C, 0xF8, 0x03, 0xA9, 0x40, 0x20,
  0xC9, 0xFC, 0xA0, 0x27, 0xA2, 0x00, 0x41, 0x3C, 0x48, 0xA1, 0x3C, 0x20, 0xED, 0xFE, 0x20, 0xBA,
  0xFC, 0xA0, 0x1D, 0x68, 0x90, 0xEE, 0xA0, 0x22, 0x20, 0xED, 0xFE, 0xF0, 0x4D, 0xA2, 0x10, 0x0A,
  0x20, 0xD6, 0xFC, 0xD0, 0xFA, 0x60, 0x20, 0x00, 0xFE, 0x68, 0x68, 0xD0, 0x6C, 0x20, 0xFA, 0xFC,
  0xA9, 0x16, 0x20, 0xC9, 0xFC, 0x85, 0x2E, 0x20, 0xFA, 0xFC, 0xA0, 0x24, 0x20, 0xFD, 0xFC, 0xB0,
  0xF9, 0x20, 0xFD, 0xFC, 0xA0, 0x3B, 0x20, 0xEC, 0xFC, 0x81, 0x3C, 0x45, 0x2E, 0x85, 0x2E, 0x20,
  0xBA, 0xFC, 0xA0, 0x35, 0x90, 0xF0, 0x20, 0xEC, 0xFC, 0xC5, 0x2E, 0xF0, 0x0D, 0xA9, 0xC5, 0x20,
  0xED, 0xFD, 0xA9, 0xD2, 0x20, 0xED, 0xFD, 0x20, 0xED, 0xFD, 0xA9, 0x87, 0x4C, 0xED, 0xFD, 0xA5,
  0x48, 0x48, 0xA5, 0x45, 0xA6, 0x46, 0xA4, 0x47, 0x28, 0x60, 0x85, 0x45, 0x86, 0x46, 0x84, 0x47,
  0x08, 0x68, 0x85, 0x48, 0xBA, 0x86, 0x49, 0xD8, 0x60, 0x20, 0x84, 0xFE, 0x20, 0x2F, 0xFB, 0x20,
  0x93, 0xFE, 0x20, 0x89, 0xFE, 0xD8, 0x20, 0x3A, 0xFF, 0xA9, 0xAA, 0x85, 0x33, 0x20, 0x67, 0xFD,
  0x20, 0xC7, 0xFF, 0x20, 0xA7, 0xFF, 0x84, 0x34, 0xA0, 0x17, 0x88, 0x30, 0xE8, 0xD9, 0xCC, 0xFF,
  0xD0, 0xF8, 0x20, 0xBE, 0xFF, 0xA4, 0x34, 0x4C, 0x73, 0xFF, 0xA2, 0x03, 0x0A, 0x0A, 0x0A, 0x0A,
  0x0A, 0x26, 0x3E, 0x26, 0x3F, 0xCA, 0x10, 0xF8, 0xA5, 0x31, 0xD0, 0x06, 0xB5, 0x3F, 0x95, 0x3D,
  0x95, 0x41, 0xE8, 0xF0, 0xF3, 0xD0, 0x06, 0xA2, 0x00, 0x86, 0x3E, 0x86, 0x3F, 0xB9, 0x00, 0x02,
  0xC8, 0x49, 0xB0, 0xC9, 0x0A, 0x90, 0xD3, 0x69, 0x88, 0xC9, 0xFA, 0xB0, 0xCD, 0x60, 0xA9, 0xFE,
  0x48, 0xB9, 0xE3, 0xFF, 0x48, 0xA5, 0x31, 0xA0, 0x00, 0x84, 0x31, 0x60, 0xBC, 0xB2, 0xBE, 0xB2,
  0xEF, 0xC4, 0xB2, 0xA9, 0xBB, 0xA6, 0xA4, 0x06, 0x95, 0x07, 0x02, 0x05, 0xF0, 0x00, 0xEB, 0x93,
  0xA7, 0xC6, 0x99, 0xB2, 0xC9, 0xBE, 0xC1, 0x35, 0x8C, 0xC4, 0x96, 0xAF, 0x17, 0x17, 0x2B, 0x1F,
  0x83, 0x7F, 0x5D, 0xCC, 0xB5, 0xFC, 0x17, 0x17, 0xF5, 0x03, 0xFB, 0x03, 0x62, 0xFA, 0x40, 0xFA
};
