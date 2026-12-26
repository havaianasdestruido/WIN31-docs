"""Phase 4: source-derived and authored function descriptions.

No behavioral claim is synthesized from a name alone.  When an authored JSON override is absent, the generator
uses the existing comment banner, declaration, definition and reference graph, and labels lexical/static-analysis
conclusions as **Inferred**.
"""
from __future__ import annotations

import json
import os
import re
from typing import Dict, Iterable, List, Optional, Sequence, Tuple

from .c_common import strip_comment_decor
from .symbols import K_ASM_MACRO, K_ASM_PROC, K_ASM_ROUTINE, K_MACRO_FUNC, LANG_ASM, Symbol


def clean_comment(comment: str) -> str:
    text = strip_comment_decor(comment or "")
    lines = []
    for line in text.split("\n"):
        s = line.strip()
        if not s:
            continue
        if re.match(r"^(?:Functions? (?:contained|called)|Last modification|-by-|Copyright|\(c\)|Microsoft Confidential)", s, re.I):
            continue
        if re.fullmatch(r"[-=*_\s]+", s):
            continue
        lines.append(s)
    return "\n".join(lines).strip()


def first_sentence(text: str) -> str:
    text = clean_ws(text)
    if not text:
        return ""
    # Keep a complete sentence where possible, but never truncate a word with an ellipsis.
    m = re.search(r"(?<=[.!?])(?:\s+|$)", text)
    if m:
        return text[:m.end()].strip()
    return text.split("\n", 1)[0].strip()


def clean_ws(s: str) -> str:
    return re.sub(r"\s+", " ", s or "").strip()


def load_authored(directory: str) -> Tuple[Dict[str, dict], List[str]]:
    """Load authored JSON files and return (entries, parse errors)."""
    entries: Dict[str, dict] = {}
    errors: List[str] = []
    if not os.path.isdir(directory):
        return entries, errors
    for root, dirs, files in os.walk(directory):
        dirs.sort()
        for name in sorted(files):
            if not name.endswith(".json"):
                continue
            path = os.path.join(root, name)
            try:
                with open(path, "r", encoding="utf-8") as fh:
                    data = json.load(fh)
                if isinstance(data, dict) and "descriptions" in data:
                    data = data["descriptions"]
                if not isinstance(data, dict):
                    raise ValueError("top level must be an object or contain a descriptions object")
                for sid, value in data.items():
                    if isinstance(value, dict):
                        entries[sid] = value
            except Exception as exc:
                errors.append("%s: %s" % (os.path.relpath(path), exc))
    return entries, errors


def _comment_summary(sym: Symbol) -> str:
    comment = clean_comment(sym.comments)
    if comment:
        # Prefer a line which describes the routine rather than a file banner or change-log entry.
        lines = [x.strip() for x in comment.split("\n") if x.strip()]
        for line in lines:
            if re.search(r"\b(?:called|performs?|handles?|calculates?|displays?|initializes?|returns?|sets?|gets?|moves?|copies?|checks?|converts?|enables?|disables?|allocates?|frees?|locks?|unlocks?|reads?|writes?|loads?|stores?|maps?|draws?|paints?|processes?|updates?|deletes?|inserts?|searches?|finds?|opens?|closes?|creates?|destroys?)\b", line, re.I):
                return first_sentence(line)
        return first_sentence(lines[0])
    if sym.doc_fields.get("NAME"):
        return "%s is an assembly routine indexed at %s:%d." % (sym.name, sym.file, sym.line)
    return "%s is a %s %s defined in %s at line %d." % (
        sym.name, sym.language, "macro" if sym.kind in (K_MACRO_FUNC, K_ASM_MACRO) else "routine",
        sym.file, sym.line)


def _parameter_authored(entry: dict, name: str) -> str:
    params = entry.get("parameters", entry.get("params", {}))
    if isinstance(params, dict):
        return str(params.get(name, ""))
    if isinstance(params, list):
        for p in params:
            if isinstance(p, dict) and p.get("name") == name:
                return str(p.get("description", p.get("text", "")))
    return ""


