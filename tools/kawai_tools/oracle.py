"""Run the Original's board logic inside Unicorn to get reference answers.

Only pure logic methods are supported: link search, move search, shuffling
and tile shifting. The few runtime functions they need are replaced by small
machine-code stubs or Python hooks.
"""
from __future__ import annotations

import random
import struct

from unicorn import UC_ARCH_X86, UC_HOOK_CODE, UC_MODE_32, Uc
from unicorn.x86_const import (
    UC_X86_REG_EAX,
    UC_X86_REG_EIP,
    UC_X86_REG_ESP,
    UC_X86_REG_FPCW,
)

from .unpack import HEAP_BASE, THUNK_BASE, THUNK_SIZE, Image
from .vb5 import Project

COLUMNS, ROWS = 18, 11
CELL = struct.Struct("<hhh")  # present (-1 or 0), sprite, kind
VTABLE = 0x6F8
BOARD_PTR = 0x4B6044
LINK_KIND, LINK_POINTS = 0x4B60B0, 0x4B60B4

STACK = 0x00200000
THIS, VTBL, BOARD, OUT, RND, HEAP = (HEAP_BASE + 0x10000 * i for i in range(6))
RETURN = THUNK_BASE + THUNK_SIZE - 0x10

# The x87 control word MSVBVM50 runs with: 64-bit precision. Unicorn starts
# with 0, which rounds every product to Single and makes Int() differ.
FPU_CONTROL = 0x133F

SHIFT_METHODS = {1: 4, 2: 5, 3: 6, 4: 7, 5: 8, 6: 9}  # stage index -> method index

Cell = tuple[int, int, int]

# x87 helpers. ST0 is the argument and, for the last two, the result.
STUBS = {
    "__vbaFpI2": "83ec08 df3c24 58 59 c3",  # fistp qword; pop eax; pop ecx
    "__vbaFpI4": "83ec08 df3c24 58 59 c3",
    "__vbaFpR4": "83ec04 d91c24 d90424 83c404 c3",
    # Int(): round down, so switch the control word around fistp.
    "__vbaR8IntI2": "83ec0c d97c2408 66c744240a7f06 d96c240a df3c24 d96c2408 58 83c408 c3",
}


class Oracle:
    def __init__(self, image: Image, project: Project):
        self.methods = {m.index: m.address for m in project.objects[0].methods}
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        uc.mem_map(0, 0x1000)  # fs:[0], the exception chain
        uc.mem_map(image.base, len(image.data))
        uc.mem_write(image.base, image.data)
        uc.mem_map(STACK, 0x100000)
        uc.mem_map(HEAP_BASE, 0x100000)
        uc.mem_map(THUNK_BASE, THUNK_SIZE)
        uc.mem_write(THUNK_BASE, b"\xc3" * THUNK_SIZE)
        uc.mem_write(THIS, struct.pack("<I", VTBL))
        for index, addr in self.methods.items():
            uc.mem_write(VTBL + VTABLE + 4 * index, struct.pack("<I", addr))
        uc.mem_write(BOARD_PTR, struct.pack("<I", BOARD))

        self.names: dict[int, str] = {}
        for i, (slot, name) in enumerate(sorted(image.imports.items())):
            thunk = THUNK_BASE + 0x40 * (i + 1)
            self.names[thunk] = name
            uc.mem_write(slot, struct.pack("<I", thunk))
            if name in STUBS:
                uc.mem_write(thunk, bytes.fromhex(STUBS[name]))
            elif name == "#593":  # Rnd: fld qword [RND]; ret 4
                uc.mem_write(thunk, b"\xdd\x05" + struct.pack("<I", RND) + b"\xc2\x04\x00")
        self.rng = 0
        self.error: str | None = None
        uc.hook_add(UC_HOOK_CODE, self._on_thunk, begin=THUNK_BASE, end=RETURN - 1)

    def _on_thunk(self, uc, addr, _size, _user) -> None:
        name = self.names.get(addr)
        if name is None or name in STUBS:
            return  # inside a stub, or a stub that needs no help
        esp = uc.reg_read(UC_X86_REG_ESP)
        args = struct.unpack("<4I", uc.mem_read(esp + 4, 16))
        if name == "#593":
            self.rng = next_seed(self.rng)
            uc.mem_write(RND, struct.pack("<d", self.rng / 2**24))
            return
        if name == "__vbaCopyBytes":
            size, dest, src = args[:3]
            uc.mem_write(dest, bytes(uc.mem_read(src, size)))
            argc = 3
        elif name == "__vbaAryConstruct":
            uc.mem_write(HEAP, b"\0" * 0x1000)
            uc.mem_write(args[0] + 0xC, struct.pack("<I", HEAP))
            argc = 2
        elif name == "__vbaAryDestruct":
            argc = 2
        elif name == "__vbaFreeVar":
            argc = 0  # fastcall
        else:
            self.error = f"unexpected runtime call {name}"
            uc.emu_stop()
            return
        uc.reg_write(UC_X86_REG_ESP, esp + 4 + 4 * argc)
        uc.reg_write(UC_X86_REG_EIP, struct.unpack("<I", uc.mem_read(esp, 4))[0])

    def call(self, index: int, *args: int) -> None:
        stack = STACK + 0xF0000
        frame = struct.pack(f"<{len(args) + 2}I", RETURN, THIS, *(a & 0xFFFFFFFF for a in args))
        self.uc.mem_write(stack, frame)
        self.uc.reg_write(UC_X86_REG_ESP, stack)
        self.uc.reg_write(UC_X86_REG_FPCW, FPU_CONTROL)
        self.uc.emu_start(self.methods[index], RETURN)
        if self.error:
            raise RuntimeError(self.error)
        assert self.uc.reg_read(UC_X86_REG_EAX) == 0
        assert self.uc.reg_read(UC_X86_REG_ESP) == stack + len(frame)

    def set_board(self, cells: list[Cell]) -> None:
        assert len(cells) == COLUMNS * ROWS
        self.uc.mem_write(BOARD, b"".join(CELL.pack(*c) for c in cells))

    def get_board(self) -> list[Cell]:
        return list(CELL.iter_unpack(self.uc.mem_read(BOARD, CELL.size * COLUMNS * ROWS)))

    def _flag(self) -> bool:
        return struct.unpack("<h", self.uc.mem_read(OUT, 2))[0] == -1

    def find_link(self, x1: int, y1: int, x2: int, y2: int) -> list[tuple[int, int]] | None:
        self.call(14, x1, y1, x2, y2, OUT)
        if not self._flag():
            return None
        segments = struct.unpack("<h", self.uc.mem_read(LINK_KIND, 2))[0]
        points = struct.unpack("<8f", self.uc.mem_read(LINK_POINTS, 32))
        return [(int(points[2 * i]), int(points[2 * i + 1])) for i in range(segments + 1)]

    def has_move(self) -> bool:
        self.call(13, OUT)
        return self._flag()

    def shuffle(self, seed: int) -> int:
        self.rng = seed
        self.call(3)
        return self.rng

    def shift(self, stage: int) -> None:
        if stage in SHIFT_METHODS:
            self.call(SHIFT_METHODS[stage])


