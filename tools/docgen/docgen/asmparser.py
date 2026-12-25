"""Dialect-aware assembly parser.

Covers the dialects present in this codebase:
- MASM with cmacros.inc (``cProc``/``cBegin``/``cEnd`` + ``parmW`` etc.)
- MASM ``NAME PROC NEAR|FAR`` ... ``ENDP`` and ``PUBLIC``/``EXTRN``
- GAS (``.globl``, ``.type name,@function``, ``name:``) basics

Local jump labels (``.L*``, ``$_*``, plain labels only referenced inside one
procedure body) are separated from real entry points: only public/declared
procedure entry points become function symbols.
"""
from __future__ import annotations

import re
from pathlib import Path

from .cparser import module_for, preproc_at
from .models import FileFacts, Parameter, Symbol
from .util import clean_comment, read_source

REGISTERS = {
    "al", "ah", "ax", "bl", "bh", "bx", "cl", "ch", "cx", "dl", "dh", "dx",
    "si", "di", "bp", "sp", "ip", "cs", "ds", "es", "ss", "fs", "gs",
    "eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp", "eip",
    "eflags", "flags", "xmm0", "ymm0", "st", "st0",
}
PARM_RE = re.compile(r"^\s*(parm\w*)\s*(?:<([^>]*)>|(.+?))\s*$", re.I)
CPROC_RE = re.compile(r"^\s*cProc\s+([A-Za-z_@$?][\w@$?]*)\s*(?:,\s*<([^>]*)>)?\s*(?:,\s*<([^>]*)>)?", re.I)
PROC_RE = re.compile(r"^\s*([A-Za-z_@$?][\w@$?]*)\s+PROC\b\s*(.*)$", re.I)
PUBLIC_RE = re.compile(r"^\s*(?:public|\.globl|\.global|global)\s+(.+)$", re.I)
EXTRN_RE = re.compile(r"^\s*(?:extrn|extern|\.extern)\s+([A-Za-z_@$?][\w@$?]*)\s*(?::\s*(\w+))?", re.I)
TYPE_RE = re.compile(r"^\s*\.type\s+([A-Za-z_@$?][\w@$?]*)\s*,\s*@?%?function", re.I)
LABEL_RE = re.compile(r"^\s*([A-Za-z_@$?.$][\w@$?.$]*):")
GAS_LABEL_RE = re.compile(r"^([A-Za-z_.$][\w.$]*):")


def _strip_comment_masm(line: str) -> str:
    # ';' starts a comment in MASM/GAS unless inside quotes (approximate:
    # take the first ';' that is not inside single/double quotes)
    in_s = in_d = False
    for i, ch in enumerate(line):
        if ch == "'" and not in_d:
            in_s = not in_s
        elif ch == '"' and not in_s:
            in_d = not in_d
        elif ch == ";" and not in_s and not in_d:
            return line[:i]
    return line


def _preceding_asm_comment(lines: list[str], start_idx: int) -> str:
    """Collect contiguous ';' comment lines immediately above (0-based idx)."""
    parts = []
    j = start_idx - 1
    while j >= 0:
        stripped = lines[j].strip()
        if stripped.startswith(";"):
            parts.append(lines[j][lines[j].index(";"):])
            j -= 1
            continue
        if stripped == "" and parts:
            j -= 1
            continue
        break
    parts.reverse()
    return clean_comment("\n".join(parts))


def _registers_in(body_lines: list[str]) -> list[str]:
    found = set()
    for line in body_lines:
        code = _strip_comment_masm(line).lower()
        for reg in re.findall(r"\b[a-z][a-z0-9]*\b", code):
            if reg in REGISTERS:
                found.add(reg)
    order = ["al", "ah", "ax", "bl", "bh", "bx", "cl", "ch", "cx", "dl", "dh", "dx",
             "si", "di", "bp", "sp", "cs", "ds", "es", "ss", "eax", "ebx", "ecx",
             "edx", "esi", "edi", "ebp", "esp", "eip"]
    return [r for r in order if r in found]


