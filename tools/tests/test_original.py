"""Checks against the Original. Set KAWAI_EXE to its path; skipped otherwise."""
import hashlib
import io
import os
import struct
from pathlib import Path

import pytest
from PIL import Image as Pillow

from kawai_tools import ghidra, vb5
from kawai_tools.extract import extract
from kawai_tools.oracle import Oracle, full_board, next_seed
from kawai_tools.pe import PE
from kawai_tools.unpack import unpack

EXE = os.environ.get("KAWAI_EXE")
pytestmark = pytest.mark.skipif(not EXE, reason="KAWAI_EXE is not set")


@pytest.fixture(scope="module")
def raw():
    return Path(EXE).read_bytes()


@pytest.fixture(scope="module")
def image(raw):
    return unpack(raw)


@pytest.fixture(scope="module")
def project(image):
    return vb5.parse(image)


def by_name(items, name):
    return next(i for i in items if i.name == name)


def test_unpack_reaches_vb_entry_point(image):
    assert image.oep == 0x401638
    assert "__vbaStrMove" in image.imports.values()


def test_project_structure(project):
    assert project.native
    assert [(o.name, o.method_count) for o in project.objects] == [
        ("Form_Main", 40), ("Mainbas", 12), ("Form_Table", 9),
        ("BasWave", 6), ("Form_Explain", 1), ("Form_Author", 1)]
    assert {d.function for d in project.declares} >= {"BitBlt", "mciSendStringA", "GetTickCount"}


def test_events_lead_to_named_methods(project):
    main = by_name(project.objects, "Form_Main")
    for control, method in (("Pic_Show", "Pic_Show_MouseDown"),
                            ("Timer_PlayMidi", "Timer_PlayMidi_Timer"),
                            ("Form", "Form_Load")):
        handlers = by_name(main.controls, control).handlers.values()
        assert method in {main.methods[i].name for i in handlers}


def test_all_methods_are_inside_the_code_range(project):
    for obj in project.objects:
        for m in obj.methods:
            assert project.code_start <= m.address < project.code_end


def test_module_functions_are_attributed(image, project):
    assert ghidra.module_functions(image, project) == [
        ("Mainbas", 0x4B3570), ("Mainbas", 0x4B3710), ("Mainbas", 0x4B38B0),
        ("BasWave", 0x4B5330), ("BasWave", 0x4B55A0)]


def test_extract(raw, image, project, tmp_path):
    manifest = extract(raw, image, project, tmp_path)
    paths = {f["path"] for f in manifest["files"]}
    count = lambda prefix: sum(p.startswith(prefix) for p in paths)
    assert (count("music/"), count("sounds/"), count("images/")) == (3, 6, 13)
    assert (count("tiles/"), count("faces/")) == (42, 12)
    assert {f"images/Form_Main.Pic_Level.{i}.jpg" for i in range(7)} <= paths
    for f in manifest["files"]:
        data = (tmp_path / f["path"]).read_bytes()
        assert hashlib.sha256(data).hexdigest() == f["sha256"]
        if f["path"].startswith("images/"):
            Pillow.open(io.BytesIO(data)).load()
        if f["path"].endswith(".wav"):
            assert struct.unpack_from("<I", data, 4)[0] + 8 <= len(data)


def test_rebuilt_pe(raw, image, project):
    pe = PE(ghidra.rebuild_pe(raw, image, project))
    assert pe.entry_rva == 0x1638
    assert pe.image_size == len(pe.data)
    desc = pe.directory(1)[0]
    lookup, _, _, name, iat = struct.unpack_from("<5I", pe.data, desc)
    assert pe.data[name:name + 12] == b"MSVBVM50.DLL"
    assert image.base + iat in image.imports


def test_oracle_shuffle_uses_the_runtime_fpu_precision(image, project):
    # Rounding Rnd * 143 to Single would turn 142.99999 into 143 here.
    def rounds_up(seed):
        product = next_seed(seed) / 2**24 * 143
        return int(struct.unpack("<f", struct.pack("<f", product))[0]) > int(product)

    seed = next(s for s in range(1 << 24) if rounds_up(s))
    oracle = Oracle(image, project)
    oracle.set_board(full_board())
    end = oracle.shuffle(seed)

    tiles, state = [c for c in full_board() if c[0]], seed
    for _ in range(80):
        for i in range(len(tiles)):
            state = next_seed(state)
            j = state * (len(tiles) - 1) >> 24
            tiles[i], tiles[j] = tiles[j], tiles[i]
    assert [c for c in oracle.get_board() if c[0]] == tiles
    assert end == state
