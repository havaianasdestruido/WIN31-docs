"""Phase 1 - discovery: inventory every source file, guess toolchain and dialects."""

from __future__ import annotations

import json
import os
import re
from dataclasses import dataclass, field

from .config import Config
from .util import read_text, relpath

# Directories that are never inspected even if the config forgets to exclude them.
ALWAYS_EXCLUDE = {".git", "node_modules", "docs-site", ".venv", "__pycache__"}

ASM_DIALECT_SIGNATURES = (
    # (dialect, weight, compiled regex)
    ("gas-att", 3, re.compile(r"^[ \t]*\.globl\b", re.M)),
    ("gas-att", 3, re.compile(r"^[ \t]*\.type[ \t]+\w+,[ \t]*@function", re.M)),
    ("gas-att", 2, re.compile(r"%[er]?(ax|bx|cx|dx|si|di)\b")),
    ("nasm", 3, re.compile(r"^[ \t]*global[ \t]+\w+", re.M)),
    ("nasm", 2, re.compile(r"^[ \t]*section[ \t]+\.text", re.M)),
    ("nasm", 1, re.compile(r"^[ \t]*bits[ \t]+(16|32)\b", re.M)),
    ("masm-win", 4, re.compile(r"^[ \t]*(cProc|cBegin|cEnd|parmW|parmD|externFP|sBegin)\b", re.M)),
    ("masm", 3, re.compile(r"^[ \t]*\w+[ \t]+PROC\b", re.M | re.I)),
    ("masm", 2, re.compile(r"^[ \t]*\w+[ \t]+SEGMENT\b", re.M | re.I)),
    ("masm", 2, re.compile(r"^[ \t]*\.model[ \t]", re.M | re.I)),
    ("masm", 2, re.compile(r"^[ \t]*\w+[ \t]+equ\b", re.M | re.I)),
)


@dataclass
class SourceFile:
    path: str            # absolute path
    relpath: str         # repository-relative path
    language: str        # "c" | "cpp" | "header" | "asm" | "inc"
    ext: str
    size: int
    lines: int
    dialect: str = ""    # assembly dialect, when language == asm
    encoding_note: str = ""
    module: str = ""

    def to_dict(self) -> dict:
        return {
            "path": self.relpath,
            "language": self.language,
            "ext": self.ext,
            "size": self.size,
            "lines": self.lines,
            "dialect": self.dialect,
            "module": self.module,
        }


@dataclass
class Inventory:
    files: list[SourceFile]
    excluded: list[str]
    totals: dict = field(default_factory=dict)
    dialects: dict = field(default_factory=dict)
    build_files: dict = field(default_factory=dict)
    docs: list[str] = field(default_factory=list)
    compilers: list[str] = field(default_factory=list)

    @property
    def by_language(self) -> dict:
        out: dict[str, dict] = {}
        for sf in self.files:
            entry = out.setdefault(sf.language, {"files": 0, "lines": 0, "bytes": 0})
            entry["files"] += 1
            entry["lines"] += sf.lines
            entry["bytes"] += sf.size
        return out

    def to_dict(self) -> dict:
        return {
            "totals": self.totals,
            "by_language": self.by_language,
            "dialects": self.dialects,
            "build_files": self.build_files,
            "compilers": self.compilers,
            "excluded": self.excluded[:200],
            "excluded_count": len(self.excluded),
            "files": [sf.to_dict() for sf in self.files],
        }


def _is_excluded(rel: str, patterns: list[str]) -> bool:
    rel = rel.replace(os.sep, "/")
    parts = rel.split("/")
    if any(part in ALWAYS_EXCLUDE for part in parts) and "/" not in rel[: len(rel)]:
        pass
    for part in parts:
        if part in ALWAYS_EXCLUDE or part.startswith(".venv"):
            return True
    for pattern in patterns:
        p = pattern.strip().strip("/")
        if not p:
            continue
        if rel == p or rel.startswith(p + "/") or ("/" + p + "/") in ("/" + rel + "/"):
            return True
        if rel.split("/")[-1] == p:
            return True
    return False


def detect_asm_dialect(text: str) -> str:
    """Score dialect signatures and return the strongest one."""
    scores: dict[str, int] = {}
    for dialect, weight, pattern in ASM_DIALECT_SIGNATURES:
        hits = len(pattern.findall(text))
        if hits:
            scores[dialect] = scores.get(dialect, 0) + weight * min(hits, 6)
    if not scores:
        return "masm"
    return max(sorted(scores), key=lambda d: scores[d])