def _is_local_label(name: str) -> bool:
    return name.startswith(".") or name.startswith("$_") or name[0].isdigit()


def parse_asm_file(path: Path, rel: str, base: str):
    src = read_source(path)
    lines = src.splitlines()
    module = module_for(rel, base)
    dialect = "Assembly (MASM)"
    if re.search(r"^\s*\.(globl|type|section|asciz)\b", src, re.M) and not re.search(r"\bPROC\b", src, re.I):
        dialect = "Assembly (GAS)"

    # Public names + function-typed names first pass.
    public_names: set[str] = set()
    function_typed: set[str] = set()
    externs: list[dict] = []
    for i, line in enumerate(lines, start=1):
        code = _strip_comment_masm(line)
        m = PUBLIC_RE.match(code)
        if m:
            for tok in re.split(r"[,\s]+", m.group(1).strip()):
                tok = tok.rstrip(":")
                if tok:
                    public_names.add(tok)
        m = EXTRN_RE.match(code)
        if m and m.group(1).lower() not in public_names:
            externs.append({"name": m.group(1), "line": i, "type": (m.group(2) or "").lower()})
        m = TYPE_RE.match(code)
        if m:
            function_typed.add(m.group(1))

    symbols: list[Symbol] = []
    facts = FileFacts(path=rel, language=dialect, parse_method="asm-dialect")
    facts.externs = externs
    facts.comments_header = _preceding_asm_comment(lines, 0)
    if not facts.comments_header:
        head = [ln for ln in lines[:40] if ln.strip().startswith(";")]
        facts.comments_header = clean_comment("\n".join(head))[:500]

    i = 0
    n = len(lines)
    while i < n:
        line = lines[i]
        code = _strip_comment_masm(line)

        m_cproc = CPROC_RE.match(code)
        m_proc = PROC_RE.match(code)
        if m_cproc:
            name = m_cproc.group(1)
            flags = (m_cproc.group(2) or "").strip()
            saved = (m_cproc.group(3) or "").strip()
            params: list[Parameter] = []
            j = i + 1
            while j < n and not re.match(r"^\s*cBegin\b", _strip_comment_masm(lines[j]), re.I):
                pm = PARM_RE.match(_strip_comment_masm(lines[j]))
                if pm:
                    ptype = pm.group(1)
                    for pname in re.split(r"[,\s]+", (pm.group(2) or pm.group(3) or "").strip()):
                        if pname:
                            params.append(Parameter(name=pname, type=ptype, raw=f"{ptype} {pname}"))
                j += 1
            # find cEnd
            k = j
            while k < n and not re.match(r"^\s*cEnd\b", _strip_comment_masm(lines[k]), re.I):
                k += 1
            end_idx = min(k, n - 1)
            body = lines[i:end_idx + 1]
            signature = f"{name} cProc" + (f" <{flags}>" if flags else "") + (f" <{saved}>" if saved else "")
            symbols.append(Symbol(
                name=name, qualified_name=name, signature=signature, file=rel,
                start_line=i + 1, end_line=end_idx + 1, language=dialect,
                module=module, kind="asm-proc",
                linkage=("public" if "public" in flags.lower() or name in public_names else "internal (cProc)"),
                params=params, definition="\n".join(body),
                comment=_preceding_asm_comment(lines, i),
                preproc=preproc_at(lines, i + 1),
                asm_registers=_registers_in(body), asm_public=name in public_names,
            ))
            i = end_idx + 1
            continue

        if m_proc and not _is_local_label(m_proc.group(1)):
            name = m_proc.group(1)
            rest = m_proc.group(2).strip()
            k = i + 1
            while k < n and not re.match(rf"^\s*{re.escape(name)}\s+ENDP\b", _strip_comment_masm(lines[k]), re.I):
                k += 1
            end_idx = min(k, n - 1)
            body = lines[i:end_idx + 1]
            params = []
            for tok in re.split(r"[,\s]+", rest):
                if tok and tok.upper() not in {"NEAR", "FAR", "NEARPTR", "FARPTR", "PUBLIC", "PRIVATE"}:
                    params.append(Parameter(name=tok, type="", raw=tok))
            symbols.append(Symbol(
                name=name, qualified_name=name,
                signature=f"{name} PROC {rest}".strip(), file=rel,
                start_line=i + 1, end_line=end_idx + 1, language=dialect,
                module=module, kind="asm-proc",
                linkage="public" if name in public_names else "internal",
                params=params, definition="\n".join(body),
                comment=_preceding_asm_comment(lines, i),
                preproc=preproc_at(lines, i + 1),
                asm_registers=_registers_in(body), asm_public=name in public_names,
            ))
            i = end_idx + 1
            continue

        # GAS-style: public/function-typed label with a body until next entry label
        m_lab = GAS_LABEL_RE.match(code.strip()) if dialect.endswith("GAS") else None
        if m_lab:
            name = m_lab.group(1)
            if name in public_names or name in function_typed:
                k = i + 1
                while k < n:
                    nxt = _strip_comment_masm(lines[k]).strip()
                    nm = GAS_LABEL_RE.match(nxt)
                    if nm and (nm.group(1) in public_names or nm.group(1) in function_typed):
                        break
                    k += 1
                end_idx = k - 1
                body = lines[i:end_idx + 1]
                symbols.append(Symbol(
                    name=name, qualified_name=name, signature=f"{name}:", file=rel,
                    start_line=i + 1, end_line=end_idx + 1, language=dialect,
                    module=module, kind="asm-proc", linkage="public",
                    definition="\n".join(body),
                    comment=_preceding_asm_comment(lines, i),
                    preproc=preproc_at(lines, i + 1),
                    asm_registers=_registers_in(body), asm_public=True,
                ))
                i = end_idx + 1
                continue
        i += 1

    symbols.sort(key=lambda s: (s.start_line, s.name))
    return symbols, facts


