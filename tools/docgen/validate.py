"""Phase 7: validation of generated pages and their relationship to the source.

The validator deliberately reports checks which could not be run (for example ctags or Lighthouse) instead of
turning an unavailable tool into a false success.
"""
from __future__ import annotations

import json
import os
import random
import re
from collections import Counter, defaultdict
from typing import Dict, List, Optional, Sequence, Tuple

import yaml

from .config import Config
from .inventory import classify
from .parse_c import SourceView, mask_c_text, regex_function_candidates
from .symbols import FUNCTION_KINDS, LANG_ASM, FileInfo, Symbol
from .util import decode_source


def _read_json(path: str, default):
    try:
        with open(path, "r", encoding="utf-8") as fh:
            return json.load(fh)
    except Exception:
        return default


def _front_matter(path: str) -> dict:
    with open(path, "r", encoding="utf-8") as fh:
        text = fh.read()
    m = re.match(r"^---\s*\n(.*?)\n---\s*\n", text, re.S)
    if not m:
        return {}
    try:
        return yaml.safe_load(m.group(1)) or {}
    except Exception:
        return {}


def _source_lines(cfg: Config, path: str) -> List[str]:
    try:
        with open(os.path.join(cfg.root, path), "rb") as fh:
            return decode_source(fh.read())[0].split("\n")
    except Exception:
        return []


def _route_set(pages: Sequence[dict]) -> set:
    routes = set()
    for p in pages:
        route = p.get("route", "")
        routes.add(route.rstrip("/") or "/")
        routes.add((route.rstrip("/") or "/") + "/")
    return routes


def _without_fenced_code(text: str) -> str:
    """Remove fenced code in linear time, preserving all prose lines."""
    output = []
    fence_char = ""
    fence_length = 0
    for line in text.splitlines(keepends=True):
        if fence_char:
            stripped = line.strip()
            if stripped and set(stripped) == {fence_char} and len(stripped) >= fence_length:
                fence_char = ""
                fence_length = 0
            continue
        match = re.match(r"^[ \t]*(`{3,}|~{3,})", line)
        if match:
            marker = match.group(1)
            fence_char = marker[0]
            fence_length = len(marker)
            continue
        output.append(line)
    return "".join(output)


def _check_internal_links(cfg: Config, pages: Sequence[dict], site_dir: str) -> Tuple[List[str], List[str]]:
    errors: List[str] = []
    warnings: List[str] = []
    routes = _route_set(pages)
    # Dedicated pages and static assets which are not docs-plugin routes.
    routes.update({"/search", "/search/", "/sitemap.xml", "/robots.txt", "/reference-data.json",
                   "/img/social.svg", "/img/favicon.svg"})
    link_re = re.compile(r"(?<!!)\[[^\]]*\]\(([^)]+)\)|href=[\"']([^\"']+)[\"']")
    for page in pages:
        path = os.path.join(site_dir, page.get("path", ""))
        try:
            with open(path, "r", encoding="utf-8") as fh:
                text = fh.read()
        except Exception as exc:
            errors.append("cannot read page %s: %s" % (page.get("path"), exc))
            continue
        # Markdown link syntax inside fenced source is not a site link.  In particular,
        # C++ lambdas contain the valid source tokens `[](...)`, which otherwise look like
        # an empty-link-text Markdown destination to this scanner.
        searchable = _without_fenced_code(text)
        for match in link_re.finditer(searchable):
            target = match.group(1) or match.group(2) or ""
            if target.startswith("pathname://"):
                target = target[len("pathname://"):]
            target = target.split("#", 1)[0].strip()
            if not target or target.startswith(("http://", "https://", "mailto:", "data:", "#")):
                continue
            if not target.startswith("/"):
                # Relative links are resolved against the page route.
                base = page.get("route", "/").rstrip("/")
                target = (base + "/" + target).replace("//", "/")
                if not target.startswith("/"):
                    target = "/" + target
            if target.startswith(cfg.base_url.rstrip("/") + "/"):
                target = target[len(cfg.base_url.rstrip("/")):]
            target = target.rstrip("/") or "/"
            if target not in routes and target + "/" not in routes:
                errors.append("broken internal link in %s -> %s" % (page.get("path"), target))
    return errors, warnings


def _independent_c_candidates(cfg: Config, file_infos: Sequence[FileInfo]) -> Tuple[List[dict], List[str]]:
    candidates: List[dict] = []
    errors: List[str] = []
    for fi in file_infos:
        role, _ = classify(fi.path)
        if role not in ("c-source", "c-header"):
            continue
        try:
            with open(os.path.join(cfg.root, fi.path), "rb") as fh:
                raw = decode_source(fh.read())[0]
            masked = mask_c_text(raw)
            view = SourceView(raw, masked)
            for c in regex_function_candidates(view):
                candidates.append({"file": fi.path, "name": c["name"], "line": c["line"], "body_offset": c["body_offset"]})
        except Exception as exc:
            errors.append("independent scan failed for %s: %s" % (fi.path, exc))
    return candidates, errors


