"""Dialect-aware x86 assembly front-end.

Handles the Microsoft cmacros style used throughout the Windows 3.1 sources
(`cProc name,<FAR,PUBLIC,LOADDS>,<si,di>` ... `cEnd`), classic MASM/TASM
`NAME PROC ... NAME ENDP`, MASM `MACRO`/`ENDM`, `PUBLIC`/`EXTRN`/`ExternFP`
declarations, plus GAS (AT&T/Intel) and NASM syntax for completeness.

Real entry points (PUBLIC/`.globl`/`cProc,<...,PUBLIC,...>`/`PROC`) are
separated from local jump labels, which are only recorded inside the enclosing
procedure.
"""
from __future__ import annotations

import re

from ..model import (
    ASM_MACRO, ASM_PROC, GLOBAL, CONSTANT, AsmInfo, FileInfo, Param, Symbol,
)
from ..util import short_hash, source_hash
from .comments import asm_header_block, clean_block, is_prototype_note, leading_comment, module_header, parse_comment_fields

REG8 = {"al", "ah", "bl", "bh", "cl", "ch", "dl", "dh"}
REG16 = {"ax", "bx", "cx", "dx", "si", "di", "bp", "sp"}
REG32 = {"eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp"}
SEGREG = {"es", "cs", "ss", "ds", "fs", "gs"}
REGISTERS = REG8 | REG16 | REG32 | SEGREG

# opcode -> (writes first operand, also reads first operand)
_OPS = {
    "mov": (True, False), "movzx": (True, False), "movsx": (True, False),
    "lea": (True, False), "pop": (True, False), "lods": (True, False),
    "lodsw": (True, False), "lodsb": (True, False),
    "add": (True, True), "adc": (True, True), "sub": (True, True), "sbb": (True, True),
    "and": (True, True), "or": (True, True), "xor": (True, True), "cmp": (False, True),
    "test": (False, True), "inc": (True, True), "dec": (True, True), "neg": (True, True),
    "not": (True, True), "shl": (True, True), "shr": (True, True), "sar": (True, True),
    "sal": (True, True), "rol": (True, True), "ror": (True, True), "rcl": (True, True),
    "rcr": (True, True), "xchg": (True, True), "imul": (True, True), "mul": (True, False),
    "idiv": (True, False), "div": (True, False), "push": (False, True),
    "stos": (True, False), "stosb": (True, False), "stosw": (True, False),
    "out": (False, True), "in": (True, False), "xlat": (True, False),
}
_NO_OPERAND_READS = {"call", "jmp", "ret", "retf", "retn", "nop", "push", "pushf", "pop", "popf",
                     "clc", "stc", "cld", "std", "cli", "sti", "int", "iret", "iretd",
                     "cmp", "test", "loop", "jz", "jnz", "je", "jne", "jc", "jnc", "ja", "jb",
                     "jae", "jbe", "jg", "jl", "jge", "jle", "js", "jns", "jo", "jno",
                     "jcxz", "jecxz", "db", "dw", "dd", "dq", "equ", "=", "even", "align"}

_JUMP_MNEMONICS = {"jmp", "loop", "loopz", "loopnz", "loope", "loopne", "jcxz", "jecxz",
                   "jz", "jnz", "je", "jne", "jc", "jnc", "ja", "jb", "jae", "jbe", "jg", "jl",
                   "jge", "jle", "js", "jns", "jo", "jno", "jp", "jnp", "jpe", "jpo",
                   "call", "ret", "retn", "retf", "iret", "iretd"}
_COND_JUMPS = _JUMP_MNEMONICS - {"jmp", "call", "ret", "retn", "retf", "iret", "iretd"}

_C_PROC_RE = re.compile(
    r"^(cProc|cproc|CPROC)\s+([A-Za-z_$?@][\w$?@]*)\s*(?:,?\s*<([^>]*)>)?\s*(?:,?\s*<([^>]*)>)?",
    re.I)