def asm_call_references(rel: str, lines: list[str], symbols_in_file: list[Symbol]) -> list[tuple]:
    """Return (target_name, line, kind) for call/jmp/bl to non-local targets."""
    out = []
    ranges = [(s.start_line, s.end_line, s.name) for s in symbols_in_file]
    local_labels: dict[str, set] = {}
    for idx, line in enumerate(lines, start=1):
        code = _strip_comment_masm(line)
        lm = LABEL_RE.match(code.strip())
        if lm and _is_local_label(lm.group(1)):
            owner = next((nm for a, b, nm in ranges if a <= idx <= b), "")
            local_labels.setdefault(owner, set()).add(lm.group(1).lower())
    for idx, line in enumerate(lines, start=1):
        code = _strip_comment_masm(line)
        owner = next((nm for a, b, nm in ranges if a <= idx <= b), "")
        for m in re.finditer(r"\b(call|jmp|b|bl)\s+([A-Za-z_@$?][\w@$?.]*)\b", code, re.I):
            instr, target = m.group(1).lower(), m.group(2)
            if _is_local_label(target):
                continue
            if target.lower() in local_labels.get(owner, set()):
                continue
            # bare local labels referenced only inside their own proc:
            if owner and target.lower() != owner.lower():
                # a label defined inside the same proc body is local
                defined_inside = any(
                    a <= (ln) <= b and re.match(rf"^\s*{re.escape(target)}\s*:", _strip_comment_masm(lines[ln - 1]), re.I)
                    for a, b, nm in ranges if nm == owner
                    for ln in range(a, b + 1)
                )
                if defined_inside and target.lower() not in {s.name.lower() for s in symbols_in_file}:
                    continue
            kind = "asm-call" if instr in ("call", "bl", "b") else "asm-jmp"
            out.append((target, idx, kind, owner))
    return out
