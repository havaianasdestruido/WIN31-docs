"""Dialect-aware, deterministic assembly declaration scanner.

The corpus contains classic MASM ``PROC/ENDP``, Windows ``cProc/cEnd``,
TMS/GAS-like ``.globl`` files and a small number of NASM-style files. Each
construct is scanned independently so a file containing more than one dialect
is not partially documented. Local labels are not functions merely because
they end in a colon; a local label is promoted only when it is a direct call
target and has return-like evidence.
"""
from __future__ import annotations

import re

try:
    from .common import Language, Parameter, Symbol, SymbolKind, short_hash, stable_symbol_id
except ImportError:  # pragma: no cover
    from common import Language, Parameter, Symbol, SymbolKind, short_hash, stable_symbol_id


_IDENT = r"[A-Za-z_@][\w@]*"
_PROC = re.compile(rf"^\s*({_IDENT})\s+proc\b(.*)$", re.IGNORECASE)
_ENDP = re.compile(rf"^\s*({_IDENT})\s+endp\b", re.IGNORECASE)
_CPROC = re.compile(rf"^\s*cProc\s+({_IDENT})\s*,?\s*(.*)$", re.IGNORECASE)
_CEND = re.compile(r"^\s*cEnd\b", re.IGNORECASE)
_MACRO = re.compile(rf"^\s*({_IDENT})\s+macro\b(.*)$", re.IGNORECASE)
_ENDM = re.compile(r"^\s*endm\b", re.IGNORECASE)
_LABEL = re.compile(rf"^\s*({_IDENT}|\.[A-Za-z_][\w.@]*):")
_GASDirective = re.compile(r"^\s*\.(?:globl|global)\b(.*)$", re.IGNORECASE)
_GAS_TYPE = re.compile(r"^\s*\.type\s+([A-Za-z_.][\w.@]*)\s*,\s*[@#%]?function\b", re.IGNORECASE)
_NASM_GLOBAL = re.compile(rf"^\s*global\s+({_IDENT})\b", re.IGNORECASE)
_CALL = re.compile(rf"\b(?:call|callr|calla|jsr|bl)\s+({_IDENT})\b", re.IGNORECASE)
_RETURN = re.compile(r"^\s*(?:ret|rets|retn|retf|iret|iretd)\b", re.IGNORECASE)
_PARAM = re.compile(
    r"^\s*(parmW|parmD|parmB|parmDW|parmQ|locW|locD)\s+(?:<([^>]*)>|([A-Za-z_@][\w@]*))",
    re.IGNORECASE,
)


def _code(line: str) -> str:
    """Remove an assembly comment for directive recognition."""
    return line.split(";", 1)[0].split("#", 1)[0].strip()


def detect_dialects(text: str) -> set[str]:
    found: set[str] = set()
    for line in text.splitlines():
        code = _code(line)
        if re.match(r"^cProc\b", code, re.IGNORECASE):
            found.add("WIN16 cmacros")
        if _PROC.match(line):
            found.add("MASM")
        if _GASDirective.match(line) or _GAS_TYPE.match(line):
            found.add("GAS/TMS")
        if _NASM_GLOBAL.match(line):
            found.add("NASM")
        if _MACRO.match(line):
            found.add("MASM macro")
    return found or {"unknown/data-only"}


def detect_dialect(text: str) -> str:
    """Compatibility helper returning the dominant dialect name."""
    dialects = detect_dialects(text)
    for preferred in ("WIN16 cmacros", "MASM", "GAS/TMS", "NASM"):
        if preferred in dialects:
            return {"WIN16 cmacros": "cmacros", "MASM": "masm",
                    "GAS/TMS": "gas", "NASM": "nasm"}[preferred]
    return "unknown"


def _macro_ranges(lines: list[str]) -> list[tuple[int, int, str, str]]:
    ranges: list[tuple[int, int, str, str]] = []
    i = 0
    while i < len(lines):
        m = _MACRO.match(_code(lines[i]))
        if not m:
            i += 1
            continue
        start = i
        name, args = m.group(1), m.group(2).strip()
        end = i + 1
        while end < len(lines) and not _ENDM.match(_code(lines[end])):
            end += 1
        if end >= len(lines):
            end = len(lines) - 1
        ranges.append((start, end, name, args))
        i = end + 1
    return ranges


