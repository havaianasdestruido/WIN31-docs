"""Phase 3: corpus-wide cross-references.

The pass is name-membership based rather than a giant regular expression. It
masks comments and literals, tracks enclosing definitions, and keeps confirmed
calls/jumps separate from possible indirect/table/callback uses. Ambiguous
same-named definitions are never presented as a confirmed call graph edge.
"""
from __future__ import annotations

import re
from pathlib import Path

try:
    from . import discovery as disc
    from .common import Confidence, Language, Reference, Symbol, SymbolKind, UseKind
    from .c_parser import _mask_c_source
    from .indexer import Index
except ImportError:  # pragma: no cover
    import discovery as disc
    from common import Confidence, Language, Reference, Symbol, SymbolKind, UseKind
    from c_parser import _mask_c_source
    from indexer import Index


_WORD = re.compile(r"[A-Za-z_@][\w@]*")
_ASM_CALL = re.compile(r"\b(call|callr|calla|jsr|bl)\s+[^;]*$", re.IGNORECASE)
_ASM_JUMP = re.compile(r"\b(jmp|j[a-z]+|b)\s+[^;]*$", re.IGNORECASE)
_INT = re.compile(r"\bint\s+((?:0x)?[0-9a-fA-F]+h?)\b", re.IGNORECASE)
_DATA = re.compile(r"\b(dd|dw|word|far|label|equ)\b", re.IGNORECASE)
_FUNCTION_KINDS = {
    SymbolKind.FUNCTION, SymbolKind.STATIC_FUNCTION, SymbolKind.INLINE_FUNCTION,
    SymbolKind.METHOD, SymbolKind.CONSTRUCTOR, SymbolKind.DESTRUCTOR,
    SymbolKind.OPERATOR, SymbolKind.LAMBDA, SymbolKind.PROTOTYPE,
}


def _ranges(index: Index):
    result: dict[str, list[tuple]] = {}
    for sym in index.symbols:
        if not sym.is_definition or sym.kind == SymbolKind.MACRO:
            continue
        result.setdefault(sym.file, []).append(
            (sym.line_start, sym.line_end, sym.id, sym.name, sym.language))
    for values in result.values():
        values.sort(key=lambda r: (r[0], -(r[1] - r[0])))
    return result


def _caller(ranges: list[tuple], line: int):
    matches = [r for r in ranges if r[0] <= line <= r[1]]
    if not matches:
        return None, "<file>", None
    # Narrowest range wins for overlapping ASM local-call ranges.
    chosen = min(matches, key=lambda r: (r[1] - r[0], -r[0]))
    return chosen[2], chosen[3], chosen[4]


def _declaration_lines(index: Index) -> set[tuple[str, int, str]]:
    result: set[tuple[str, int, str]] = set()
    for sym in index.raw_symbols:
        result.add((sym.file, sym.line_start, sym.name))
        result.add((sym.file, sym.line_start, sym.qualified_name))
    return result


def _mask_asm(text: str) -> str:
    # Preserve offsets/newlines while removing assembly comments and quoted
    # strings. Semicolon comments are the dominant form in this corpus.
    chars = list(text)
    i = 0
    while i < len(chars):
        if chars[i] == ";":
            while i < len(chars) and chars[i] not in "\r\n":
                chars[i] = " "
                i += 1
            continue
        if chars[i] in "\"'":
            quote = chars[i]
            chars[i] = " "
            i += 1
            while i < len(chars):
                c = chars[i]
                if c not in "\r\n":
                    chars[i] = " "
                if c == "\\" and i + 1 < len(chars):
                    i += 2
                    continue
                i += 1
                if c == quote:
                    break
            continue
        i += 1
    return "".join(chars)


def _lookup(name: str, by_name: dict, normalized: dict) -> list[Symbol]:
    exact = by_name.get(name)
    if exact:
        return exact
    # Win16/C name decoration is commonly one leading underscore. Keep the
    # normalized match possible unless there is only one candidate.
    return normalized.get(name.lstrip("_"), [])


def _choose(candidates: list[Symbol], caller_file: str, caller_lang: Language):
    definitions = [s for s in candidates if s.is_definition and s.kind != SymbolKind.MACRO]
    pool = definitions or candidates
    if not pool:
        return None, False
    if len(pool) == 1:
        return pool[0], True
    same_file = [s for s in pool if s.file == caller_file]
    if len(same_file) == 1:
        return same_file[0], True
    same_language = [s for s in pool if s.language == caller_lang]
    if len(same_language) == 1:
        return same_language[0], False
    return None, False


