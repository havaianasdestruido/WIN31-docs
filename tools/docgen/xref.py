"""Phase 3: deterministic cross-reference graph.

A use is attached to a target only when a source-level name can be resolved to an indexed symbol.  Exact direct
references are confirmed; prefix-normalized, indirect and virtual references are possible.  Unknown indirect calls
are retained in a separate report instead of being guessed to be calls to a particular function.
"""
from __future__ import annotations

import re
from collections import defaultdict
from typing import Dict, Iterable, List, Optional, Sequence, Tuple

from .symbols import K_ASM_PROC, K_ASM_ROUTINE, K_MACRO_FUNC, LANG_ASM, Symbol, Use


def norm_name(name: str) -> str:
    n = name.strip()
    # MASM is case insensitive; C names are also indexed case-insensitively only as a fallback.
    n = n.lstrip("_")
    # Microsoft stdcall decoration: name@16, name@8, ...
    n = re.sub(r"@\d+$", "", n)
    return n.lower()


def demangle_itanium(name: str) -> List[str]:
    """Return likely source names for a small, safe subset of Itanium mangling.

    Full C++ demangling is deliberately not guessed.  Length-prefixed function names are unambiguous enough for
    the possible-reference index; other mangled names remain unresolved.
    """
    if not name.startswith("_Z"):
        return []
    body = name[2:].split("@", 1)[0]
    out = []
    i = 0
    while i < len(body):
        m = re.match(r"(\d+)([A-Za-z_][A-Za-z0-9_]*)", body[i:])
        if not m:
            break
        length = int(m.group(1))
        token = m.group(2)
        if len(token) >= length:
            out.append(token[:length])
            i += len(m.group(0))
        else:
            break
    return out


def build_name_index(symbols: Sequence[Symbol]) -> Dict[str, List[Symbol]]:
    index: Dict[str, List[Symbol]] = defaultdict(list)
    for s in symbols:
        for key in {s.name, s.qualified_name, norm_name(s.name), norm_name(s.qualified_name)}:
            if key:
                index[key].append(s)
        for key in demangle_itanium(s.name):
            index[key].append(s)
    # Stable de-duplication by symbol id.
    return {k: sorted({x.id: x for x in v}.values(), key=lambda x: x.id) for k, v in index.items()}


def resolve(name: str, index: Dict[str, List[Symbol]], caller: Symbol) -> Tuple[List[Symbol], str, str]:
    """Return (targets, confidence, note) for one source-level reference."""
    name = name.strip()
    if not name:
        return [], "possible", "empty reference"
    candidates = index.get(name, [])
    confidence = "confirmed"
    note = "exact source name"
    if not candidates:
        # Assembly and Microsoft C commonly add an underscore or stdcall suffix.
        candidates = index.get(norm_name(name), [])
        confidence = "possible"
        note = "normalized underscore/case/calling-convention prefix"
    if not candidates:
        for dem in demangle_itanium(name):
            candidates = index.get(dem, []) + candidates
        if candidates:
            confidence = "possible"
            note = "partial Itanium name demangling"
    if not candidates:
        # Case-insensitive fallback is useful for MASM includes and old headers.
        lowered = name.lower().lstrip("_")
        # build_name_index already contains normalized lowercase keys.  Do not scan every
        # index entry for every unresolved token; that becomes quadratic on the full tree.
        candidates = index.get(lowered, [])
        if candidates:
            confidence = "possible"
            note = "case/prefix-normalized reference"
    if not candidates:
        return [], "possible", "no indexed definition or declaration"
    # Overloads and same-spelling definitions in different files cannot be distinguished by a bare token.
    if len(candidates) > 1:
        same_file = [s for s in candidates if s.file == caller.file]
        if len(same_file) == 1 and caller.language != LANG_ASM:
            return same_file, "confirmed", "same-file direct reference"
        return candidates, "possible", "ambiguous overloaded or repeated source name"
    return candidates, confidence, note


def add_use(store: Dict[str, List[Use]], target: Symbol, use: Use) -> None:
    store[target.id].append(use)


