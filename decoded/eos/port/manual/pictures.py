#!/usr/bin/env python3
"""Makes the pictures of the manual: python3 pictures.py [FOLDER]

Without FOLDER only the pictures made from the game's art. FOLDER holds screen shots, 2560x1440,
which are cut to size here (README.md says how to make them). Needs Pillow.
"""
import pathlib
import sys

from PIL import Image

HERE = pathlib.Path(__file__).resolve().parent
PORT = HERE.parent
OUT = HERE / "pictures"
DATA = PORT / "frontend/skin/data"

# name of the picture: screen shot, box to cut (left, top, right, bottom)
SHOTS = {
    "screen": ("large-q2-station", (0, 0, 2560, 1440)),
    "market": ("large-start-market", (14, 868, 1634, 1356)),
    "go": ("large-q1-end", (554, 296, 2004, 1142)),
    "forecast": ("large-q1-commerce", (1944, 150, 2548, 612)),
    "spring": ("q1-station", (640, 500, 1746, 1040)),
    "summer": ("q2-station", (640, 330, 1746, 1000)),
    "fall": ("q3-balance", (586, 114, 1872, 1384)),
    "research": ("large-research-activity", (0, 134, 2560, 1372)),
    "shuttles": ("large-shuttles-to-load", (0, 134, 1826, 1372)),
    "probes": ("large-probes", (650, 134, 1826, 1372)),
    "colony": ("cargo-colony", (541, 118, 1912, 1376)),
    "ore": ("cargo-colony", (1918, 778, 2554, 1040)),
    "news": ("news-1", (290, 176, 2266, 1258)),
}

# Strips above the chapters, from the pictures behind the pages: name, top, bottom.
PLACES = {
    "low-earth": (330, 1010),
    "ascent": (400, 1080),
    "moon": (400, 1080),
    "saturn": (170, 850),
    "lagrange": (230, 910),
    "mars": (300, 980),
    "jupiter": (240, 920),
    "cape": (60, 740),
}

PLACED = ["colony", "catcher", "depot", "drydock", "explorer", "fabrication", "hospital",
          "materials", "mine", "settlement"]


def jpeg(image, name, quality=85):
    image.thumbnail((1950, 1950), Image.LANCZOS)  # 300 dots an inch across the page
    image.convert("RGB").save(OUT / (name + ".jpg"), quality=quality, optimize=True)


def small(image, name, size):
    image = image.convert("RGBA")
    image.thumbnail((size, size), Image.LANCZOS)
    image.save(OUT / (name + ".png"), optimize=True)


def art():
    for name, (top, bottom) in PLACES.items():
        jpeg(Image.open(DATA / f"places/{name}.png").crop((0, top, 1920, bottom)), "place-" + name)
    jpeg(Image.open(DATA / "places/title.png"), "cover", 90)
    small(Image.open(DATA / "name.png"), "name", 1016)
    for i in range(7):
        small(Image.open(DATA / f"patches/{i}.png"), f"patches/{i}", 384)
    for name in PLACED:
        small(Image.open(PORT / f"art/stations/pictures/{name}.png"), f"stations/{name}", 420)
    for path in sorted((PORT / "art/round3/sprites").glob("*-r0.png")):
        number, use = path.name[:2], path.stem.split("-")[-2]
        if use in ("on", "commerce"):
            image = Image.open(path).convert("RGBA")  # 128 dots a square; all are kept
            image.resize((image.width * 3 // 4, image.height * 3 // 4), Image.LANCZOS).save(
                OUT / f"modules/{number}.png", optimize=True)


def shots(folder):
    for name, (shot, box) in SHOTS.items():
        jpeg(Image.open(folder / (shot + ".png")).crop(box), name, 86)


if __name__ == "__main__":
    art()
    if len(sys.argv) > 1:
        shots(pathlib.Path(sys.argv[1]))
