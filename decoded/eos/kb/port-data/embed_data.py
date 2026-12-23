#!/usr/bin/env python3
"""Embed the fixed EOS game data into checked-in C++17 aggregate records."""

from __future__ import annotations

import argparse
import hashlib
from pathlib import Path
from typing import Iterable, Sequence


DEFAULT_IMAGE_DIR = Path("/home/ubuntu/eos/EOS_Crack")
DEFAULT_OUTPUT_DIR = Path(__file__).resolve().parents[2] / "port" / "data" / "generated"
GAME_TEXTS_TSV = Path(__file__).resolve().parents[1] / "game-texts.tsv"
NEWS_TEXTS_TSV = Path(__file__).resolve().parent / "news-texts.tsv"
PLANS_TSV = Path(__file__).resolve().parent / "computer-plans.tsv"
DISKS = {
    "d1": ("d1_boot.dsk", "df9b58ea21adb2c4c20ec5445bed92b0a1ce3e16cc7c968ce03bbbf7f0a83a4b"),
    "d2": ("d2_archive.dsk", "e8715dbcc0d687a49fe29600be19d82f1d310511d9d2bfe7cb5f3d7ec76b6134"),
    "d3": ("d3_mission.dsk", "2a5941b1e051aed1490ae2602a294d0e4a2510d24e64c1e02c953ec1c1de0696"),
}

STATE_SPECS = (
    ("archive-research", "d2", 0x00),
    ("archive-dry-dock", "d2", 0x05),
    ("archive-shuttle", "d2", 0x0A),
    ("archive-mars-rescue", "d2", 0x0F),
    ("archive-lunar-base", "d2", 0x14),
    ("archive-space-colony", "d2", 0x19),
    ("archive-search-life", "d2", 0x1E),
    ("mission-generated", "d3", 0x00),
)


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def be16(data: bytes, offset: int) -> int:
    return (data[offset] << 8) | data[offset + 1]


def be32(data: bytes, offset: int) -> int:
    return int.from_bytes(data[offset : offset + 4], "big")


def sext8(value: int) -> int:
    return value - 256 if value & 0x80 else value


def cpp_bytes(data: bytes, indent: str = "        ") -> str:
    lines = []
    for i in range(0, len(data), 16):
        part = ", ".join(f"0x{b:02X}" for b in data[i : i + 16])
        lines.append(indent + part + ("," if i + 16 < len(data) else ""))
    return "\n".join(lines)


def cpp_array(value: Sequence[int], indent: str = "        ") -> str:
    return cpp_bytes(bytes(value), indent)


def cpp_u32_array(data: bytes, offset: int, count: int) -> str:
    values = [be32(data, offset + 4 * i) for i in range(count)]
    return ", ".join(f"0x{value:08X}U" for value in values)


def write_if_changed(path: Path, text: str) -> bytes:
    encoded = text.encode("utf-8")
    if path.exists() and path.read_bytes() == encoded:
        return encoded
    path.write_bytes(encoded)
    return encoded


def sector(disk: bytes, track: int, number: int) -> bytes:
    start = track * 16 * 256 + number * 256
    result = disk[start : start + 256]
    if len(result) != 256:
        raise ValueError(f"missing sector {track:02X}:{number:02X}")
    return result


def coordinates(disk: str, track: int, sectors_: Iterable[int]) -> list[tuple[int, int, str]]:
    return [(track, item, disk) for item in sectors_]


def concat_sectors(images: dict[str, bytes], specs: Iterable[tuple[int, int, str]]) -> bytes:
    return b"".join(sector(images[disk], track, number) for track, number, disk in specs)


def xor_even_counter_decode(raw: bytes) -> bytes:
    result = bytearray(raw)
    key = 1
    limit = 3
    for position in range(0, len(result), 2):
        result[position] ^= key
        key += 1
        if key > limit:
            key = 1
            limit += 1
    return bytes(result)


def xor_even_counter_encode(decoded: bytes) -> bytes:
    # XOR is its own inverse, and the fixed transform is not inferred at runtime.
    return xor_even_counter_decode(decoded)


def pstr(data: bytes, width: int, where: str) -> None:
    if len(data) != width or data[0] >= width:
        raise ValueError(f"invalid Pascal string at {where}")


def pstr_text(data: bytes, width: int, where: str) -> str:
    """Text of a proven length-prefixed, zero-padded, printable ASCII field."""
    pstr(data, width, where)
    body, pad = data[1 : 1 + data[0]], data[1 + data[0] :]
    if any(not 0x20 <= b < 0x7F for b in body) or any(pad):
        raise ValueError(f"not a clean Pascal string at {where}")
    return cpp_string(body.decode("ascii"))


