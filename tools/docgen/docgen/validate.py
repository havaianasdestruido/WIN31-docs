"""Phase 7: validation. Fails (exit 1) when:

- a function found by an independent count has no page (tree-sitter and a
  separate ctags-style regex counter are both consulted when available);
- a usage snippet does not match the source at the stated path/line;
- a title, description or slug is missing or duplicated, or a description
  is outside 120–160 chars;
- an internal documentation link targets a slug that was not generated;
- a description entry is missing or stale (source hash mismatch).

Usage: ``python -m docgen.validate --config docgen.yaml``
       (reads tools/docgen/index.json produced by the generation run)
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

from .config import find_repo_root, load_config
from .util import read_lines

LINK_RE = re.compile(r"\]\((/(?:functions|files|modules)/[^)\s]+|/a-z-index|/architecture|/coverage|/getting-started|/)\)")
FENCE_RE = re.compile(r"^(`{3,})(\w*)\s*$")


def _independent_counts(root: Path, scoped_files: list[str], symbols: list[dict]) -> list[str]:
    """Second opinion on function-definition coverage, by (file, name)."""
    errors: list[str] = []
    documented = {(s["file"], s["name"].lower()) for s in symbols
                  if s["kind"] not in ("prototype", "lambda")}
    # tree-sitter recount
    try:
        from tree_sitter import Language, Parser
        import tree_sitter_c

        parser = Parser(Language(tree_sitter_c.language()))
        have_ts = True
    except Exception:
        have_ts = False
    ts_defs: dict[tuple, int] = {}
    if have_ts:
        for rel in scoped_files:
            if not rel.lower().endswith((".c", ".h")):
                continue
            src = (root / rel).read_bytes()
            tree = parser.parse(src)
            stack = [tree.root_node]
            while stack:
                node = stack.pop()
                if node.type == "function_definition":
                    # crude name: identifier just before first '(' in declarator text
                    text = src[node.start_byte:node.end_byte].decode("latin-1")
                    m = re.search(r"([A-Za-z_]\w*)\s*\(", text.split("{")[0])
                    if m:
                        key = (rel, m.group(1).lower())
                        ts_defs[key] = ts_defs.get(key, 0) + 1
                stack.extend(node.children)
    for (rel, name), count in sorted(ts_defs.items()):
        if (rel, name) not in documented:
            errors.append(f"tree-sitter recount: definition {name} in {rel} has no documented page")
    # ctags-style regex recount (independent of both parsers above)
    for rel in scoped_files:
        if not rel.lower().endswith((".c", ".h", ".cpp")):
            continue
        lines = read_lines(root / rel)
        for i, line in enumerate(lines):
            m = re.match(r"^[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:\{)?\s*$", line)
            if not m:
                continue
            name = m.group(1)
            if name in {"if", "for", "while", "switch", "return", "sizeof"}:
                continue
            nxt = lines[i + 1].strip() if i + 1 < len(lines) else ""
            if line.rstrip().endswith("{") or nxt == "{" or (")" in line and not line.rstrip().endswith(";")):
                # candidate definition line; verify a documented symbol starts nearby
                if not any(s["file"] == rel and s["name"].lower() == name.lower()
                           and abs(s["start_line"] - (i + 1)) <= 3 for s in symbols):
                    # allow K&R/multi-line; only flag exact-name files with known gaps is
                    # handled by tree-sitter above — record as soft error here too,
                    # but exclude obvious false positives (calls at line start with '{' next)
                    if re.match(r"^\s", line) is None:
                        errors.append(f"ctags-style recount: possible definition {name} at {rel}:{i + 1} has no page starting within 3 lines")
    return errors


def validate(root: Path, config_path: Path) -> tuple[bool, list[str], dict]:
    tool_dir = config_path.resolve().parent
    index_path = tool_dir / "index.json"
    errors: list[str] = []
    if not index_path.exists():
        return False, [f"index.json not found at {index_path} — run generation first"], {}
    index = json.loads(index_path.read_text(encoding="utf-8"))
    symbols = index["symbols"]
    cfg = load_config(config_path)
    docs_dir = root / cfg.get("docs_dir", "docs-site/docs")
    pages = sorted(docs_dir.rglob("*.md"))
    if not pages:
        return False, [f"no generated pages under {docs_dir}"], index

    titles, descriptions, slugs = {}, {}, {}
    known_slugs: set[str] = set()
    page_by_file: dict[str, Path] = {}
    for page_path in pages:
        text = page_path.read_text(encoding="utf-8")
        page_by_file[str(page_path)] = page_path
        fm_match = re.match(r"^---\n(.*?)\n---\n", text, re.S)
        if not fm_match:
            errors.append(f"{page_path.relative_to(root)}: missing front matter")
            continue
        fm = fm_match.group(1)

        def field(name):
            m = re.search(rf'^{name}:\s*"(.*)"\s*$', fm, re.M)
            if m:
                return m.group(1).replace('\\"', '"').replace("\\\\", "\\")
            m = re.search(rf"^{name}:\s*(.+)$", fm, re.M)
            return m.group(1).strip().strip('"') if m else ""

        title, desc, slug = field("title"), field("description"), field("slug")
        for label, value in (("title", title), ("description", desc), ("slug", slug)):
            if not value:
                errors.append(f"{page_path.relative_to(root)}: missing {label}")
        if title in titles:
            errors.append(f"duplicate title {title!r} in {page_path.relative_to(root)} and {titles[title]}")
        titles[title] = str(page_path.relative_to(root))
        if desc in descriptions:
            errors.append(f"duplicate description in {page_path.relative_to(root)} and {descriptions[desc]}")
        descriptions[desc] = str(page_path.relative_to(root))
        if not (120 <= len(desc) <= 160):
            errors.append(f"{page_path.relative_to(root)}: description length {len(desc)} outside 120-160")
        if slug in slugs:
            errors.append(f"duplicate slug {slug!r} in {page_path.relative_to(root)}")
        slugs[slug] = str(page_path.relative_to(root))
        if slug:
            known_slugs.add(slug)
    # documented symbol pages must exist by slug
    for sym in symbols:
        if sym["kind"] == "lambda":
            continue
        # prototypes merged into definition pages are recorded via merged flag
        if sym.get("merged_prototype"):
            continue
        slug = sym.get("page_slug", "")
        if slug and slug not in known_slugs:
            errors.append(f"symbol {sym['qualified_name']} ({sym['file']}:{sym['start_line']}) has no page for slug {slug}")

    # internal links
    for page_path in pages:
        text = page_path.read_text(encoding="utf-8")
        for m in LINK_RE.finditer(text):
            target = m.group(1).split("#")[0].rstrip("/")
            if target and target != "/" and target not in known_slugs and target not in {"/getting-started", "/"}:
                # links to curated pages resolve by file, not slug front matter alone
                rel_docs = target.lstrip("/")
                if not (docs_dir / f"{rel_docs}.md").exists() and not (docs_dir / rel_docs / "index.md").exists():
                    errors.append(f"{page_path.relative_to(root)}: broken internal link {target}")

    # snippets match source
    snippet_checked = 0
    for page_path in pages:
        if "functions" not in page_path.parts:
            continue
        lines = page_path.read_text(encoding="utf-8").splitlines()
        i = 0
        while i < len(lines):
            fm = FENCE_RE.match(lines[i])
            if not fm:
                i += 1
                continue
            fence = fm.group(1)
            block: list[str] = []
            j = i + 1
            while j < len(lines) and not lines[j].startswith(fence):
                block.append(lines[j])
                j += 1
            if block and re.match(r"^(//|;) File: (.+), line (\d+)\s*$", block[0]):
                m = re.match(r"^(//|;) File: (.+), line (\d+)\s*$", block[0])
                rel, stated = m.group(2), int(m.group(3))
                src_lines = read_lines(root / rel)
                snippet_body = block[1:]
                # snippet should appear contiguously starting within 3 lines of stated-2
                found = False
                for start in range(max(1, stated - 5), min(len(src_lines), stated + 3) + 1):
                    if src_lines[start - 1:start - 1 + len(snippet_body)] == snippet_body:
                        found = True
                        break
                snippet_checked += 1
                if not found:
                    errors.append(f"{page_path.relative_to(root)}: snippet for {rel} line {stated} does not match source")
            i = j + 1

    # descriptions present + fresh
    fresh = index.get("descriptions", {})
    for sym in symbols:
        entry = fresh.get(sym["id"])
        if not entry:
            errors.append(f"missing description for {sym['qualified_name']} ({sym['id']})")
        elif entry.get("source_hash") != sym.get("source_hash"):
            errors.append(f"stale description for {sym['qualified_name']} ({sym['id']})")

    scoped_files = index.get("scoped_files", [])
    errors.extend(_independent_counts(root, scoped_files, symbols))
    stats = {"pages": len(pages), "snippets_checked": snippet_checked,
             "known_slugs": len(known_slugs)}
    return (not errors), errors, {**index, **stats}


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(prog="docgen.validate")
    ap.add_argument("--config", default="docgen.yaml")
    args = ap.parse_args(argv)
    config_path = Path(args.config)
    if not config_path.is_absolute():
        config_path = Path.cwd() / config_path
    root = find_repo_root(config_path)
    ok, errors, _ = validate(root, config_path)
    for err in errors[:200]:
        print(f"ERROR: {err}")
    if len(errors) > 200:
        print(f"... and {len(errors) - 200} more errors")
    print("VALIDATION PASSED" if ok else f"VALIDATION FAILED ({len(errors)} errors)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
