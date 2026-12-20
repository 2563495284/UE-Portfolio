#!/usr/bin/env python3
"""Inspect and augment AnimeStudio CABMap .bin files without touching game data.

The map is written by AssetsHelper.DumpCABMap with BinaryWriter:
  string baseFolder, int32 count, then for each bundle:
  string cab, string relativePath, int64 offset, int32 depCount, string[depCount].
BinaryWriter strings use a 7-bit encoded UTF-8 byte-length prefix.
"""

from __future__ import annotations

import argparse
import json
import os
import struct
from collections import Counter, defaultdict


class MapReader:
    def __init__(self, path: str) -> None:
        self.f = open(path, "rb")

    def read_exact(self, n: int) -> bytes:
        b = self.f.read(n)
        if len(b) != n:
            raise EOFError
        return b

    def string(self) -> str:
        length = 0
        shift = 0
        while True:
            b = self.read_exact(1)[0]
            length |= (b & 0x7F) << shift
            if not (b & 0x80):
                break
            shift += 7
        return self.read_exact(length).decode("utf-8")

    def i32(self) -> int:
        return struct.unpack("<i", self.read_exact(4))[0]

    def i64(self) -> int:
        return struct.unpack("<q", self.read_exact(8))[0]

    def close(self) -> None:
        self.f.close()


def enc_string(s: str) -> bytes:
    payload = s.encode("utf-8")
    n = len(payload)
    prefix = bytearray()
    while n >= 0x80:
        prefix.append((n & 0x7F) | 0x80)
        n >>= 7
    prefix.append(n)
    return bytes(prefix) + payload


def read_map(path: str):
    r = MapReader(path)
    base = r.string()
    count = r.i32()
    entries = []
    for _ in range(count):
        cab = r.string()
        rel = r.string()
        offset = r.i64()
        deps = [r.string() for _ in range(r.i32())]
        entries.append((cab, rel, offset, deps))
    trailing = r.f.read(1)
    r.close()
    if trailing:
        raise ValueError("unexpected trailing bytes")
    return base, entries


def write_map(path: str, base: str, entries) -> None:
    with open(path, "wb") as f:
        f.write(enc_string(base))
        f.write(struct.pack("<i", len(entries)))
        for cab, rel, offset, deps in entries:
            f.write(enc_string(cab))
            f.write(enc_string(rel))
            f.write(struct.pack("<q", offset))
            f.write(struct.pack("<i", len(deps)))
            for dep in deps:
                f.write(enc_string(dep))


def main() -> int:
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("inspect")
    p.add_argument("map")
    p.add_argument("--paths", nargs="*", default=[])
    p.add_argument("--limit", type=int, default=20)
    p = sub.add_parser("augment")
    p.add_argument("map")
    p.add_argument("--output", required=True)
    p.add_argument("--link", action="append", default=[], metavar="MAIN_BLOCK=DEP_BLOCK[,DEP_BLOCK...]")
    args = ap.parse_args()

    base, entries = read_map(args.map)
    if args.cmd == "inspect":
        print(json.dumps({"base": base, "entries": len(entries), "unique_cabs": len({e[0] for e in entries})}))
        by_path = defaultdict(list)
        for cab, rel, offset, deps in entries:
            by_path[os.path.basename(rel)].append((cab, offset, len(deps)))
        for path in args.paths:
            rows = by_path.get(path, [])
            print(path, len(rows), json.dumps(rows[:args.limit]))
        return 0

    if os.path.exists(args.output):
        raise SystemExit(f"refusing to overwrite {args.output}")
    by_path = defaultdict(list)
    by_cab = defaultdict(list)
    for idx, (cab, rel, offset, deps) in enumerate(entries):
        by_path[os.path.basename(rel)].append(idx)
        by_cab[cab].append(idx)
    added = 0
    for spec in args.link:
        main, deps_csv = spec.split("=", 1)
        dep_paths = deps_csv.split(",")
        main_idxs = by_path[os.path.basename(main)]
        if not main_idxs:
            raise SystemExit(f"main block not in CABMap: {main}")
        extra_cabs = []
        for dp in dep_paths:
            idxs = by_path[os.path.basename(dp)]
            if not idxs:
                raise SystemExit(f"dependency block not in CABMap: {dp}")
            extra_cabs.extend(entries[i][0] for i in idxs)
        for i in main_idxs:
            cab, rel, offset, deps = entries[i]
            for ec in extra_cabs:
                if ec not in deps:
                    deps.append(ec)
                    added += 1
    write_map(args.output, base, entries)
    print(json.dumps({"output": args.output, "entries": len(entries), "dependencies_added": added, "bytes": os.path.getsize(args.output)}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
