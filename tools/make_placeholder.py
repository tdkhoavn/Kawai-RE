"""Draw the placeholder assets shipped in assets/placeholder.

Everything here is made from scratch; nothing comes from the Original. The
layout matches what `kawai_tools extract` writes, limited to the files the
Rewrite reads. There is no music.

    python tools/make_placeholder.py
"""
import colorsys
import math
import struct
import wave
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent / "assets"
OUT = ROOT / "placeholder"
SCALE = 4  # shapes are drawn larger, then reduced for smooth edges

COLORS = [(214, 48, 49), (9, 110, 210), (0, 140, 90), (225, 120, 0)]
FACES = [(250, 246, 225), (225, 240, 250), (230, 248, 228), (252, 232, 236), (240, 232, 250), (238, 238, 238)]


def font(size):
    return ImageFont.truetype(str(ROOT / "fonts/NotoSans-Bold.ttf"), size)


def regular(sides, radius, turn=-90.0, inner=None):
    """Points of a regular polygon, or of a star when `inner` is given."""
    count = sides * (2 if inner else 1)
    points = []
    for i in range(count):
        r = inner if inner and i % 2 else radius
        a = math.radians(turn + 360 * i / count)
        points.append((r * math.cos(a), r * math.sin(a)))
    return points


SHAPES = [
    regular(3, 15), regular(4, 15), regular(4, 16, turn=-45), regular(5, 14), regular(6, 14),
    regular(5, 16, inner=7), regular(4, 16, inner=6),
    [(-5, -14), (5, -14), (5, -5), (14, -5), (14, 5), (5, 5), (5, 14), (-5, 14), (-5, 5), (-14, 5), (-14, -5), (-5, -5)],
    None,  # a ring
]