_PROC_RE = re.compile(r"^([A-Za-z_$?@][\w$?@]*)\s*,?\s+(PROC|PROCESS|ENDP|proc|endp)\b(.*)$", re.I)
_MACRO_RE = re.compile(r"^([A-Za-z_$?@][\w$?@]*)\s+MACRO\b(.*)$", re.I)
_ENDM_RE = re.compile(r"^\s*ENDM\b", re.I)
_PUBLIC_RE = re.compile(r"^(?:PUBLIC|GLOBAL|\.GLOBL|\.GLOBAL)\s+(.+)$", re.I)
_EXTERN_RE = re.compile(r"^(?:EXTRN|EXTERN|EXTERNDEF|ExternFP|ExternP|ExternF|ExternNF?|extrn)\s+(.+)$", re.I)
_INCLUDE_RE = re.compile(r"^(?:include|INCLUDE|\.include)\s+[<\"']?([^>\"'\s]+)", re.I)
_LABEL_RE = re.compile(r"^([A-Za-z_$?@][\w$?@]*?)(::?)\s*(.*)$")
_CCALL_RE = re.compile(r"^(cCall|cCallProc|cInvoke|CallProc)\s+([A-Za-z_$?@][\w$?@]*)", re.I)
_DATA_LABEL_RE = re.compile(r"^([A-Za-z_$?@][\w$?@]*)\s+(LABEL\s+[A-Za-z]+|db|dw|dd|dq|dt|DB|DW|DD|DQ|DT)\b", re.I)
_EQU_RE = re.compile(r"^([A-Za-z_$?@][\w$?@]*)\s+(?:equ|EQU|=)\s+(.+)$")
_GAS_TYPE_RE = re.compile(r"^\.type\s+([\w.$]+)\s*,\s*@?(function|object)", re.I)
_SEGMENT_RE = re.compile(r"^([A-Za-z_$?@][\w$?@]*)\s+(SEGMENT|segment)\b")
_ASM_KEYWORDS = {
    "if", "ifdef", "ifndef", "ifb", "ifnb", "ifidn", "ifdif", "else", "elseif", "endif",
    "endm", "repeat", "rept", "irp", "irpc", "while", "endw", "include", "includelib",
    "public", "extrn", "extern", "assume", "org", "end", "even", "align", "title", "subttl",
    "page", "list", "nolist", "xlist", "lall", "sall", ".list", ".xlist", ".sall", ".lall",
    ".286", ".286p", ".386", ".386p", ".8086", ".186", ".model", ".code", ".data", ".stack",
    "segment", "ends", "macro", "proc", "endp", "equ", "db", "dw", "dd", "dq", "dt",
    "createseg", "endseg", "startproc", "cproc", "cbegin", "cend", "label", "local",
    "parmword", "parmdword", "parmpush", "parmreload", "saveReg", "restoreReg",
    "sete", "setne", "errnz", "err", "not", "and", "or", "xor", "shl", "shr",
}


def detect_dialect(text: str) -> str:
    low = text.lower()
    if "%eax" in low or "%cs" in low or re.search(r"^\s*\.intel_syntax", low, re.M):
        return "gas-intel" if re.search(r"^\s*\.intel_syntax", low, re.M) else "gas-att"
    if re.search(r"^\s*section\s+\.text", low, re.M) and re.search(r"^\s*global\s+\w+", low, re.M):
        return "nasm"
    if re.search(r"^\s*(cproc|cbegin|cend)\b", low, re.M) or "cmacros.inc" in low:
        return "masm-cmacros"
    if re.search(r"^\s*\w+\s+proc\b", low, re.M) or re.search(r"^\s*\w+\s+(segment|ends)\b", low, re.M):
        return "masm"
    if re.search(r"^\s*\.globl\b", low, re.M):
        return "gas-att"
    if re.search(r"^\s*\w+\s+macro\b", low, re.M) or "equ" in low:
        return "masm"
    return "unknown"


