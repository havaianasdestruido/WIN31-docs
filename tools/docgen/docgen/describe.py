"""Phase 4: per-symbol descriptions.

Two layers, merged deterministically:

``derived``
    Text built *only* from facts found in the source: the existing comment
    block, the call/return statements, the module-level variables the body
    touches, the assembly register analysis.  Every sentence is traceable, and
    anything that is a judgement call is prefixed **Inferred**.

``curated``
    Hand-written entries in ``descriptions/*.json`` keyed by symbol ID and
    guarded by the symbol's source hash.  The pipeline reports curated entries
    whose hash no longer matches as *stale* and never silently re-uses them.
"""
from __future__ import annotations

import json
import os
import re
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from .config import Config
from .index import Index
from .model import (
    ASM_MACRO, ASM_PROC, CONSTANT, GLOBAL, MACRO, PROTOTYPE, TYPEDEF, USE_CALL,
    USE_ADDRESS, USE_ASM_CALL, USE_ASM_JUMP, USE_INDIRECT, USE_MACRO, Symbol,
)
from .lang.comments import is_prototype_note, parse_comment_fields
from .util import clamp_text, one_line, plural, read_source, slugify, source_hash

KIND_WORDS = {
    "function": " function", "method": " method", "constructor": " constructor",
    "destructor": " destructor", "operator": " operator overload",
    "template": " function template", "template_specialization": " template specialization",
    "macro": " function-like macro", "asm_proc": " assembly procedure",
    "asm_macro": " assembly macro", "struct": " structure", "union": " union",
    "enum": " enumeration", "class": " class", "typedef": " type alias",
    "global": " global variable", "constant": " constant", "prototype": "n external declaration",
}


def _linkage_word(sym: Symbol) -> str:
    if sym.kind in (MACRO, ASM_MACRO):
        return ""
    if sym.linkage in ("internal", "local"):
        return " file-local"
    if sym.lang == "asm" and sym.linkage == "public":
        return " public"
    return ""


ERROR_RETURNS = re.compile(r"\breturn\s+(FALSE|TRUE|0|1|-1|NULL|FALSE\s*|0L|NULLPTR)\b")
ALLOC_RE = re.compile(r"\b(\w*(?:Alloc|alloc|New|Create)\w*)\s*\(", )
FREE_RE = re.compile(r"\b(\w*(?:Free|free|Destroy|Destroy\w*)\w*)\s*\(")
LOCK_RE = re.compile(r"\b(EnterCriticalSection|LeaveCriticalSection|LocalLock|GlobalLock|"
                     r"LocalUnlock|GlobalUnlock|WaitSemaphore|SignalSemaphore|CreateSemaphore|"
                     r"LockData|UnlockData|Disable|Enable)\b")
MESSAGE_MACROS = re.compile(r"\bcase\s+([A-Z][A-Z0-9_]{2,})\s*:")


@dataclass
class Description:
    symbol_id: str
    hash: str
    summary: str = ""
    detail: list[str] = field(default_factory=list)
    params: dict[str, str] = field(default_factory=dict)
    returns: str = ""
    side_effects: list[str] = field(default_factory=list)
    notes: list[str] = field(default_factory=list)
    curated: bool = False
    author: str = "derived"
    stale: bool = False

    def to_dict(self) -> dict[str, Any]:
        return {
            "hash": self.hash, "summary": self.summary, "detail": self.detail,
            "params": self.params, "returns": self.returns,
            "side_effects": self.side_effects, "notes": self.notes,
        }


# ---------------------------------------------------------------------------
# evidence collection
# ---------------------------------------------------------------------------

_GLOBAL_CACHE: dict[str, dict[str, Symbol]] = {}


