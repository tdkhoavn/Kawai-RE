"""Parse the structures the VB5 compiler leaves in a native-code executable.

Field offsets were worked out against the Original; docs/re/vb5-structures.md
lists them.
"""
from __future__ import annotations

import struct
from dataclasses import dataclass, field

from .unpack import Image

ENCODING = "cp950"  # Big5: the Original is Taiwanese
IS_MODULE_TYPES = {0x18001}


class VBError(ValueError):
    pass


@dataclass(frozen=True)
class Declare:
    """A `Declare Function` statement."""

    dll: str
    function: str
    stub: int  # code calls this address


@dataclass(frozen=True)
class Method:
    index: int
    name: str | None  # None when the compiler did not keep the name
    slot: int  # address of the dispatch stub
    address: int  # address of the code


@dataclass(frozen=True)
class Control:
    name: str
    id: int | None  # None for the form itself
    handlers: dict[int, int]  # event index -> method index


@dataclass(frozen=True)
class FormImage:
    """A Picture or Icon property stored in the form data."""

    owner: str
    array_index: int | None
    address: int
    size: int


@dataclass
class VBObject:
    name: str
    type: int
    method_count: int
    methods: list[Method] = field(default_factory=list)
    controls: list[Control] = field(default_factory=list)
    form_data: tuple[int, int] | None = None  # (address, size)
    images: list[FormImage] = field(default_factory=list)

    @property
    def is_module(self) -> bool:
        return self.type in IS_MODULE_TYPES


@dataclass
class Project:
    header: int
    name: str
    exe_name: str
    language_dll: str
    runtime_dll: str
    native: bool
    code_start: int
    code_end: int
    objects: list[VBObject]
    declares: list[Declare]


class Reader:
    def __init__(self, image: Image):
        self.base = image.base
        self.data = image.data

    def _off(self, addr: int) -> int:
        off = addr - self.base
        if not 0 <= off < len(self.data):
            raise VBError(f"address {addr:#x} is outside the image")
        return off

    def u8(self, addr: int) -> int:
        return self.data[self._off(addr)]

    def u16(self, addr: int) -> int:
        return struct.unpack_from("<H", self.data, self._off(addr))[0]

    def u32(self, addr: int) -> int:
        return struct.unpack_from("<I", self.data, self._off(addr))[0]

    def i32(self, addr: int) -> int:
        return struct.unpack_from("<i", self.data, self._off(addr))[0]

    def bytes(self, addr: int, size: int) -> bytes:
        off = self._off(addr)
        return self.data[off:off + size]

    def cstr(self, addr: int) -> str:
        off = self._off(addr)
        return self.data[off:self.data.index(b"\0", off)].decode(ENCODING, "replace")


def parse(image: Image) -> Project:
    r = Reader(image)
    if r.u8(image.oep) != 0x68:
        raise VBError("entry point is not a VB start-up stub")
    header = r.u32(image.oep + 1)
    if r.bytes(header, 4) != b"VB5!":
        raise VBError("VB5! header not found")
    info = r.u32(header + 0x30)
    table = r.u32(info + 4)
    descriptors = r.u32(table + 0x30)
    objects = [_object(r, descriptors + 0x30 * i) for i in range(r.u16(table + 0x2A))]
    _attach_forms(r, header, objects)
    return Project(
        header=header,
        name=r.cstr(header + r.u32(header + 0x64)),
        exe_name=r.cstr(header + r.u32(header + 0x5C)),
        language_dll=r.cstr(header + 6),
        runtime_dll="MSVBVM50.DLL",  # implied by the VB5! signature
        native=r.u32(info + 0x20) != 0,
        code_start=r.u32(info + 0xC),
        code_end=r.u32(info + 0x10),
        objects=objects,
        declares=_declares(r, info),
    )


