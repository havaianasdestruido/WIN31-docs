"""Function-like C preprocessor macro extraction.

Only ``#define NAME(...)`` forms are indexed; object-like macros are not
functions. Backslash continuations are retained as raw source and the starting
line is preserved for source links and snippet validation.
"""
from __future__ import annotations

import re

try:
    from .common import Language, Parameter, Symbol, SymbolKind, short_hash, stable_symbol_id
except ImportError:  # pragma: no cover
    from common import Language, Parameter, Symbol, SymbolKind, short_hash, stable_symbol_id


_MACRO_DEF = re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)\s*\((.*?)\)(.*)$", re.DOTALL)


def _logical_directives(lines: list[str]):
    i = 0
    while i < len(lines):
        start = i
        raw = lines[i]
        while raw.rstrip("\r").endswith("\\") and i + 1 < len(lines):
            i += 1
            raw += "\n" + lines[i]
        yield start, i, raw
        i += 1


def parse_macros(rel_path: str, text: str, language: Language) -> list[Symbol]:
    out: list[Symbol] = []
    lines = text.splitlines()
    conditions: list[str] = []
    for start, end, raw in _logical_directives(lines):
        first = raw.splitlines()[0] if raw.splitlines() else raw
        directive = re.match(r"^\s*#\s*(\w+)(.*)$", first)
        if directive:
            word = directive.group(1).lower()
            rest = directive.group(2).strip()
            if word in ("if", "ifdef", "ifndef"):
                conditions.append(f"{word} {rest}".strip())
            elif word in ("elif", "else") and conditions:
                conditions[-1] = f"{word} {rest}".strip()
            elif word == "endif" and conditions:
                conditions.pop()
        m = _MACRO_DEF.match(raw)
        if not m:
            continue
        name, params_raw, body = m.group(1), m.group(2), m.group(3).strip()
        params: list[Parameter] = []
        if params_raw.strip():
            # Macro parameters are names, not typed C parameters. Split only at
            # top-level commas (the usual form is a simple comma-separated list).
            for p in params_raw.split(","):
                p = p.strip()
                if p:
                    params.append(Parameter(name=p))
        signature = f"#define {name}({params_raw}) {body}".strip()
        sid = stable_symbol_id(name, rel_path, signature)
        out.append(Symbol(
            id=sid, name=name, kind=SymbolKind.MACRO, language=language,
            file=rel_path, line_start=start + 1, line_end=end + 1,
            signature=signature, definition=raw, namespace="",
            linkage="global", params=params, return_type="",
            comments="", conditions=list(conditions), source_hash=short_hash(raw),
            qualified_name=name, is_definition=True,
        ))
    return out