def _global_index(idx: Index) -> dict[str, dict[str, Symbol]]:
    """Per-module map of module-level variable names (built once per run)."""
    if _GLOBAL_CACHE:
        return _GLOBAL_CACHE
    by_module: dict[str, dict[str, Symbol]] = {}
    for sym in idx.symbols:
        if sym.kind not in (GLOBAL,):
            continue
        info = idx.files.get(sym.path)
        key = info.module if info else os.path.dirname(sym.path)
        by_module.setdefault(key, {}).setdefault(sym.name, sym)
        if sym.lang == "asm":
            by_module.setdefault("*asm", {}).setdefault(sym.name, sym)
    _GLOBAL_CACHE.update(by_module)
    return _GLOBAL_CACHE


class Evidence:
    """Facts read straight out of one symbol's source text."""

    def __init__(self, config: Config, idx: Index, sym: Symbol) -> None:
        self.config = config
        self.idx = idx
        self.sym = sym
        try:
            lines = read_source(config.root / sym.path).splitlines()
        except OSError:
            lines = []
        start = max(0, sym.line_start - 1)
        end = min(len(lines), max(sym.line_end, sym.line_start))
        self.lines = lines
        self.body_lines = lines[start:end]
        self.body = "\n".join(self.body_lines)
        self.offset = start
        self.callees = [u for u in idx.uses_from(sym.id)]
        self.globals_written: list[tuple[str, int]] = []
        self.globals_read: list[tuple[str, int]] = []
        self.returns: list[tuple[int, str]] = []
        self.branches = 0
        self.loops = 0
        self.switches: list[str] = []
        self.inline_asm: list[int] = []
        self.alloc_calls: list[str] = []
        self.free_calls: list[str] = []
        self.locks: list[str] = []
        self.locals_declared: list[str] = []
        self._scan()

    # -- helpers -----------------------------------------------------------
    def line_no(self, index: int) -> int:
        return self.offset + index + 1

    def _known_globals(self) -> dict[str, Symbol]:
        table = _global_index(self.idx)
        info = self.idx.files.get(self.sym.path)
        module = info.module if info else os.path.dirname(self.sym.path)
        out: dict[str, Symbol] = {}
        out.update(table.get(module, {}))
        if self.sym.lang == "asm":
            for name, sym in table.get("*asm", {}).items():
                out.setdefault(name, sym)
        return out

    def _scan(self) -> None:
        globals_ = self._known_globals() if self.sym.lang == "c" else {}
        for i, raw in enumerate(self.body_lines):
            line = raw
            stripped = line.strip()
            if self.sym.lang == "c":
                if re.match(r"^if\s*\(", stripped):
                    self.branches += 1
                if re.match(r"^(for|while|do)\b", stripped):
                    self.loops += 1
                if re.match(r"^switch\s*\(", stripped):
                    self.switches.append(stripped)
                m = MESSAGE_MACROS.search(stripped)
                if m and re.search(r"\bWM_[A-Z0-9_]+|\b[A-Z]{3,}_[A-Z0-9_]+", m.group(1)):
                    pass
            m = re.search(r"\breturn\b\s*(.*?);", stripped)
            if m:
                self.returns.append((self.line_no(i), m.group(1).strip()[:60]))
            for name in globals_:
                if re.search(rf"\b{re.escape(name)}\b", stripped):
                    if re.search(rf"\b{re.escape(name)}\s*(?:\[[^\]]*\])?\s*(?:=[^=]|\+=|-=|\|=|&=)", stripped) \
                            or self.sym.lang == "asm":
                        self.globals_written.append((name, self.line_no(i)))
                    else:
                        self.globals_read.append((name, self.line_no(i)))
            for m in ALLOC_RE.finditer(stripped):
                self.alloc_calls.append(m.group(1))
            for m in FREE_RE.finditer(stripped):
                self.free_calls.append(m.group(1))
            for m in LOCK_RE.finditer(stripped):
                self.locks.append(m.group(1))
            if re.search(r"\b_?asm\b|\b__asm\b", stripped):
                self.inline_asm.append(self.line_no(i))
            if self.sym.lang == "c":
                m = re.match(r"^\s*(?:register\s+|static\s+|unsigned\s+|signed\s+|const\s+)*"
                             r"([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*(?:=[^;]*)?;\s*$",
                             stripped)
                if m and m.group(1) not in ("return", "if", "else", "case", "break"):
                    self.locals_declared.append(m.group(2))

    # -- summarised facts ---------------------------------------------------
    def callee_names(self) -> list[str]:
        seen: list[str] = []
        for use in self.callees:
            if use.to_name not in seen:
                seen.append(use.to_name)
        return seen

    def param_evidence(self, name: str) -> list[str]:
        if not name:
            return []
        pat = re.escape(name)
        facts: list[str] = []
        for use in self.callees:
            pass
        for i, raw in enumerate(self.body_lines):
            for m in re.finditer(rf"([A-Za-z_]\w*)\s*\(([^()]*(?:\({1}[^()]*\)[^()]*)*)\)", raw):
                fname, args = m.group(1), m.group(2)
                parts = [a.strip() for a in args.split(",")]
                for pos, arg in enumerate(parts, start=1):
                    if re.search(rf"\b{pat}\b", arg):
                        facts.append(f"passed as argument {pos} of "
                                     f"`{fname}()` at line {self.line_no(i)}")
                        break
        for i, raw in enumerate(self.body_lines):
            s = raw.strip()
            m = re.match(rf"^if\s*\(\s*!?\s*{pat}\b", s)
            if m:
                facts.append(f"tested by the condition at line {self.line_no(i)}")
            m = re.match(rf"^(?:return|.*=\s*)\s*\(?\s*{pat}\b\s*(?:;|\))", s)
            if m:
                facts.append(f"returned to the caller (line {self.line_no(i)})")
            m = re.search(rf"\b{pat}\s*\[", s)
            if m:
                facts.append(f"used as an index into a table at line {self.line_no(i)}")
            m = re.search(rf"\b{pat}\s*(?:\.|->)\s*([A-Za-z_]\w*)", s)
            if m:
                facts.append(f"dereferenced to read field `{m.group(1)}` at line {self.line_no(i)}")
            m = re.search(rf"\b{pat}\s*=\s*(?!=[^=])", s)
            if m:
                facts.append(f"assigned a new value at line {self.line_no(i)}")
        out: list[str] = []
        for f in facts:
            if f not in out:
                out.append(f)
        return out[:4]

    def return_summary(self) -> str:
        if not self.returns:
            if self.sym.lang == "asm":
                return "The procedure leaves its result in `ax` and returns via " \
                       f"`{self.sym.asm.return_insn or 'ret'}`." if self.sym.asm else ""
            return "The function contains no `return` statement, so it is a `void` routine."
        values: list[str] = []
        for _, expr in self.returns:
            key = expr or "void"
            if key not in values:
                values.append(key)
        shown = ", ".join(f"`{v}`" for v in values[:6])
        if len(values) > 6:
            shown += f" and {len(values) - 6} more expressions"
        text = f"Returns at {plural(len(self.returns), 'point')}: {shown}."
        errors = [v for v in values if re.fullmatch(r"(FALSE|NULL|0|-1|0L)", v)]
        if errors:
            text += f" The values {', '.join('`'+e+'`' for e in errors)} are success/failure " \
                    f"codes; **Inferred**: they mark the failure paths of the enclosing `if` tests."
        return text