def _strip_comment(line: str, dialect: str) -> str:
    if dialect.startswith("gas") or dialect == "nasm":
        for marker in (";", "#", "//"):
            idx = line.find(marker)
            if idx >= 0 and not line[:idx].count('"') % 2:
                line = line[:idx]
                break
        return line.rstrip()
    idx = line.find(";")
    if idx >= 0:
        line = line[:idx]
    return line.rstrip()


def _regs_in(operand: str) -> set[str]:
    found = set()
    for tok in re.findall(r"[A-Za-z%][\w]*", operand.lower()):
        tok = tok.lstrip("%")
        if tok in REGISTERS:
            found.add(tok)
    return found


def _clean_target(operand: str) -> str:
    op = operand.strip()
    op = re.sub(r"\b(far|near|short|ptr|offset|cs|ds|es|ss|fs|gs)\b", " ", op, flags=re.I)
    op = op.replace("[", " ").replace("]", " ")
    m = re.search(r"[A-Za-z_$?@][\w$?@.]*", op)
    return m.group(0) if m else ""


def _split_operands(rest: str) -> list[str]:
    parts, depth, cur = [], 0, ""
    for ch in rest:
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        if ch == "," and depth == 0:
            parts.append(cur.strip())
            cur = ""
        else:
            cur += ch
    if cur.strip():
        parts.append(cur.strip())
    return parts


class AsmScan:
    def __init__(self) -> None:
        self.symbols: list[Symbol] = []
        self.calls: list[dict] = []
        self.includes: list[str] = []
        self.public: set[str] = set()
        self.externs: set[str] = set()
        self.labels: set[str] = set()
        self.macros: set[str] = set()
        self.segments: list[str] = []
        self.routine_notes: dict[str, str] = {}
        self.dialect = "masm"
        self.error = ""


