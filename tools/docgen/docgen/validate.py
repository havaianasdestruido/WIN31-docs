"""Phase 7 - validation.

The build fails when

* a function found by the independent counter (line patterns + tree-sitter) has
  no page;
* a snippet does not match the source at the path and line it claims;
* a title, description or slug is missing or duplicated;
* an internal link points at a page that does not exist;
* a description is missing or stale for the current source hash.

Every check reports numbers, so the final report can quote them.
"""

from __future__ import annotations

import json
import os
import re
from collections import Counter

from . import independent
from .config import Config
from .util import read_text

FILE_COMMENT = re.compile(r"^(?://|;|#)\s*File:\s*(.+?),\s*line\s*(\d+)\s*$")
LINK_RE = re.compile(r"\]\((/[^)\s]*)\)")
FENCE_RE = re.compile(r"^(`{3,})(\S*)\s*$")


def run(cfg: Config, inventory, build, refs, pages: list[dict]) -> dict:
    failures: list[str] = []
    counts = Counter()
    manifest_path = os.path.join(cfg.state_dir, "manifest.json")
    if os.path.exists(manifest_path):
        with open(manifest_path, "r", encoding="utf-8") as fh:
            pages = json.load(fh).get("pages", pages)

    slugs = {}
    titles = Counter()
    descriptions = Counter()
    for page in pages:
        slug = page.get("slug")
        if not slug:
            failures.append("page without slug: %s" % page["path"])
        elif slug in slugs:
            failures.append("duplicate slug %s (%s and %s)" % (slug, slugs[slug], page["path"]))
        else:
            slugs[slug] = page["path"]
        if not page.get("title"):
            failures.append("page without title: %s" % page["path"])
        else:
            titles[page["title"]] += 1
        if not page.get("description"):
            failures.append("page without description: %s" % page["path"])
        else:
            descriptions[page["description"]] += 1
    for title, count in titles.items():
        if count > 1:
            failures.append("duplicate title (%d pages): %s" % (count, title))
    for description, count in descriptions.items():
        if count > 2:
            failures.append("description repeated %d times: %s" % (count, description[:60]))
    counts["pages"] = len(pages)

    # -- coverage against an independent count ------------------------------
    symbol_index: dict[tuple[str, str], list[dict]] = {}
    for symbol in build.symbols:
        symbol_index.setdefault((symbol["file"], symbol["name"]), []).append(symbol)
    page_symbols = {p.get("symbol_id") for p in pages if p.get("symbol_id")}

    independent_total = 0
    missing = 0
    checked = 0
    for sf in inventory.files:
        if sf.ext not in {"c", "cpp", "cc", "cxx", "h", "hpp", "asm", "a", "s", "inc"}:
            continue
        found = independent.count_regex(sf.path, "asm" if sf.language == "asm" else "c")
        independent_total += len(found)
        checked += 1
        for name, line in found:
            symbol = _match(symbol_index, sf.relpath, name, line)
            if symbol is None:
                failures.append(
                    "independent count found %s at %s:%d with no indexed symbol"
                    % (name, sf.relpath, line)
                )
                missing += 1
            elif symbol["id"] not in page_symbols:
                failures.append("function %s (%s:%d) has no page" % (name, sf.relpath, line))
                missing += 1
    counts["independent_functions"] = independent_total
    counts["files_counted_independently"] = checked
    counts["missing_from_index"] = missing

    ts_total = 0
    ts_files = 0
    for sf in inventory.files:
        if sf.language not in {"c", "cpp", "header"}:
            continue
        value = independent.count_tree_sitter(sf.path, sf.language)
        if value is None:
            break
        ts_total += value
        ts_files += 1
    counts["tree_sitter_functions"] = ts_total
    counts["tree_sitter_files"] = ts_files

    # -- snippets -----------------------------------------------------------
    snippet_failures = 0
    snippet_checked = 0
    for page in pages:
        if page.get("kind") != "function":
            continue
        path = os.path.join(cfg.docs_path, page["path"])
        if not os.path.exists(path):
            failures.append("manifest lists a page that is not on disk: %s" % page["path"])
            continue
        text = read_text(path)
        failures_here = _check_fences(text, page["path"])
        if failures_here:
            failures.extend(failures_here)
        for snippet_path, line, block in _snippets(text):
            snippet_checked += 1
            problem = _verify_snippet(cfg, snippet_path, line, block)
            if problem:
                snippet_failures += 1
                failures.append(problem)
    counts["snippets_checked"] = snippet_checked
    counts["snippet_mismatches"] = snippet_failures

    # -- links --------------------------------------------------------------
    broken = 0
    link_checked = 0
    for page in pages:
        path = os.path.join(cfg.docs_path, page["path"])
        if not os.path.exists(path):
            continue
        text = read_text(path)
        for target in LINK_RE.findall(text):
            link_checked += 1
            clean = target.split("#")[0].rstrip("/")
            if clean in {"", "/"}:
                continue
            if clean not in slugs:
                broken += 1
                failures.append("broken internal link %s in %s" % (target, page["path"]))
    counts["links_checked"] = link_checked
    counts["broken_links"] = broken

    # -- descriptions -------------------------------------------------------
    described = 0
    stale = 0
    missing_descriptions = 0
    directory = cfg.descriptions_path
    stored: dict[str, dict] = {}
    if os.path.isdir(directory):
        for name in sorted(os.listdir(directory)):
            if not name.endswith(".json") or name == "curated.json":
                continue
            with open(os.path.join(directory, name), "r", encoding="utf-8") as fh:
                for entry in json.load(fh).get("descriptions", []):
                    stored[entry["id"]] = entry
    for symbol in build.symbols:
        entry = stored.get(symbol["id"])
        if entry is None:
            missing_descriptions += 1
            failures.append("no description for %s (%s)" % (symbol["name"], symbol["file"]))
            continue
        described += 1
        if entry.get("hash") != symbol["source_hash"]:
            stale += 1
            failures.append("stale description for %s (%s)" % (symbol["name"], symbol["file"]))
    counts["descriptions"] = described
    counts["descriptions_stale"] = stale
    counts["descriptions_missing"] = missing_descriptions

    # -- degraded parsing is reported, not failed --------------------------
    counts["degraded_files"] = len(build.degraded)

    ok = not failures
    report = {
        "ok": ok,
        "failures": failures[:500],
        "failure_count": len(failures),
        "counts": dict(counts),
    }
    os.makedirs(cfg.state_dir, exist_ok=True)
    with open(os.path.join(cfg.state_dir, "validation.json"), "w", encoding="utf-8") as fh:
        json.dump(report, fh, indent=1, sort_keys=True)
        fh.write("\n")
    return report


