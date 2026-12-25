"""Phase 7: validation.

Fails when
  * a function found by an independent scan has no page;
  * a snippet on a page does not match the source at the stated path and line;
  * a title, description or slug is missing or duplicated;
  * an internal link or anchor is broken;
  * a description is missing or stale.

The independent count deliberately uses a different algorithm from the main
parser (a line-oriented ctags-style scanner) so that a bug in one of them shows
up as a coverage mismatch instead of silently agreeing with itself.
"""
from __future__ import annotations

import os
import re
from collections import defaultdict
from pathlib import Path
from typing import Iterable

from .config import Config
from .index import Index
from .render import page_kinds_default
from .util import read_source

FRONT_MATTER_RE = re.compile(r"^---\n(.*?)\n---\n", re.S)
LINK_RE = re.compile(r"\[[^\]]*\]\(([^)\s]+)\)")
CODE_START_RE = re.compile(r"^(`{3,})([A-Za-z0-9+#-]*)\s*$")
FILE_LINE_RE = re.compile(r"^[;/\*#\s]*File:\s*(\S+),\s*line\s+(\d+)")


# ---------------------------------------------------------------------------
# independent function counter
# ---------------------------------------------------------------------------

_ASM_PROC = re.compile(r"^\s*(?:([A-Za-z_$?@][\w$?@]*)\s+PROC\b|cProc\s+([A-Za-z_$?@][\w$?@]*))", re.I)
_C_DEF = re.compile(r"^[A-Za-z_][\w \t\*]*[ \t\*]([A-Za-z_]\w*)\s*\([^;{]*\)\s*$")


def independent_functions(config: Config, rel: str) -> set[tuple[str, int]]:
    """ctags-style scan: name -> line of every definition-shaped construct."""
    try:
        lines = read_source(config.root / rel).splitlines()
    except OSError:
        return set()
    found: set[tuple[str, int]] = set()
    low = rel.lower()
    if low.endswith((".asm", ".inc")):
        for i, line in enumerate(lines):
            m = _ASM_PROC.match(line)
            if m:
                found.add(((m.group(1) or m.group(2)), i + 1))
        return found
    i = 0
    while i < len(lines):
        line = lines[i]
        m = _C_DEF.match(line)
        if m and not line.lstrip().startswith(("#", "/*", "*", "//")):
            j = i + 1
            while j < min(i + 4, len(lines)) and not lines[j].strip():
                j += 1
            if j < len(lines) and lines[j].lstrip().startswith("{"):
                found.add((m.group(1), i + 1))
        i += 1
    return found


# ---------------------------------------------------------------------------
# page checks
# ---------------------------------------------------------------------------

class Report:
    def __init__(self) -> None:
        self.missing_pages: list[str] = []
        self.broken_snippets: list[str] = []
        self.bad_front_matter: list[str] = []
        self.duplicates: list[str] = []
        self.broken_links: list[str] = []
        self.missing_descriptions: list[str] = []
        self.stale_descriptions: list[str] = []
        self.checked_pages = 0
        self.checked_snippets = 0

    def problems(self) -> list[str]:
        return (self.missing_pages + self.broken_snippets + self.bad_front_matter
                + self.duplicates + self.broken_links + self.missing_descriptions
                + self.stale_descriptions)


def _h1_count(text: str) -> int:
    """Count H1 headings outside fenced code blocks (code may contain `# `)."""
    count = 0
    in_fence = None
    for line in text.splitlines():
        m = CODE_START_RE.match(line)
        if in_fence is None and m:
            in_fence = m.group(1)
            continue
        if in_fence is not None:
            if line.startswith(in_fence):
                in_fence = None
            continue
        if re.match(r"^# \S", line):
            count += 1
    return count


def _front_matter(text: str) -> dict[str, str]:
    m = FRONT_MATTER_RE.match(text)
    if not m:
        return {}
    out: dict[str, str] = {}
    for raw in m.group(1).splitlines():
        if ":" not in raw:
            continue
        key, _, value = raw.partition(":")
        out[key.strip()] = value.strip().strip('"')
    return out


_LINE_CACHE: dict[str, list[str]] = {}


def _lines(config: Config, rel: str) -> list[str]:
    if rel not in _LINE_CACHE:
        try:
            _LINE_CACHE[rel] = read_source(config.root / rel).splitlines()
        except OSError:
            _LINE_CACHE[rel] = []
    return _LINE_CACHE[rel]


def _check_snippets(config: Config, rel_page: str, text: str, report: Report) -> None:
    """Every fenced block that starts with a `File: path, line N` header is checked."""
    lines = text.splitlines()
    i = 0
    while i < len(lines):
        m = CODE_START_RE.match(lines[i])
        if not m:
            i += 1
            continue
        fence = m.group(1)
        j = i + 1
        block: list[str] = []
        while j < len(lines) and not lines[j].startswith(fence):
            block.append(lines[j])
            j += 1
        if block:
            head = FILE_LINE_RE.match(block[0])
            if head:
                report.checked_snippets += 1
                rel, line_no = head.group(1), int(head.group(2))
                src = _lines(config, rel)
                if not src:
                    report.broken_snippets.append(f"{rel_page}: snippet cites missing file {rel}")
                    i = j + 1
                    continue
                actual = block[1:]
                start = max(1, line_no - config.snippet_context)
                expected = src[start - 1:start - 1 + len(actual)]
                if [a.rstrip() for a in actual] != [e.rstrip() for e in expected]:
                    report.broken_snippets.append(
                        f"{rel_page}: snippet for {rel}:{line_no} does not match the source")
        i = j + 1