def _attach(index: Index, ref: Reference, candidates: list[Symbol], chosen: Symbol | None):
    targets = [chosen] if chosen is not None else candidates
    for sym in targets:
        sym.callers.append((ref.caller_id, ref.caller_name, ref.file, ref.line,
                            ref.use, ref.confidence))
        if ref.caller_id and ref.caller_id in index.by_id:
            caller = index.by_id[ref.caller_id]
            caller.callees.append((sym.id, sym.name, ref.file, ref.line,
                                   ref.use, ref.confidence))


def build_xrefs(index: Index, entries, root: Path, verbose: bool = False) -> list[Reference]:
    by_name: dict[str, list[Symbol]] = {}
    normalized: dict[str, list[Symbol]] = {}
    for sym in index.symbols:
        by_name.setdefault(sym.name, []).append(sym)
        normalized.setdefault(sym.name.lstrip("_"), []).append(sym)
    ranges = _ranges(index)
    declarations = _declaration_lines(index)
    references: list[Reference] = []
    total = len(entries)

    for n, entry in enumerate(entries, 1):
        if verbose and n % 200 == 0:
            print(f"  xref {n}/{total} files")
        try:
            raw_text = disc.read_entry(entry)
        except Exception:
            continue
        if entry.language in (Language.C, Language.CPP):
            masked = _mask_c_source(raw_text)
        else:
            masked = _mask_asm(raw_text)
        masked_lines = masked.splitlines()
        raw_lines = raw_text.splitlines()
        file_ranges = ranges.get(entry.rel_path, [])
        for line_no, (line, raw_line) in enumerate(zip(masked_lines, raw_lines), start=1):
            if not line.strip():
                continue
            if entry.language in (Language.C, Language.CPP) and line.lstrip().startswith("#"):
                continue
            caller_id, caller_name, caller_lang = _caller(file_ranges, line_no)
            # Assembly software interrupts are references even though they do
            # not name a source-level function.
            if entry.language in (Language.ASM, Language.ASM_INC):
                for im in _INT.finditer(line):
                    references.append(Reference(
                        caller_id=caller_id, caller_name=caller_name,
                        callee_name=f"interrupt {im.group(1)}", file=entry.rel_path,
                        line=line_no, use=UseKind.INTERRUPT,
                        confidence=Confidence.CONFIRMED, raw=raw_line.strip()))
            for match in _WORD.finditer(line):
                name = match.group(0)
                candidates = _lookup(name, by_name, normalized)
                if not candidates:
                    continue
                if (entry.rel_path, line_no, name) in declarations:
                    continue
                col = match.start()
                before = line[:col]
                after = line[match.end():]
                is_call = after.lstrip().startswith("(")
                asm_call = bool(_ASM_CALL.search(before))
                asm_jump = bool(_ASM_JUMP.search(before))
                is_macro = any(s.kind == SymbolKind.MACRO for s in candidates)
                is_address = before.rstrip().endswith("&")
                is_data = entry.language in (Language.ASM, Language.ASM_INC) and bool(_DATA.search(before))
                if asm_jump:
                    use = UseKind.JUMP
                elif asm_call or is_call:
                    if is_macro:
                        use = UseKind.MACRO_EXPANSION
                    elif any(s.kind == SymbolKind.CONSTRUCTOR for s in candidates):
                        use = UseKind.CONSTRUCTOR_CALL
                    elif caller_lang in (Language.ASM, Language.ASM_INC) and any(
                            s.language in (Language.C, Language.CPP) for s in candidates):
                        use = UseKind.ASM_TO_C
                    elif caller_lang in (Language.C, Language.CPP) and any(
                            s.language in (Language.ASM, Language.ASM_INC) for s in candidates):
                        use = UseKind.C_TO_ASM
                    else:
                        use = UseKind.CALL
                elif is_address:
                    use = UseKind.ADDRESS_TAKEN
                elif is_data:
                    use = UseKind.VECTOR
                elif entry.language in (Language.C, Language.CPP) and "=" in before:
                    use = UseKind.FUNC_PTR_TABLE
                else:
                    use = UseKind.CALLBACK

                chosen, unique = _choose(candidates, entry.rel_path, caller_lang or entry.language)
                if use in (UseKind.CALLBACK, UseKind.FUNC_PTR_TABLE, UseKind.VECTOR):
                    confidence = Confidence.POSSIBLE
                elif unique:
                    confidence = Confidence.CONFIRMED
                else:
                    confidence = Confidence.POSSIBLE
                ref = Reference(
                    caller_id=caller_id, caller_name=caller_name, callee_name=name,
                    file=entry.rel_path, line=line_no, use=use, confidence=confidence,
                    raw=raw_line.strip(), callee_id=chosen.id if chosen else None,
                )
                references.append(ref)
                _attach(index, ref, candidates, chosen)
    return references
