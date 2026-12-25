"""Phase 7: fail-fast validation of generated documentation."""
from __future__ import annotations

import json
import posixpath
import re
from collections import Counter
from pathlib import Path
from urllib.parse import unquote, urlparse

import yaml

try:
    from . import discovery as disc
    from .independent import coverage_differences, independent_functions
    from .pagegen import redact_sensitive
    from .descriptions import _safe_name
except ImportError:  # pragma: no cover
    import discovery as disc
    from independent import coverage_differences, independent_functions
    from pagegen import redact_sensitive
    from descriptions import _safe_name


_FENCE = re.compile(r"^\s*(`{3,})")
# A backslash-escaped opening bracket is literal source prose, not a Markdown
# link. Generated pages intentionally escape source comments with mdx_text().
_LINK = re.compile(r"(?<![!\\])\[[^\]]*\]\(([^)]+)\)")


def _outside_fences(text: str) -> str:
    output: list[str] = []
    fence: str | None = None
    for line in text.splitlines():
        match = _FENCE.match(line)
        if match:
            marker = match.group(1)
            if fence is None:
                fence = marker[0]
            elif marker[0] == fence:
                fence = None
            output.append("")
            continue
        output.append("" if fence else line)
    return "\n".join(output)


def _front_matter(text: str) -> dict:
    if not text.startswith("---\n"):
        return {}
    end = text.find("\n---\n", 4)
    if end < 0:
        return {}
    try:
        return yaml.safe_load(text[4:end]) or {}
    except Exception:
        return {}


def _route(value: str) -> str:
    return value.strip("/")


def _check_links(config: dict, root: Path, manifest: dict) -> tuple[list[str], set[str]]:
    errors: list[str] = []
    records = manifest.get("pages", [])
    routes = {_route(record["path"]) for record in records}
    routes.add("search")  # React page, linked from the navbar.
    referenced: set[str] = {"search", "index", "getting-started", "architecture", "a-z", "coverage"}
    base = "/" + config["base_url"].strip("/") + "/"
    site_url = config["site_url"].rstrip("/")
    for record in records:
        path = root / record["file"]
        if not path.exists():
            errors.append(f"missing page file: {record['file']}")
            continue
        text = _outside_fences(path.read_text(encoding="utf-8", errors="replace"))
        for match in _LINK.finditer(text):
            raw = match.group(1).strip().split()[0].strip("<>")
            if not raw or raw.startswith(("http://", "https://", "mailto:")):
                if raw.startswith(site_url):
                    pass  # own absolute URL is checked below
                else:
                    continue
            if raw.startswith(site_url):
                raw = raw[len(site_url):]
            raw = unquote(raw.split("#", 1)[0].split("?", 1)[0])
            if not raw:
                continue
            if raw.startswith(base):
                target = raw[len(base):]
            elif raw.startswith("/"):
                target = raw.lstrip("/")
                if target.startswith(config["base_url"].strip("/") + "/"):
                    target = target[len(config["base_url"].strip("/")) + 1:]
            else:
                target = posixpath.normpath(posixpath.join(posixpath.dirname(record["path"]), raw))
            target = _route(target)
            if not target:
                continue
            referenced.add(target)
            if target not in routes:
                errors.append(f"broken internal link in {record['path']}: {match.group(1)} -> {target}")
    # Every generated page should be reachable from an index, navbar, or another
    # page. The home page and the three index routes are explicit entry points.
    entry_points = {"index", "files", "modules", "search"}
    for route in sorted(routes - referenced - entry_points):
        errors.append(f"orphan generated route: {route}")
    return errors, referenced


def _check_metadata(root: Path, manifest: dict) -> list[str]:
    errors: list[str] = []
    records = manifest.get("pages", [])
    titles: dict[str, str] = {}
    descriptions: dict[str, str] = {}
    paths: dict[str, str] = {}
    for record in records:
        path = root / record["file"]
        if not path.exists():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        matter = _front_matter(text)
        for key in ("title", "description", "slug", "sidebar_label"):
            if not matter.get(key):
                errors.append(f"missing front matter {key}: {record['file']}")
        expected_slug = "/" if record["path"] == "index" else "/" + record["path"]
        if matter.get("slug") != expected_slug:
            errors.append(f"slug mismatch: {record['file']} ({matter.get('slug')} != {expected_slug})")
        title = matter.get("title", "")
        description = matter.get("description", "")
        if title in titles:
            errors.append(f"duplicate title: {title} ({titles[title]} and {record['file']})")
        titles[title] = record["file"]
        if description in descriptions:
            errors.append(f"duplicate description: {record['file']}")
        descriptions[description] = record["file"]
        if not 120 <= len(description) <= 160:
            errors.append(f"description length {len(description)} outside 120–160: {record['file']}")
        if record["path"] in paths:
            errors.append(f"duplicate route: {record['path']}")
        paths[record["path"]] = record["file"]
        headings = [line for line in _outside_fences(text).splitlines() if line.startswith("# ")]
        if len(headings) != 1:
            errors.append(f"expected one H1 in {record['file']}, found {len(headings)}")
    return errors


