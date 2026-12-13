"""Write the Original's assets to a folder the Rewrite can load."""
from __future__ import annotations

import hashlib
import io
import json
from pathlib import Path

from PIL import Image as Pillow

from .pe import iter_resources
from .unpack import Image
from .vb5 import Project

MANIFEST_VERSION = 1

# Layout of the Pic_MjData sheet, taken from the BitBlt calls in the drawing
# methods 0x4AABB0 and 0x4AC3F0 (see docs/re/assets.md).
TILE_SHEET_OWNER = "Pic_MjData"
SPRITE_W, SPRITE_H = 0x28, 0x32
SPRITE_COLUMNS, SPRITE_COUNT = 9, 42
SPRITE_MASK_Y = 0xFA
FACE_W, FACE_H = 0x2E, 0x38
FACE_COLORS = 6
FACE_MASK_COLUMN = 6
FACE_Y = {"normal": 0x1F4, "selected": 0x22C}

IMAGE_EXT = {b"\xff\xd8": "jpg", b"GI": "gif", b"\0\0": "ico", b"BM": "bmp"}


class Writer:
    def __init__(self, out: Path):
        self.out = out
        self.entries: list[dict] = []

    def add(self, path: str, data: bytes, **source) -> None:
        target = self.out / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        self.entries.append({
            "path": path,
            "size": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
            "source": source,
        })


def extract(raw: bytes, image: Image, project: Project, out: Path) -> dict:
    w = Writer(out)
    _resources(w, image)
    sheet = _form_images(w, image, project)
    if sheet:
        _slice_tiles(w, *sheet)
    manifest = {
        "version": MANIFEST_VERSION,
        "input": {"sha256": hashlib.sha256(raw).hexdigest(), "size": len(raw)},
        "files": w.entries,
    }
    (out / "manifest.json").write_text(
        json.dumps(manifest, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return manifest


def _resources(w: Writer, image: Image) -> None:
    for res in iter_resources(image.data, image.resource_rva):
        data = image.data[res.rva:res.rva + res.size]
        if data[:4] == b"RIFF":
            path = f"sounds/{res.name}.wav"
        elif data[:4] == b"MThd":
            path = f"music/{res.name}.mid"
        else:
            continue  # icon and version info
        w.add(path, data, kind="resource", type=res.type, id=res.name,
              address=f"{image.base + res.rva:#x}")


def _form_images(w: Writer, image: Image, project: Project) -> tuple[bytes, str] | None:
    sheet = None
    for obj in project.objects:
        for pic in obj.images:
            off = pic.address - image.base
            data = image.data[off:off + pic.size]
            stem = obj.name if pic.owner == obj.name else f"{obj.name}.{pic.owner}"
            if pic.array_index is not None:
                stem += f".{pic.array_index}"
            path = f"images/{stem}.{IMAGE_EXT.get(data[:2], 'bin')}"
            w.add(path, data, kind="form", form=obj.name, control=pic.owner,
                  index=pic.array_index, address=f"{pic.address:#x}")
            if pic.owner == TILE_SHEET_OWNER:
                sheet = data, path
    return sheet


def _slice_tiles(w: Writer, data: bytes, sheet_path: str) -> None:
    sheet = Pillow.open(io.BytesIO(data)).convert("RGB")

    def cut(path: str, at: tuple[int, int], mask_at: tuple[int, int], size: tuple[int, int]) -> None:
        box = (*at, at[0] + size[0], at[1] + size[1])
        mask_box = (*mask_at, mask_at[0] + size[0], mask_at[1] + size[1])
        # The mask is black where the sprite is opaque. JPEG noise makes it
        # only nearly black and white, so threshold it.
        alpha = sheet.crop(mask_box).convert("L").point(lambda v: 255 if v < 128 else 0)
        picture = sheet.crop(box).convert("RGBA")
        picture.putalpha(alpha)
        buf = io.BytesIO()
        picture.save(buf, "PNG")
        w.add(path, buf.getvalue(), kind="slice", sheet=sheet_path, rect=[*at, *size])

    for i in range(SPRITE_COUNT):
        x, y = i % SPRITE_COLUMNS * SPRITE_W, i // SPRITE_COLUMNS * SPRITE_H
        cut(f"tiles/{i:02d}.png", (x, y), (x, y + SPRITE_MASK_Y), (SPRITE_W, SPRITE_H))
    for state, y in FACE_Y.items():
        for color in range(FACE_COLORS):
            cut(f"faces/{state}_{color}.png", (color * FACE_W, y),
                (FACE_MASK_COLUMN * FACE_W, FACE_Y["normal"]), (FACE_W, FACE_H))