def _inside_ranges(line: int, ranges: list[tuple[int, int, str, str]]) -> bool:
    return any(start <= line <= end for start, end, _, _ in ranges)


def _public_names(lines: list[str]) -> set[str]:
    names: set[str] = set()
    for line in lines:
        code = _code(line)
        m = re.match(r"^public\s+(.+)$", code, re.IGNORECASE)
        if m:
            for name in re.findall(_IDENT, m.group(1)):
                if name.lower() not in {"near", "far", "public"}:
                    names.add(name.lower())
    return names


def _params_between(lines: list[str], start: int, end: int) -> list[Parameter]:
    params: list[Parameter] = []
    for line in lines[start:end]:
        m = _PARAM.match(_code(line))
        if not m:
            continue
        kind = m.group(1).upper()
        raw_names = m.group(2) if m.group(2) is not None else m.group(3)
        if not raw_names:
            continue
        for name in re.findall(_IDENT, raw_names):
            params.append(Parameter(name=name, type={"PARMW": "WORD", "PARMB": "BYTE",
                                                       "PARMD": "DWORD", "PARMDW": "DWORD",
                                                       "PARMQ": "QWORD"}.get(kind, kind)))
    return params


def _make_symbol(rel_path: str, lines: list[str], start: int, end: int, name: str,
                 kind: SymbolKind, language: Language, dialect: str, signature: str,
                 linkage: str, params: list[Parameter] | None = None) -> Symbol:
    end = max(start, min(end, len(lines) - 1))
    body = "\n".join(lines[start:end + 1]).rstrip()
    sig = signature.strip() or lines[start].strip()
    return Symbol(
        id=stable_symbol_id(name, rel_path, sig), name=name, kind=kind,
        language=language, file=rel_path, line_start=start + 1, line_end=end + 1,
        dialect=dialect, signature=sig, definition=body, namespace="",
        linkage=linkage, params=params or [], return_type="", comments="",
        conditions=[], source_hash=short_hash(body), qualified_name=name,
        is_definition=True,
    )


def _cproc_symbols(rel_path: str, lines: list[str], language: Language,
                   macro_ranges: list[tuple]) -> list[Symbol]:
    out: list[Symbol] = []
    i = 0
    while i < len(lines):
        if _inside_ranges(i, macro_ranges):
            i += 1
            continue
        m = _CPROC.match(_code(lines[i]))
        if not m:
            i += 1
            continue
        name, flags = m.group(1), m.group(2).strip()
        begin = i + 1
        while begin < len(lines) and not re.match(r"^\s*cBegin\b", _code(lines[begin]), re.IGNORECASE):
            if _CPROC.match(_code(lines[begin])):
                break
            begin += 1
        end = begin
        while end < len(lines) and not _CEND.match(_code(lines[end])):
            if _CPROC.match(_code(lines[end])):
                break
            end += 1
        if end >= len(lines):
            end = len(lines) - 1
        linkage = "public" if re.search(r"\bpublic\b", flags, re.IGNORECASE) else "static"
        kind = SymbolKind.FUNCTION if linkage == "public" else SymbolKind.STATIC_FUNCTION
        params = _params_between(lines, i + 1, min(begin, end))
        signature = f"cProc {name}, <{flags}>" if flags else f"cProc {name}"
        out.append(_make_symbol(rel_path, lines, i, end, name, kind, language,
                                "WIN16 cmacros", signature, linkage, params))
        i = end + 1
    return out