def _check_snippets(root: Path, manifest: dict) -> list[str]:
    errors: list[str] = []
    for snippet in manifest.get("snippets", []):
        path = root / snippet["file"]
        if not path.exists():
            errors.append(f"snippet source missing: {snippet['file']}")
            continue
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        start, end = snippet["context_start"], snippet["context_end"]
        if start < 1 or end > len(lines) or start > end:
            errors.append(f"snippet range invalid: {snippet['file']}:{snippet['line']}")
            continue
        context, _ = redact_sensitive("\n".join(lines[start - 1:end]))
        comment = "//" if snippet.get("language") in ("C", "C++") else ";"
        code = f"{comment} File: {snippet['file']}, line {snippet['line']}\n{context}"
        import hashlib
        actual = hashlib.sha256(code.encode("utf-8", "replace")).hexdigest()
        if actual != snippet["code_sha256"]:
            errors.append(f"snippet does not match source: {snippet['file']}:{snippet['line']} ({snippet['symbol_id']})")
    return errors


def _check_descriptions(config: dict, root: Path, manifest: dict) -> list[str]:
    errors: list[str] = []
    cache_dir = root / config["output"]["descriptions_dir"]
    caches: dict[str, dict] = {}
    for symbol in manifest.get("symbols", []):
        file = symbol["file"]
        if file not in caches:
            cache_file = cache_dir / (_safe_name(file) + ".json")
            try:
                caches[file] = json.loads(cache_file.read_text(encoding="utf-8")).get("symbols", {})
            except Exception:
                caches[file] = {}
        entry = caches[file].get(symbol["id"])
        if not entry:
            errors.append(f"missing description cache: {symbol['id']}")
        elif entry.get("source_hash") != symbol["source_hash"]:
            errors.append(f"stale description cache: {symbol['id']}")
        elif not entry.get("summary"):
            errors.append(f"empty description cache: {symbol['id']}")
    return errors


def _check_independent(config: dict, root: Path, manifest: dict) -> tuple[list[str], dict]:
    entries = disc.discover(root, config.get("source_dirs", ["."]), config.get("exclude", []))
    candidates, tools = independent_functions(root, entries)
    differences = coverage_differences(candidates, manifest.get("symbols", []))
    return differences, {"independent_definitions": len(candidates), "tools": tools}


def validate_generated(config: dict, root: Path, index=None, references=None,
                       manifest: dict | None = None) -> dict:
    if manifest is None:
        manifest_path = root / config["output"].get(
            "manifest_file", "tools/docgen/generated-manifest.json")
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    errors: list[str] = []
    errors.extend(_check_metadata(root, manifest))
    errors.extend(_check_snippets(root, manifest))
    errors.extend(_check_descriptions(config, root, manifest))
    link_errors, _ = _check_links(config, root, manifest)
    errors.extend(link_errors)
    independent_errors, independent_info = _check_independent(config, root, manifest)
    errors.extend(independent_errors)
    # Keep the process output bounded while retaining an accurate total.
    error_count = len(errors)
    python_recovery = bool(config.get("use_tree_sitter", True)
                           and independent_info["tools"].get("python_tree_sitter"))
    native_tools_note = (
        "Optional Python tree-sitter recovery is enabled for the main parser; "
        "independent validation uses the regex fallback. libclang is not integrated; "
        "ctags is not used for coverage."
        if python_recovery else
        "The main parser uses the lexical fallback (tree-sitter disabled or unavailable); "
        "independent validation uses the regex fallback. libclang is not integrated; "
        "ctags is not used for coverage."
    )
    result = {
        "status": "passed" if error_count == 0 else "failed",
        "error_count": error_count,
        "errors": errors[:80],
        "pages": len(manifest.get("pages", [])),
        "snippets_checked": len(manifest.get("snippets", [])),
        "descriptions_checked": len(manifest.get("symbols", [])),
        "independent": independent_info,
        "native_tools_note": native_tools_note,
        "manual_random_page_review": "not performed; programmatic source checks only",
    }
    return result


def validate_existing(config: dict, root: Path) -> dict:
    return validate_generated(config, root)