def tile(kind):
    """A shape and colour unique to the kind, plus a letter or digit."""
    image = Image.new("RGBA", (40 * SCALE, 50 * SCALE))
    draw = ImageDraw.Draw(image)
    shape, color = SHAPES[kind % 9], COLORS[kind // 9]
    cx, cy = 19 * SCALE, 24 * SCALE
    if shape:
        draw.polygon([(cx + x * SCALE, cy + y * SCALE) for x, y in shape], fill=color)
    else:
        r = 14 * SCALE
        draw.ellipse((cx - r, cy - r, cx + r, cy + r), fill=color)
    r = 7 * SCALE
    draw.ellipse((cx - r, cy - r, cx + r, cy + r), fill="white")
    label = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[kind]
    draw.text((cx, cy), label, font=font(10 * SCALE), fill=color, anchor="mm")
    return image.resize((40, 50), Image.LANCZOS)


def face(color, selected):
    image = Image.new("RGBA", (46, 56))
    draw = ImageDraw.Draw(image)
    if selected:
        color = (255, 205, 120)
    side = tuple(c * 2 // 3 for c in color)
    draw.polygon([(0, 0), (40, 0), (45, 5), (45, 55), (5, 55), (0, 50)], fill=side)
    draw.rectangle((0, 0, 40, 50), fill=color, outline=tuple(c // 2 for c in color))
    return image


def background(level):
    image = Image.new("RGB", (600, 450))
    draw = ImageDraw.Draw(image)
    for step in range(60):
        size = 1 - step / 60
        r, g, b = colorsys.hsv_to_rgb(level / 7, 0.6, 0.45 * (1 - size))
        box = (300 - 300 * size, 225 - 225 * size, 300 + 300 * size, 225 + 225 * size)
        draw.ellipse(box, fill=(int(r * 255), int(g * 255), int(b * 255)))
    draw.text((300, 225), str(level + 1), font=font(200), fill=(255, 255, 255, 40), anchor="mm")
    return Image.blend(Image.new("RGB", image.size), image, 0.6)


def title():
    image = Image.new("RGB", (500, 375))
    draw = ImageDraw.Draw(image)
    for i, letter in enumerate("KAWAI"):
        x = 90 + 80 * i
        draw.rounded_rectangle((x - 34, 110, x + 34, 190), 10, fill=COLORS[i % 4])
        draw.text((x, 150), letter, font=font(52), fill="white", anchor="mm")
    draw.text((250, 250), "Bộ hình thay thế", font=font(22), fill=(200, 200, 200), anchor="mm")
    return image


def status_sheet():
    """Digits, the lives icon, the time bar and a credit line."""
    image = Image.new("RGB", (510, 240))
    draw = ImageDraw.Draw(image)
    for digit in range(10):
        draw.text((15 * digit + 7, 12), str(digit), font=font(20), fill=(190, 220, 255), anchor="mm")
    draw.text((365, 12), "KAWAI-RE", font=font(18), fill=(255, 150, 0), anchor="mm")
    draw.polygon([(10 + x * 0.6, 37 + y * 0.6) for x, y in regular(4, 16, inner=5)], fill=(150, 190, 255))
    for x in range(300):
        red, green = min(1.0, 2 - 2 * x / 300), min(1.0, 2 * x / 300)
        draw.line((20 + x, 25, 20 + x, 39), fill=(int(255 * red), int(255 * green), 0))
    return image


def icon(size):
    """The app icon of iOS, which rounds the corners itself: one Tile."""
    image = Image.new("RGB", (1024, 1024), (18, 34, 66))
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((232, 152, 852, 932), 70, fill=(167, 164, 150))
    draw.rounded_rectangle((172, 92, 792, 872), 70, fill=FACES[0])
    cx, cy = 482, 482
    draw.polygon([(cx + x * 17, cy + y * 17) for x, y in regular(5, 16, inner=8)], fill=COLORS[0])
    draw.ellipse((cx - 125, cy - 125, cx + 125, cy + 125), fill="white")
    draw.text((cx, cy), "K", font=font(190), fill=COLORS[0], anchor="mm")
    return image.resize((size, size), Image.LANCZOS)


def sound(path, notes):
    """Write (frequency, seconds) notes as a decaying tone each."""
    rate, samples = 22050, bytearray()
    for frequency, seconds in notes:
        count = int(rate * seconds)
        for i in range(count):
            level = math.sin(2 * math.pi * frequency * i / rate) * (1 - i / count)
            samples += struct.pack("<h", int(level * 9000))
    with wave.open(str(path), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(rate)
        out.writeframes(samples)


def main():
    for name in ("tiles", "faces", "images", "sounds"):
        (OUT / name).mkdir(parents=True, exist_ok=True)
    for sprite in range(42):
        # Sprites 34-37 are one kind, and so are 38-41.
        kind = sprite if sprite < 34 else 34 + (sprite - 34) // 4
        tile(kind).save(OUT / f"tiles/{sprite:02}.png")
    for i, color in enumerate(FACES):
        face(color, False).save(OUT / f"faces/normal_{i}.png")
        face(color, True).save(OUT / f"faces/selected_{i}.png")
    for level in range(7):
        background(level).save(OUT / f"images/Form_Main.Pic_Level.{level}.jpg", quality=85)
    title().save(OUT / "images/Form_Main.Pic_Title.jpg", quality=90)
    status_sheet().save(OUT / "images/Form_Main.Pic_Data.gif")
    for name, size in {"60x60@2x": 120, "60x60@3x": 180, "76x76@2x": 152, "83.5x83.5@2x": 167}.items():
        icon(size).save(ROOT.parent / f"ios/Icon-{name}.png")
    for number, notes in {
        201: [(330, 0.08)],
        202: [(660, 0.06)],
        203: [(660, 0.07), (990, 0.12)],
        204: [(160, 0.2)],
        205: [(523, 0.1), (659, 0.1), (784, 0.1), (1047, 0.25)],
        206: [(440, 0.12), (330, 0.12), (220, 0.25)],
    }.items():
        sound(OUT / f"sounds/{number}.wav", notes)


if __name__ == "__main__":
    main()