def _masm_symbols(rel_path: str, lines: list[str], language: Language,
                  macro_ranges: list[tuple]) -> list[Symbol]:
    """Extract every PROC, including nested routines in legacy sources.

    A stack is necessary because files such as HIMEM4A.ASM deliberately nest
    procedures. Matching only a depth counter loses the procedure names and can
    consume the rest of a file after one malformed ENDP.
    """
    pairs: dict[int, int] = {}
    stack: list[tuple[str, int]] = []
    for j, line in enumerate(lines):
        if _inside_ranges(j, macro_ranges):
            continue
        code = _code(line)
        proc = _PROC.match(code)
        if proc:
            stack.append((proc.group(1).lower(), j))
            continue
        endp = _ENDP.match(code)
        if not endp or not stack:
            continue
        end_name = endp.group(1).lower()
        match_index = next((k for k in range(len(stack) - 1, -1, -1)
                            if stack[k][0] == end_name), None)
        if match_index is None:
            continue  # orphan ENDP; retain the surrounding procedures
        # Close any malformed nested routines at this boundary, then close the
        # matching procedure itself. Unclosed entries are handled below.
        while len(stack) > match_index:
            name, start = stack.pop()
            if name == end_name:
                pairs[start] = j
            else:
                pairs.setdefault(start, max(start, j - 1))

    out: list[Symbol] = []
    publics = _public_names(lines)
    for i, line in enumerate(lines):
        if _inside_ranges(i, macro_ranges):
            continue
        m = _PROC.match(_code(line))
        if not m:
            continue
        name, flags = m.group(1), m.group(2).strip()
        end = pairs.get(i, len(lines) - 1)
        end = max(i, min(end, len(lines) - 1))
        linkage = "public" if name.lower() in publics or re.search(r"\bpublic\b", flags, re.IGNORECASE) else "static"
        kind = SymbolKind.FUNCTION if linkage == "public" else SymbolKind.STATIC_FUNCTION
        params = _params_between(lines, i + 1, end)
        out.append(_make_symbol(rel_path, lines, i, end, name, kind, language,
                                "MASM", lines[i].strip(), linkage, params))
    return out


def _call_targets(lines: list[str]) -> set[str]:
    targets: set[str] = set()
    for line in lines:
        code = _code(line)
        for match in _CALL.finditer(code):
            targets.add(match.group(1))
    return targets


def _gas_symbols(rel_path: str, lines: list[str], language: Language,
                 macro_ranges: list[tuple], nasm: bool = False) -> list[Symbol]:
    globals_: set[str] = set()
    typed: set[str] = set()
    for line in lines:
        code = _code(line)
        if nasm:
            m = _NASM_GLOBAL.match(code)
            if m:
                globals_.add(m.group(1))
        else:
            m = _GASDirective.match(line)
            if m:
                globals_.update(re.findall(r"[A-Za-z_.][\w.@]*", m.group(1)))
            tm = _GAS_TYPE.match(line)
            if tm:
                typed.add(tm.group(1))
    labels: dict[str, int] = {}
    for i, line in enumerate(lines):
        if _inside_ranges(i, macro_ranges):
            continue
        m = _LABEL.match(_code(line))
        if m:
            labels.setdefault(m.group(1), i)
    calls = _call_targets(lines)
    # A global label is an entry point when it is typed/called or has a
    # return-like instruction. This avoids turning global data labels into
    # functions in TMS/GAS source files.
    entry_names = [name for name in labels
                   if name in globals_ or name in typed or name in calls]
    entry_lines = sorted(labels[name] for name in entry_names)
    candidates: list[str] = []
    for name in entry_names:
        line = labels[name]
        later = [x for x in entry_lines if x > line]
        stop = min(later) if later else len(lines)
        body = lines[line:stop]
        if name in typed or name in calls or any(_RETURN.match(_code(x)) for x in body):
            candidates.append(name)
    candidates.sort(key=lambda name: labels[name])
    out: list[Symbol] = []
    entry_lines = sorted(labels[name] for name in candidates)
    for name in candidates:
        start = labels[name]
        later = [x for x in entry_lines if x > start]
        end = (min(later) - 1) if later else len(lines) - 1
        # Do not consume a following section/end directive as part of the body.
        for k in range(start + 1, end + 1):
            code = _code(lines[k])
            if re.match(r"^(?:\.end\b|\w+\s+ends\b)", code, re.IGNORECASE):
                end = k - 1
                break
        linkage = "public" if name in globals_ else "static"
        kind = SymbolKind.FUNCTION if linkage == "public" else SymbolKind.STATIC_FUNCTION
        out.append(_make_symbol(rel_path, lines, start, end, name, kind, language,
                                "NASM" if nasm else "GAS/TMS", lines[start].strip(),
                                linkage, []))
    return out