# ---------------------------------------------------------------------------
# derived description
# ---------------------------------------------------------------------------

def _signature_phrase(sym: Symbol) -> str:
    if sym.lang == "asm":
        attrs = sym.signature.replace("PROC", "").replace("<", " ").replace(">", " ").strip()
        return f"assembly procedure `{sym.name}`" + (f" declared as {attrs}" if attrs else "")
    ret = one_line(sym.return_type, 40) or "void"
    return f"{sym.kind} `{sym.name}` returning `{ret}`"


def derive(config: Config, idx: Index, sym: Symbol) -> Description:
    ev = Evidence(config, idx, sym)
    desc = Description(symbol_id=sym.id, hash=sym.hash, author="derived")
    where = f"{sym.path}, lines {sym.line_start}-{sym.line_end}"
    callees = ev.callee_names()

    fields = parse_comment_fields(sym.comment)
    fields = {k: v for k, v in fields.items() if v.strip(" ?-\t.\n") != ""}
    arg_docs = _argument_docs(fields.get("arguments", ""))

    # ---- summary ---------------------------------------------------------
    comment_summary = _first_sentence(fields.get("description") or sym.comment)
    header_note = sym.header_comment or ""
    header_summary = "" if is_prototype_note(header_note) else _first_sentence(header_note)
    if comment_summary:
        desc.summary = comment_summary
        desc.notes.append("Summary quoted from the comment block in the source.")
    elif header_summary:
        desc.summary = header_summary
        desc.notes.append("Summary quoted from the module header (`Routines:` listing) of the file.")
    else:
        kind = KIND_WORDS.get(sym.kind, sym.kind)
        where = f"`{sym.path}`, lines {sym.line_start}-{sym.line_end}"
        sentence = f"`{sym.name}` is a {_linkage_word(sym)}{kind} defined in {where}."
        if callees:
            sentence += (f" It calls {_list(callees, 4)}"
                         f" ({plural(len(ev.callees), 'call site')}).")
        else:
            sentence += " It makes no call to another documented routine."
        if ev.globals_written:
            uniq = _uniq(n for n, _ in ev.globals_written)
            sentence += f" It writes {_list(uniq, 4)}."
        if sym.lang == "asm" and sym.asm is not None and sym.asm.convention:
            sentence += f" Entered with a {sym.asm.convention} call."
        desc.summary = sentence
        desc.notes.append("No description comment exists in the source for this symbol, so the "
                          "summary states only what the code itself shows.")
    if is_prototype_note(header_note):
        desc.notes.append(f"Declared in the module header as `{one_line(header_note, 160)}`.")

    # ---- behaviour -------------------------------------------------------
    detail: list[str] = []
    detail.append(f"Defined in `{sym.path}` at lines {sym.line_start}-{sym.line_end}"
                  f" ({plural(sym.line_end - sym.line_start + 1, 'line')}).")
    if callees:
        detail.append(f"The body calls {plural(len(ev.callees), 'site')} into "
                      f"{plural(len(callees), 'routine')}: {_list(callees, 8)}.")
    else:
        detail.append("The body contains no detected call to another documented routine.")
    if ev.globals_written:
        uniq = _uniq(f"{n} (line {ln})" for n, ln in ev.globals_written)
        detail.append(f"Module-level state written: {_list(uniq, 6)}.")
    if ev.globals_read:
        uniq = _uniq(n for n, ln in ev.globals_read)
        detail.append(f"Module-level state read: {_list(uniq, 8)}.")
    if sym.lang == "c":
        shape = f"Control flow: {plural(ev.branches, 'conditional')}, {plural(ev.loops, 'loop')}"
        if ev.switches:
            shape += f", {plural(len(ev.switches), 'switch statement')}"
        detail.append(shape + ".")
    if sym.has_inline_asm or ev.inline_asm:
        detail.append("The body contains inline assembly (line"
                      f"{'s' if len(ev.inline_asm) > 1 else ''} "
                      f"{_list([str(n) for n in ev.inline_asm[:6]], 6)}).")
    if sym.lang == "asm" and sym.asm is not None:
        a = sym.asm
        detail.append(
            f"Calling convention: {'`' + a.convention + '`' if a.convention else 'not declared'}; "
            f"registers saved by the prologue: {_list(a.saved_regs, 8) if a.saved_regs else 'none listed'}; "
            f"registers written by the body: {_list(a.regs_written, 10) if a.regs_written else 'none detected'}."
        )
        detail.append(
            f"**Inferred** clobbers (written but neither listed as saved nor pushed/popped): "
            f"{_list(a.clobbers, 10) if a.clobbers else 'none'}. Return instruction: "
            f"`{a.return_insn or 'end of file'}`"
            + (f"; bytes of arguments popped by the callee: {a.stack_adjust}." if a.stack_adjust else ".")
        )
        if a.locals_:
            detail.append(f"Stack locals declared in the body: {_list(a.locals_, 8)}.")
        if a.labels:
            detail.append(f"{plural(len(a.labels), 'local jump label')}: {_list(a.labels, 10)}. "
                          "Local labels are internal control-flow targets, not entry points.")
        if a.externs:
            detail.append(f"Alternate/extra entry points declared public: {_list(a.externs, 8)}.")
    if sym.kind in (MACRO, ASM_MACRO):
        detail.append(f"Implemented as a text macro with "
                      f"{plural(len(sym.params), 'parameter')}: "
                      f"{_list([p.name for p in sym.params], 8) if sym.params else 'no parameters'}.")
    if sym.kind == PROTOTYPE:
        decl = idx.declared_in.get(sym.id, [])
        detail.append(f"This is a declaration only: {plural(len(decl), 'occurrence')} in this tree "
                      f"({_list(decl, 6)}) and no definition. It is marked **external**.")

    # ---- parameters ------------------------------------------------------
    for param in sym.params:
        evidence = ev.param_evidence(param.name)
        ptype = param.type or ("argument" if sym.lang == "asm" else "unspecified type")
        if param.name in arg_docs:
            documented = arg_docs[param.name]
            extra = f" Static evidence: {'; '.join(evidence)}." if evidence else ""
            desc.params[param.name] = (f"`{ptype}` — {documented} "
                                       f"(as documented by the source comment).{extra}")
        elif evidence:
            desc.params[param.name] = f"`{ptype}` — " + "; ".join(evidence) + "."
        else:
            desc.params[param.name] = (f"`{ptype}` — no use of this parameter could be located in "
                                       f"the body text; **Inferred** unused or consumed by an "
                                       f"expanding macro.")

    # ---- returns ---------------------------------------------------------
    static_returns = ev.return_summary()
    if fields.get("returns") or fields.get("error_returns"):
        parts = []
        if fields.get("returns"):
            parts.append(f"Documented return: {fields['returns']}.")
        if fields.get("error_returns"):
            parts.append(f"Documented error return: {fields['error_returns']}.")
        parts.append("Quoted from the source comment block.")
        parts.append(static_returns)
        desc.returns = " ".join(p for p in parts if p)
    else:
        desc.returns = static_returns

    # ---- side effects ----------------------------------------------------
    if ev.globals_written:
        desc.side_effects.append("Modifies module-level state: "
                                 + _list(_uniq(n for n, _ in ev.globals_written), 8) + ".")
    if ev.alloc_calls:
        desc.side_effects.append("Calls allocation routines: "
                                 + _list(_uniq(ev.alloc_calls), 6) + ".")
    if ev.free_calls:
        desc.side_effects.append("Calls deallocation routines: "
                                 + _list(_uniq(ev.free_calls), 6) + ".")
    if ev.locks:
        desc.side_effects.append("Takes or releases locks/semaphores: "
                                 + _list(_uniq(ev.locks), 6) + ".")
    if fields.get("side_effects"):
        desc.side_effects.insert(0, "Documented side effects: " + fields["side_effects"]
                                    + " (source comment block).")
    if not desc.side_effects:
        desc.side_effects.append("No module-level write, allocation or locking call was detected "
                                 "in the body.")

    # ---- memory ownership / thread safety -------------------------------
    if ev.alloc_calls and ev.free_calls:
        desc.notes.append("**Inferred**: both allocation and deallocation appear in the body; "
                          "ownership transfers are not documented in the source.")
    elif ev.alloc_calls:
        desc.notes.append("**Inferred**: memory is allocated here and not released in this routine, "
                          "so the caller owns the result unless a later call frees it.")
    if ev.locks:
        desc.notes.append("**Inferred**: the body touches semaphores/locks, so it is not simply "
                          "reentrant; the exact locking discipline is not documented.")
    elif sym.lang == "c" and ev.globals_written:
        desc.notes.append("**Inferred** thread/interrupt safety: the routine writes module-level "
                          "state without any locking call, so concurrent or re-entrant use would "
                          "race. Windows 3.1 is cooperatively multitasked, which normally makes "
                          "this safe; this is a property of the platform, not of the code.")
    if sym.conditions:
        desc.notes.append("Compiled only under: " + ", ".join(f"`{c}`" for c in sym.conditions) + ".")
    if fields.get("registers_preserved") or fields.get("registers_destroyed"):
        documented_destroyed = _reg_set(fields.get("registers_destroyed", ""))
        computed = set(sym.asm.clobbers) if sym.asm else set()
        note = ("Source comment block: registers preserved "
                f"{_list(_reg_order(fields.get('registers_preserved', '')), 12) if fields.get('registers_preserved') else 'not stated'}, "
                f"destroyed {_list(_reg_order(fields.get('registers_destroyed', '')), 12) if fields.get('registers_destroyed') else 'not stated'}.")
        if documented_destroyed and computed:
            missing = sorted(documented_destroyed - computed)
            extra = sorted(computed - documented_destroyed)
            if not missing and not extra:
                note += " The static analysis agrees with this list."
            else:
                bits = []
                if missing:
                    bits.append("the analysis did not see writes to " + _list(missing, 8))
                if extra:
                    bits.append("the analysis additionally saw writes to " + _list(extra, 8))
                note += " **Inferred** differences: " + "; ".join(bits) + "."
        desc.notes.append(note)
    if fields.get("calls"):
        documented_calls = [c.strip() for c in re.split(r"[,\s]+", fields["calls"]) if c.strip()]
        parsed = {c.lower() for c in callees}
        unparsed = [c for c in documented_calls if c.lower() not in parsed]
        note = f"Source comment block lists calls to {_list(documented_calls, 8)}."
        if unparsed:
            note += (" **Inferred** the parser did not see a direct call to "
                     + _list(unparsed, 6)
                     + ", which usually means the call is inside a macro expansion, a jump "
                       "table or a call the compiler emitted.")
        desc.notes.append(note)
    if fields.get("warning"):
        desc.notes.append("Warning from the source comment block: " + fields["warning"])
    if fields.get("linkage") and len(fields["linkage"]) > 3:
        desc.notes.append("Linkage/entry notes from the source comment block: " + fields["linkage"])
    if fields.get("history"):
        desc.notes.append("History recorded in the source comment block: "
                          + one_line(fields["history"], 300))
    return desc


