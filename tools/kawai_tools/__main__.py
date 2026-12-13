from __future__ import annotations

import argparse
import dataclasses
import hashlib
import json
import sys
from pathlib import Path

from . import KNOWN_SHA256, disasm, ghidra, oracle, vb5
from .extract import extract
from .pe import PEError
from .unpack import UnpackError, unpack


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="kawai_tools", description="Study tools for D4s.exe v1.02")
    parser.add_argument("--force", action="store_true",
                        help="accept an input whose SHA-256 is not the known v1.02")
    commands = parser.add_subparsers(dest="command", required=True)
    for name, text in (("extract", "write images, sounds, music and tiles"),
                       ("analyze", "write an unpacked PE, Ghidra symbols and the VB structure")):
        sub = commands.add_parser(name, help=text)
        sub.add_argument("exe", type=Path)
        sub.add_argument("out_dir", type=Path)
    sub = commands.add_parser("golden", help="write reference answers for the Rewrite's tests (takes minutes)")
    sub.add_argument("exe", type=Path)
    sub.add_argument("out_file", type=Path)
    args = parser.parse_args(argv)

    try:
        raw = args.exe.read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        if digest != KNOWN_SHA256 and not args.force:
            print(f"error: {args.exe} is not D4s.exe v1.02 (sha256 {digest}); "
                  "use --force to try anyway", file=sys.stderr)
            return 2
        image = unpack(raw)
        project = vb5.parse(image)
        if args.command == "golden":
            args.out_file.write_text(oracle.golden(image, project), encoding="utf-8", newline="\n")
            return 0
        args.out_dir.mkdir(parents=True, exist_ok=True)
        if args.command == "extract":
            manifest = extract(raw, image, project, args.out_dir)
            print(f"{len(manifest['files'])} files written to {args.out_dir}")
        else:
            _analyze(raw, image, project, args.out_dir)
            print(f"analysis written to {args.out_dir}")
    except (OSError, PEError, UnpackError, vb5.VBError) as e:
        print(f"error: {e}", file=sys.stderr)
        return 1
    return 0


def _analyze(raw, image, project, out: Path) -> None:
    (out / "D4s.unpacked.exe").write_bytes(ghidra.rebuild_pe(raw, image, project))
    rows = ghidra.symbols(image, project)
    (out / "symbols.txt").write_text(
        "".join(f"{name} {addr:#x} {kind}\n" for name, addr, kind in rows), encoding="utf-8")
    (out / "vb.json").write_text(
        json.dumps(dataclasses.asdict(project), indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8")
    asm = out / "asm"
    asm.mkdir(exist_ok=True)
    for name, lines in disasm.listing(image, project).items():
        (asm / f"{name}.asm").write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    sys.exit(main())