def _local_call_symbols(rel_path: str, lines: list[str], language: Language,
                        existing: list[Symbol], macro_ranges: list[tuple]) -> list[Symbol]:
    """Promote direct-call labels outside macro definitions to static routines."""
    calls = _call_targets(lines)
    labels: dict[str, int] = {}
    for i, line in enumerate(lines):
        if _inside_ranges(i, macro_ranges):
            continue
        m = _LABEL.match(_code(line))
        if m and m.group(1) in calls:
            labels.setdefault(m.group(1), i)
    existing_names = {s.name for s in existing}
    out: list[Symbol] = []
    for name, start in sorted(labels.items(), key=lambda item: item[1]):
        if name in existing_names:
            continue
        end = start
        for k in range(start + 1, len(lines)):
            if _inside_ranges(k, macro_ranges):
                continue
            if _RETURN.match(_code(lines[k])):
                end = k
                break
            label_match = _LABEL.match(_code(lines[k]))
            if (_PROC.match(_code(lines[k])) or _CPROC.match(_code(lines[k]))
                    or (label_match and label_match.group(1) in calls)):
                # A new procedure or another direct-call target before any
                # return ends this routine. Ordinary local jump labels do not.
                end = k - 1
                break
        if end < start or not any(_RETURN.match(_code(x)) for x in lines[start:end + 1]):
            continue
        out.append(_make_symbol(rel_path, lines, start, end, name,
                                SymbolKind.STATIC_FUNCTION, language, "MASM local call target",
                                lines[start].strip(), "static", []))
    return out


def _macro_symbols(rel_path: str, lines: list[str], language: Language,
                   ranges: list[tuple]) -> list[Symbol]:
    out: list[Symbol] = []
    for start, end, name, args in ranges:
        params = [Parameter(name=p.strip()) for p in args.split(",") if p.strip()]
        signature = f"{name} macro {args}".rstrip()
        out.append(_make_symbol(rel_path, lines, start, end, name, SymbolKind.MACRO,
                                language, "MASM macro", signature, "global", params))
    return out


def parse_asm_file(rel_path: str, text: str, language: Language) -> list[Symbol]:
    lines = text.splitlines()
    macro_ranges = _macro_ranges(lines)
    symbols: list[Symbol] = []
    symbols += _macro_symbols(rel_path, lines, language, macro_ranges)
    symbols += _cproc_symbols(rel_path, lines, language, macro_ranges)
    symbols += _masm_symbols(rel_path, lines, language, macro_ranges)
    # Only invoke a directive-driven parser when that directive family is
    # present. Otherwise a MASM `call local_label` could be misclassified as a
    # second GAS routine with a different body range.
    if any(_GASDirective.match(line) or _GAS_TYPE.match(line) for line in lines):
        symbols += _gas_symbols(rel_path, lines, language, macro_ranges, nasm=False)
    if any(_NASM_GLOBAL.match(_code(line)) for line in lines):
        symbols += _gas_symbols(rel_path, lines, language, macro_ranges, nasm=True)
    symbols += _local_call_symbols(rel_path, lines, language, symbols, macro_ranges)
    # Deduplicate labels found through more than one directive path.
    unique: dict[tuple, Symbol] = {}
    for sym in symbols:
        key = (sym.name, sym.line_start, sym.kind)
        unique.setdefault(key, sym)
    return sorted(unique.values(), key=lambda s: (s.line_start, s.name, s.kind.value))


def asm_file_degraded(text: str) -> bool:
    """Report unterminated procedure/macro constructs for the coverage report."""
    lines = text.splitlines()
    ranges = _macro_ranges(lines)
    for i, line in enumerate(lines):
        code = _code(line)
        if _PROC.match(code) and not any(_ENDP.match(_code(x)) for x in lines[i + 1:]):
            return True
        if _CPROC.match(code) and not any(_CEND.match(_code(x)) for x in lines[i + 1:]):
            return True
    return any(end == len(lines) - 1 and not _ENDM.match(_code(lines[end]))
               for start, end, _, _ in ranges)
