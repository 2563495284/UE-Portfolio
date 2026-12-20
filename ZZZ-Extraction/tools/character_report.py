#!/usr/bin/env python3
"""Report blocks and related assets for selected Animator model names."""

from __future__ import annotations

import argparse
import collections
import gzip
import json
import os


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("catalog_gz")
    ap.add_argument("--block-dir")
    ap.add_argument("--models", nargs="+", required=True)
    ap.add_argument("--tokens", nargs="*", default=[])
    args = ap.parse_args()
    targets = set(args.models)
    rows = []
    by_src = collections.defaultdict(list)
    with gzip.open(args.catalog_gz, "rt", encoding="utf-8") as fh:
        for line in fh:
            x = json.loads(line)
            rows.append(x)
            by_src[x["source"]].append(x)
    for name, token in zip(args.models, args.tokens or [m.split("_")[ -2] for m in args.models]):
        print(f"\n### {name} (token={token})")
        src_counts = collections.Counter(x["source"] for x in rows if x["type"] == "Animator" and x["name"] == name)
        for src, _ in src_counts.most_common():
            r = by_src[src]
            matched = [x for x in r if token.lower() in x["name"].lower()]
            mb = os.path.getsize(os.path.join(args.block_dir, src)) / 1048576 if args.block_dir else 0
            types = dict(collections.Counter(x["type"] for x in matched))
            sample_names = [x["name"] for x in matched if x["type"] in ("Mesh", "Texture2D")][:8]
            print(f" {src} blockMB={mb:.1f} entries={len(r)} tokenAssets={len(matched)} types={types} names={sample_names}")


if __name__ == "__main__":
    main()
