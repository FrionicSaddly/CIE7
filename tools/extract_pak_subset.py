import argparse
import os
import struct
import zlib
from pathlib import Path


def read_u4be(buf, off):
    return struct.unpack_from(">I", buf, off)[0], off + 4


def read_u4le(buf, off):
    return struct.unpack_from("<I", buf, off)[0], off + 4


def parse_entry(buf, off, base=""):
    entry_type = buf[off]
    name_len = buf[off + 1]
    off += 2
    name = buf[off:off + name_len].decode("utf-8")
    off += name_len
    path = f"{base}/{name}" if base else name

    if entry_type == 0:
        child_count, off = read_u4le(buf, off)
        entries = []
        for _ in range(child_count):
            child, off = parse_entry(buf, off, path)
            entries.extend(child)
        return entries, off

    if entry_type == 1:
        offset, off = read_u4le(buf, off)
        compressed_len, off = read_u4le(buf, off)
        original_len, off = read_u4le(buf, off)
        off += 4
        compression_type, off = read_u4be(buf, off)
        off += 4
        return [{
            "path": path.replace("\\", "/"),
            "offset": offset,
            "compressed_len": compressed_len,
            "original_len": original_len,
            "compression_type": compression_type,
        }], off

    raise ValueError(f"Unknown entry type {entry_type} at {off}")


def parse_pak(data):
    if data[:4] != b"FORM" or data[8:12] != b"PAC1":
        raise ValueError("Not a PAC1 FORM file")

    off = 12
    files = []
    while off < len(data):
        chunk_type = struct.unpack_from("<I", data, off)[0]
        off += 4
        length, off = read_u4be(data, off)
        body = data[off:off + length]
        off += length

        if chunk_type == 1162627398:  # FILE
            files, _ = parse_entry(body, 0)
            break

    return files


def decode_file(raw, entry):
    payload = raw[entry["offset"]:entry["offset"] + entry["compressed_len"]]
    compression = entry["compression_type"]
    if compression == 0:
        return payload
    if compression == 0x106:
        return zlib.decompress(payload[2:], -15)
    raise ValueError(f"Unknown compression type {compression:#x} for {entry['path']}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("pak")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--out")
    parser.add_argument("--file", action="append", default=[])
    parser.add_argument("--contains", action="append", default=[])
    args = parser.parse_args()

    pak_path = Path(args.pak)
    raw = pak_path.read_bytes()
    entries = parse_pak(raw)

    if args.list:
        for entry in entries:
            print(entry["path"])
        return

    selected = []
    requested = {item.replace("\\", "/") for item in args.file}
    contains = [item.replace("\\", "/").lower() for item in args.contains]

    for entry in entries:
        path_lower = entry["path"].lower()
        if entry["path"] in requested or any(token in path_lower for token in contains):
            selected.append(entry)

    if not selected:
        print("No matching files")
        return

    out_dir = Path(args.out or pak_path.with_suffix("").name)
    for entry in selected:
        target = out_dir / entry["path"]
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(decode_file(raw, entry))
        print(entry["path"])


if __name__ == "__main__":
    main()
