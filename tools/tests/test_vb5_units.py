"""Checks that need no original file."""
import pytest

from kawai_tools.__main__ import main
from kawai_tools.pe import PE, PEError
from kawai_tools.vb5 import _picture_owner


def test_rejects_non_pe():
    with pytest.raises(PEError):
        PE(b"hello" * 100)


def test_unknown_input_is_refused(tmp_path, capsys):
    other = tmp_path / "other.exe"
    other.write_bytes(b"MZ")
    assert main(["extract", str(other), str(tmp_path / "out")]) == 2
    assert not (tmp_path / "out").exists()


NAMES = {2: "Pic_Title", 3: "Pic_Level"}


def test_picture_owner_of_single_control():
    assert _picture_owner(b"\xff\x03\0\0\0\0\x02\x09\0Pic_Title\0\0\x01", NAMES) == ("Pic_Title", None)


def test_picture_owner_of_array_member():
    props = b"\x02\x09\0Pic_Title\0" + b"\0\x80\x03\x06\0\x09\0Pic_Level\0\0"
    assert _picture_owner(props, NAMES) == ("Pic_Level", 6)


def test_picture_owner_of_form():
    assert _picture_owner(b"\x0d\x01\0", NAMES) is None