def _argument_docs(text: str) -> dict[str, str]:
    """Map parameter names to the description the source comment gives them."""
    out: dict[str, str] = {}
    for raw in (text or "").splitlines():
        line = raw.strip()
        m = re.match(r"^([A-Za-z_][\w,\s]*?)\s*[-:]\s*(.+)$", line)
        if not m:
            continue
        names, doc = m.group(1), m.group(2).strip()
        for name in re.split(r"[,/]", names):
            name = name.strip()
            if re.fullmatch(r"[A-Za-z_]\w*", name):
                out.setdefault(name, doc)
    return out


_REG_ORDER = ["ax", "bx", "cx", "dx", "si", "di", "bp", "sp", "es", "cs", "ss", "ds", "fs", "gs"]


def _reg_set(text: str) -> set[str]:
    return {r.strip().lower() for r in re.split(r"[,\s]+", text or "") if r.strip()}


def _reg_order(text: str) -> list[str]:
    regs = _reg_set(text)
    rank = {r: i for i, r in enumerate(_REG_ORDER)}
    return sorted(regs, key=lambda r: (rank.get(r, 99), r))


def _first_sentence(text: str) -> str:
    text = one_line(text or "")
    if not text:
        return ""
    m = re.match(r"^(.{15,220}?[.!?])(?:\s|$)", text + " ")
    candidate = m.group(1) if m else text[:200]
    candidate = candidate.strip(" -:;,")
    if len(candidate) < 15:
        return ""
    return candidate


