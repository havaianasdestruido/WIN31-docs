"""Phase 4: evidence-based descriptions and deterministic cache.

No prose in this module claims behavior that is not present in a source comment
or declaration. Heuristic observations are prefixed with **Inferred**. Cache
entries are keyed by stable symbol ID and contain the definition's source hash;
only changed or missing entries are regenerated.
"""
from __future__ import annotations

import json
import re
from pathlib import Path

try:
    from .common import Language, Symbol, SymbolKind
except ImportError:  # pragma: no cover
    from common import Language, Symbol, SymbolKind


_PUSH = re.compile(r"\bpush\s+([A-Za-z_@][\w@]*)", re.IGNORECASE)
_POP = re.compile(r"\bpop\s+([A-Za-z_@][\w@]*)", re.IGNORECASE)
_CALL = re.compile(r"\b(call|callr|calla|jsr|bl)\s+([A-Za-z_@][\w@]*)", re.IGNORECASE)
_INT = re.compile(r"\bint\s+((?:0x)?[0-9a-fA-F]+h?)\b", re.IGNORECASE)
_REGISTER_WRITE = re.compile(
    r"^\s*(?:mov|pop|inc|dec|add|sub|adc|sbb|xor|or|and|shl|shr|sal|sar|rol|ror|neg|not|lds|les)\s+([A-Za-z_@][\w@]*)",
    re.IGNORECASE,
)
_REGISTER = re.compile(r"\b(?:e?[abcd][xlh]?|e?[sd][xl]?|e?[sb][lp]|[csdefgs]s|eflags|flags)\b", re.IGNORECASE)


def extract_leading_comment(text: str, line_start: int, language: Language) -> str:
    """Return the contiguous comment block immediately above a definition."""
    lines = text.splitlines()
    i = line_start - 2
    collected: list[str] = []
    if language in (Language.C, Language.CPP):
        # First collect contiguous // lines.
        while i >= 0 and lines[i].strip().startswith("//"):
            collected.insert(0, lines[i].strip().lstrip("/ ").strip())
            i -= 1
        if collected:
            return "\n".join(collected).strip()
        # Then collect a /* ... */ block, including its interior '*' prefixes.
        end = i
        while end >= 0 and not lines[end].strip():
            end -= 1
        if end >= 0 and lines[end].strip().endswith("*/"):
            block: list[str] = []
            while end >= 0:
                stripped = lines[end].strip()
                block.insert(0, stripped.lstrip("/* ").rstrip("*/").strip())
                if stripped.startswith("/*") or stripped.startswith("/***"):
                    break
                end -= 1
            return "\n".join(x for x in block if x).strip()
    else:
        while i >= 0:
            stripped = lines[i].strip()
            if not stripped:
                if collected:
                    break
                i -= 1
                continue
            if stripped.startswith(";"):
                collected.insert(0, stripped.lstrip("; ").strip())
                i -= 1
                continue
            break
        return "\n".join(x for x in collected if x).strip()
    return ""


def _first_sentence(text: str) -> str:
    text = re.sub(r"\s+", " ", text).strip()
    match = re.search(r"(?<=[.!?])(?:\s|$)", text)
    if match:
        return text[:match.end()].strip()
    return text[:180].strip()


def _asm_facts(sym: Symbol) -> dict:
    pushes = _PUSH.findall(sym.definition)
    pops = _POP.findall(sym.definition)
    calls = sorted({m.group(2) for m in _CALL.finditer(sym.definition)})
    interrupts = sorted({m.group(1) for m in _INT.finditer(sym.definition)})
    writes: set[str] = set()
    mentioned: set[str] = set()
    for line in sym.definition.splitlines():
        code = line.split(";", 1)[0]
        mentioned.update(x.lower() for x in _REGISTER.findall(code))
        m = _REGISTER_WRITE.match(code)
        if m:
            writes.add(m.group(1).lower())
    convention = "FAR" if re.search(r"\bFAR\b", sym.signature, re.IGNORECASE) else "NEAR"
    if re.search(r"\bPASCAL\b", sym.signature, re.IGNORECASE):
        convention += "/PASCAL"
    return {
        "registers_mentioned": sorted(mentioned),
        "registers_written_inferred": sorted(writes),
        "calls": calls,
        "interrupts": interrupts,
        "calling_convention_inferred": convention,
        "stack_effect_inferred_bytes_16bit": (len(pushes) - len(pops)) * 2,
        "push_count": len(pushes),
        "pop_count": len(pops),
    }


