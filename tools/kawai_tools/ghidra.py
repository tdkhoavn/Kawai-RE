"""Produce Ghidra inputs: an unpacked PE and a symbol list."""
from __future__ import annotations

import re
import struct

from .pe import PE
from .unpack import Image
from .vb5 import Project

PAGE = 0x1000


def rebuild_pe(raw: bytes, image: Image, project: Project) -> bytes:
    """Turn the memory image back into a PE with a valid entry point and imports.

    Raw layout equals virtual layout. Imports are rebuilt in a new section,
    because the packer wiped the original descriptors.
    """
    pe = PE(raw)
    out = bytearray(image.data)
    rva = len(out)
    section = _import_section(image, project, rva)
    size = (len(section) + PAGE - 1) & ~(PAGE - 1)
    out += section.ljust(size, b"\0")

    opt = pe.optional_offset
    put = lambda off, *v: struct.pack_into(f"<{len(v)}I", out, off, *v)
    for i, s in enumerate(pe.sections):
        span = (s.vsize + PAGE - 1) & ~(PAGE - 1)
        put(pe.section_table + 40 * i + 8, span, s.rva, span, s.rva)
    new = pe.section_table + 40 * len(pe.sections)
    if new + 40 > pe.headers_size:
        raise ValueError("no room for another section header")
    out[new:new + 40] = struct.pack(
        "<8sIIIIIIHHI", b".kimport", size, rva, size, rva, 0, 0, 0, 0, 0xC0000040)
    struct.pack_into("<H", out, pe.pe_offset + 6, len(pe.sections) + 1)
    put(opt + 16, image.oep - image.base)
    put(opt + 36, PAGE)  # file alignment
    put(opt + 56, len(out))
    put(opt + 64, 0)  # checksum
    for i in range(16):
        if i != 2:  # keep only the resource directory
            put(opt + 96 + 8 * i, 0, 0)
    put(opt + 96 + 8, rva, 40)
    return bytes(out)


def _import_section(image: Image, project: Project, rva: int) -> bytes:
    """One descriptor per run of adjacent IAT slots; all belong to the VB runtime."""
    slots = sorted(image.imports)
    runs: list[list[int]] = []
    for s in slots:
        if runs and s == runs[-1][-1] + 4:
            runs[-1].append(s)
        else:
            runs.append([s])
    body = bytearray(20 * (len(runs) + 1))

    def append(data: bytes) -> int:
        at = rva + len(body)
        body.extend(data + b"\0" * (len(data) % 2))
        return at

    dll = append(project.runtime_dll.encode("ascii") + b"\0")
    for i, run in enumerate(runs):
        lookup = []
        for s in run:
            name = image.imports[s]
            lookup.append(0x80000000 | int(name[1:]) if name[0] == "#"
                          else append(b"\0\0" + name.encode("ascii") + b"\0"))
        table = append(struct.pack(f"<{len(lookup) + 1}I", *lookup, 0))
        struct.pack_into("<5I", body, 20 * i, table, 0, 0, dll, run[0] - image.base)
    return bytes(body)


def module_functions(image: Image, project: Project) -> list[tuple[str, int]]:
    """Locate module procedures, which have no dispatch table.

    The compiler emits code in object order, so a function lying between two
    forms belongs to the module declared between them.
    """
    known = {m.address for o in project.objects for m in o.methods}
    start = project.code_start - image.base
    code = image.data[start:project.code_end - image.base]
    found = []
    for m in re.finditer(rb"\x55\x8b\xec", code):
        addr = project.code_start + m.start()
        if addr in known or addr % 16:
            continue
        owner = project.objects[0].name
        for i, obj in enumerate(project.objects):
            if obj.methods and max(x.address for x in obj.methods) < addr:
                nxt = project.objects[i + 1] if i + 1 < len(project.objects) else obj
                owner = nxt.name if nxt.is_module else obj.name
        found.append((owner, addr))
    return found


def symbols(image: Image, project: Project) -> list[tuple[str, int, str]]:
    """(name, address, 'f' or 'l') rows for Ghidra's ImportSymbolsScript.py."""
    rows = [("VB_Header", project.header, "l"), ("VB_EntryPoint", image.oep, "f")]
    rows += [(f"api_{d.function}", d.stub, "f") for d in project.declares]
    for obj in project.objects:
        for m in obj.methods:
            rows.append((f"{obj.name}__{m.name or f'sub_{m.index:02d}'}", m.address, "f"))
        if obj.form_data:
            rows.append((f"{obj.name}__FormData", obj.form_data[0], "l"))
        for p in obj.images:
            suffix = "" if p.array_index is None else f"_{p.array_index}"
            rows.append((f"img_{obj.name}_{p.owner}{suffix}", p.address, "l"))
    rows += [(f"{owner}__{addr:x}", addr, "f") for owner, addr in module_functions(image, project)]
    return sorted(rows, key=lambda row: row[1])