def _uniq(values) -> list[str]:
    out: list[str] = []
    for v in values:
        if v not in out:
            out.append(v)
    return out


def _list(values: list[str], limit: int) -> str:
    values = [v for v in values if v]
    if not values:
        return "none"
    shown = values[:limit]
    text = ", ".join(f"`{v}`" for v in shown)
    if len(values) > limit:
        text += f" and {len(values) - limit} more"
    return text


# ---------------------------------------------------------------------------
# curated layer
# ---------------------------------------------------------------------------

def load_curated(config: Config) -> dict[str, dict[str, Any]]:
    out: dict[str, dict[str, Any]] = {}
    for path in sorted(config.descriptions_path.glob("*.json")):
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            continue
        for sid, entry in (data.get("symbols") or {}).items():
            entry = dict(entry)
            entry["_file"] = path.name
            out[sid] = entry
    return out


def merge(curated: dict[str, dict[str, Any]], derived: Description, sym: Symbol) -> Description:
    entry = curated.get(sym.id)
    if not entry:
        return derived
    desc = Description(
        symbol_id=sym.id, hash=sym.hash,
        summary=entry.get("summary") or derived.summary,
        detail=list(entry.get("detail") or derived.detail),
        params={**derived.params, **(entry.get("params") or {})},
        returns=entry.get("returns") or derived.returns,
        side_effects=list(entry.get("side_effects") or derived.side_effects),
        notes=list(entry.get("notes") or derived.notes),
        curated=True, author=entry.get("author", "curated"),
    )
    if entry.get("hash") and entry["hash"] != sym.hash:
        desc.stale = True
    return desc