def generate_description(sym: Symbol, comment: str) -> dict:
    is_asm = sym.language in (Language.ASM, Language.ASM_INC)
    if comment:
        summary = _first_sentence(comment)
        behavior = comment
    elif sym.external:
        summary = f"External declaration for {sym.name}; no definition was found in the indexed corpus."
        behavior = "The declaration is reproduced from the source. Its implementation and behavior are outside this corpus."
    else:
        summary = f"{sym.kind.value} {sym.name} at {sym.file}:{sym.line_start}."
        behavior = ("No behavioral comment is present in the source. The full definition is provided; "
                    "only explicitly marked observations below are inferred.")

    params: list[str] = []
    for param in sym.params:
        type_text = f" (declared type `{param.type}`)" if param.type else ""
        if comment and re.search(rf"\b{re.escape(param.name)}\b", comment):
            params.append(f"`{param.name}`{type_text}: mentioned in the leading source comment; see that comment for its role.")
        else:
            params.append(f"`{param.name}`{type_text}: role is not documented in the source; its presence in the declarator is confirmed.")
    if not params:
        params.append("No parameters are declared in the extracted declarator.")

    if is_asm:
        returns = "Return value and return register are not documented in the assembly source; no return convention is asserted."
    elif not sym.return_type or sym.return_type.split()[-1].rstrip("*") in ("void", "VOID"):
        returns = "The declaration has no non-void return type; no return value is asserted."
    else:
        returns = f"Declared return type: `{sym.return_type}`. Return semantics are not documented in the source."

    side_effects: list[str] = []
    global_state = "Global state: no definitive global-state list is claimed without target compilation and whole-program analysis."
    errors = "Errors: error behavior is not documented in the source; no error contract is inferred."
    ownership = "Memory ownership: ownership is not documented; no allocation lifetime is inferred."
    safety = "Thread and interrupt safety: no safety guarantee is documented or inferred."
    complexity = "Complexity: no asymptotic claim is made from this source fragment."
    asm: dict = {}
    if is_asm:
        asm = _asm_facts(sym)
        side_effects.append(f"**Inferred** direct call targets in the body: {', '.join(asm['calls']) or 'none'}.")
        side_effects.append(f"**Inferred** software interrupts in the body: {', '.join(asm['interrupts']) or 'none'}.")
        side_effects.append(f"**Inferred** registers written by simple destination-operand instructions: {', '.join(asm['registers_written_inferred']) or 'not established'}.")
        side_effects.append(f"**Inferred** 16-bit stack effect from explicit push/pop instructions: {asm['stack_effect_inferred_bytes_16bit']} bytes.")
        safety = ("Interrupt safety: **Inferred** the body contains interrupt instructions; register preservation "
                  "must be checked against the full definition.")
    else:
        calls = sorted(set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", sym.definition)))
        side_effects.append(f"Direct call-like names visible in the body: {', '.join(calls) or 'none'}. This is a lexical observation, not a confirmed call-graph claim.")
        if re.search(r"\b(malloc|calloc|realloc|free|GlobalAlloc|LocalAlloc|GlobalFree|LocalFree)\b", sym.definition):
            ownership = "Memory ownership: **Inferred** allocation/free-like calls are present; exact ownership requires the called implementations."
        if re.search(r"\b(fopen|open|read|write|close|CreateFile|WriteFile|int\s+21h)\b", sym.definition, re.IGNORECASE):
            side_effects.append("**Inferred** file or system I/O-like operations are present; see the full definition for exact arguments.")

    notes: list[str] = []
    if sym.conditions:
        notes.append("Build conditions: " + "; ".join(sym.conditions) + ".")
    if sym.external:
        notes.append("No definition was found in this corpus; this is an external declaration.")
    if not comment and not sym.external:
        notes.append("No leading source comment was available; behavioral statements are limited to marked inferences.")
    if sym.declarations:
        notes.append(f"Additional declaration locations: {len(sym.declarations)}.")
    if sym.variants:
        notes.append(f"Additional source variants: {len(sym.variants)}; see the Variants section.")

    return {
        "summary": summary,
        "behavior": behavior,
        "params": params,
        "returns": returns,
        "side_effects": side_effects,
        "global_state": global_state,
        "errors": errors,
        "memory_ownership": ownership,
        "thread_interrupt_safety": safety,
        "complexity": complexity,
        "assembly": asm,
        "notes": notes,
        "source_hash": sym.source_hash,
    }


def _safe_name(rel_path: str) -> str:
    return re.sub(r"[^A-Za-z0-9_.-]", "_", rel_path)


def build_descriptions(index, root: Path, out_dir: Path, reread_texts: dict):
    """Generate/reuse descriptions and return report, stale IDs and mapping."""
    out_dir.mkdir(parents=True, exist_ok=True)
    cache: dict[str, dict] = {}
    for file in sorted(out_dir.glob("*.json")):
        try:
            data = json.loads(file.read_text(encoding="utf-8"))
        except Exception:
            continue
        for sid, desc in data.get("symbols", {}).items():
            cache[sid] = desc

    results: dict[str, dict] = {}
    stale: list[str] = []
    generated = reused = 0
    current_files: set[str] = set()
    for sym in index.symbols:
        existing = cache.get(sym.id)
        if existing and existing.get("source_hash") == sym.source_hash and existing.get("summary"):
            results[sym.id] = existing
            reused += 1
            continue
        if existing:
            stale.append(sym.id)
        if sym.file not in reread_texts:
            path = root / sym.file
            reread_texts[sym.file] = path.read_text(encoding="utf-8", errors="replace") if path.exists() else ""
        text = reread_texts[sym.file]
        comment = extract_leading_comment(text, sym.line_start, sym.language)
        results[sym.id] = generate_description(sym, comment)
        generated += 1

    by_file: dict[str, dict] = {}
    for sym in index.symbols:
        by_file.setdefault(sym.file, {})[sym.id] = results[sym.id]
    for rel_path, symbols in by_file.items():
        filename = _safe_name(rel_path) + ".json"
        current_files.add(filename)
        (out_dir / filename).write_text(
            json.dumps({"file": rel_path, "symbols": symbols}, indent=2,
                       ensure_ascii=False, sort_keys=True) + "\n", encoding="utf-8")
    for old in out_dir.glob("*.json"):
        if old.name not in current_files:
            old.unlink()

    report = {
        "total_symbols": len(index.symbols),
        "descriptions_generated": generated,
        "descriptions_reused": reused,
        "stale_symbols": len(stale),
    }
    return report, stale, results
