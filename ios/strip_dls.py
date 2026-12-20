"""Remove the names from a DLS file, because macOS refuses those in the gm.dls
of Windows. The instruments stay the same.

    python3 ios/strip_dls.py gm.dls windows.dls
"""
import struct
import sys


def chunks(data):
    at = 0
    while at + 8 <= len(data):
        tag, size = struct.unpack_from("<4sI", data, at)
        yield at, tag, data[at + 8:at + 8 + size]
        at += 8 + size + size % 2


def chunk(tag, body):
    return tag + struct.pack("<I", len(body)) + body + b"\0" * (len(body) % 2)


def strip(body, moved):
    """The content of a list without names. `moved` maps the old place of each
    wave to its new one."""
    kind, result = body[:4], b""
    for at, tag, content in chunks(body[4:]):
        if tag == b"LIST" and content[:4] == b"INFO":
            continue
        if kind == b"wvpl":
            moved[at] = len(result)
        result += chunk(tag, strip(content, moved) if tag == b"LIST" else content)
    return kind + result


def main(source, target):
    with open(source, "rb") as file:
        data = file.read()
    moved = {}
    body = strip(data[8:], moved)
    result = body[:4]
    for _, tag, content in chunks(body[4:]):
        if tag == b"ptbl":  # where each wave is
            header, count = struct.unpack_from("<II", content)
            places = struct.unpack_from(f"<{count}I", content, header)
            content = content[:header] + struct.pack(f"<{count}I", *(moved[p] for p in places))
        result += chunk(tag, content)
    with open(target, "wb") as file:
        file.write(chunk(b"RIFF", result))


if __name__ == "__main__":
    main(*sys.argv[1:])