def emit_mission(data: bytes, indent: str) -> str:
    text = pstr_text(data[0:18], 18, "mission")
    value = f"""{{
{indent}{{{cpp_array(data[0:18], indent + '  ')}}}, {text}, 0x{be16(data,0x12):04X}U,
{indent}0x{be32(data,0x14):08X}U,
{indent}{{{cpp_array(data[0x18:0x1A], indent + '  ')}}},
{indent}0x{be16(data,0x1A):04X}U,
{indent}{{{cpp_array(data[0x1C:0x20], indent + '  ')}}},
{indent}{{{cpp_u32_array(data,0x20,4)}}},
{indent}{{{cpp_array(data[0x30:0x31], indent + '  ')}}},
{indent}0x{data[0x31]:02X}U,
{indent}{{{cpp_array(data[0x32:0x39], indent + '  ')}}},
{indent}0x{data[0x39]:02X}U,
{indent}{{{cpp_array(data[0x3A:0x40], indent + '  ')}}},
{indent}{{{cpp_bytes(data[0x40:0xCC], indent + '  ')}}},
{indent}{{{cpp_bytes(data[0xCC:0x200], indent + '  ')}}}
"""
    return value + indent + "}"


def emit_planet(data: bytes) -> str:
    text = pstr_text(data[0:18], 18, "planet")
    slots = ", ".join(
        pstr_text(data[0x40 + 10 * j : 0x4A + 10 * j], 10, f"planet location {j}")
        for j in range(14)
    )
    indent = "        "
    return f"""{{
{indent}{{{cpp_array(data[0:18])}}}, {text},
{indent}{{{cpp_array(data[0x12:0x13])}}}, 0x{data[0x13]:02X}U,
{indent}{{{cpp_array(data[0x14:0x17])}}},
{indent}{sext8(data[0x17])},
{indent}{{{cpp_array(data[0x18:0x20])}}},
{indent}{{{cpp_u32_array(data,0x20,4)}}},
{indent}{{{cpp_array(data[0x30:0x40])}}},
{indent}{{{cpp_bytes(data[0x40:0xCC])}}},
{indent}{{{slots}}},
{indent}{{{cpp_bytes(data[0xCC:0x200])}}}
      }}"""


def emit_module(data: bytes) -> str:
    text = pstr_text(data[0:18], 18, "module")
    i = "        "
    return f"""{{
{i}{{{cpp_array(data[0:18])}}}, {text}, 0x{data[0x12]:02X}U,
{i}{sext8(data[0x13])}, {sext8(data[0x14])}, {sext8(data[0x15])},
{i}0x{data[0x16]:02X}U, 0x{data[0x17]:02X}U, 0x{data[0x18]:02X}U,
{i}0x{data[0x19]:02X}U, 0x{data[0x1A]:02X}U,
{i}{{{cpp_array(data[0x1B:0x1C])}}},
{i}0x{be32(data,0x1C):08X}U, 0x{be32(data,0x20):08X}U,
{i}0x{be32(data,0x24):08X}U, 0x{be32(data,0x28):08X}U,
{i}{{{cpp_array(data[0x2C:0x30])}}},
{i}{{{cpp_array(data[0x30:0x40])}}}
      }}"""


def emit_technology(data: bytes) -> str:
    text = pstr_text(data[0:16], 16, "technology")
    i = "        "
    return f"""{{
{i}{{{cpp_array(data[0:16])}}}, {text},
{i}0x{be32(data,0x10):08X}U, 0x{be32(data,0x14):08X}U,
{i}{{{cpp_array(data[0x18:0x1A])}}}, 0x{be16(data,0x1A):04X}U,
{i}0x{be32(data,0x1C):08X}U, 0x{be32(data,0x20):08X}U,
{i}{{{cpp_array(data[0x24:0x2C])}}},
{i}0x{data[0x2C]:02X}U, 0x{data[0x2D]:02X}U, 0x{data[0x2E]:02X}U,
{i}{{{cpp_array(data[0x2F:0x30])}}},
{i}{{{cpp_array(data[0x30:0x34])}}},
{i}{{{cpp_array(data[0x34:0x38])}}},
{i}{{{cpp_array(data[0x38:0x3C])}}},
{i}{{{cpp_array(data[0x3C:0x40])}}}
      }}"""


def emit_shuttle(data: bytes) -> str:
    text = pstr_text(data[0:14], 14, "shuttle")
    return f"{{{{{cpp_array(data[0:14])}}}, {text}, 0x{be16(data,0x0E):04X}U}}"


def emit_player(data: bytes) -> str:
    text = pstr_text(data[0:18], 18, "player")
    i = "        "
    return f"""{{
{i}{{{cpp_array(data[0:18])}}}, {text}, 0x{be32(data,0x12):08X}U,
{i}0x{be32(data,0x16):08X}U,
{i}{{{cpp_array(data[0x1A:0x1B8])}}},
{i}{{{cpp_array(data[0x1B8:0x1CC])}}},
{i}{{{cpp_array(data[0x1CC:0x1E0])}}},
{i}{{{cpp_u32_array(data,0x1E0,20)}}},
{i}{{{cpp_u32_array(data,0x230,20)}}}
      }}"""