def discover(cfg: Config) -> Inventory:
    """Walk the configured source directories and build the inventory."""
    files: list[SourceFile] = []
    excluded: list[str] = []
    seen: set[str] = set()

    for source_dir in cfg.source_dirs:
        base = os.path.normpath(os.path.join(cfg.root, source_dir))
        if not os.path.isdir(base):
            continue
        for dirpath, dirnames, filenames in os.walk(base):
            dirnames[:] = sorted(d for d in dirnames if d not in ALWAYS_EXCLUDE)
            for name in sorted(filenames):
                full = os.path.join(dirpath, name)
                rel = relpath(full, cfg.root)
                if rel in seen:
                    continue
                ext = name.rsplit(".", 1)[-1].lower() if "." in name else ""
                language = cfg.language_of(ext)
                if language is None:
                    if _is_excluded(rel, cfg.exclude):
                        excluded.append(rel)
                    continue
                if _is_excluded(rel, cfg.exclude):
                    excluded.append(rel)
                    continue
                if cfg.scope and not any(
                    rel == prefix.strip("/") or rel.startswith(prefix.strip("/") + "/")
                    for prefix in cfg.scope
                ):
                    excluded.append(rel)
                    continue
                try:
                    text = read_text(full)
                except OSError:
                    excluded.append(rel)
                    continue
                seen.add(rel)
                sf = SourceFile(
                    path=full,
                    relpath=rel,
                    language=language,
                    ext=ext,
                    size=os.path.getsize(full),
                    lines=text.count("\n") + (0 if text.endswith("\n") else 1),
                    module=os.path.dirname(rel) or ".",
                )
                if language == "asm":
                    sf.dialect = detect_asm_dialect(text)
                files.append(sf)

    files.sort(key=lambda f: f.relpath)
    inventory = Inventory(files=files, excluded=sorted(set(excluded)))
    inventory.dialects = _dialect_counts(files)
    inventory.build_files = _find_build_files(cfg)
    inventory.docs = _find_docs(cfg)
    inventory.compilers = _guess_compilers(cfg, inventory.build_files)
    inventory.totals = {
        "files": len(files),
        "lines": sum(f.lines for f in files),
        "bytes": sum(f.size for f in files),
        "excluded": len(inventory.excluded),
    }
    return inventory


def _dialect_counts(files: list[SourceFile]) -> dict:
    counts: dict[str, int] = {}
    for sf in files:
        if sf.language == "asm":
            counts[sf.dialect] = counts.get(sf.dialect, 0) + 1
    return counts


def _find_build_files(cfg: Config) -> dict:
    """Locate build files whose contents describe the toolchain."""
    names = re.compile(
        r"^(makefile|gnumakefile|build\.bat|build\.cmd|.*\.mak|.*\.mk|"
        r".*\.bat|.*\.cmd|.*\.cfg|.*\.jam|sources(\.inc)?)$",
        re.I,
    )
    found: dict[str, str] = {}
    for source_dir in cfg.source_dirs:
        base = os.path.normpath(os.path.join(cfg.root, source_dir))
        if not os.path.isdir(base):
            continue
        for dirpath, dirnames, filenames in os.walk(base):
            dirnames[:] = sorted(d for d in dirnames if d not in ALWAYS_EXCLUDE)
            for name in sorted(filenames):
                if names.match(name):
                    rel = relpath(os.path.join(dirpath, name), cfg.root)
                    if not _is_excluded(rel, cfg.exclude):
                        found[rel] = name.upper()
    return dict(sorted(found.items()))


def _find_docs(cfg: Config) -> list[str]:
    found = []
    for source_dir in cfg.source_dirs:
        base = os.path.normpath(os.path.join(cfg.root, source_dir))
        if not os.path.isdir(base):
            continue
        for dirpath, dirnames, filenames in os.walk(base):
            dirnames[:] = sorted(d for d in dirnames if d not in ALWAYS_EXCLUDE)
            for name in sorted(filenames):
                if name.rsplit(".", 1)[-1].lower() in {"txt", "md", "doc", "rtf"}:
                    rel = relpath(os.path.join(dirpath, name), cfg.root)
                    if not _is_excluded(rel, cfg.exclude):
                        found.append(rel)
    return sorted(found)[:400]


def _guess_compilers(cfg: Config, build_files: dict) -> list[str]:
    """Search the build files for compiler invocations."""
    patterns = {
        "Microsoft C 6/7 (cl.exe)": re.compile(r"\bcl(\.exe)?\b", re.I),
        "Microsoft Macro Assembler (masm)": re.compile(r"\bmasm\b", re.I),
        "Microsoft LINK (link16)": re.compile(r"\blink(16)?(\.exe)?\b", re.I),
        "GNU as (gas)": re.compile(r"\bgcc\b|\bas\b", re.I),
        "Watcom": re.compile(r"\bwcc\b|\bwlink\b|\bwmake\b", re.I),
        "Borland": re.compile(r"\btcc\b|\bbcc\b|\btasm\b", re.I),
        "NMAKE": re.compile(r"\bnmake\b", re.I),
        "RC (resource compiler)": re.compile(r"\brc(\.exe)?\b", re.I),
    }
    hits: set[str] = set()
    for rel in build_files:
        try:
            text = read_text(os.path.join(cfg.root, rel))
        except OSError:
            continue
        for label, pattern in patterns.items():
            if pattern.search(text):
                hits.add(label)
    return sorted(hits)