def apply_global_facts(symbols: Sequence[Symbol], file_infos: Sequence[object]) -> None:
    """Populate the lexical global read/write fields used by descriptions.

    This is deliberately separate from graph construction so a generation-only
    run can restore the same derived fields after loading xref.json.
    """
    for symbol in symbols:
        symbol.globals_read = []
        symbol.globals_written = []
    globals_by_file: Dict[str, List[str]] = defaultdict(list)
    for fi in file_infos:
        path = getattr(fi, "path", "")
        for g in getattr(fi, "globals", []) or []:
            globals_by_file[path].append(g.get("name", ""))
        for g in getattr(fi, "data_labels", []) or []:
            globals_by_file[path].append(g.get("name", ""))
    for path in globals_by_file:
        globals_by_file[path] = sorted(set(globals_by_file[path]))
    for caller in symbols:
        names = set(globals_by_file.get(caller.file, []))
        if not names:
            continue
        body = caller.definition
        params = {p.name for p in caller.params}
        locals_ = set(caller.static_locals)
        for name in sorted(names - params - locals_):
            if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name):
                continue
            if re.search(r"\b" + re.escape(name) + r"\b", body):
                caller.globals_read.append(name)
            if re.search(r"\b" + re.escape(name) + r"\s*(?:=|\+=|-=|\*=|/=|\+\+|--)", body):
                caller.globals_written.append(name)