def arrays_of(data: bytes, start: int, stride: int, count: int, emitter) -> str:
    rows = [emitter(data[start + stride * i : start + stride * (i + 1)]) for i in range(count)]
    return ",\n      ".join(rows)


def emit_state(name: str, disk: str, base_track: int, source: bytes) -> str:
    i = "    "
    return f"""  {{
    // {disk} T{base_track:02X}:S00 through T{base_track + 3:02X}:S0F; 0x4000 bytes.
    {emit_mission(source[0:0x200], i)},
    {{{{{arrays_of(source,0x200,0x200,9,emit_planet)}}}}},
    {{{{{arrays_of(source,0x1400,0x40,40,emit_module)}}}}},
    {{{cpp_bytes(source[0x1E00:0x2200])}}},
    {{{{{arrays_of(source,0x2200,0x40,16,emit_technology)}}}}},
    {{{{{arrays_of(source,0x2600,0x10,32,emit_shuttle)}}}}},
    {{{cpp_bytes(source[0x2800:0x3200])}}},
    {{{{{arrays_of(source,0x3200,0x280,4,emit_player)}}}}},
    {{{cpp_bytes(source[0x3C00:0x4000])}}},
    {{{cpp_bytes(source)}}}
  }}"""


def records_header(images: dict[str, bytes]) -> tuple[str, list[tuple[str, str, int, int]]]:
    states = []
    manifest = []
    for name, disk, base in STATE_SPECS:
        source = b"".join(
            sector(images[disk], track, number)
            for track in range(base, base + 4)
            for number in range(16)
        )
        if len(source) != 0x4000:
            raise ValueError("state count mismatch")
        states.append(emit_state(name, disk, base, source))
        manifest.append((name, disk, 1, len(source)))

    text = """// generated by embed_data.py; do not edit
// Fixed source hashes are recorded in comments. Endian decoding is complete.
#pragma once
#include <array>
#include <cstdint>
#include <string_view>

namespace eos::data {

// name_text and location_names are the length-prefixed text of the byte arrays beside them
// (the prefix gives the length; the rest is zero); data_parity checks that they agree.
struct MissionRecord {
  std::array<std::uint8_t, 18> name;
  std::string_view name_text;
  std::uint16_t const_07d0;
  std::uint32_t const_15;
  std::array<std::uint8_t, 2> target_opaque;
  std::uint16_t flags_1a;
  std::array<std::uint8_t, 4> pad_1c;
  std::array<std::uint32_t, 4> value_20;
  std::array<std::uint8_t, 1> pad_30;
  std::uint8_t flag_31;
  std::array<std::uint8_t, 7> pad_32;
  std::uint8_t quarters;
  std::array<std::uint8_t, 6> pad_3a;
  std::array<std::uint8_t, 140> text_40;
  std::array<std::uint8_t, 308> pad_cc;
};

struct PlanetRecord {
  std::array<std::uint8_t, 18> name;
  std::string_view name_text;
  std::array<std::uint8_t, 1> pad_12;
  std::uint8_t index_13;
  std::array<std::uint8_t, 3> pad_14;
  std::int8_t byte_17;
  std::array<std::uint8_t, 8> pad_18;
  std::array<std::uint32_t, 4> value_20;
  std::array<std::uint8_t, 16> pad_30;
  std::array<std::uint8_t, 140> locations;
  std::array<std::string_view, 14> location_names;
  std::array<std::uint8_t, 308> map_opaque;
};

struct ModuleRecord {
  std::array<std::uint8_t, 18> name;
  std::string_view name_text;
  std::uint8_t crew;
  std::int8_t life;
  std::int8_t galley_gym;
  std::int8_t power;
  std::uint8_t mass;
  std::uint8_t cargo_needed;
  std::uint8_t tech_index;
  std::uint8_t tech_letter;
  std::uint8_t tech_number;
  std::array<std::uint8_t, 1> pad_1b;
  std::uint32_t cost_ticks;
  std::uint32_t op_cost_ticks;
  std::uint32_t op_cost_copy_ticks;
  std::uint32_t base_charge_ticks;
  std::array<std::uint8_t, 4> opaque_2c;
  std::array<std::uint8_t, 16> tiles_opaque;
};

struct TechnologyRecord {
  std::array<std::uint8_t, 16> name;
  std::string_view name_text;
  std::uint32_t value_a_ticks;
  std::uint32_t value_b_ticks;
  std::array<std::uint8_t, 2> pad_18;
  std::uint16_t varying;
  std::uint32_t value_c;
  std::uint32_t value_d;
  std::array<std::uint8_t, 8> pad_24;
  std::uint8_t weight_placeholder;
  std::uint8_t const_64;
  std::uint8_t byte_2e;
  std::array<std::uint8_t, 1> pad_2f;
  std::array<std::uint8_t, 4> level_letter_opaque;
  std::array<std::uint8_t, 4> pad_34;
  std::array<std::uint8_t, 4> level_number_opaque;
  std::array<std::uint8_t, 4> ids_opaque;
};

struct ShuttleRecord {
  std::array<std::uint8_t, 14> name;
  std::string_view name_text;
  std::uint16_t value_opaque;
};

struct PlayerRecord {
  std::array<std::uint8_t, 18> name;
  std::string_view name_text;
  std::uint32_t cash_ticks;
  std::uint32_t value_18_ticks;
  std::array<std::uint8_t, 414> pad_1a;
  std::array<std::uint8_t, 20> flags_1b8;
  std::array<std::uint8_t, 20> pad_1cc;
  std::array<std::uint32_t, 20> charges_1_ticks;
  std::array<std::uint32_t, 20> charges_2_ticks;
};

struct GameState {
  MissionRecord mission;
  std::array<PlanetRecord, 9> planets;
  std::array<ModuleRecord, 40> modules;
  std::array<std::uint8_t, 1024> gap_1e00;
  std::array<TechnologyRecord, 16> technologies;
  std::array<ShuttleRecord, 32> vehicles;
  std::array<std::uint8_t, 2560> gap_2800;
  std::array<PlayerRecord, 4> players;
  std::array<std::uint8_t, 1024> tail_3c00;
  std::array<std::uint8_t, 16384> source_bytes;
};

// d1 """
    text += sha256(images["d1"]) + "\n// d2 " + sha256(images["d2"]) + "\n// d3 " + sha256(images["d3"]) + "\n"
    text += "inline constexpr std::array<GameState, 8> kGameStates = {{\n"
    text += ",\n".join(states)
    text += "\n}};\n\n}  // namespace eos::data\n"
    return text, manifest


