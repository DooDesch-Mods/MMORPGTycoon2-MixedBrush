"""Draws the icon and the banner of this mod: a brush circle with a mix of plants. Needs Pillow."""
from pathlib import Path
import math
import random

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[1]
FONT = "C:/Windows/Fonts/arialbd.ttf"
SCALE = 4
ORANGE = (255, 150, 40)


def scaled(points): return [(x * SCALE, y * SCALE) for x, y in points]
def circle(d, x, y, r, fill): d.ellipse(scaled([(x - r, y - r), (x + r, y + r)]), fill=fill)


def mushroom(d, x, y, s):
    d.rounded_rectangle(scaled([(x - 7 * s, y - 34 * s), (x + 7 * s, y)]), radius=int(5 * s * SCALE), fill=(238, 224, 200))
    d.pieslice(scaled([(x - 30 * s, y - 66 * s), (x + 30 * s, y - 6 * s)]), 180, 360, fill=(214, 62, 58))
    for dx, dy, r in ((-14, -46, 5), (3, -55, 6), (16, -43, 4)): circle(d, x + dx * s, y + dy * s, r * s, (255, 240, 226))


def fern(d, x, y, s):
    for angle, high in ((-58, 46), (58, 46), (-30, 60), (30, 60), (0, 68)):
        a = math.radians(angle)
        tip = (x + math.sin(a) * high * s, y - math.cos(a) * high * s)
        side = (math.cos(a) * 8 * s, math.sin(a) * 8 * s)
        middle = ((x + tip[0]) / 2, (y + tip[1]) / 2)
        tone = 150 + int(high * .7)
        d.polygon(scaled([(x, y), (middle[0] - side[0], middle[1] - side[1]), tip, (middle[0] + side[0], middle[1] + side[1])]), fill=(66, tone, 84))


def flower(d, x, y, s):
    d.line(scaled([(x, y), (x, y - 44 * s)]), fill=(70, 160, 80), width=int(6 * s * SCALE))
    d.ellipse(scaled([(x, y - 24 * s), (x + 20 * s, y - 14 * s)]), fill=(84, 180, 92))
    for i in range(6):
        a = math.radians(i * 60)
        circle(d, x + math.cos(a) * 13 * s, y - 50 * s + math.sin(a) * 13 * s, 9.5 * s, (142, 120, 240))
    circle(d, x, y - 50 * s, 8 * s, (255, 220, 96))


PLANTS = (mushroom, fern, flower)


def brush(d, x, y, wide, high, plants, seed, size):
    """The circle of the brush with plants in rows from back to front."""
    d.ellipse(scaled([(x - wide, y - high), (x + wide, y + high)]), fill=(58, 104, 66), outline=ORANGE, width=int(5 * SCALE))
    dice = random.Random(seed)
    last = -1
    for row in range(plants):
        v = -.62 + 1.32 * row / (plants - 1)
        half = math.sqrt(1 - v * v) * .8
        count = max(2, round(half * plants * 1.05))
        for i in range(count):
            u = (i + .5) / count * 2 - 1
            kind = dice.choice([k for k in range(3) if k != last])
            last = kind
            PLANTS[kind](d, x + (u * half + dice.uniform(-.03, .03)) * wide, y + v * high + 14 * size, size * dice.uniform(.85, 1.15))


def tile(d, x, y, plant, chosen):
    d.rounded_rectangle(scaled([(x, y), (x + 104, y + 104)]), radius=14 * SCALE, fill=ORANGE if chosen else (58, 76, 112))
    d.rounded_rectangle(scaled([(x + 7, y + 7), (x + 97, y + 97)]), radius=9 * SCALE, fill=(255, 196, 120) if chosen else (78, 98, 138))
    if plant: plant(d, x + 52, y + 88, 1.05)


def tree(d, x, y, s):
    d.rectangle(scaled([(x - 6 * s, y - 16 * s), (x + 6 * s, y)]), fill=(122, 90, 66))
    for top, wide in ((-70, 18), (-54, 24), (-38, 30)): d.polygon(scaled([(x, y + top * s), (x - wide * s, y + (top + 28) * s), (x + wide * s, y + (top + 28) * s)]), fill=(78, 128, 112))


def banner():
    wide, high = 1600, 500
    picture = Image.new("RGB", (wide * SCALE, high * SCALE))
    d = ImageDraw.Draw(picture)
    for y in range(high * SCALE):
        t = y / (high * SCALE)
        d.line([(0, y), (wide * SCALE, y)], fill=tuple(int(a + (b - a) * t) for a, b in zip((32, 52, 92), (18, 26, 48))))
    for i, (plant, chosen) in enumerate(((mushroom, True), (tree, False), (fern, True), (flower, True))):
        tile(d, 60 + i % 2 * 118, 139 + i // 2 * 118, plant, chosen)
    brush(d, 530, 262, 205, 150, 4, 5, .95)
    picture = picture.resize((wide, high), Image.LANCZOS)
    d = ImageDraw.Draw(picture)
    d.text((800, 190), "Mixed Brush", font=ImageFont.truetype(FONT, 116), fill=(255, 255, 255), anchor="lm")
    d.text((806, 292), "Paint many kinds of scenery at once", font=ImageFont.truetype(FONT, 40), fill=(255, 190, 100), anchor="lm")
    out = ROOT / "assets" / "brand" / "banner.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    picture.save(out, optimize=True)


def icon():
    side = 256
    picture = Image.new("RGBA", (side * SCALE, side * SCALE))
    d = ImageDraw.Draw(picture)
    d.ellipse(scaled([(10, 118), (246, 236)]), fill=(58, 104, 66), outline=ORANGE, width=8 * SCALE)
    fern(d, 128, 172, 2.0)
    mushroom(d, 76, 206, 1.75)
    flower(d, 184, 208, 1.7)
    shade = Image.new("RGBA", picture.size)
    shade.paste((10, 16, 30, 130), mask=picture.getchannel("A"))
    shade = shade.filter(ImageFilter.GaussianBlur(5 * SCALE))
    shade.alpha_composite(picture)
    shade.resize((side, side), Image.LANCZOS).save(ROOT / "assets" / "icon.png", optimize=True)


if __name__ == "__main__":
    banner()
    icon()
    print("info: icon and banner in", ROOT / "assets")