def run(config: Config, idx: Index, verbose: bool = True) -> dict[str, Any]:
    curated = load_curated(config)
    derived_count = 0
    curated_count = 0
    stale: list[str] = []
    cache_dir = config.cache_path / "descriptions"
    cache_dir.mkdir(parents=True, exist_ok=True)
    progress_path = cache_dir / "progress.json"
    progress: dict[str, Any] = {"built": {}, "stale": []}
    batch: dict[str, list[str]] = {}
    for sym in idx.symbols:
        if not config.in_scope(sym.path):
            continue
        desc = derive(config, idx, sym)
        merged = merge(curated, desc, sym)
        if merged.curated:
            curated_count += 1
            if merged.stale:
                stale.append(f"{sym.qualified} ({sym.path}:{sym.line_start})")
        else:
            derived_count += 1
        idx.descriptions = getattr(idx, "descriptions", {})
        idx.descriptions[sym.id] = merged
        batch.setdefault(sym.path, []).append(f"{sym.id}:{sym.hash}")
    progress["built"] = batch
    progress["stale"] = stale
    progress_path.write_text(json.dumps(progress, sort_keys=True), encoding="utf-8")
    return {"curated": curated_count, "derived": derived_count, "stale": stale,
            "missing_curated": sorted(set(curated) - {s.id for s in idx.symbols})}