def build_xref(symbols: Sequence[Symbol], file_infos: Sequence[object]) -> dict:
    symbols = sorted(symbols, key=lambda s: (s.file, s.line, s.id))
    by_id = {s.id: s for s in symbols}
    index = build_name_index(symbols)
    uses_by_target: Dict[str, List[Use]] = defaultdict(list)
    uses_by_caller: Dict[str, List[Use]] = defaultdict(list)
    callees: Dict[str, List[str]] = defaultdict(list)
    callers: Dict[str, List[str]] = defaultdict(list)
    unresolved: List[dict] = []
    indirect: List[dict] = []
    seen = set()

    def record(caller: Symbol, target: Symbol, line: int, use_type: str, confidence: str, note: str = "") -> None:
        key = (target.id, caller.id, line, use_type, confidence)
        if key in seen:
            return
        seen.add(key)
        use = Use(caller=caller.id, caller_name=caller.qualified_name, caller_file=caller.file, file=caller.file,
                  line=line, use_type=use_type, confidence=confidence, note=note)
        uses_by_target[target.id].append(use)
        uses_by_caller[caller.id].append(use)
        if target.id not in callees[caller.id]:
            callees[caller.id].append(target.id)
        if caller.id not in callers[target.id]:
            callers[target.id].append(caller.id)

    # Direct calls, assembly calls/jumps, and macro invocations.
    for caller in symbols:
        tokens: List[dict] = []
        if caller.language == LANG_ASM:
            tokens.extend(caller.asm_calls)
            tokens.extend(caller.jmp_targets)
        else:
            tokens.extend(caller.callee_tokens)
        for token in tokens:
            name = token.get("name", "")
            line = int(token.get("line", caller.line))
            op = token.get("op", "")
            token_kind = token.get("kind", "direct")
            targets, confidence, note = resolve(name, index, caller)
            if token_kind == "member" and targets:
                # A member token can identify a method, but not the dynamic dispatch target.
                confidence = "possible"
                note = "member call; dynamic dispatch target is not proven"
            if not targets:
                unresolved.append({"caller": caller.id, "caller_name": caller.qualified_name, "file": caller.file,
                                   "line": line, "name": name, "reason": note})
                continue
            use_type = "virtual call" if token_kind == "member" else \
                       "ASM to C call" if caller.language != LANG_ASM and any(t.language == LANG_ASM for t in targets) else \
                       "C to ASM call" if caller.language == LANG_ASM and any(t.language != LANG_ASM for t in targets) else \
                       "jump" if op == "jmp" else "tail call" if op == "bl" else \
                       "macro expansion" if any(t.kind == K_MACRO_FUNC for t in targets) else "direct call"
            for target in targets:
                record(caller, target, line, use_type, confidence, note)
        # Address-taken names are direct references when the spelling is exact; otherwise they remain possible.
        for item in caller.addr_taken:
            name = item.get("name", "")
            targets, confidence, note = resolve(name, index, caller)
            for target in targets:
                record(caller, target, int(item.get("line", caller.line)), "address taken", confidence, note)
        for item in caller.indirect_calls:
            indirect.append({"caller": caller.id, "caller_name": caller.qualified_name, "file": caller.file,
                             "line": item.get("line"), "expression": item.get("expr", "")})
        # Inline assembly is source too.  Link only identifiers which survived opcode/register
        # filtering in the C parser; do not turn instruction words into function references.
        for block in getattr(caller, "inline_asm", []) or []:
            references = getattr(block, "references", []) or []
            if not references:
                references = [{"name": name, "line": getattr(block, "line", caller.line), "op": ""}
                              for name in getattr(block, "referenced", [])]
            for item in references:
                name = item.get("name", "")
                if not name:
                    continue
                line = int(item.get("line") or getattr(block, "line", caller.line))
                targets, confidence, note = resolve(name, index, caller)
                for target in targets:
                    op = str(item.get("op", "")).lower()
                    use_type = "jump" if op == "jmp" else "inline assembly call" if op == "call" else "inline assembly reference"
                    record(caller, target, line, use_type, confidence, note)

    # Function-pointer tables and callback registration are possible uses unless the table contains an exact
    # direct identifier.  Keep the use type distinct from an ordinary call.
    symbols_by_file: Dict[str, List[Symbol]] = defaultdict(list)
    for symbol in symbols:
        symbols_by_file[symbol.file].append(symbol)
    for fi in file_infos:
        path = getattr(fi, "path", "")
        full = None
        # The source text is read by the generator and attached temporarily as _source_text when available.
        text = getattr(fi, "_source_text", "")
        if not text:
            continue
        file_callers = symbols_by_file.get(path, [])
        for idx, line in enumerate(text.split("\n"), 1):
            if not re.search(r"FARPROC|NEARPROC|MakeProcInstance|signal\s*\(|SetWindowLong|CreateDialog", line, re.I):
                continue
            caller = next((s for s in file_callers if s.line <= idx <= s.end_line), None)
            if caller is None:
                continue
            for name in re.findall(r"\b[A-Za-z_][A-Za-z0-9_]*\b", line):
                targets, confidence, note = resolve(name, index, caller)
                for target in targets:
                    record(caller, target, idx, "function pointer table" if "PROC" in line.upper() else "callback registration",
                           "possible", "indirect table/callback reference")

    # Fill global read/write facts using the file-level global table.  This is intentionally lexical and is
    # labelled as inferred in generated prose when it is used.
    apply_global_facts(symbols, file_infos)

    # Stable ordering is part of the byte-identical output contract.
    for mapping in (uses_by_target, uses_by_caller):
        for key in mapping:
            mapping[key].sort(key=lambda u: (u.file, u.line, u.caller, u.use_type, u.confidence))
    for mapping in (callees, callers):
        for key in mapping:
            mapping[key] = sorted(set(mapping[key]))
    all_uses = [u for values in uses_by_target.values() for u in values]
    all_uses.sort(key=lambda u: (u.caller, u.file, u.line, u.use_type, u.confidence))
    unreferenced = [s.id for s in symbols if not uses_by_target.get(s.id)]
    stats = {
        "symbols": len(symbols),
        "uses": len(all_uses),
        "confirmed_uses": sum(1 for u in all_uses if u.confidence == "confirmed"),
        "possible_uses": sum(1 for u in all_uses if u.confidence == "possible"),
        "unresolved_direct_references": len(unresolved),
        "indirect_calls": len(indirect),
        "no_references_found": len(unreferenced),
    }
    return {
        "uses": [u.to_dict() for u in all_uses],
        "uses_by_target": {k: [u.to_dict() for u in v] for k, v in sorted(uses_by_target.items())},
        "uses_by_caller": {k: [u.to_dict() for u in v] for k, v in sorted(uses_by_caller.items())},
        "callees": dict(sorted(callees.items())),
        "callers": dict(sorted(callers.items())),
        "unreferenced": sorted(unreferenced),
        "unresolved": sorted(unresolved, key=lambda x: (x.get("caller", ""), x.get("file", ""), x.get("line", 0), x.get("name", ""))),
        "indirect": sorted(indirect, key=lambda x: (x.get("caller", ""), x.get("file", ""), x.get("line") or 0)),
        "stats": stats,
    }