def _object(r: Reader, desc: int) -> VBObject:
    info = r.u32(desc)
    count = r.u32(desc + 0x1C)
    obj = VBObject(r.cstr(r.u32(desc + 0x18)), r.u32(desc + 0x28), count)
    if obj.is_module:
        return obj  # modules have no dispatch table

    names = r.u32(desc + 0x20)
    slots = r.u32(info + 0x68)
    slot_index = {}
    for i in range(r.u16(info + 0x60)):
        slot = r.u32(slots + 4 * i)
        if r.u8(slot) != 0xE9:
            raise VBError(f"{obj.name}: method slot {slot:#x} is not a jmp")
        name_ptr = r.u32(names + 4 * i) if names and i < count else 0
        target = slot + 5 + r.i32(slot + 1)
        obj.methods.append(Method(i, r.cstr(name_ptr) if name_ptr else None, slot, target))
        # Event sinks enter 8 bytes earlier, at `sub dword [esp+4], <offset>`.
        slot_index[slot - 8] = i

    first = r.u32(info + 0x5C)
    for i in range(r.u32(info + 0x58)):
        rec = first + 0x28 * i
        control_id = r.u16(rec + 0xC)
        events = r.u32(rec + 0x18)
        handlers = {}
        for e in range(r.u16(rec + 2)):
            if sink := r.u32(events + 0x18 + 4 * e):
                handlers[e] = slot_index[sink]
        obj.controls.append(Control(
            r.cstr(r.u32(rec + 0x20)), None if control_id == 0xFFFF else control_id, handlers))
    return obj


def _attach_forms(r: Reader, header: int, objects: list[VBObject]) -> None:
    entry = r.u32(header + 0x4C)
    for _ in range(r.u16(header + 0x44)):
        obj = objects[r.u32(entry + 0x24)]
        obj.form_data = (r.u32(entry + 0x48), r.u32(entry + 0x40))
        obj.images = _form_images(r, obj)
        entry += r.u32(entry)


def _form_images(r: Reader, obj: VBObject) -> list[FormImage]:
    """Find pictures: u32 size+8, 'lt\\0\\0', u32 size, then the file itself."""
    addr, size = obj.form_data
    data = r.bytes(addr, size)
    names = {c.id: c.name for c in obj.controls if c.id is not None}
    images = []
    pos = previous_end = 0
    while (pos := data.find(b"lt\0\0", pos)) >= 0:
        outer = struct.unpack_from("<I", data, pos - 4)[0] if pos >= 4 else 0
        inner = struct.unpack_from("<I", data, pos + 4)[0]
        if outer != inner + 8 or pos + 8 + inner > size:
            pos += 1
            continue
        owner, index = _picture_owner(data[previous_end:pos], names) or (obj.name, None)
        images.append(FormImage(owner, index, addr + pos + 8, inner))
        pos = previous_end = pos + 8 + inner
    return images


def _picture_owner(props: bytes, names: dict[int, str]) -> tuple[str, int | None] | None:
    """Name the control whose property block is open at the end of `props`.

    A control record holds its id, for array members (0x80 flag) its index,
    then a length-prefixed name.
    """
    best = None
    for control_id, name in names.items():
        tail = struct.pack("<H", len(name)) + name.encode("ascii") + b"\0"
        at = props.rfind(tail)
        if at < 0 or (best and at <= best[0]):
            continue
        if at >= 4 and props[at - 4] == 0x80 and props[at - 3] == control_id:
            best = (at, name, struct.unpack_from("<H", props, at - 2)[0])
        elif at >= 1 and props[at - 1] == control_id:
            best = (at, name, None)
    return best and best[1:]


def _declares(r: Reader, info: int) -> list[Declare]:
    table, count = r.u32(info + 0x234), r.u32(info + 0x238)
    out = []
    for i in range(count):
        kind, p = r.u32(table + 8 * i), r.u32(table + 8 * i + 4)
        if kind == 7:
            out.append(Declare(r.cstr(r.u32(p)), r.cstr(r.u32(p + 4)), p + 0x10))
    return out