def validate(cfg: Config, symbols: Sequence[Symbol], file_infos: Sequence[FileInfo], xref: dict,
             report: dict, write: bool = True) -> dict:
    errors: List[str] = []
    warnings: List[str] = []
    pages = _read_json(os.path.join(cfg.out_dir_abs, "pages.json"), [])
    descriptions = _read_json(os.path.join(cfg.out_dir_abs, "descriptions.json"), {}).get("descriptions", {})
    site_dir = cfg.docs_site_abs
    if not pages:
        errors.append("pages.json is missing or empty; generate pages before validation")
    by_symbol: Dict[str, List[dict]] = defaultdict(list)
    for p in pages:
        if p.get("symbol_id"):
            by_symbol[p["symbol_id"]].append(p)
    expected = [s for s in symbols if s.kind in FUNCTION_KINDS]
    for s in expected:
        if len(by_symbol.get(s.id, [])) != 1:
            errors.append("function coverage: %s has %d pages (expected 1)" % (s.id, len(by_symbol.get(s.id, []))))
        desc = descriptions.get(s.id)
        if not desc or not desc.get("summary") or not desc.get("details"):
            errors.append("description missing for %s" % s.id)
    # Metadata and front matter checks use the files themselves, not just the generator's sidecar metadata.
    titles: Dict[str, str] = {}
    descriptions_seen: Dict[str, str] = {}
    slugs: Dict[str, str] = {}
    for p in pages:
        path = os.path.join(site_dir, p.get("path", ""))
        fm = _front_matter(path)
        for key in ("title", "description", "slug", "sidebar_label", "keywords"):
            if key not in fm or fm[key] in (None, ""):
                errors.append("front matter %s missing %s" % (p.get("path"), key))
        title = str(fm.get("title", ""))
        description = str(fm.get("description", ""))
        slug = str(fm.get("slug", ""))
        if title:
            if title in titles:
                errors.append("duplicate title %r in %s and %s" % (title, titles[title], p.get("path")))
            titles[title] = p.get("path", "")
            if len(title) > 80:
                warnings.append("title longer than 80 characters: %s" % p.get("path"))
        if description:
            if not 120 <= len(description) <= 160:
                errors.append("description length %d outside 120..160 in %s" % (len(description), p.get("path")))
            if description in descriptions_seen:
                errors.append("duplicate description in %s and %s" % (descriptions_seen[description], p.get("path")))
            descriptions_seen[description] = p.get("path", "")
        if slug:
            if slug in slugs:
                errors.append("duplicate slug %s in %s and %s" % (slug, slugs[slug], p.get("path")))
            slugs[slug] = p.get("path", "")
        if fm.get("slug", "") != p.get("slug", ""):
            warnings.append("front matter slug differs from pages.json in %s" % p.get("path"))
    # Snippet fidelity: each recorded code block is compared byte-for-character with the decoded source lines.
    # Many use sites share a file; cache decoded lines instead of rereading the tree for every snippet.
    source_cache: Dict[str, List[str]] = {}
    snippet_count = 0
    for p in pages:
        for snippet in p.get("snippets", []) or []:
            snippet_count += 1
            path = snippet.get("source_file", "")
            first = int(snippet.get("first_line", 0))
            expected_line = int(snippet.get("source_line", 0))
            code = snippet.get("code", "")
            if path not in source_cache:
                source_cache[path] = _source_lines(cfg, path)
            lines = source_cache[path]
            code_lines = code.split("\n")
            if first < 1 or first + len(code_lines) - 1 > len(lines):
                errors.append("snippet range outside source in %s: %s:%d" % (p.get("path"), path, first))
                continue
            actual = "\n".join(lines[first - 1:first - 1 + len(code_lines)])
            if actual != code:
                errors.append("snippet does not match source in %s at %s:%d" % (p.get("path"), path, first))
            if not first <= expected_line <= first + len(code_lines) - 1:
                errors.append("snippet does not contain stated use line in %s at %s:%d" % (p.get("path"), path, expected_line))
    link_errors, link_warnings = _check_internal_links(cfg, pages, site_dir)
    errors.extend(link_errors)
    warnings.extend(link_warnings)
    # Independent lexical count. ctags is not installed in the execution environment; this is reported, not hidden.
    candidates, scan_errors = _independent_c_candidates(cfg, file_infos)
    errors.extend(scan_errors)
    indexed_locations: Dict[Tuple[str, str], List[int]] = defaultdict(list)
    for s in expected:
        if s.language != LANG_ASM:
            indexed_locations[(s.file, s.name)].append(s.line)
    missing_independent = []
    for c in candidates:
        # The scanner reports the name's line; tree-sitter can include a return type on the preceding line.
        lines = indexed_locations.get((c["file"], c["name"]), [])
        if not any(abs(c["line"] - line) <= 1 for line in lines):
            missing_independent.append(c)
    if missing_independent:
        # These are failures only when the scanner found a complete definition body; ambiguous lexical candidates
        # are retained as warnings for manual inspection rather than silently ignored.
        for c in missing_independent:
            errors.append("independent function count has no page: %s:%d %s" % (c["file"], c["line"], c["name"]))
    # Stale authored descriptions are errors because the acceptance criterion requires fresh descriptions.
    for item in report.get("descriptions", {}).get("stale", []) if isinstance(report.get("descriptions"), dict) else []:
        errors.append("stale authored description: %s" % item.get("id"))
    for item in report.get("descriptions", {}).get("parse_errors", []) if isinstance(report.get("descriptions"), dict) else []:
        errors.append("authored description parse error: %s" % item)
    # Deterministic 30-page source spot check. This is an automated check, not represented as manual review.
    rng = random.Random(0)
    function_pages = [p for p in pages if p.get("symbol_id")]
    sample = rng.sample(function_pages, min(30, len(function_pages)))
    spot = []
    for p in sample:
        sym = next((s for s in expected if s.id == p.get("symbol_id")), None)
        path = os.path.join(site_dir, p.get("path", ""))
        try:
            with open(path, "r", encoding="utf-8") as fh:
                text = fh.read()
        except Exception:
            text = ""
        ok = bool(sym and text.count("\n# ") + (1 if text.startswith("# ") else 0) >= 1 and sym.name in text)
        if sym and sym.definition and sym.definition not in text:
            ok = False
        spot.append({"route": p.get("route"), "symbol_id": p.get("symbol_id"), "passed": ok})
        if not ok:
            errors.append("random source spot check failed for %s" % p.get("route"))
    # The bounded HTML representation must not become the only copy of the
    # reference graph.  Verify the static, complete target-use data as well.
    reference_path = os.path.join(site_dir, "static", "reference-data.json")
    reference_uses = 0
    reference_unresolved = 0
    if not os.path.isfile(reference_path):
        errors.append("complete reference data is missing: static/reference-data.json")
    else:
        try:
            with open(reference_path, encoding="utf-8") as fh:
                reference_data = json.load(fh)
            reference_uses = sum(len(v) for v in reference_data.get("uses_by_target", {}).values())
            reference_unresolved = len(reference_data.get("unresolved", []))
            expected_uses = xref.get("stats", {}).get("uses", 0)
            expected_unresolved = xref.get("stats", {}).get("unresolved_direct_references", 0)
            if reference_uses != expected_uses:
                errors.append("reference data use count %d does not match xref %d" % (reference_uses, expected_uses))
            if reference_unresolved != expected_unresolved:
                errors.append("reference data unresolved count %d does not match xref %d" %
                              (reference_unresolved, expected_unresolved))
        except Exception as exc:
            errors.append("cannot read complete reference data: %s" % exc)
    degraded = [f.path for f in file_infos if f.degraded]
    result = {
        "passed": not errors,
        "errors": sorted(set(errors)),
        "warnings": sorted(set(warnings)),
        "stats": {
            "expected_function_pages": len(expected),
            "actual_function_pages": sum(1 for p in pages if p.get("symbol_id")),
            "pages": len(pages),
            "snippets_checked": snippet_count,
            "independent_c_candidates": len(candidates),
            "independent_missing": len(missing_independent),
            "confirmed_references": xref.get("stats", {}).get("confirmed_uses", 0),
            "possible_references": xref.get("stats", {}).get("possible_uses", 0),
            "degraded_files": len(degraded),
            "reference_data_uses": reference_uses,
            "reference_data_unresolved": reference_unresolved,
            "random_pages_checked": len(spot),
        },
        "degraded_files": sorted(degraded),
        "ctags": {"available": False, "note": "ctags is not installed; tree-sitter plus the independent lexical scanner were used"},
        "lighthouse": report.get("lighthouse", {"measured": False, "note": "No browser/Lighthouse measurement was run"}),
        "random_spot_check": spot,
        "internal_link_errors": link_errors,
    }
    if write:
        os.makedirs(cfg.out_dir_abs, exist_ok=True)
        with open(os.path.join(cfg.out_dir_abs, "validation.json"), "w", encoding="utf-8", newline="\n") as fh:
            json.dump(result, fh, ensure_ascii=False, sort_keys=True, indent=1)
            fh.write("\n")
    return result


def main(cfg: Config) -> int:
    symbols = [Symbol.from_dict(x) for x in _read_json(os.path.join(cfg.out_dir_abs, "symbols.json"), [])]
    files = [FileInfo.from_dict(x) for x in _read_json(os.path.join(cfg.out_dir_abs, "files.json"), [])]
    xref = _read_json(os.path.join(cfg.out_dir_abs, "xref.json"), {})
    report = _read_json(os.path.join(cfg.out_dir_abs, "report.json"), {})
    result = validate(cfg, symbols, files, xref, report)
    print(json.dumps({"passed": result["passed"], "errors": len(result["errors"]), "warnings": len(result["warnings"]),
                      "stats": result["stats"]}, indent=2, sort_keys=True))
    for error in result["errors"][:100]:
        print("ERROR:", error)
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", default="docgen.yaml")
    args = parser.parse_args()
    raise SystemExit(main(__import__("docgen.config", fromlist=["load_config"]).load_config(args.config)))