# ---------------------------------------------------------------------------
# helper for the curated workflow
# ---------------------------------------------------------------------------

def emit_skeleton(config: Config, idx: Index, paths: list[str] | None = None,
                  names: list[str] | None = None, module: str = "") -> Path:
    """Write a skeleton JSON of symbol IDs + hashes for hand-written prose.

    `python -m docgen --emit-curated --scope WIN31/CORE/GDI` produces
    `descriptions/_skeleton.json`; fill in the prose, drop the entries you do not
    want into `descriptions/<module>.json`, and the pipeline will pick them up.
    """
    selected = []
    for sym in idx.symbols:
        if not config.in_scope(sym.path) or not (sym.is_callable and sym.defined):
            continue
        if paths and not any(sym.path == p for p in paths):
            continue
        if names and sym.name.upper() not in {n.upper() for n in names}:
            continue
        selected.append(sym)
    payload = {
        "module": module or config.scope_label,
        "symbols": {
            s.id: {
                "hash": s.hash,
                "summary": "",
                "detail": [],
                "params": {},
                "returns": "",
                "side_effects": [],
                "notes": [],
                "author": "hand-written",
                "_where": f"{s.path}:{s.line_start}-{s.line_end}",
                "_name": s.qualified,
            }
            for s in sorted(selected, key=lambda s: (s.path, s.line_start))
        },
    }
    path = config.descriptions_path / "_skeleton.json"
    path.write_text(json.dumps(payload, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return path