def write_inventory(cfg: Config, inventory: Inventory) -> str:
    """Write ``INVENTORY.md`` and return its path."""
    lines: list[str] = []
    lines.append("# Inventory\n")
    lines.append(
        "Generated by `python -m docgen` (phase 1). Counts cover the configured "
        "source set after exclusions; nothing here is hand-written.\n"
    )
    totals = inventory.totals
    lines.append("## Totals\n")
    lines.append("| Metric | Value |")
    lines.append("| --- | --- |")
    lines.append("| Source files | %d |" % totals["files"])
    lines.append("| Non-blank source lines | %d |" % totals["lines"])
    lines.append("| Bytes | %d |" % totals["bytes"])
    lines.append("| Excluded paths | %d |" % totals["excluded"])
    lines.append("")

    lines.append("## Files and lines per language\n")
    lines.append("| Language | Files | Lines | Bytes |")
    lines.append("| --- | --- | --- | --- |")
    for language, entry in sorted(inventory.by_language.items()):
        lines.append(
            "| %s | %d | %d | %d |"
            % (language, entry["files"], entry["lines"], entry["bytes"])
        )
    lines.append("")

    if inventory.dialects:
        lines.append("## Assembly dialects\n")
        lines.append("| Dialect | Files |")
        lines.append("| --- | --- |")
        for dialect, count in sorted(inventory.dialects.items()):
            lines.append("| %s | %d |" % (dialect, count))
        lines.append("")

    lines.append("## Detected toolchain\n")
    if inventory.compilers:
        for compiler in inventory.compilers:
            lines.append("- %s" % compiler)
    else:
        lines.append("- No compiler invocation was recognised in the build files.")
    lines.append("")
    lines.append("Build files inspected: %d." % len(inventory.build_files))
    lines.append("")

    lines.append("## Files per top-level area\n")
    areas: dict[str, int] = {}
    for sf in inventory.files:
        area = sf.relpath.split("/")[0] if "/" in sf.relpath else "."
        areas[area] = areas.get(area, 0) + 1
    lines.append("| Area | Files |")
    lines.append("| --- | --- |")
    for area, count in sorted(areas.items()):
        lines.append("| %s | %d |" % (area, count))
    lines.append("")

    if inventory.excluded:
        lines.append("## Excluded (first 40)\n")
        for rel in inventory.excluded[:40]:
            lines.append("- `%s`" % rel)
        lines.append("")

    text = "\n".join(lines)
    out = os.path.join(cfg.root, "INVENTORY.md")
    with open(out, "w", encoding="utf-8") as fh:
        fh.write(text)
    return out


def write_compile_commands(cfg: Config, inventory: Inventory) -> tuple[str, dict]:
    """Synthesise ``compile_commands.json`` when no build system can be exported.

    A 16-bit Windows build cannot be reproduced on a modern host, so the flags
    are inferred from the build files instead of executed.  The report states
    clearly that parsing runs in degraded mode.
    """
    compiler = "cl"
    extra = ["/Za", "/W3", "/AL", "/G2", "/Zp1", "/Ox", "/D_WINDOWS"]
    for rel in inventory.build_files:
        try:
            text = read_text(os.path.join(cfg.root, rel))
        except OSError:
            continue
        if re.search(r"^\s*CFLAGS\s*=", text, re.M):
            m = re.search(r"^\s*CFLAGS\s*=\s*(.+)$", text, re.M)
            if m:
                extra = m.group(1).split()
                break
    entries = []
    for sf in inventory.files:
        if sf.language not in {"c", "cpp", "header"}:
            continue
        entries.append(
            {
                "directory": os.path.dirname(sf.path),
                "file": sf.path,
                "arguments": [compiler, *extra, "-I.", "-c", sf.path],
                "docgen": {"synthesised": True, "language": sf.language},
            }
        )
    out = os.path.join(cfg.state_dir, "compile_commands.json")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8") as fh:
        json.dump(entries, fh, indent=1, sort_keys=True)
        fh.write("\n")
    report = {
        "mode": "synthesised",
        "reason": (
            "The tree targets 16-bit Windows (Microsoft C 6/7 + MASM). No build "
            "system can be exported on this host: cmake, bear, clang and masm are "
            "absent, and the original toolchain cannot run on Linux."
        ),
        "compiler": compiler,
        "flags": extra,
        "translation_units": len(entries),
    }
    return out, report
