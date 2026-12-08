# SPDX-License-Identifier: GPL-3.0-or-later
"""Regenerate the original CC0-style pixel assets used by the platformer demo."""
from pathlib import Path
import json
import math
import struct
import wave

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets" / "platformer"

WIDTH, HEIGHT = 48, 14
tiles = [0] * (WIDTH * HEIGHT)
for y in (12, 13):
    for x in range(WIDTH):
        tiles[y * WIDTH + x] = 1
for x in (11, 12, 33):
    tiles[11 * WIDTH + x] = 7
for start, end, y in ((4, 6, 9), (18, 22, 8), (25, 29, 10)):
    for x in range(start, end):
        tiles[y * WIDTH + x] = 2
for x, y in ((31, 11), (32, 10), (40, 11), (41, 10), (42, 11)):
    tiles[y * WIDTH + x] = 1

level = {
    "chunk_size": 4,
    "exit": {"x": 45, "y": 11},
    "height": HEIGHT,
    "start": {"x": 2, "y": 11},
    "tiles": tiles,
    "width": WIDTH,
}
(ASSETS / "maps").mkdir(parents=True, exist_ok=True)
(ASSETS / "maps" / "level01.json").write_text(json.dumps(level, indent=2) + "\n", encoding="utf-8")

(ASSETS / "sprites").mkdir(parents=True, exist_ok=True)
(ASSETS / "audio").mkdir(parents=True, exist_ok=True)

def save_sheet(name, frames, painter):
    image = Image.new("RGBA", (32 * len(frames), 32), (0, 0, 0, 0))
    for index, frame in enumerate(frames):
        draw = ImageDraw.Draw(image)
        painter(draw, index * 32, frame)
    image.save(ASSETS / "sprites" / name)

def tile_painter(draw, ox, frame):
    if frame == 1:
        draw.rectangle((ox, 0, ox + 31, 31), fill=(78, 102, 73, 255))
        draw.rectangle((ox, 0, ox + 31, 7), fill=(126, 176, 90, 255))
        for x in range(4, 32, 10):
            draw.line((ox + x, 12, ox + x - 4, 28), fill=(56, 76, 65, 255), width=2)
    elif frame == 2:
        draw.rectangle((ox, 4, ox + 31, 12), fill=(184, 133, 74, 255))
        draw.rectangle((ox, 4, ox + 31, 7), fill=(238, 190, 104, 255))
    elif frame == 7:
        for x in (0, 11, 22):
            draw.polygon(((ox + x, 31), (ox + x + 5, 8), (ox + x + 10, 31)), fill=(219, 91, 98, 255))

save_sheet("tiles.png", range(8), tile_painter)

def player_painter(draw, ox, frame):
    bob = 1 if frame == 1 else 0
    draw.rectangle((ox + 10, 5 + bob, ox + 21, 13 + bob), fill=(244, 205, 157, 255))
    draw.rectangle((ox + 8, 14 + bob, ox + 23, 25 + bob), fill=(72, 156, 214, 255))
    draw.rectangle((ox + 9, 25, ox + 14, 31), fill=(39, 62, 91, 255))
    draw.rectangle((ox + 18, 25, ox + 23, 31), fill=(39, 62, 91, 255))
    draw.rectangle((ox + 18, 9 + bob, ox + 20, 10 + bob), fill=(28, 35, 47, 255))
    if frame == 2:
        draw.rectangle((ox + 5, 16, ox + 9, 20), fill=(244, 205, 157, 255))
    if frame == 3:
        draw.rectangle((ox + 7, 3, ox + 23, 7), fill=(239, 105, 105, 255))

save_sheet("player.png", range(4), player_painter)

def enemy_painter(draw, ox, frame):
    draw.rectangle((ox + 5, 12, ox + 26, 28), fill=(173, 82, 153, 255))
    draw.rectangle((ox + 8, 8, ox + 23, 14), fill=(206, 112, 177, 255))
    draw.rectangle((ox + 9, 16, ox + 12, 19), fill=(255, 238, 153, 255))
    draw.rectangle((ox + 20, 16, ox + 23, 19), fill=(255, 238, 153, 255))
    offset = 2 if frame else 0
    draw.rectangle((ox + 6, 28, ox + 12, 30 + offset), fill=(74, 45, 79, 255))
    draw.rectangle((ox + 20, 28, ox + 26, 30 - offset), fill=(74, 45, 79, 255))

save_sheet("enemy.png", range(2), enemy_painter)

def object_painter(draw, ox, frame):
    if frame == 0:
        draw.rectangle((ox + 14, 8, ox + 17, 31), fill=(227, 211, 142, 255))
        draw.rectangle((ox + 5, 4, ox + 26, 10), fill=(85, 201, 177, 255))
    elif frame == 1:
        draw.rectangle((ox + 5, 19, ox + 26, 27), fill=(128, 91, 62, 255))
        draw.rectangle((ox + 13, 8, ox + 18, 20), fill=(235, 91, 82, 255))
    elif frame == 2:
        draw.rectangle((ox + 3, 0, ox + 28, 31), fill=(87, 99, 123, 255))
        for y in range(5, 32, 8):
            draw.line((ox + 3, y, ox + 28, y), fill=(143, 158, 181, 255), width=2)
    else:
        draw.rectangle((ox + 13, 3, ox + 18, 31), fill=(237, 214, 127, 255))
        draw.polygon(((ox + 18, 4), (ox + 30, 9), (ox + 18, 15)), fill=(99, 215, 153, 255))

save_sheet("objects.png", range(4), object_painter)

RATE = 22050

def tone(name, frequency, duration, decay=8.0):
    samples = []
    count = int(RATE * duration)
    for i in range(count):
        t = i / RATE
        envelope = max(0.0, 1.0 - t * decay)
        value = int(12000 * envelope * math.sin(2 * math.pi * frequency * t))
        samples.append(value)
    with wave.open(str(ASSETS / "audio" / name), "wb") as output:
        output.setnchannels(1)
        output.setsampwidth(2)
        output.setframerate(RATE)
        output.writeframes(struct.pack("<" + "h" * len(samples), *samples))

tone("jump.wav", 520, 0.16)
tone("stomp.wav", 180, 0.18)
tone("switch.wav", 760, 0.28, 4.0)
tone("checkpoint.wav", 920, 0.30, 3.5)
tone("death.wav", 110, 0.35, 3.0)
tone("complete.wav", 1040, 0.45, 2.5)
