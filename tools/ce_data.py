"""Combine the PilRC art and sound databases for Windows CE."""
from pathlib import Path
from struct import pack, unpack_from
import sys


def entries(path):
    data = path.read_bytes()
    count, = unpack_from(">H", data, 76)
    table = [unpack_from(">6sI", data, 78 + i * 10) for i in range(count)]
    stops = [offset for key, offset in table[1:]] + [len(data)]
    for (key, start), stop in zip(table, stops):
        if start >= stop or stop > len(data):
            raise ValueError(f"Bad resource offset in {path}")
        yield key, data[start:stop]


def combine(art, sprites, sounds, mottle, target):
    records = [item for path in (art, sprites, sounds) for item in entries(path)]
    records.append((pack(">4sH", b"Motl", 1000), mottle.read_bytes()))
    if len(set(key for key, data in records)) != len(records):
        raise ValueError("Duplicate resource")
    header = bytearray(art.read_bytes()[:76])
    header[:32] = b"Par386".ljust(32, b"\0")
    header.extend(pack(">H", len(records)))
    offset = 80 + 10 * len(records)
    for key, data in records:
        header.extend(pack(">6sI", key, offset))
        offset += len(data)
    target.write_bytes(header + b"\0\0" + b"".join(data for key, data in records))
    if list(entries(target)) != records:
        raise ValueError("Resource round trip failed")


if __name__ == "__main__":
    combine(*map(Path, sys.argv[1:]))