def asset_specs() -> list[tuple[str, str, list[tuple[int, int, str]], str]]:
    d1 = "d1"
    d3 = "d3"
    t4000 = coordinates(d1, 7, range(15, -1, -1))
    t4000 += coordinates(d1, 8, range(15, -1, -1))
    t4000 += coordinates(d1, 9, range(15, 7, -1))
    return [
        ("opaque-nonruntime-coded-main-data-with-menus", d1, t4000, "t4000"),
        ("plain-ui-fonts-menus", d1, coordinates(d1, 10, range(16)) + coordinates(d1, 11, range(16)), "identity"),
        ("title-hires", d1, coordinates(d1, 0x20, range(15, -1, -1)) + coordinates(d1, 0x21, range(15, -1, -1)), "identity"),
        ("boot-hires", d1, coordinates(d1, 0x02, range(0x0F, 0x07, -1)), "identity"),
        ("eos-logo-lores", d1, coordinates(d1, 14, range(16)) + coordinates(d1, 31, range(16)), "identity"),
        ("opaque-nonruntime-ff-fill", d1, coordinates(d1, 1, range(3)), "identity"),
        ("opaque-nonruntime-pattern", d1, coordinates(d1, 2, [5]), "identity"),
        ("opaque-nonruntime-track05", d1, coordinates(d1, 5, range(16)), "identity"),
        ("opaque-nonruntime-sound-data", d1, coordinates(d1, 24, [2, 3, 4, 5, 6, 8]), "identity"),
        ("opaque-nonruntime-raster-grid", d3,
         [item for track in range(4, 14) for item in coordinates(d3, track, range(16))]
         + coordinates(d3, 14, range(6)), "identity"),
        ("sprite-sheet-lores", d3, coordinates(d3, 14, range(7, 15)), "identity"),
        ("opaque-nonruntime-new-label", d3, coordinates(d3, 14, [6]), "identity"),
        ("icon-sets-lores", d3, coordinates(d3, 18, [14, 15]) + coordinates(d3, 19, [14, 15]) + coordinates(d3, 21, [15]), "identity"),
        ("library-strings", d3, [item for track in range(22, 25) for item in coordinates(d3, track, range(16))], "identity"),
        ("mission-bitmaps-hires", d3, [item for track in range(31, 35) for item in coordinates(d3, track, range(16))], "identity"),
    ]