def parse(path: str, text: str, module: str = "") -> tuple[AsmScan, FileInfo]:
    scan = AsmScan()
    lines = text.splitlines()
    scan.dialect = detect_dialect(text)
    info = FileInfo(path=path, lang="asm", module=module, module_slug="",
                    lines=len(lines), bytes=len(text.encode("latin-1", "replace")),
                    hash=short_hash(text, 16), dialect=scan.dialect)
    scan.routine_notes = module_header(lines)

    cleaned: list[tuple[int, str]] = []
    for i, raw in enumerate(lines):
        cleaned.append((i, _strip_comment(raw, scan.dialect)))

    # ---- pass 1: declarations, macros, segments -----------------------
    i = 0
    macro_depth = 0
    while i < len(cleaned):
        row, line = cleaned[i]
        s = line.strip()
        if not s:
            i += 1
            continue
        if _MACRO_RE.match(s) and not re.match(r"^\s*endm", s, re.I):
            m = _MACRO_RE.match(s)
            name = m.group(1)
            scan.macros.add(name.lower())
            member_lines = [row]
            j = i + 1
            depth = 1
            while j < len(cleaned):
                inner = cleaned[j][1].strip()
                if _MACRO_RE.match(inner):
                    depth += 1
                elif _ENDM_RE.match(inner):
                    depth -= 1
                    if depth == 0:
                        member_lines.append(cleaned[j][0])
                        break
                j += 1
            start, end = member_lines[0], member_lines[-1] if len(member_lines) > 1 else member_lines[0]
            args = [a.strip() for a in m.group(2).replace(",", " ").split() if a.strip()]
            sig = f"{name} MACRO {', '.join(args)}".strip()
            scan.symbols.append(Symbol(
                id=short_hash(f"{path}|asm_macro|{name}|{sig}"), name=name, kind=ASM_MACRO,
                lang="asm", path=path, line_start=start + 1, line_end=end + 1,
                signature=sig, qualified=name, params=[Param(name=a, index=k) for k, a in enumerate(args)],
                linkage="macro", conditions=[], comment=leading_comment(lines, start, style="asm"),
                hash=source_hash("\n".join(lines[start:end + 1])), defined=True,
                dialect=scan.dialect, parsed_by=["asm"],
            ))
            i = j + 1
            continue
        m = _PUBLIC_RE.match(s)
        if m:
            for name in re.split(r"[,\s]+", m.group(1).split(":")[0]):
                name = name.strip()
                if name and re.fullmatch(r"[A-Za-z_$?@][\w$?@]*", name):
                    scan.public.add(name)
            i += 1
            continue
        m = _EXTERN_RE.match(s)
        if m:
            for name in re.split(r"[,\s]+", m.group(1)):
                name = name.split(":")[0].strip()
                if name and re.fullmatch(r"[A-Za-z_$?@][\w$?@]*", name):
                    scan.externs.add(name)
            i += 1
            continue
        m = _INCLUDE_RE.match(s)
        if m:
            scan.includes.append(m.group(1))
            i += 1
            continue
        m = _GAS_TYPE_RE.match(s)
        if m:
            if m.group(2).lower() == "function":
                scan.public.add(m.group(1))
            i += 1
            continue
        m = _SEGMENT_RE.match(s)
        if m:
            scan.segments.append(m.group(1))
            i += 1
            continue
        m = _EQU_RE.match(s)
        if m:
            name = m.group(1)
            if re.fullmatch(r"[A-Za-z_$?@][\w$?@]*", name):
                sig = f"{name} equ {m.group(2).strip()}"
                scan.symbols.append(Symbol(
                    id=short_hash(f"{path}|constant|{name}|{sig}"), name=name, kind=CONSTANT,
                    lang="asm", path=path, line_start=row + 1, line_end=row + 1,
                    signature=sig[:200], qualified=name, linkage="constant",
                    comment=leading_comment(lines, row, style="asm"), hash=source_hash(line), defined=True,
                    dialect=scan.dialect, parsed_by=["asm"],
                ))
            i += 1
            continue
        m = _DATA_LABEL_RE.match(s)
        if m and m.group(1).lower() not in _ASM_KEYWORDS:
            scan.labels.add(m.group(1))
            i += 1
            continue
        m = _LABEL_RE.match(s)
        if m and m.group(1).lower() not in _ASM_KEYWORDS and not _PROC_RE.match(s):
            name = m.group(1)
            rest = m.group(3).strip()
            if not rest or not re.match(r"^(proc|segment|endp|equ|macro)\b", rest, re.I):
                scan.labels.add(name)
        i += 1

    # ---- pass 2: procedures ------------------------------------------
    proc_defs = _find_procedures(cleaned, scan, lines, path, info)
    for sym in proc_defs:
        scan.symbols.append(sym)

    # a public label inside a procedure body is an alternate entry point
    alt_entries: dict[str, list[str]] = {}
    for name in sorted(scan.labels & scan.public):
        row = _label_row(cleaned, name)
        for sym in proc_defs:
            if sym.line_start <= row <= sym.line_end:
                alt_entries.setdefault(sym.name, []).append(name)
                break
    for sym in proc_defs:
        if sym.name in alt_entries and sym.asm is not None:
            sym.asm.externs = sorted(set(sym.asm.externs) | set(alt_entries[sym.name]))

    # data labels that are exported get a page as globals (data tables, WEP stubs)
    proc_names = {s.name for s in proc_defs}
    alt_label_names = {n for names in alt_entries.values() for n in names}
    for name in sorted(scan.labels - proc_names - alt_label_names):
        if name in scan.public:
            row = next((r for r, l in cleaned if _LABEL_RE.match(l.strip() or "x") and (_LABEL_RE.match(l.strip()).group(1) == name)), 0)
            sig = f"{name}: (public data label)"
            scan.symbols.append(Symbol(
                id=short_hash(f"{path}|asm_data|{name}|{sig}"), name=name, kind=GLOBAL, lang="asm",
                path=path, line_start=row + 1, line_end=row + 1, signature=sig, qualified=name,
                linkage="public", comment=leading_comment(lines, row, style="asm"), hash=source_hash(name),
                defined=True, dialect=scan.dialect, parsed_by=["asm"],
            ))

    info.degraded = False
    return scan, info


