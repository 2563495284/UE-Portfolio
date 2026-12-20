#!/usr/bin/env python3
"""Collect searchable asset facts from a (possibly partial) AnimeStudio XML map."""

from __future__ import annotations

import argparse
import collections
import gzip
import json
import os
import re
import xml.etree.ElementTree as ET


KEEP = {
    "GameObject",
    "Mesh",
    "Texture2D",
    "Animator",
    "AnimationClip",
    "Material",
    "Sprite",
    "TextAsset",
    "Shader",
    "Font",
}


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("xml")
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--pattern", default=r"Avatar|Role|Agent|_Model|Character")
    args = ap.parse_args()
    os.makedirs(args.out_dir, exist_ok=True)
    path_out = os.path.join(args.out_dir, "catalog_relevant.jsonl.gz")
    counts = collections.Counter()
    unique = collections.defaultdict(set)
    sources = set()
    matched = collections.defaultdict(list)
    rx = re.compile(args.pattern, re.I)
    total = 0
    parse_error = None
    try:
        with gzip.open(path_out, "wt", encoding="utf-8", compresslevel=3) as gz:
            for event, elem in ET.iterparse(args.xml, events=("end",)):
                if elem.tag != "Asset":
                    continue
                type_name = (elem.findtext("Type") or "").strip()
                name = (elem.findtext("Name") or "").strip()
                total += 1
                counts[type_name] += 1
                if type_name not in KEEP:
                    elem.clear()
                    continue
                rec = {
                    "name": name,
                    "type": type_name,
                    "container": (elem.findtext("Container") or "").strip(),
                    "path_id": (elem.findtext("PathID") or "").strip(),
                    "source": os.path.basename((elem.findtext("Source") or "").strip()),
                }
                gz.write(json.dumps(rec, ensure_ascii=False) + "\n")
                unique[type_name].add(name)
                sources.add(rec["source"])
                if rx.search(name) and len(matched[type_name]) < 120:
                    matched[type_name].append(name)
                elem.clear()
    except ET.ParseError as exc:
        parse_error = str(exc)

    summary = {
        "partial": parse_error is not None,
        "parse_error": parse_error,
        "total_scanned": total,
        "counts": dict(counts),
        "unique_names": {k: len(v) for k, v in unique.items()},
        "blocks_with_relevant_assets": len(sources),
        "pattern": args.pattern,
        "matched_samples": matched,
        "common_animator_names": collections.Counter(
            line for line in ()
        ).most_common(0),
    }
    # Most frequent names by selected type are easier to inspect from the gz dump;
    # keep the summary compact and deterministic.
    with open(os.path.join(args.out_dir, "catalog_survey.json"), "w", encoding="utf-8") as f:
        json.dump(summary, f, ensure_ascii=False, indent=2)
    print(json.dumps({k: v for k, v in summary.items() if k != "matched_samples"}, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
