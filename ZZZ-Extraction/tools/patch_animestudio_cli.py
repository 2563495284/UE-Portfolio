#!/usr/bin/env python3
"""Patch a private AnimeStudio.CLI copy so --map_op CABMap+Load loads the map.

The shipped 1.1.0 CLI has the two branches inverted in Program.Run:
when both CABMap and Load flags are present it rebuilds the map instead of
loading it.  That prevents it from ever enabling ResolveDependencies for an
export.  This changes the single conditional branch from brfalse.s to
brtrue.s.  It must be run against a copy, never the installed original.
"""

from __future__ import annotations

import argparse
import hashlib
import struct
from pathlib import Path


EXPECTED_SHA256 = "fa7a6954355f4b4d1cf0bd1907deefdb04475dc0b4b4bd7d9394958cabe5954d"
PROGRAM_RUN_RVA = 16444
BRANCH_IL_OFFSET = 0x04C2


def pe_rva_to_offset(data: bytes, rva: int) -> int:
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError("not a PE image")
    machine, section_count, _, _, _, opt_size, _ = struct.unpack_from("<HHIIIHH", data, pe + 4)
    opt = pe + 24
    if struct.unpack_from("<H", data, opt)[0] != 0x20B:
        raise ValueError("expected PE32+")
    sections = opt + opt_size
    for index in range(section_count):
        off = sections + index * 40
        virtual_size, virtual_address, raw_size, raw_ptr = struct.unpack_from("<IIII", data, off + 8)
        extent = max(virtual_size, raw_size)
        if virtual_address <= rva < virtual_address + extent:
            result = raw_ptr + (rva - virtual_address)
            if result >= len(data):
                raise ValueError("RVA points outside file")
            return result
    raise ValueError(f"RVA {rva:#x} is not mapped by a PE section")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("dll", type=Path)
    ap.add_argument("--apply", action="store_true")
    args = ap.parse_args()
    path = args.dll.resolve()
    if "AppData" in str(path):
        raise SystemExit("Refusing to modify the installed AnimeStudio copy")
    data = bytearray(path.read_bytes())
    digest = hashlib.sha256(data).hexdigest()
    if digest == EXPECTED_SHA256:
        header_size = 12  # fat method header, as reported by Mono.Cecil for this build
        file_offset = pe_rva_to_offset(data, PROGRAM_RUN_RVA + header_size + BRANCH_IL_OFFSET)
        if data[file_offset] != 0x2C:
            raise SystemExit(f"expected brfalse.s at {file_offset:#x}, found {data[file_offset]:#x}")
        # Sanity check the preceding call opcode (HasFlag) five bytes earlier.
        if data[file_offset - 5] != 0x28 or data[file_offset - 11] != 0x17:
            raise SystemExit("unexpected surrounding IL bytes")
        print(f"original: sha256={digest} branch@file{file_offset:#x}=brfalse.s")
        if args.apply:
            data[file_offset] = 0x2D
            path.write_bytes(data)
            print(f"patched: sha256={hashlib.sha256(data).hexdigest()} branch=brtrue.s")
        else:
            print("dry run only; pass --apply to patch the private copy")
    elif digest == "20dad18880b032ed10222d20b20048fd87bd18db5732e9004f98372259da7ab6":
        print("private copy is already patched")
    else:
        raise SystemExit(f"unexpected CLI digest: {digest}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