def _find_procedures(cleaned, scan: AsmScan, lines: list[str], path: str, info: FileInfo) -> list[Symbol]:
    out: list[Symbol] = []
    n = len(cleaned)
    i = 0
    while i < n:
        row, line = cleaned[i]
        s = line.strip()
        start = None
        name = None
        attrs: list[str] = []
        saved: list[str] = []
        convention = ""
        end = row
        body_start = i
        label_style = False
        m = _C_PROC_RE.match(s)
        if m:
            name = m.group(2)
            attrs = [a.strip().upper() for a in (m.group(3) or "").split(",") if a.strip()]
            saved = [a.strip().lower() for a in (m.group(4) or "").replace(" ", "").split(",") if a.strip()]
            convention = "far" if "FAR" in attrs else ("near" if "NEAR" in attrs else "")
            j = i + 1
            while j < n:
                t = cleaned[j][1].strip()
                if re.match(r"^cEnd\b", t, re.I):
                    end = cleaned[j][0]
                    break
                if _C_PROC_RE.match(t):
                    end = cleaned[j - 1][0] if j > i else row
                    break
                j += 1
            start = row
            i = body_start = i + 1
        else:
            m = _PROC_RE.match(s)
            if m and m.group(2).lower() == "proc":
                name = m.group(1)
                tail = m.group(3).strip().upper()
                attrs = [t for t in re.split(r"[\s,]+", tail) if t]
                convention = "far" if "FAR" in attrs else ("near" if "NEAR" in attrs else "")
                saved = [a for a in attrs if a.lower() in REGISTERS]
                j = i + 1
                while j < n:
                    t = cleaned[j][1].strip()
                    mm = _PROC_RE.match(t)
                    if mm and mm.group(2).lower() == "endp":
                        end = cleaned[j][0]
                        break
                    if _PROC_RE.match(t) and _PROC_RE.match(t).group(2).lower() == "proc":
                        end = cleaned[j - 1][0] if j > i else row
                        break
                    j += 1
                start = row
                i = j
            else:
                m2 = _LABEL_RE.match(s)
                if (m2 and m2.group(1) in scan.public and m2.group(1).lower() not in _ASM_KEYWORDS
                        and _looks_like_code_start(cleaned, i)):
                    name = m2.group(1)
                    label_style = True
                    start = row
                    end = _label_body_end(cleaned, i)
                    attrs = ["PUBLIC"]
                    convention = ""
                    i = body_start = i + 1
                else:
                    i += 1
                    continue
        if name is None:
            i += 1
            continue
        end = max(end, start)
        body = [cleaned[k][1] for k in range(body_start + 1 if not label_style else body_start, n)
                if cleaned[k][0] <= end]
        uses_cend = any(cleaned[k][1].strip().lower().startswith("cend")
                        for k in range(body_start, n) if cleaned[k][0] <= end)
        asm = _analyse_body(body, saved, convention, uses_cend, lines, start)
        public = label_style or "PUBLIC" in attrs or name in scan.public
        raw_prologue = lines[start].strip() if start < len(lines) else ""
        sig = re.sub(r"\s+", " ", raw_prologue).strip() or f"{name} PROC"
        body_text = "\n".join(lines[start:end + 1])
        sym = Symbol(
            id=short_hash(f"{path}|asm_proc|{name}|{sig}"), name=name, kind=ASM_PROC, lang="asm",
            path=path, line_start=start + 1, line_end=end + 1, signature=sig, qualified=name,
            linkage="public" if public else "local",
            comment=clean_block(asm_header_block(lines, start)),
            hash=source_hash(body_text), body_hash=short_hash(body_text, 16), defined=True,
            dialect=scan.dialect, asm=asm, parsed_by=["asm"],
            params=_params_from_body(body),
        )
        note = scan.routine_notes.get(name) or scan.routine_notes.get(name.upper())
        if note and is_prototype_note(note):
            sym.header_comment = note
        out.append(sym)
        for call in asm_calls(cleaned, start, end, path, sym, scan):
            scan.calls.append(call)
    return out


