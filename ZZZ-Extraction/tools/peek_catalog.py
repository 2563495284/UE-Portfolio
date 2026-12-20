#!/usr/bin/env python3
"""Summarize an AnimeStudio AssetMap XML without loading the whole file."""

from __future__ import annotations

import argparse
import collections
import json
import os
import xml.etree.ElementTree as ET


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("xml")
    parser.add_argument("--out")
    parser.add_argument("--samples", type=int, default=12)
    args = parser.parse_args()

    counts: collections.Counter[str] = collections.Counter()
    sources: collections.Counter[str] = collections.Counter()
    examples: dict[str, list[str]] = collections.defaultdict(list)
    total = 0
    parse_error = None
    try:
        for event, elem in ET.iterparse(args.xml, events=("end",)):
            if elem.tag != "Asset":
                continue
            name = (elem.findtext("Name") or "").strip()
            type_name = (elem.findtext("Type") or "").strip()
            source = (elem.findtext("Source") or "").strip()
            total += 1
            counts[type_name] += 1
            sources[os.path.basename(source)] += 1
            if len(examples[type_name]) < args.samples:
                examples[type_name].append(name)
            elem.clear()
    except ET.ParseError as exc:
        parse_error = str(exc)

    result = {
        "xml": os.path.abspath(args.xml),
        "bytes_at_read": os.path.getsize(args.xml),
        "partial": parse_error is not None,
        "parse_error": parse_error,
        "assets_seen": total,
        "source_blocks_seen": len(sources),
        "types": dict(counts.most_common()),
        "examples": examples,
    }
    text = json.dumps(result, ensure_ascii=False, indent=2)
    if args.out:
        with open(args.out, "w", encoding="utf-8") as f:
            f.write(text)
    else:
        print(text)


if __name__ == "__main__":
    main()