def assets_header(images: dict[str, bytes]) -> tuple[str, list[tuple[str, str, int, int]]]:
    rows = []
    seen: dict[tuple[str, int], tuple[str, int]] = {}
    used_specs = asset_specs()
    for name, disk, source_specs, transform in used_specs:
        keys = [(disk, track * 4096 + number * 256) for track, number, _ in source_specs]
        if len(keys) != len(set(keys)):
            raise ValueError(f"asset count/coordinate overlap in {name}")
        for key in keys:
            if key in seen:
                raise ValueError(f"overlap between {seen[key][0]} and {name}")
            seen[key] = (name, 256)
        raw = concat_sectors(images, source_specs)
        if transform == "identity":
            generated = raw
        elif transform == "t4000":
            generated = xor_even_counter_decode(raw)
            if xor_even_counter_encode(generated) != raw:
                raise ValueError("t4000 round trip failed")
        else:
            raise ValueError(f"unknown transform: {transform}")
        coords = ", ".join(f"T{track:02X}:S{number:02X}" for track, number, _ in source_specs)
        rows.append((name, disk, raw, generated, coords, transform))
    text = """// generated by embed_data.py; do not edit
// Source coordinates are fixed; generated data never reads a disk at runtime.
#pragma once
#include <array>
#include <cstdint>

namespace eos::data {

template <std::size_t N>
struct EmbeddedAsset {
  std::array<std::uint8_t, N> bytes;
};

template <std::size_t N>
struct TransformedAsset {
  std::array<std::uint8_t, N> bytes;
  std::array<std::uint8_t, N> source_bytes;
};

"""
    manifest = []
    for name, disk, raw, generated, coords, transform in rows:
        text += (
            f"// {name}: {disk} {coords}; transform={transform}; "
            f"source_sha256={sha256(images[disk])}\n"
        )
        identifier = "k" + name.title().replace("-", "")
        if transform == "identity":
            text += (
                f"inline constexpr EmbeddedAsset<{len(generated)}> {identifier} = {{{{\n"
                f"{cpp_bytes(generated, '    ')}\n}}}};\n\n"
            )
        else:
            text += (
                f"inline constexpr TransformedAsset<{len(generated)}> {identifier} = {{\n"
                f"  {{{{\n{cpp_bytes(generated, '      ')}\n  }}}},\n"
                f"  {{{{\n{cpp_bytes(raw, '      ')}\n  }}}}\n"
                f"}};\n\n"
            )
        manifest.append((name, disk, 1, len(raw)))
    text += "}  // namespace eos::data\n"
    return text, manifest


def startup_assets_header(
    images: dict[str, bytes],
) -> tuple[str, list[tuple[str, str, str, str, int]]]:
    specs = {
        name: (disk, source_specs, transform)
        for name, disk, source_specs, transform in asset_specs()
    }
    entries = [
        (
            "eos-logo-lores",
            "lores",
            154,
            0,
            "observed",
            "Observed label: 154 pixels wide (22 bytes per row), begins at "
            "T14:S08:56; row endpoint is unmeasured, so height is unspecified.",
        ),
        (
            "title-hires",
            "hires",
            280,
            192,
            "observed",
            "Hi-res page loaded from T20 and T21 in descending sector order.",
        ),
        (
            "boot-hires",
            "hires",
            224,
            64,
            "observed",
            "Eight interleaved pages of 32-byte rows; copied to x=28, y=64 "
            "on a white hi-res page, matching the original boot frame.",
        ),
        (
            "plain-ui-fonts-menus",
            "font",
            0,
            0,
            "inferred",
            "Generated source group is named plain-ui-fonts-menus; individual "
            "glyph/text boundaries and dimensions are unmeasured.",
        ),
    ]
    text = """// generated by embed_data.py; do not edit
#pragma once

#include "assets.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace eos::data {

struct ImmutableView {
  const std::uint8_t* data;
  std::size_t size;
};

struct StartupAssetRecord {
  std::string_view name;
  std::string_view mode;
  std::size_t width;
  std::size_t height;
  std::size_t bytes;
  std::string_view source_coordinates;
  std::string_view source_sha256;
  std::string_view confidence;
  std::string_view evidence;
  std::string_view payload_sha256;
  ImmutableView payload;
};

inline constexpr StartupAssetRecord kStartupAssets[] = {
"""
    manifest_rows = []
    for name, mode, width, height, confidence, evidence in entries:
        disk, source_specs, transform = specs[name]
        if transform != "identity":
            raise ValueError(f"startup asset must retain embedded bytes: {name}")
        raw = concat_sectors(images, source_specs)
        coordinates_text = " + ".join(
            f"T{track:02X}:S{number:02X}" for track, number, _ in source_specs
        )
        asset_identifier = "k" + name.title().replace("-", "")
        text += (
            f'  {{"{name}", "{mode}", {width}, {height}, {len(raw)}, '
            f'"{coordinates_text}", "{sha256(images[disk])}", "{confidence}",\n'
            f'   "{evidence}", "{sha256(raw)}", {{{asset_identifier}.bytes.data(), '
            f'{asset_identifier}.bytes.size()}}}},\n'
        )
        manifest_rows.append((
            f"startup-{name}", "startup_assets.hpp", sha256(images[disk]),
            "", len(raw),
        ))
    text += """};

struct StartupTimelineRecord {
  std::string_view name;
  std::uint32_t first_frame;
  std::uint32_t last_frame;
  std::uint32_t event_count;
  std::string_view confidence;
  std::string_view evidence;
};

inline constexpr StartupTimelineRecord kStartupTimeline[] = {
  {"boot-hold", 225, 375, 1, "observed",
   "Hi-res EA splash is displayed during frames 225-375."},
  {"title-animation", 916, 1845, 228, "observed",
   "The ttl hook reports 228 steps, counter E4 through 01, from frame 916 through 1845."},
  {"transition-allowance", 1845, 1900, 55, "observed",
   "Elapsed frames from the final title step to the text-page clear."},
  {"blank-text", 1900, 1900, 1, "observed",
   "txtclr clears the text page at frame 1900."},
  {"display-question", 1901, 2030, 1, "observed",
   "Question drawing begins at frame 1901; text mode is observed through 2030."},
};

}  // namespace eos::data
"""
    return text, manifest_rows


