"""Unpack an ASPack-compressed PE32 by emulating its stub.

The Original is never run on the host: its stub runs inside Unicorn with the
few kernel32 functions it needs faked here. See docs/adr/0004.
"""
from __future__ import annotations

import struct
from dataclasses import dataclass

from unicorn import UC_ARCH_X86, UC_HOOK_CODE, UC_MODE_32, Uc, UcError
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from .pe import PE

PAGE = 0x1000
STACK_BASE, STACK_SIZE = 0x00100000, 0x100000
HEAP_BASE, HEAP_SIZE = 0x10000000, 0x4000000
THUNK_BASE, THUNK_SIZE = 0x70000000, 0x10000
FAKE_MODULE = 0x7C800000
MAX_INSTRUCTIONS = 500_000_000


class UnpackError(RuntimeError):
    pass


@dataclass(frozen=True)
class Image:
    """A memory image as it is at the original entry point (OEP)."""

    base: int
    data: bytes
    oep: int
    imports: dict[int, str]  # IAT slot address -> imported name
    resource_rva: int


def _align(n: int) -> int:
    return (n + PAGE - 1) & ~(PAGE - 1)


class _Emulator:
    def __init__(self, raw: bytes):
        self.pe = pe = PE(raw)
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.base = pe.image_base
        self.size = _align(pe.image_size)
        uc.mem_map(self.base, self.size)
        uc.mem_write(self.base, raw[:pe.headers_size])
        for s in pe.sections:
            uc.mem_write(self.base + s.rva, raw[s.raw_offset:s.raw_offset + s.raw_size])
        uc.mem_map(STACK_BASE, STACK_SIZE)
        uc.mem_map(HEAP_BASE, HEAP_SIZE)
        uc.mem_map(THUNK_BASE, THUNK_SIZE)
        self.heap_next = HEAP_BASE
        self.thunks: dict[int, str] = {}
        self.thunk_by_name: dict[str, int] = {}
        self.oep: int | None = None
        self.failure: str | None = None
        self._resolve_stub_imports()

    def u32(self, addr: int) -> int:
        return struct.unpack("<I", self.uc.mem_read(addr, 4))[0]

    def cstr(self, addr: int) -> str:
        out = bytearray()
        while (c := self.uc.mem_read(addr, 1)[0]) != 0:
            out.append(c)
            addr += 1
        return out.decode("latin1")

    def thunk(self, name: str) -> int:
        if name not in self.thunk_by_name:
            addr = THUNK_BASE + 0x10 * (len(self.thunks) + 1)
            if addr >= THUNK_BASE + THUNK_SIZE:
                raise UnpackError("too many imports")
            self.thunks[addr] = name
            self.thunk_by_name[name] = addr
        return self.thunk_by_name[name]

    def _resolve_stub_imports(self) -> None:
        desc = self.base + self.pe.directory(1)[0]
        while True:
            lookup, _, _, name_rva, iat = struct.unpack("<IIIII", self.uc.mem_read(desc, 20))
            if name_rva == 0:
                return
            src = self.base + (lookup or iat)
            dst = self.base + iat
            while (v := self.u32(src)) != 0:
                name = f"#{v & 0xFFFF}" if v & 0x80000000 else self.cstr(self.base + v + 2)
                self.uc.mem_write(dst, struct.pack("<I", self.thunk(name)))
                src += 4
                dst += 4
            desc += 20

    def _arg(self, n: int) -> int:
        return self.u32(self.uc.reg_read(UC_X86_REG_ESP) + 4 + 4 * n)

    def _ret(self, value: int, argc: int) -> None:
        """Return from a stdcall function taking `argc` arguments."""
        esp = self.uc.reg_read(UC_X86_REG_ESP)
        target = self.u32(esp)
        self.uc.reg_write(UC_X86_REG_EAX, value & 0xFFFFFFFF)
        self.uc.reg_write(UC_X86_REG_ESP, esp + 4 + 4 * argc)
        self.uc.reg_write(UC_X86_REG_EIP, target)

    def _api(self, name: str) -> None:
        if name == "GetModuleHandleA":
            self._ret(self.base if self._arg(0) == 0 else FAKE_MODULE, 1)
        elif name == "LoadLibraryA":
            self._ret(FAKE_MODULE, 1)
        elif name == "GetProcAddress":
            p = self._arg(1)
            self._ret(self.thunk(self.cstr(p) if p > 0xFFFF else f"#{p}"), 2)
        elif name == "VirtualAlloc":
            addr = self.heap_next
            self.heap_next += _align(self._arg(1)) + PAGE
            if self.heap_next > HEAP_BASE + HEAP_SIZE:
                raise UnpackError("stub asked for too much memory")
            self._ret(addr, 4)
        elif name == "VirtualFree":
            self._ret(1, 3)
        elif name == "VirtualProtect":
            if self._arg(3):
                self.uc.mem_write(self._arg(3), struct.pack("<I", 4))
            self._ret(1, 4)
        else:
            raise UnpackError(f"stub called unexpected API {name}")

    def _on_api(self, uc, addr, _size, _user) -> None:
        # Exceptions do not propagate through Unicorn, so record them.
        try:
            if addr not in self.thunks:
                raise UnpackError(f"jump to unknown thunk {addr:#x}")
            self._api(self.thunks[addr])
        except (UnpackError, UcError) as e:
            self.failure = str(e)
            uc.emu_stop()

    def _on_text(self, uc, addr, _size, _user) -> None:
        # The stub briefly runs a `ret` inside .text. A VB program really
        # starts with `push <VB header>`.
        if uc.mem_read(addr, 1)[0] == 0x68:
            self.oep = addr
            uc.emu_stop()

    def run(self) -> Image:
        uc = self.uc
        # Hooking every instruction would take about a minute.
        text = self.pe.sections[0]
        uc.hook_add(UC_HOOK_CODE, self._on_api, begin=THUNK_BASE, end=THUNK_BASE + THUNK_SIZE - 1)
        uc.hook_add(UC_HOOK_CODE, self._on_text, begin=self.base + text.rva,
                    end=self.base + text.rva + text.vsize - 1)
        uc.reg_write(UC_X86_REG_ESP, STACK_BASE + STACK_SIZE - PAGE)
        try:
            uc.emu_start(self.base + self.pe.entry_rva, 0xFFFFFFFF, count=MAX_INSTRUCTIONS)
        except UcError as e:
            self.failure = f"{e} at {uc.reg_read(UC_X86_REG_EIP):#x}"
        if self.failure:
            raise UnpackError(self.failure)
        if self.oep is None:
            raise UnpackError("the original entry point was never reached")
        data = bytes(uc.mem_read(self.base, self.size))
        return Image(self.base, data, self.oep, self._imports(data), self.pe.directory(2)[0])

    def _imports(self, data: bytes) -> dict[int, str]:
        """Find the rebuilt IAT: every .idata dword holding one of our thunks."""
        idata = next((s for s in self.pe.sections if s.name == ".idata"), None)
        if idata is None:
            return {}
        end = min(idata.rva + idata.vsize, len(data) - 3)
        return {
            self.base + rva: self.thunks[v]
            for rva in range(idata.rva, end, 4)
            if (v := struct.unpack_from("<I", data, rva)[0]) in self.thunks
        }


def unpack(raw: bytes) -> Image:
    return _Emulator(raw).run()