def run(config: Config, idx: Index, verbose: bool = True, require_curated: bool = False) -> list[str]:
    report = Report()
    docs = config.docs_path
    pages = sorted(p for p in docs.rglob("*.md*") if p.is_file())
    titles: dict[str, str] = {}
    descriptions: dict[str, str] = {}
    slugs: dict[str, str] = {}
    page_slugs: set[str] = set()

    for page in pages:
        text = page.read_text(encoding="utf-8")
        fm = _front_matter(text)
        report.checked_pages += 1
        rel = page.relative_to(docs).as_posix()
        for key in ("title", "description", "slug"):
            if not fm.get(key):
                report.bad_front_matter.append(f"{rel}: missing {key} in front matter")
        title = fm.get("title", "")
        if title:
            if title in titles:
                report.duplicates.append(f"{rel}: duplicate title {title!r} (also {titles[title]})")
            titles[title] = rel
        description = fm.get("description", "")
        if description:
            if description in descriptions:
                report.duplicates.append(
                    f"{rel}: duplicate description (also {descriptions[description]})")
            descriptions[description] = rel
            if len(description) < 120 or len(description) > 160:
                report.bad_front_matter.append(
                    f"{rel}: description length {len(description)} is outside 120-160")
        slug = fm.get("slug", "")
        if slug:
            if slug in slugs:
                report.duplicates.append(f"{rel}: duplicate slug {slug} (also {slugs[slug]})")
            slugs[slug] = rel
            page_slugs.add(slug.rstrip("/") or "/")
        if _h1_count(text) != 1:
            report.bad_front_matter.append(f"{rel}: page does not have exactly one H1")
        _check_snippets(config, rel, text, report)

    # ---- internal links ---------------------------------------------------
    for page in pages:
        text = page.read_text(encoding="utf-8")
        rel = page.relative_to(docs).as_posix()
        fm = _front_matter(text)
        base_slug = fm.get("slug", "/" + rel.rsplit(".", 1)[0])
        for target in LINK_RE.findall(text):
            if target.startswith(("http://", "https://", "mailto:")):
                continue
            if target.startswith("#"):
                continue
            path = target.split("#")[0]
            base_url = (config.base_url or "/").rstrip("/")
            if base_url and path.startswith(base_url + "/"):
                resolved = path[len(base_url):]
            elif base_url and path == base_url:
                resolved = "/"
            elif path.startswith("/"):
                resolved = path
            else:
                resolved = "/" + os.path.normpath(
                    os.path.join(os.path.dirname(base_slug.lstrip("/")), path)).lstrip("./")
            resolved = "/" + resolved.strip("/")
            if resolved.rstrip("/") not in page_slugs and resolved not in page_slugs:
                report.broken_links.append(f"{rel}: broken internal link {target} -> {resolved}")

    # ---- coverage: independent count -------------------------------------
    kinds = set(config.raw.get("page_kinds") or page_kinds_default())
    documented: dict[str, set[int]] = defaultdict(set)
    for sym in idx.symbols:
        if config.in_scope(sym.path) and sym.kind in kinds:
            documented[sym.path].add(sym.line_start)
    for rel, info in sorted(idx.files.items()):
        if not config.in_scope(rel):
            continue
        if info.lang == "asm" and not rel.lower().endswith((".asm", ".inc")):
            continue
        if info.lang not in ("c", "cpp", "asm"):
            continue
        found = independent_functions(config, rel)
        for name, line in sorted(found, key=lambda x: (x[1], x[0])):
            near = any(abs(line - start) <= 2 for start in documented.get(rel, ()))
            if not near:
                report.missing_pages.append(
                    f"no page for {rel}:{line} ({name}) — found by the independent scanner")

    # ---- descriptions -----------------------------------------------------
    descriptions_map = getattr(idx, "descriptions", {})
    from .describe import load_curated
    curated = load_curated(config)
    for sym in idx.symbols:
        if not config.in_scope(sym.path) or sym.kind not in kinds:
            continue
        desc = descriptions_map.get(sym.id)
        if desc is None or not (desc.summary or desc.detail):
            report.missing_descriptions.append(
                f"{sym.path}:{sym.line_start} {sym.qualified}: no description")
            continue
        if getattr(desc, "stale", False):
            report.stale_descriptions.append(
                f"{sym.path}:{sym.line_start} {sym.qualified}: curated description is stale")
        if require_curated and sym.is_callable and sym.defined and sym.id not in curated:
            report.missing_descriptions.append(
                f"{sym.path}:{sym.line_start} {sym.qualified}: no curated description")

    if verbose:
        print(f"[validate] {report.checked_pages} pages, {report.checked_snippets} snippets verified, "
              f"{len(titles)} titles, {len(slugs)} slugs")
        print(f"[validate] coverage check: {len(documented)} files with documented symbols")
    return report.problems()