def _label_row(cleaned, name: str) -> int:
    for row, line in cleaned:
        m = _LABEL_RE.match(line.strip())
        if m and m.group(1) == name:
            return row + 1
    return -1


def _looks_like_code_start(cleaned, i: int) -> bool:
    for k in range(i + 1, min(i + 6, len(cleaned))):
        t = cleaned[k][1].strip()
        if not t:
            continue
        op = t.split()[0].lower()
        if op in _OPS or op in _JUMP_MNEMONICS or op in ("cbegin", "push", "mov"):
            return True
        if _LABEL_RE.match(t):
            continue
        return False
    return False


def _label_body_end(cleaned, i: int) -> int:
    for k in range(i + 1, len(cleaned)):
        t = cleaned[k][1].strip()
        if not t:
            continue
        if _PROC_RE.match(t) or _C_PROC_RE.match(t):
            return cleaned[k - 1][0] if k > i + 1 else cleaned[i][0]
        if _LABEL_RE.match(t) and t.split()[0] in ("end", "endp"):
            return cleaned[k][0]
    return cleaned[min(i + 1, len(cleaned) - 1)][0]


_PARM_RE = re.compile(r"^(parm[A-Za-z]*)\s+([^;]+?)\s*(?:;\s*(.*))?$")
_PARM_TYPES = {
    "parmword": "word", "parmw": "word", "parmdword": "dword", "parmd": "dword",
    "parmbyte": "byte", "parmb": "byte", "parmqword": "qword", "parmq": "qword",
    "parmfword": "far pointer", "parmfp": "far pointer", "parmnear": "near pointer",
    "parmpush": "pushed argument", "parm": "argument",
}


def _params_from_body(body: list[str]) -> list[Param]:
    """cProc bodies declare their arguments with parmW/parmD/... macros."""
    params: list[Param] = []
    for raw in body:
        m = _PARM_RE.match(raw.strip())
        if not m:
            continue
        macro = m.group(1).lower()
        rest = m.group(2).strip()
        tokens = rest.split(None, 1)
        if not tokens:
            continue
        name = tokens[0]
        note = (m.group(3) or "").strip()
        if len(tokens) > 1 and not note:
            note = tokens[1].strip()
        params.append(Param(name=name, type=_PARM_TYPES.get(macro, macro), index=len(params),
                            comment=note))
    return params


