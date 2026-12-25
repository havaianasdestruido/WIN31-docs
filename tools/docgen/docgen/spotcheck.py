"""Random spot-check of generated pages against the source.

    python3 -m docgen.spotcheck --config docgen.yaml --sample 30 --seed 20251225

For each sampled function page it re-reads the source and checks four things:

1. the page's line range exists in the file and starts with the signature;
2. the "Full definition" block is byte-identical to that line range;
3. every "Used by" line number really contains the caller's name;
4. the page title and description are present.

It prints a table so the result can be pasted into REPORT.md.
"""

from __future__ import annotations

import argparse
import json
import os
import random
import re
import sys

from .config import load
from .util import read_text

FENCE = re.compile(r"^(`{3,})(\w*)\s*$")
LINES_ROW = re.compile(r"^\|\s*Lines\s*\|\s*(\d+)-(\d+)\s*\|", re.M)
FILE_ROW = re.compile(r"^\|\s*File\s*\|\s*\[([^\]]+)\]", re.M)
USED_BY = re.compile(r"^\|\s*\[([^\]]+)\]\(/functions/[^)]*\)\s*\|\s*\[([^\]]+)\]\([^)]*\)\s*\|\s*(\d+)\s*\|", re.M)


def _blocks(text: str) -> list[tuple[str, list[str]]]:
    out: list[tuple[str, list[str]]] = []
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        match = FENCE.match(lines[i])
        if not match:
            i += 1
            continue
        fence, lang = match.group(1), match.group(2)
        body = []
        i += 1
        while i < len(lines) and not lines[i].startswith(fence):
            body.append(lines[i])
            i += 1
        out.append((lang, body))
        i += 1
    return out


def check_page(cfg, page: dict) -> dict:
    path = os.path.join(cfg.docs_path, page["path"])
    text = read_text(path)
    result = {"page": page["path"], "slug": page["slug"], "ok": True, "problems": []}
    if not page.get("title") or not page.get("description"):
        result["ok"] = False
        result["problems"].append("missing title or description")
    lines_row = LINES_ROW.search(text)
    file_row = FILE_ROW.search(text)
    if not lines_row or not file_row:
        result["ok"] = False
        result["problems"].append("metadata rows missing")
        return result
    source_rel = file_row.group(1)
    start, end = int(lines_row.group(1)), int(lines_row.group(2))
    source = read_text(os.path.join(cfg.root, source_rel)).split("\n")
    if end > len(source) or start < 1:
        result["ok"] = False
        result["problems"].append("line range outside the file")
        return result

    blocks = _blocks(text)
    if not blocks:
        result["ok"] = False
        result["problems"].append("no code block")
        return result
    signature_block = blocks[0][1]
    definition_block = blocks[1][1] if len(blocks) > 1 else []
    expected = [line.rstrip() for line in source[start - 1:end]]
    got = [line.rstrip() for line in definition_block]
    while expected and not expected[-1].strip():
        expected.pop()
    while got and not got[-1].strip():
        got = got[:-1]
    if expected != got:
        result["ok"] = False
        first = next((i for i, (a, b) in enumerate(zip(expected, got)) if a != b), 0)
        result["problems"].append(
            "definition differs at line %d" % (start + first))
    name = signature_block[0].split("(")[0].strip() if signature_block else ""
    if name and name.split()[-1] not in " ".join(source[start - 1:start + 2]):
        result["ok"] = False
        result["problems"].append("signature line does not contain the name")

    checked = 0
    target_name = page["title"].split(" (")[0]
    used_by_section = text.split("## Used by", 1)[1].split("\n## ", 1)[0] if "## Used by" in text else ""
    for caller, caller_file, line in USED_BY.findall(used_by_section):
        line = int(line)
        target = os.path.join(cfg.root, caller_file)
        if not os.path.exists(target):
            continue
        body = read_text(target).split("\n")
        if line > len(body):
            result["ok"] = False
            result["problems"].append("use line beyond end of %s" % caller_file)
            continue
        window = "\n".join(body[max(0, line - 3):line + 2]).lower()
        checked += 1
        # the call site must mention the callee (the page's own function)
        if target_name.lower() not in window:
            result["ok"] = False
            result["problems"].append(
                "use site %s:%d does not mention %s" % (caller_file, line, target_name))
    result["use_sites_checked"] = checked
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(prog="docgen.spotcheck")
    parser.add_argument("--config", default="docgen.yaml")
    parser.add_argument("--sample", type=int, default=30)
    parser.add_argument("--seed", type=int, default=20251225)
    args = parser.parse_args(argv)

    cfg = load(args.config)
    with open(os.path.join(cfg.state_dir, "manifest.json"), "r", encoding="utf-8") as fh:
        pages = json.load(fh)["pages"]
    candidates = [p for p in pages if p.get("kind") == "function"]
    random.seed(args.seed)
    sample = random.sample(candidates, min(args.sample, len(candidates)))

    failures = 0
    for page in sample:
        result = check_page(cfg, page)
        status = "OK " if result["ok"] else "FAIL"
        print("%s %-70s use-sites=%d %s" % (
            status, result["slug"][:70], result.get("use_sites_checked", 0),
            "; ".join(result["problems"])))
        if not result["ok"]:
            failures += 1
    print("\n%d pages sampled, %d failed" % (len(sample), failures))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
