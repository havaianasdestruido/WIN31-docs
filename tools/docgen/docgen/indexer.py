"""Phase 3: cross-references between C/C++ and assembly symbols.

Confidence rules (never mixed):
- ``confirmed``: a direct call instruction / ``name(...)`` call expression to
  a resolved symbol, or an ASM ``call``/``bl`` to a resolved symbol.
- ``possible``: address-taken, function-pointer registration, tail ``jmp`` to
  an entry point, and macro-mediated calls (indirect by construction).
"""
from __future__ import annotations

import re
from pathlib import Path

from .asmparser import asm_call_references
from .cparser import _mask_comments_strings
from .models import Reference, Symbol
from .util import read_lines

IDENT = r"[A-Za-z_]\w*"


def build_lookup(symbols: list[Symbol]) -> dict[str, list[Symbol]]:
    lookup: dict[str, list[Symbol]] = {}
    for sym in symbols:
        for key in sym.lookup_keys():
            lookup.setdefault(key, []).append(sym)
    return lookup


def resolve(lookup: dict, key: str, prefer_file: str = "") -> Symbol | None:
    cands = lookup.get(key.lower()) or lookup.get("_" + key.lower().lstrip("_")) or []
    if not cands:
        return None
    defs = [c for c in cands if c.kind not in ("prototype", "lambda")]
    pool = defs or cands
    if prefer_file:
        same = [c for c in pool if c.file == prefer_file]
        if same:
            return same[0]
    return pool[0]


def _enclosing(symbols: list[Symbol], line: int) -> Symbol | None:
    for s in symbols:
        if s.start_line <= line <= s.end_line and s.kind != "prototype":
            return s
    return None


def index_references(root: Path, scoped_files: list[Path], symbols: list[Symbol],
                     file_symbols: dict[str, list[Symbol]],
                     macro_aliases: dict[str, str] | None = None) -> list[Reference]:
    lookup = build_lookup(symbols)
    refs: list[Reference] = []
    macro_aliases = macro_aliases or {}

    names = sorted({k for k in lookup if not k.startswith("_") or True}, key=len, reverse=True)
    # map lowercase name -> canonical display name (definitions preferred)
    canonical: dict[str, str] = {}
    for key in names:
        target = resolve(lookup, key)
        if target:
            canonical[key] = target.name

    for path in scoped_files:
        rel = path.relative_to(root).as_posix()
        lines = read_lines(path)
        file_syms = file_symbols.get(rel, [])
        ext = path.suffix.lower()
        if ext in {".asm", ".s"} or path.suffix.upper() == ".ASM":
            for target, line, kind, owner in asm_call_references(rel, lines, file_syms):
                resolved = resolve(lookup, target, prefer_file=rel)
                if resolved is None:
                    continue
                if resolved.file == rel and resolved.start_line <= line <= resolved.end_line:
                    continue  # self reference inside own body via jump table etc. still record? skip own-body
                owner_sym = next((s for s in file_syms if s.name == owner), None)
                refs.append(Reference(
                    target_key=resolved.name.lower(), source_file=rel, line=line,
                    enclosing=owner, enclosing_id=owner_sym.symbol_id if owner_sym else "",
                    kind=kind,
                    confidence="confirmed" if kind == "asm-call" else "possible",
                ))
            continue
        if ext not in {".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx", ".inl", ".ipp"}:
            continue
        masked_lines = _mask_comments_strings("\n".join(lines)).splitlines()
        for idx, masked in enumerate(masked_lines, start=1):
            owner_sym = _enclosing(file_syms, idx)
            # direct calls: name(
            for m in re.finditer(rf"\b({IDENT})\s*\(", masked):
                cname = m.group(1)
                if cname.lower() in {"if", "for", "while", "switch", "return", "sizeof"}:
                    continue
                resolved = resolve(lookup, cname, prefer_file=rel)
                if resolved is None:
                    continue
                if owner_sym is not None and resolved.symbol_id == owner_sym.symbol_id:
                    continue  # recursion: recorded as call in own page Calls list? keep out of Used-by on self
                refs.append(Reference(
                    target_key=resolved.name.lower(), source_file=rel, line=idx,
                    enclosing=owner_sym.name if owner_sym else "",
                    enclosing_id=owner_sym.symbol_id if owner_sym else "",
                    kind="call", confidence="confirmed",
                ))
            # address-taken / registration: &name or bare name in assignment/initializer
            for m in re.finditer(rf"&?\b({IDENT})\b(?!\s*\()", masked):
                cname = m.group(1)
                if cname.lower() not in canonical:
                    continue
                resolved = resolve(lookup, cname, prefer_file=rel)
                if resolved is None or resolved.kind == "prototype":
                    continue
                if owner_sym is not None and resolved.symbol_id == owner_sym.symbol_id:
                    continue
                before = masked[max(0, m.start() - 3):m.start()]
                if "&" not in before and "=" not in masked[max(0, m.start() - 40):m.start()]:
                    continue  # bare mention (e.g. type name) is not a use
                refs.append(Reference(
                    target_key=resolved.name.lower(), source_file=rel, line=idx,
                    enclosing=owner_sym.name if owner_sym else "",
                    enclosing_id=owner_sym.symbol_id if owner_sym else "",
                    kind="address", confidence="possible",
                ))
    # de-duplicate exact repeats (same target/file/line/enclosing/kind)
    seen = set()
    unique = []
    for r in refs:
        key = (r.target_key, r.source_file, r.line, r.enclosing, r.kind)
        if key not in seen:
            seen.add(key)
            unique.append(r)
    return unique


def gather_macro_aliases(facts_by_file: dict) -> dict[str, str]:
    aliases = {}
    for facts in facts_by_file.values():
        for macro in getattr(facts, "macros", []):
            repl = macro.get("replacement", "").strip()
            if re.fullmatch(r"[A-Za-z_]\w*", repl):
                aliases[macro["name"].lower()] = repl
    return aliases