def describe_symbol(sym: Symbol, xref: dict, authored: Optional[dict] = None) -> dict:
    entry = authored or {}
    summary = str(entry.get("summary") or _comment_summary(sym))
    comment = clean_comment(sym.comments)
    facts: List[str] = []
    if comment:
        facts.append(comment)
    if sym.definition:
        facts.append("The indexed definition spans %d source lines in `%s`." % (max(1, sym.end_line - sym.line + 1), sym.file))
    else:
        facts.append("This is an external declaration at `%s:%d`; no definition is present in the indexed tree."
                     % (sym.file, sym.line))
    direct_calls = sorted(set(sym.callee_names))
    if direct_calls:
        facts.append("Direct source-level call tokens in the definition: %s." % ", ".join("`%s`" % x for x in direct_calls))
    if sym.inline_asm:
        facts.append("The definition contains %d inline assembly block(s), recorded with the enclosing routine." % len(sym.inline_asm))
    if sym.language == LANG_ASM:
        if sym.calling_convention:
            facts.append("The procedure declaration specifies the %s convention/flag." % sym.calling_convention)
        if sym.doc_fields.get("REGS"):
            facts.append("The existing routine banner states: %s" % sym.doc_fields["REGS"])
        if sym.registers_used or sym.registers_clobbered:
            facts.append("**Inferred** from the lexical instruction scan: registers read include %s; registers written include %s."
                         % (", ".join(sym.registers_used) or "none identified", ", ".join(sym.registers_clobbered) or "none identified"))
        if sym.stack_effect:
            facts.append("Return/stack instruction text: %s." % sym.stack_effect)
    details = str(entry.get("details") or entry.get("description") or "\n\n".join(facts))
    parameters = []
    for p in sym.params:
        authored_text = _parameter_authored(entry, p.name)
        text = authored_text or p.comment
        if not text and sym.language == LANG_ASM and sym.doc_fields.get("ARGS"):
            # Preserve the exact banner fragment for this register/argument when present.
            for fragment in re.split(r"[,;]", sym.doc_fields["ARGS"]):
                if re.search(r"\b" + re.escape(p.name) + r"\b", fragment):
                    text = fragment.strip()
                    break
        if not text:
            text = "Declared as `%s` at `%s:%d`." % (p.type or "type not recovered", sym.file, p.line or sym.line)
            if not p.type:
                text += " **Inferred**: the parser did not recover a type for this parameter."
        parameters.append({"name": p.name or "(unnamed)", "type": p.type, "description": text, "line": p.line,
                           "source": p.source})
    returns = str(entry.get("returns") or "")
    if not returns:
        if sym.language == LANG_ASM and sym.doc_fields.get("RETS"):
            returns = sym.doc_fields["RETS"]
        elif sym.return_type:
            returns = "Declared return type: `%s`." % sym.return_type
            nret = len(re.findall(r"\breturn\b", sym.definition))
            if nret:
                returns += " The definition contains %d return statement(s)." % nret
        else:
            returns = "No recoverable return declaration is present in the indexed source."
    side_effects = str(entry.get("side_effects") or "")
    if not side_effects:
        effects = []
        if sym.globals_written:
            effects.append("**Inferred** lexical writes to file globals: %s." % ", ".join("`%s`" % x for x in sorted(sym.globals_written)))
        if sym.globals_read:
            effects.append("**Inferred** lexical reads of file globals: %s." % ", ".join("`%s`" % x for x in sorted(sym.globals_read)))
        allocation_calls = [x for x in direct_calls if re.search(r"(?:Alloc|Free|Lock|Unlock|malloc|calloc|realloc|LockResource|Global|Local)", x, re.I)]
        if allocation_calls:
            effects.append("Allocation/memory-related calls present in the body: %s. Ownership is not inferred beyond those calls."
                           % ", ".join("`%s`" % x for x in allocation_calls))
        side_effects = "\n".join(effects) if effects else "No file-global write or allocation call was identified by the lexical scan; this is not a proof of absence (**Inferred**)."
    errors = str(entry.get("errors") or "")
    if not errors:
        error_calls = [x for x in direct_calls if re.search(r"Error|MessageBox|MessageBeep|DisplayError|Fatal|Throw", x, re.I)]
        errors = ("Error-related calls present in the body: %s." % ", ".join("`%s`" % x for x in error_calls)) if error_calls else \
                 "No error-handling call was identified by the lexical scan (**Inferred**)."
    memory = str(entry.get("memory_ownership") or "")
    if not memory:
        memory = "No ownership transfer is asserted by this source-derived entry; inspect the allocation and deallocation calls in the full definition (**Inferred**)."
    safety = str(entry.get("thread_safety") or "")
    if not safety:
        if sym.language == LANG_ASM and (sym.is_interrupt_handler or re.search(r"\b(?:cli|sti|int)\b", sym.definition, re.I)):
            safety = "The routine contains interrupt/control instructions or is marked as an interrupt handler; re-entrancy and interrupt safety require the surrounding driver context (**Inferred**)."
        else:
            safety = "No thread or interrupt safety claim is made from this definition alone (**Inferred**)."
    complexity = str(entry.get("complexity") or "")
    if not complexity:
        loops = len(re.findall(r"\b(?:for|while)\s*\(", sym.definition))
        recursive = sum(1 for x in sym.callee_names if x == sym.name)
        if loops or recursive:
            complexity = "The definition contains %d loop construct(s) and %d direct recursive call(s); no asymptotic bound is claimed (**Inferred**)." % (loops, recursive)
    notes = str(entry.get("notes") or "")
    if not notes:
        notes = "This entry was generated deterministically from the source, its existing comments and the reference index; no authored override was present."
    result = {
        "summary": summary,
        "details": details,
        "parameters": parameters,
        "returns": returns,
        "side_effects": side_effects,
        "errors": errors,
        "memory_ownership": memory,
        "thread_safety": safety,
        "complexity": complexity,
        "notes": notes,
        "source_derived": not bool(entry),
        "source_hash": sym.source_hash,
    }
    if sym.language == LANG_ASM:
        result.update({"registers_used": sym.registers_used, "registers_clobbered": sym.registers_clobbered,
                       "calling_convention": sym.calling_convention, "stack_effect": sym.stack_effect})
    return result


def describe_all(symbols: Sequence[Symbol], xref: dict, descriptions_dir: str, out_path: str) -> dict:
    authored, errors = load_authored(descriptions_dir)
    generated: Dict[str, dict] = {}
    stale: List[dict] = []
    missing: List[str] = []
    for sym in sorted(symbols, key=lambda s: s.id):
        entry = authored.get(sym.id)
        if entry and entry.get("source_hash") and entry.get("source_hash") != sym.source_hash:
            stale.append({"id": sym.id, "file": sym.file, "expected": entry.get("source_hash"), "actual": sym.source_hash})
            entry = None
        if entry is None and sym.id in authored:
            missing.append(sym.id)
        desc = describe_symbol(sym, xref, entry)
        generated[sym.id] = {"source_hash": sym.source_hash, **desc}
    payload = {"version": 1, "descriptions": generated}
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(payload, fh, ensure_ascii=False, sort_keys=True, indent=1)
        fh.write("\n")
    return {"descriptions": generated, "authored_count": len(authored), "stale": stale, "parse_errors": errors,
            "missing_authored": missing, "generated_count": len(generated)}
