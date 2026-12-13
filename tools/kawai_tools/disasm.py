"""Annotated, condensed disassembly of the Original's methods.

Names runtime calls, API stubs, methods and object calls, and drops the
bounds and overflow checks the VB compiler emits around every access.
"""
from __future__ import annotations

import re
import struct

import capstone

from .ghidra import module_functions
from .unpack import Image
from .vb5 import Project

NOISE = {"__vbaGenerateBoundsError", "__vbaErrorOverflow", "__vbaFPException"}


VTABLE = 0x6F8  # offset of a form's first own method in its COM vtable


def _name_vcall(line: str, vtable: dict[str, str]) -> str:
    m = re.search(r"call \[e\w\w \+ (0x\w+)\]$", line)
    return f"{line}  ; {vtable[m[1]]}" if m and m[1] in vtable else line


def listing(image: Image, project: Project) -> dict[str, list[str]]:
    funcs = {m.address: f"{o.name}__{m.name or f'sub_{m.index:02d}'}"
             for o in project.objects for m in o.methods}
    funcs |= {a: f"{o}__{a:x}" for o, a in module_functions(image, project)}
    names = dict(funcs)
    names |= {m.slot: funcs[m.address] for o in project.objects for m in o.methods}
    names |= {d.stub: f"api_{d.function}" for d in project.declares}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    code = image.data

    for addr in range(0x401000 - image.base, project.header - image.base):
        if code[addr:addr + 2] == b"\xff\x25":  # jmp [iat]
            slot = struct.unpack_from("<I", code, addr + 2)[0]
            if slot in image.imports:
                names[image.base + addr] = image.imports[slot]

    starts = sorted(funcs)
    out = {}
    for start, end in zip(starts, starts[1:] + [project.code_end]):
        insns = list(md.disasm(code[start - image.base:end - image.base], start))
        owner = next(o for o in project.objects if funcs[start].startswith(o.name + "__"))
        vtable = {f"{VTABLE + 4 * m.index:#x}": funcs[m.address] for m in owner.methods}
        out[funcs[start]] = [_name_vcall(line, vtable) for line in _render(insns, image, names)]
    return out


def _render(insns, image: Image, names: dict[int, str]) -> list[str]:
    def mem(m):
        a = int(m[1], 16)
        if a in image.imports:
            return f"[{image.imports[a]}]"
        if 0x401000 <= a < 0x401640 and a % 4 == 0:
            f = struct.unpack_from("<f", image.data, a - image.base)[0]
            q = struct.unpack_from("<d", image.data, a - image.base)[0]
            return f"[{a:#x} f32={f:g} f64={q:g}]"
        return m[0]

    rows, regs = [], {}
    for x in insns:
        if x.mnemonic in ("int3", "nop"):
            continue
        op = re.sub(r"\[(0x4[0-9a-f]{5})\]", mem, x.op_str)
        op = op.replace("dword ptr ", "").replace("word ptr ", "w:")
        if x.mnemonic == "mov" and (m := re.fullmatch(r"(e\w\w), \[(\w+)\]", op)):
            if m[2] in image.imports.values():
                regs[m[1]] = m[2]
        elif x.mnemonic == "call" and op in regs:
            op = regs[op] + f" ({op})"
        elif x.mnemonic in ("call", "jmp") and re.fullmatch(r"0x[0-9a-f]+", op):
            op = names.get(int(op, 16), op)
        rows.append([x.address, x.mnemonic, op])

    # Remove `jcc over; call <noise>` pairs and jumps to shared error exits.
    noise_at = {r[0] for r in rows if r[1] == "call" and r[2].split(" ")[0].strip("[]") in NOISE}
    drop = set()
    for i, r in enumerate(rows):
        if r[0] in noise_at:
            drop.add(i)
            prev = rows[i - 1]
            after = rows[i + 1][0] if i + 1 < len(rows) else 0
            if prev[1][0] == "j" and prev[2] == hex(after):
                drop.add(i - 1)
                if i >= 2 and rows[i - 2][1] == "cmp":
                    drop.add(i - 2)
        elif r[1][0] == "j" and r[2].startswith("0x") and int(r[2], 16) in noise_at:
            drop.add(i)
    targets = {r[2] for i, r in enumerate(rows) if r[1][0] == "j" and i not in drop}
    out = []
    for i, (addr, mnem, op) in enumerate(rows):
        if i in drop:
            continue
        mark = ">" if hex(addr) in targets else " "
        out.append(f"{mark}{addr:x} {mnem} {op}".rstrip())
    return out