def next_seed(seed: int) -> int:
    return (seed * 0xFD43FD + 0xC39EC3) & 0xFFFFFF


def full_board() -> list[Cell]:
    """The Board as the Original deals it, before shuffling (0x4A8730)."""
    cells = [(0, 0, 0)] * (COLUMNS * ROWS)
    for i in range(144):
        x, y = 1 + i % 16, 1 + i // 16
        cells[y * COLUMNS + x] = (-1, i // 4 if i < 136 else i - 102, i // 4)
    return cells


def golden(image: Image, project: Project, seed: int = 1) -> str:
    """Build the text file checked by the Rewrite's tests.

    Boards are written as 198 kind numbers, or `.` for an empty cell. Lines:
      board <stage> <cells>      a board, then facts about it:
      move <0|1>                 whether any move exists
      link x1 y1 x2 y2 [points]  the link found, or nothing
      shift <cells>              the board after the stage's tile shifting
      shuffle <seed> <seed after> <cells>
    """
    o, r, lines = Oracle(image, project), random.Random(seed), []

    def text(cells):
        return " ".join(str(k) if p else "." for p, _, k in cells)

    for n in range(140):
        stage = n % 7
        cells = full_board()
        o.set_board(cells)
        o.shuffle(r.randrange(1 << 24))
        cells = o.get_board()
        # Empty cells at random, from almost none to almost all.
        density = r.random()
        cells = [c if c[0] and r.random() < density else (0, 0, 0) for c in cells]
        o.set_board(cells)
        lines.append(f"board {stage} {text(cells)}")
        lines.append(f"move {int(o.has_move())}")
        present = [(i % COLUMNS, i // COLUMNS) for i, c in enumerate(cells) if c[0]]
        for _ in range(60 if len(present) > 1 else 0):
            a, b = r.sample(present, 2)
            link = o.find_link(*a, *b)
            points = "".join(f" {x} {y}" for x, y in link or [])
            lines.append(f"link {a[0]} {a[1]} {b[0]} {b[1]}{points}")
        start = r.randrange(1 << 24)
        end = o.shuffle(start)
        lines.append(f"shuffle {start} {end} {text(o.get_board())}")
        o.set_board(cells)
        o.shift(stage)
        lines.append(f"shift {text(o.get_board())}")
    return "\n".join(lines) + "\n"
