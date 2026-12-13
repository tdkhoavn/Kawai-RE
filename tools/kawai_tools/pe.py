"""Minimal PE32 reader: sections, header fields and the resource tree."""
from __future__ import annotations

import struct
from dataclasses import dataclass
from typing import Iterator


class PEError(ValueError):
    pass


@dataclass(frozen=True)
class Section:
    name: str
    rva: int
    vsize: int
    raw_offset: int
    raw_size: int


@dataclass(frozen=True)
class Resource:
    type: int | str
    name: int | str
    lang: int
    rva: int
    size: int


class PE:
    def __init__(self, data: bytes):
        self.data = data
        if data[:2] != b"MZ":
            raise PEError("not an MZ executable")
        self.pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
        pe = self.pe_offset
        if data[pe:pe + 4] != b"PE\0\0":
            raise PEError("missing PE signature")
        section_count = struct.unpack_from("<H", data, pe + 6)[0]
        optional_size = struct.unpack_from("<H", data, pe + 20)[0]
        self.optional_offset = opt = pe + 24
        if struct.unpack_from("<H", data, opt)[0] != 0x10B:
            raise PEError("only PE32 is supported")
        self.entry_rva = struct.unpack_from("<I", data, opt + 16)[0]
        self.image_base = struct.unpack_from("<I", data, opt + 28)[0]
        self.image_size = struct.unpack_from("<I", data, opt + 56)[0]
        self.headers_size = struct.unpack_from("<I", data, opt + 60)[0]
        self.section_table = opt + optional_size
        self.sections = []
        for i in range(section_count):
            off = self.section_table + 40 * i
            name = data[off:off + 8].rstrip(b"\0").decode("latin1")
            vsize, rva, raw_size, raw_offset = struct.unpack_from("<IIII", data, off + 8)
            self.sections.append(Section(name, rva, vsize, raw_offset, raw_size))

    def directory(self, index: int) -> tuple[int, int]:
        """Return (rva, size) of a data directory entry."""
        return struct.unpack_from("<II", self.data, self.optional_offset + 96 + 8 * index)


def iter_resources(image: bytes, root: int) -> Iterator[Resource]:
    """Walk the resource tree of a *mapped* image whose directory is at RVA `root`."""

    def entries(rva: int):
        named, ids = struct.unpack_from("<HH", image, rva + 12)
        for i in range(named + ids):
            yield struct.unpack_from("<II", image, rva + 16 + 8 * i)

    def label(value: int) -> int | str:
        if not value & 0x80000000:
            return value
        off = root + (value & 0x7FFFFFFF)
        length = struct.unpack_from("<H", image, off)[0]
        return image[off + 2:off + 2 + 2 * length].decode("utf-16le")

    for type_id, type_off in entries(root):
        for name_id, name_off in entries(root + (type_off & 0x7FFFFFFF)):
            for lang, leaf in entries(root + (name_off & 0x7FFFFFFF)):
                rva, size = struct.unpack_from("<II", image, root + leaf)
                yield Resource(label(type_id), label(name_id), lang, rva, size)