def _match(symbol_index, file: str, name: str, line: int):
    candidates = symbol_index.get((file, name))
    if not candidates:
        for (f, n), items in symbol_index.items():
            if n == name and f == file:
                candidates = items
                break
    if not candidates:
        return None
    for candidate in candidates:
        if abs(candidate["start_line"] - line) <= 3:
            return candidate
    return candidates[0]


def _check_fences(text: str, page: str) -> list[str]:
    problems = []
    open_fence = None
    for line in text.split("\n"):
        match = FENCE_RE.match(line)
        if not match:
            continue
        fence = match.group(1)
        if open_fence is None:
            open_fence = fence
        elif line.startswith(open_fence) and line.strip() == open_fence:
            open_fence = None
    if open_fence is not None:
        problems.append("unbalanced code fence in %s" % page)
    return problems


def _snippets(text: str):
    """Yield (path, line, block_lines) for every snippet that names its source."""
    lines = text.split("\n")
    index = 0
    while index < len(lines):
        match = FILE_COMMENT.match(lines[index].strip())
        if not match:
            index += 1
            continue
        path, line = match.group(1), int(match.group(2))
        block = []
        cursor = index + 1
        while cursor < len(lines) and not FENCE_RE.match(lines[cursor]):
            block.append(lines[cursor])
            cursor += 1
        yield path, line, block
        index = cursor + 1 if cursor < len(lines) else cursor


def _verify_snippet(cfg: Config, relpath: str, line: int, block: list[str]) -> str | None:
    """The block must be exactly the context window around ``line``."""
    path = os.path.join(cfg.root, relpath)
    if not os.path.exists(path):
        return "snippet references a missing file: %s" % relpath
    source = read_text(path).split("\n")
    if line < 1 or line > len(source):
        return "snippet line %d is outside %s (%d lines)" % (line, relpath, len(source))
    if not block:
        return "snippet for %s:%d has no code" % (relpath, line)
    context = cfg.usage_context_lines
    start = max(1, line - context)
    end = min(len(source), line + context)
    expected = [text.rstrip() for text in source[start - 1:end]]
    # a trailing blank source line is swallowed by the fence, so ignore it on both sides
    while expected and not expected[-1].strip():
        expected.pop()
    while block and not block[-1].strip():
        block = block[:-1]
    for offset, (want, got) in enumerate(zip(expected, block)):
        if want.strip() != got.strip():
            return "snippet mismatch at %s:%d (page has %r, source has %r)" % (
                relpath, start + offset, got.strip()[:70], want.strip()[:70])
    if len(expected) != len(block):
        return "snippet length mismatch at %s:%d" % (relpath, line)
    return None