def cpp_string(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def game_texts_header(tsv: bytes) -> tuple[str, int]:
    lines = tsv.decode("utf-8").split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    expected = ["key", "line", "text", "confidence", "evidence"]
    if lines[0].split("\t") != expected:
        raise ValueError("unexpected game-texts.tsv header")
    rows = []
    previous = None
    for number, line in enumerate(lines[1:], start=2):
        fields = line.split("\t")
        if len(fields) != len(expected):
            raise ValueError(f"game-texts.tsv line {number}: expected {len(expected)} fields")
        if "*/" in fields[3] + fields[4] or not fields[1].isdigit() or not fields[0]:
            raise ValueError(f"game-texts.tsv line {number}: bad field")
        if fields[3] not in ("observed", "static", "inferred", "hypothesis"):
            raise ValueError(f"game-texts.tsv line {number}: bad confidence")
        order = (fields[0], int(fields[1]))
        if previous is not None and order <= previous:
            raise ValueError(f"game-texts.tsv line {number}: not sorted by key then line")
        previous = order
        rows.append(fields)
    text = """// generated by embed_data.py; do not edit
// Source: decoded/eos/kb/game-texts.tsv, in file order; fields are copied verbatim.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace eos::data {

struct GameText {
  std::string_view key;
  std::uint16_t line;
  std::string_view text;
};

"""
    text += f"inline constexpr std::array<GameText, {len(rows)}> kGameTexts = {{{{\n"
    for fields in rows:
        text += (f"    {{{cpp_string(fields[0])}, {int(fields[1])}, {cpp_string(fields[2])}}},"
                 f"  // {fields[3]}; {fields[4]}\n")
    text += "}};\n\n}  // namespace eos::data\n"
    return text, len(rows)


def unescape_news(text: str) -> str:
    """The TSV's escapes (news.py `esc`): \\t is a tab, \\\\ a backslash."""
    out = []
    i = 0
    while i < len(text):
        if text[i] == "\\" and i + 1 < len(text) and text[i + 1] in "t\\":
            out.append("\t" if text[i + 1] == "t" else "\\")
            i += 2
        else:
            out.append(text[i])
            i += 1
    return "".join(out)


def cpp_news_string(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"').replace("\t", "\\t") + '"'


def news_texts_header(tsv: bytes, images: dict[str, bytes]) -> tuple[str, int]:
    """news-texts.tsv (written by kb/analysis/news.py texts) as kNewsTexts. Every row is
    checked against the disk bytes at its coordinates: a text row must be the bytes there
    (up to the `*` that ends the item), a from-by-type row `list6:N` the byte N."""
    lines = tsv.decode("latin-1").split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    expected = ["key", "disk", "track", "sector", "offset", "text", "confidence", "evidence"]
    if lines[0].split("\t") != expected:
        raise ValueError("unexpected news-texts.tsv header")
    rows = []
    keys = set()
    for number, line in enumerate(lines[1:], start=2):
        if line.startswith("#"):
            continue
        fields = line.split("\t")
        if len(fields) != len(expected):
            raise ValueError(f"news-texts.tsv line {number}: expected {len(expected)} fields")
        key, disk, track, sector_, offset, text, confidence = fields[:7]
        if not key or key in keys or disk not in images or "*/" in fields[6] + fields[7]:
            raise ValueError(f"news-texts.tsv line {number}: bad field")
        keys.add(key)
        if confidence not in ("observed", "static", "inferred", "hypothesis"):
            raise ValueError(f"news-texts.tsv line {number}: bad confidence")
        position = (int(track, 16) * 16 + int(sector_, 16)) * 256 + int(offset, 16)
        image = images[disk]
        value = unescape_news(text)
        if key.startswith("from-by-type:"):
            if not value.startswith("list6:") or image[position] != int(value[6:]):
                raise ValueError(f"news-texts.tsv line {number}: differs from the disk")
        else:
            raw = value.encode("latin-1")
            if image[position:position + len(raw)] != raw or \
                    image[position + len(raw)] != ord("*"):
                raise ValueError(f"news-texts.tsv line {number}: differs from the disk")
        rows.append((key, value, disk, track, sector_, offset, confidence))
    text = """// generated by embed_data.py; do not edit
// Source: decoded/eos/kb/port-data/news-texts.tsv (kb/analysis/news.py texts), in file
// order; each text is the disk's bytes at the coordinates in its comment (checked by the
// generator). The rules that use them are in kb/notes/news.md.
#pragma once

#include <array>
#include <string_view>

namespace eos::data {

struct NewsText {
  std::string_view key;
  std::string_view text;
};

"""
    text += f"inline constexpr std::array<NewsText, {len(rows)}> kNewsTexts = {{{{\n"
    for key, value, disk, track, sector_, offset, confidence in rows:
        text += (f"    {{{cpp_news_string(key)}, {cpp_news_string(value)}}},"
                 f"  // {confidence}; {disk} {track} {sector_} {offset}\n")
    text += "}};\n\n}  // namespace eos::data\n"
    return text, len(rows)


def computer_plans_header(tsv: bytes, images: dict[str, bytes]) -> tuple[str, int]:
    """The computer player's station plans (op 5E, kb/notes/opponents.md). The plan
    pointers ($E5AB), the technology-to-plan tables a and b ($E158, $E168) and the per-quarter
    odds ($E178, quarters 0-64) are read from d3 track $13, where sector s holds page $E0 + s;
    every row of computer-plans.tsv must be the two disk bytes at its coordinates, and every
    (table, t) must list its whole plan up to the $FF end mark."""
    disk = images["d3"]
    page = lambda address: (0x13 * 16 + (address >> 8) - 0xE0) * 256 + (address & 0xFF)
    at = lambda address, count: disk[page(address) : page(address) + count]
    pointers = [int.from_bytes(at(0xE5AB + 2 * p, 2), "little") for p in range(8)]
    index = {"a": list(at(0xE158, 16)), "b": list(at(0xE168, 16))}
    odds = list(at(0xE178, 65))
    if pointers[0] != 0xE1B9 or any(v > 7 for v in index["a"] + index["b"]):
        raise ValueError("computer plan tables are not where expected")
    plans = []
    for pointer in pointers:
        entries = []
        while at(pointer + 2 * len(entries), 1)[0] != 0xFF:
            b0, cell = at(pointer + 2 * len(entries), 2)
            entries.append((b0 & 0x3F, b0 >> 6, cell))
            if cell >= 144 or len(entries) > 127:
                raise ValueError(f"bad computer plan at ${pointer:04X}")
        plans.append(entries)

    lines = tsv.decode("ascii").split("\n")
    if lines and lines[-1] == "":
        lines.pop()
    expected = ["table", "t", "step", "module", "rotation", "cell", "disk",
                "confidence", "evidence"]
    if lines[0].split("\t") != expected:
        raise ValueError("unexpected computer-plans.tsv header")
    seen: dict[tuple[str, int], int] = {}
    for number, line in enumerate(lines[1:], start=2):
        table, t_, step_, module, rotation, cell, coordinate = line.split("\t")[:7]
        t, step = int(t_), int(step_)
        plan = plans[index[table][t]]
        disk_name, track, sector_, offset = coordinate.split(":")
        position = (int(track, 16) * 16 + int(sector_, 16)) * 256 + int(offset, 16)
        entry = (int(module), int(rotation), int(cell))
        if (disk_name != "d3" or seen.get((table, t), 0) != step or step >= len(plan)
                or position != page(pointers[index[table][t]] + 2 * step)
                or entry != plan[step]):
            raise ValueError(f"computer-plans.tsv line {number}: differs from the disk")
        seen[(table, t)] = step + 1
    for table in "ab":
        for t in range(16):
            if seen.get((table, t), 0) != len(plans[index[table][t]]):
                raise ValueError(f"computer-plans.tsv: table {table} t {t} is incomplete")

    total = sum(len(plan) for plan in plans)
    text = """// generated by embed_data.py; do not edit
// Source: d3_mission.dsk, checked against kb/port-data/computer-plans.tsv. The computer
// player's station plans (op 5E, kb/notes/opponents.md sections 2 and 3).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace eos::data {

struct PlanModule {
  std::uint8_t module;
  std::uint8_t rotation;
  std::uint8_t cell;
};

// The entries kComputerPlanModules[first .. first + count).
struct ComputerPlan {
  std::size_t first;
  std::size_t count;
};

"""
    text += f"inline constexpr std::array<PlanModule, {total}> kComputerPlanModules = {{{{\n"
    ranges = []
    first = 0
    for p, plan in enumerate(plans):
        text += f"    // plan {p}\n"
        for module, rotation, cell in plan:
            text += f"    {{{module}, {rotation}, {cell}}},\n"
        ranges.append((first, len(plan)))
        first += len(plan)
    text += "}};\n\n"
    text += f"inline constexpr std::array<ComputerPlan, {len(plans)}> kComputerPlans = {{{{\n"
    for start, count in ranges:
        text += f"    {{{start}, {count}}},\n"
    text += "}};\n\n"
    text += "// Plan by technology t, for an even and for an odd demand change.\n"
    for name, values in (("kComputerPlanEven", index["a"]), ("kComputerPlanOdd", index["b"])):
        text += (f"inline constexpr std::array<std::uint8_t, 16> {name} = {{\n"
                 f"    {', '.join(map(str, values))}}};\n")
    text += "\n// The status-change percentage by quarter number, quarters 0-64.\n"
    text += f"inline constexpr std::array<std::uint8_t, {len(odds)}> kComputerStatusOdds = {{\n"
    for i in range(0, len(odds), 16):
        text += "    " + ", ".join(map(str, odds[i:i + 16])) + ",\n"
    text += "};\n\n}  // namespace eos::data\n"
    return text, total


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image-dir", type=Path, default=DEFAULT_IMAGE_DIR,
                        help="directory holding the fixed disk images")
    parser.add_argument("--output-dir", type=Path, default=DEFAULT_OUTPUT_DIR,
                        help="directory the generated headers and manifest are written to")
    args = parser.parse_args()
    global IMAGE_DIR, OUTPUT_DIR
    IMAGE_DIR = args.image_dir
    OUTPUT_DIR = args.output_dir
    images: dict[str, bytes] = {}
    for disk, (filename, expected) in DISKS.items():
        path = IMAGE_DIR / filename
        if not path.is_file():
            raise FileNotFoundError(f"missing fixed source: {filename}")
        value = path.read_bytes()
        if sha256(value) != expected:
            raise ValueError(f"hash mismatch for {filename}")
        if len(value) != 143360:
            raise ValueError(f"size mismatch for {filename}")
        images[disk] = value

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    records_text, record_rows = records_header(images)
    assets_text, asset_rows = assets_header(images)
    startup_text, startup_rows = startup_assets_header(images)
    texts_tsv = GAME_TEXTS_TSV.read_bytes()
    texts_text, text_count = game_texts_header(texts_tsv)
    texts_bytes = write_if_changed(OUTPUT_DIR / "texts.hpp", texts_text)
    news_tsv = NEWS_TEXTS_TSV.read_bytes()
    news_text, news_count = news_texts_header(news_tsv, images)
    news_bytes = write_if_changed(OUTPUT_DIR / "news_texts.hpp", news_text)
    plans_tsv = PLANS_TSV.read_bytes()
    plans_text, plan_count = computer_plans_header(plans_tsv, images)
    plans_bytes = write_if_changed(OUTPUT_DIR / "computer_plans.hpp", plans_text)
    records_bytes = write_if_changed(OUTPUT_DIR / "records.hpp", records_text)
    assets_bytes = write_if_changed(OUTPUT_DIR / "assets.hpp", assets_text)
    startup_bytes = write_if_changed(OUTPUT_DIR / "startup_assets.hpp", startup_text)
    generated_hashes = {
        "records.hpp": sha256(records_bytes),
        "assets.hpp": sha256(assets_bytes),
        "startup_assets.hpp": sha256(startup_bytes),
    }

    manifest_rows = []
    for name, disk, count, byte_count in record_rows:
        manifest_rows.append((name, "records.hpp", sha256(images[disk]), generated_hashes["records.hpp"], count, byte_count))
    for name, disk, count, byte_count in asset_rows:
        manifest_rows.append((name, "assets.hpp", sha256(images[disk]), generated_hashes["assets.hpp"], count, byte_count))
    for name, filename, source_hash, _, byte_count in startup_rows:
        manifest_rows.append((name, filename, source_hash,
                               generated_hashes["startup_assets.hpp"], 1,
                               byte_count))
    manifest_rows.append(("game-texts", "texts.hpp", sha256(texts_tsv),
                          sha256(texts_bytes), text_count, 0))
    manifest_rows.append(("news-texts", "news_texts.hpp", sha256(news_tsv),
                          sha256(news_bytes), news_count, 0))
    manifest_rows.append(("computer-plans", "computer_plans.hpp", sha256(plans_tsv),
                          sha256(plans_bytes), plan_count, 0))
    manifest = ["asset\tfile\tsource_sha256\tgenerated_sha256\trows\tround_trip_bytes"]
    for row in sorted(manifest_rows):
        manifest.append("\t".join(str(column) for column in row))
    write_if_changed(OUTPUT_DIR / "manifest.tsv", "\n".join(manifest) + "\n")
    print(
        "generated"
        f" {len(record_rows)} states and {len(asset_rows)} assets;"
        f" round_trip_bytes={sum(row[-1] for row in manifest_rows)}"
    )


if __name__ == "__main__":
    main()
