"""Phase 4: per-symbol descriptions, stored as JSON keyed by symbol ID+hash.

Existing entries whose source_hash still matches are preserved verbatim (so
hand-written enrichment survives re-runs). Symbols whose hash changed are
regenerated and reported as stale. Nothing here invents behaviour: every
field is either taken from the preceding source comment, read directly off
the signature/body, or explicitly marked as not stated / inferred.
"""
from __future__ import annotations

import json
import re
from pathlib import Path

from .models import Symbol
from .util import first_sentence, redact_secrets


def auto_description(sym: Symbol, globals_by_file: dict, called_names: list[str]) -> dict:
    comment = redact_secrets(sym.comment.strip())
    inferred = not comment
    if comment:
        summary = first_sentence(comment, limit=200) or comment[:200]
        detail = comment
    else:
        kind_word = {
            "asm-proc": "Assembly procedure",
            "prototype": "Function prototype (no definition in this file)",
            "method": "Method",
        }.get(sym.kind, "Function")
        summary = f"{kind_word} defined in {sym.file}, lines {sym.start_line}–{sym.end_line}."
        detail = (
            f"No descriptive comment precedes this {kind_word.lower()} in the source. "
            f"The description below is limited to facts read from its signature and "
            f"body; anything not stated there is marked as such."
        )

    params: dict[str, str] = {}
    for p in sym.params:
        if p.name == "void" or (p.name == "" and p.type == "void"):
            continue
        if p.name:
            declared = " ".join(x for x in (p.type.strip(), p.raw.strip()) if x)
            params[p.name] = (
                f"Declared in the signature as `{p.raw.strip() or p.name}`"
                + (" (K&R style declaration in the definition)." if p.type.startswith("(") else ".")
                + " No further role is stated in the source comments."
                if not comment else
                f"Declared as `{p.raw.strip() or p.name}`. See the source comment above."
            )
            _ = declared
        elif p.type:
            params[p.type] = f"Unnamed parameter declared as `{p.type}`."

    if sym.kind == "prototype":
        returns = "Prototype only: the return type comes from the declaration; see the linked definition page if one exists in this documentation set."
    elif (sym.return_type or "").strip() in ("void", ""):
        returns = "No value is returned (the declaration has no non-void return type)."
    else:
        returns = f"Returns a value of the declared type `{sym.return_type}`."

    notes: list[str] = []
    if sym.comment:
        notes.append("Behaviour summary is taken from the comment block preceding the definition in the source.")
    else:
        notes.append("Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.")
    if sym.preproc:
        notes.append("Build conditions enclosing this definition: " + "; ".join(sym.preproc) + ".")
    if sym.language.startswith("Assembly"):
        notes.append("Assembly particulars are read from the body below (registers referenced, public linkage, stack effect).")
        if sym.asm_registers:
            notes.append("Registers referenced in the body: " + ", ".join(f"`{r}`" for r in sym.asm_registers) + ".")
        rets = re.findall(r"\bret\s+(\d+)", sym.definition)
        if rets:
            notes.append("Body contains `ret " + "`, `ret ".join(sorted(set(rets))) + "` — a stack adjustment is visible at the return instruction(s).")
        else:
            notes.append("No immediate stack adjustment (`ret N`) is visible in the body.")
        ints = sorted(set(re.findall(r"\bint\s+([0-9A-Fa-f]+h?|\d+)\b", sym.definition)))
        if ints:
            notes.append("Software interrupts invoked in the body: " + ", ".join(f"`int {v}`" for v in ints) + ".")
    # globals touched (name match in body against file facts)
    touched = []
    body = sym.definition or ""
    for gname in globals_by_file.get(sym.file, []):
        if re.search(rf"\b{re.escape(gname)}\b", body) and gname != sym.name:
            touched.append(gname)
    if touched:
        notes.append("Global(s) declared for this file referenced by name in the body: " + ", ".join(f"`{g}`" for g in touched) + ".")
    if called_names:
        notes.append("Calls detected in the body (see Calls section): " + ", ".join(f"`{c}`" for c in dict.fromkeys(called_names)) + ".")

    return {
        "symbol_id": sym.symbol_id,
        "source_hash": sym.source_hash,
        "name": sym.qualified_name,
        "summary": redact_secrets(summary),
        "detail": redact_secrets(detail),
        "parameters": params,
        "returns": returns,
        "side_effects": (
            "Not stated in the source comments; see the calls and globals referenced in the body (above)."
            if not sym.language.startswith("Assembly") else
            "See registers/interrupts noted above; no other side effects are stated in the source comments."
        ),
        "ownership": "Not stated in the source comments." if not re.search(r"(?i)\b(alloc|free|owner|leak|ownership)\b", comment) else "Memory ownership is mentioned in the source comment; read it above.",
        "thread_safety": "Not stated in the source comments.",
        "interrupt_safety": "Not stated in the source comments." if "interrupt" not in comment.lower() else "Interrupt behaviour is mentioned in the source comment; read it above.",
        "complexity": "Not stated in the source comments.",
        "inferred": inferred,
        "notes": notes,
    }


def merge_descriptions(symbols: list[Symbol], descriptions_dir: Path,
                       globals_by_file: dict, calls_by_symbol: dict) -> tuple[dict, list[str]]:
    """Load/repair descriptions/*.json; return (by_id, stale_ids)."""
    descriptions_dir.mkdir(parents=True, exist_ok=True)
    by_id: dict[str, dict] = {}
    for jf in sorted(descriptions_dir.glob("*.json")):
        try:
            data = json.loads(jf.read_text(encoding="utf-8"))
        except (ValueError, OSError):
            continue
        if isinstance(data, dict):
            by_id.update(data)
    stale: list[str] = []
    changed = False
    for sym in symbols:
        existing = by_id.get(sym.symbol_id)
        if existing and existing.get("source_hash") == sym.source_hash:
            continue  # preserved hand-written entry
        if existing:
            stale.append(sym.symbol_id)
        by_id[sym.symbol_id] = auto_description(sym, globals_by_file, calls_by_symbol.get(sym.symbol_id, []))
        changed = True
    # drop entries for symbols no longer present
    live = {s.symbol_id for s in symbols}
    for sid in [k for k in by_id if k not in live]:
        del by_id[sid]
        changed = True
    if changed:
        for module in sorted({s.module for s in symbols}):
            subset = {sid: by_id[sid] for sid in sorted(by_id) if any(s.symbol_id == sid and s.module == module for s in symbols)}
            out = descriptions_dir / f"{module}.json"
            out.write_text(json.dumps(subset, indent=2, ensure_ascii=False, sort_keys=True) + "\n", encoding="utf-8")
    return by_id, stale