def _analyse_body(body: list[str], saved: list[str], convention: str, uses_cend: bool,
                  lines: list[str], start_row: int) -> AsmInfo:
    info = AsmInfo(dialect="masm", convention=convention, saved_regs=sorted(set(saved)))
    read: set[str] = set()
    written: set[str] = set()
    pushed: dict[str, int] = {}
    saved_count = 0
    locals_: list[str] = []
    local_labels: list[str] = []
    return_insn = ""
    stack_adjust = 0
    has_frame = False
    unknown_instr = 0
    for raw in body:
        s = raw.strip()
        if not s:
            continue
        low = s.lower()
        if low.startswith("cbegin") or low.startswith("cend"):
            has_frame = True
            continue
        if re.match(r"^(local|parmword|parmdword|parmpush)\b", low):
            parts = s.split(None, 1)
            if len(parts) > 1:
                locals_.append(parts[1].strip())
            continue
        if low.startswith("assume") or low.startswith("#"):
            continue
        m = _LABEL_RE.match(s)
        if m and m.group(1).lower() not in _ASM_KEYWORDS:
            rest = m.group(3).strip()
            if rest and rest.split()[0].lower() in ("db", "dw", "dd", "equ"):
                continue
            local_labels.append(m.group(1))
            s = rest
            if not s:
                continue
        parts = s.split(None, 1)
        op = parts[0].lower()
        rest = parts[1] if len(parts) > 1 else ""
        if op.startswith("ret"):
            return_insn = s.strip()
            if len(parts) > 1 and re.match(r"^\d+$", rest.strip()):
                stack_adjust = int(rest.strip())
            continue
        if op in ("push", "pushf"):
            for r in _regs_in(rest):
                pushed[r] = pushed.get(r, 0) + 1
            read |= _regs_in(rest)
            continue
        if op in ("pop", "popf"):
            for r in _regs_in(rest):
                if pushed.get(r):
                    pushed[r] -= 1
            written |= _regs_in(rest)
            continue
        if op in ("sub", "add") and "sp" in _regs_in(rest):
            nums = re.findall(r"(\d+)", rest)
            if nums:
                delta = int(nums[-1])
                stack_adjust += delta if op == "sub" else -delta
            continue
        if op in ("mov",) and "bp" in _regs_in(rest) and "sp" in _regs_in(rest):
            has_frame = True
            continue
        if op in ("call", "jmp", "int"):
            read |= _regs_in(rest)
            continue
        if op in ("cld", "std", "cli", "sti", "nop", "clc", "stc", "cld", "pusha", "popa", ""):
            continue
        ops_list = _split_operands(rest)
        writes_first, reads_first = _OPS.get(op, (False, False))
        if op not in _OPS and op not in _JUMP_MNEMONICS and not op.startswith("set"):
            unknown_instr += 1
        if ops_list:
            first = ops_list[0]
            if writes_first and not re.search(r"\[.*\]\s*$", first) or (writes_first and re.match(r"^\[", first) is None):
                written |= _regs_in(first)
            if reads_first:
                read |= _regs_in(first)
            for operand in ops_list[1:]:
                read |= _regs_in(operand)
        if op.startswith("set"):
            written |= set()
    info.regs_read = sorted(read)
    info.regs_written = sorted(written)
    info.clobbers = sorted(written - set(saved) - {r for r, c in pushed.items() if c > 0})
    info.return_insn = return_insn
    info.stack_adjust = stack_adjust
    info.has_frame = has_frame
    info.locals_ = locals_
    info.labels = local_labels
    if not return_insn and uses_cend:
        info.return_insn = "cEnd macro (expands to epilogue + ret)"
    if uses_cend and not has_frame:
        info.has_frame = True
    return info


def asm_calls(cleaned, start: int, end: int, path: str, sym: Symbol, scan: AsmScan) -> list[dict]:
    """Direct `call`/`jmp` targets inside a procedure body."""
    out: list[dict] = []
    local_labels = {l.lower() for l in (sym.asm.labels if sym.asm else [])}
    for row, line in cleaned:
        if row < start or row > end:
            continue
        s = line.strip()
        if not s:
            continue
        m = _LABEL_RE.match(s)
        if m and m.group(1).lower() not in _ASM_KEYWORDS:
            s = m.group(3).strip()
            if not s:
                continue
        mcall = _CCALL_RE.match(s)
        if mcall:
            out.append({
                "from_id": sym.id, "from_name": sym.qualified,
                "name": mcall.group(2), "raw": s.strip(), "path": path,
                "line": row + 1, "col": 0, "indirect": False,
                "macro": mcall.group(1), "kind": "call",
            })
            continue
        parts = s.split(None, 1)
        op = parts[0].lower()
        rest = parts[1].strip() if len(parts) > 1 else ""
        if op not in ("call", "jmp", "callf", "jmpf"):
            continue
        target = _clean_target(rest)
        if not target or target.lower() in local_labels:
            continue
        indirect = bool(re.search(r"\b(ax|bx|cx|dx|si|di|bp|sp|eax|ebx|ecx|edx|esi|edi|ebp|esp)\b", rest.lower())) \
            or "[" in rest
        out.append({
            "from_id": sym.id,
            "from_name": sym.qualified,
            "name": target,
            "raw": rest,
            "path": path,
            "line": row + 1,
            "col": 0,
            "indirect": indirect,
            "macro": "",
            "kind": "call" if op.startswith("call") else "jump",
        })
    return out
