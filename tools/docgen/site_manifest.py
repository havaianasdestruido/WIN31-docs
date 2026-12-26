#!/usr/bin/env python3
"""Write a deterministic, streaming SHA-256 manifest for a static site."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from typing import Optional, Sequence


def file_hash(path: str) -> str:
    digest = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def make_manifest(root: str) -> dict:
    root = os.path.abspath(root)
    files = []
    tree = hashlib.sha256()
    total_bytes = 0
    for directory, dirs, names in os.walk(root):
        dirs.sort()
        for name in sorted(names):
            path = os.path.join(directory, name)
            if not os.path.isfile(path):
                continue
            relative = os.path.relpath(path, root).replace(os.sep, "/")
            digest = file_hash(path)
            size = os.path.getsize(path)
            files.append({"path": relative, "bytes": size, "sha256": digest})
            total_bytes += size
            tree.update((relative + "\0" + digest + "\n").encode("utf-8"))
    files.sort(key=lambda item: item["path"])
    return {"algorithm": "sha256", "file_count": len(files),
            "total_bytes": total_bytes, "tree_sha256": tree.hexdigest(), "files": files}


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True)
    parser.add_argument("--output", required=True)
    args = parser.parse_args(argv)
    manifest = make_manifest(args.root)
    os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
    with open(args.output, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(manifest, fh, ensure_ascii=False, sort_keys=True, indent=1)
        fh.write("\n")
    print(json.dumps({k: v for k, v in manifest.items() if k != "files"}, indent=2, sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
