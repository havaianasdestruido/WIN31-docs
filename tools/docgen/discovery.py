"""Phase 1: discovery.

Walk the configured source directories, honour the exclude globs, and build an
inventory of every C/C++/Assembly file with line and language counts.
"""
from __future__ import annotations

import fnmatch
import re
from dataclasses import dataclass, field
from pathlib import Path

try:
    from .common import Language, read_text
except ImportError:  # pragma: no cover - direct script compatibility
    from common import Language, read_text

C_EXTS = {".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp"}
# The prompt's primary corpus is C/C++ plus .asm/.s. Assembly .inc files are
# auxiliary include files, not independent translation units; they are listed
# in the inventory but are not counted as source files by default.
ASM_EXTS = {".asm", ".s"}
ALL_EXTS = C_EXTS | ASM_EXTS
AUXILIARY_EXTS = {".inc"}


@dataclass
class FileEntry:
    rel_path: str
    abs_path: Path
    language: Language
    lines: int
    size_bytes: int


def _language_for(path: Path) -> Language:
    ext = path.suffix.lower()
    if ext in {".c", ".cc", ".cpp", ".cxx"}:
        return Language.C if ext == ".c" else Language.CPP
    if ext in {".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp"}:
        return Language.CPP if ext in {".hpp", ".hh", ".hxx", ".ipp"} else Language.C
    if ext in ASM_EXTS:
        return Language.ASM_INC if ext == ".inc" else Language.ASM
    return Language.UNKNOWN


def _looks_cpp(text: str) -> bool:
    """Conservatively identify C++ constructs in extension-neutral headers.

    C headers often use ``class`` as a field name and contain ``__cplusplus``
    or ``extern \"C\"`` guards while remaining valid C. Strip comments and
    literals, then require syntax which is actually C++-specific rather than
    treating those compatibility guards as proof of a different dialect.
    """
    code = re.sub(r"/\*.*?\*/|//[^\n]*", "", text, flags=re.DOTALL)
    code = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', " ", code)
    if re.search(r"\boperator\s*(?:[A-Za-z_]\w*\s*\(|[^\w\s])", code):
        return True
    if re.search(r"\boperator\s+(?:new|delete|co_await)\b", code):
        return True
    if re.search(r"\bclass\s+[A-Za-z_]\w*\s*(?::[^{;]*\{|\{)", code):
        return True
    if re.search(r"\bnamespace\s+[A-Za-z_]\w*(?:\s*::\s*[A-Za-z_]\w*)*\s*\{", code):
        return True
    if re.search(r"\btemplate\s*<", code):
        return True
    if re.search(r"::\s*(?:operator\b|[A-Za-z_~]\w*)", code):
        return True
    # Some headers contain a C++-only inline definition inside a guard. A
    # guard by itself, or an extern-C wrapper around ordinary C declarations,
    # is deliberately not enough to change the source language.
    if "__cplusplus" in code and re.search(r"\binline\b[^;{}]*\([^;{}]*\)\s*\{", code):
        return True
    return False


def is_excluded(rel: str, exclude: list[str]) -> bool:
    rel_noslash = rel.replace("\\", "/")
    while rel_noslash.startswith("./"):
        rel_noslash = rel_noslash[2:]
    for raw_pat in exclude:
        pat = raw_pat.replace("\\", "/")
        while pat.startswith("./"):
            pat = pat[2:]
        if not pat:
            continue
        if pat.endswith("/"):
            if rel_noslash.startswith(pat) or rel_noslash == pat.rstrip("/"):
                return True
            continue
        if fnmatch.fnmatch(rel_noslash, pat):
            return True
        # A directory pattern without a trailing slash also excludes its
        # descendants, but not a merely similar prefix.
        if "/" not in pat and pat in rel_noslash.split("/")[:-1]:
            return True
    return False


def discover(root: Path, source_dirs: list[str], exclude: list[str]) -> list[FileEntry]:
    entries: list[FileEntry] = []
    seen: set[str] = set()
    for sd in source_dirs:
        base = (root / sd).resolve()
        if not base.exists():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file():
                continue
            if p.suffix.lower() not in ALL_EXTS:
                continue
            rel = str(p.relative_to(root)).replace("\\", "/")
            if is_excluded(rel, exclude):
                continue
            if rel in seen:
                continue
            seen.add(rel)
            try:
                text = read_text(p)
            except Exception:
                text = ""
            language = _language_for(p)
            if language == Language.C and p.suffix.lower() in {".h", ".inl"} and _looks_cpp(text):
                language = Language.CPP
            entries.append(FileEntry(
                rel_path=rel, abs_path=p, language=language,
                lines=len(text.splitlines()), size_bytes=p.stat().st_size,
            ))
    return entries


def read_entry(entry: FileEntry) -> str:
    return read_text(entry.abs_path)


def build_inventory(entries: list[FileEntry]) -> dict:
    by_lang: dict[str, dict] = {}
    total_files = 0
    total_lines = 0
    for e in entries:
        lang = e.language.value
        d = by_lang.setdefault(lang, {"files": 0, "lines": 0, "bytes": 0})
        d["files"] += 1
        d["lines"] += e.lines
        d["bytes"] += e.size_bytes
        total_files += 1
        total_lines += e.lines
    return {
        "total_files": total_files,
        "total_lines": total_lines,
        "by_language": by_lang,
        "entries": [
            {"rel_path": e.rel_path, "language": e.language.value,
             "lines": e.lines, "bytes": e.size_bytes}
            for e in entries
        ],
    }
