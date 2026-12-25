"""Dialect-aware assembly parser.

The tree mixes three assembly families:

* **MASM with the Windows kernel macros** (``cProc``/``cBegin``/``cEnd``,
  ``parmW``/``parmD``, ``sBegin``/``sEnd``) - the bulk of ``WIN31/CORE``.
* **Plain MASM** (``NAME PROC``/``ENDP``, ``PUBLIC``, ``EXTRN``).
* **GAS/NASM style** (``.globl``/``global``, ``label:``, mostly TMS340 display
  driver code and a handful of NASM files).

One tolerant scanner handles all three: it records real entry points (procedures
and exported labels), keeps local jump labels out of the page set, and captures
the call, jump and address-taken references used later for cross-referencing.
"""

from __future__ import annotations

import re
from dataclasses import dataclass, field

from .util import source_hash

LABEL_RE = re.compile(r"^([A-Za-z_?@$][\w?@$]*)\s*:{1,2}\s*(.*)$")
CPROC_RE = re.compile(
    r"^\s*cProc\s+([A-Za-z_?@$][\w?@$]*)\s*(?:,\s*<([^>]*)>)?\s*(?:,\s*<([^>]*)>)?",
    re.I,
)
ENDPROC_RE = re.compile(r"^\s*([A-Za-z_?@$][\w?@$]*)?\s*ENDP\b", re.I)
PROC_RE = re.compile(r"^\s*([A-Za-z_?@$][\w?@$]*)[ \t]+PROC\b(.*)$", re.I)
PARM_RE = re.compile(r"^\s*(parm[WwDdBbQq]|parmPtr|local[WwDdBbQq]|localPtr)\s+([A-Za-z_?@$][\w?@$]*)", re.I)
PUBLIC_RE = re.compile(r"^\s*(?:PUBLIC|\.globl|\.global|GLOBAL|XDEF)\s+(.+)$", re.I)
EXTRN_RE = re.compile(r"^\s*(?:EXTRN|EXTERNDEF|EXTRNDEF)\s+(.+)$", re.I)
EXTERN_MACRO_RE = re.compile(r"^\s*extern(FP|NP|W|D|P|B|QW)\s+<?([^>]*)>?", re.I)
GAS_TYPE_RE = re.compile(r"^\s*\.type\s+([\w.$]+)\s*,\s*@function", re.I)
MACRO_RE = re.compile(r"^\s*([A-Za-z_?@$][\w?@$]*)[ \t]+MACRO\b(.*)$", re.I)
ENDM_RE = re.compile(r"^\s*ENDM\b", re.I)
CALL_RE = re.compile(
    r"\b(ccall|cjmp|cinvoke|call|jmp|jz|jnz|je|jne|jmpf|bl|invoke)\s+"
    r"(?:(?:far|near|short|ptr|offset|cs|ds|es|ss)\s*:?\s*)*"
    r"([A-Za-z_?@$][\w?@$]*)",
    re.I,
)
DATA_REF_RE = re.compile(
    r"^\s*(?:d[bwdq]|\.long|\.word|\.byte)\s+(?:offset\s+|OFFSET\s+|:\s*\w+\s+)?"
    r"([A-Za-z_?@$][\w?@$]*)",
    re.I,
)
COND_OPEN_RE = re.compile(r"^\s*(ifdef|ifndef|ife|if1|if2|if|ifb|ifnb|ifidn)\b(.*)$", re.I)
COND_ELSE_RE = re.compile(r"^\s*else\b", re.I)
COND_END_RE = re.compile(r"^\s*endif\b", re.I)

COMMENT_CHARS = {"gas": "#", "nasm": ";", "masm": ";", "masm-win": ";"}


@dataclass
class AsmProc:
    name: str
    start_line: int
    end_line: int
    attrs: list[str] = field(default_factory=list)
    registers: list[str] = field(default_factory=list)
    params: list[dict] = field(default_factory=list)
    calls: list[dict] = field(default_factory=list)
    refs: list[dict] = field(default_factory=list)
    conditions: list[str] = field(default_factory=list)
    comment: str = ""
    dialect: str = "masm"
    style: str = "cProc"          # cProc | PROC | label | macro
    exported: bool = True
    raw_header: str = ""


@dataclass
class AsmParseResult:
    procs: list[AsmProc]
    labels: list[dict]
    imports: list[dict]
    exports: list[str]
    macros: list[dict]
    stats: dict

    def to_dict(self) -> dict:
        return {
            "procs": [p.__dict__ for p in self.procs],
            "labels": self.labels,
            "imports": self.imports,
            "exports": self.exports,
            "macros": self.macros,
            "stats": self.stats,
        }


def _strip_comment(line: str, dialect: str) -> tuple[str, str]:
    """Split a line into (code, comment) honouring the dialect comment char."""
    chars = [COMMENT_CHARS.get(dialect, ";")]
    if dialect == "gas":
        chars.append("#")
    in_string = False
    quote = ""
    for idx, ch in enumerate(line):
        if in_string:
            if ch == quote:
                in_string = False
            continue
        if ch in "'\"":
            in_string = True
            quote = ch
            continue
        if ch in chars:
            return line[:idx], line[idx + 1:]
        if ch == ";" and dialect != "gas":
            return line[:idx], line[idx + 1:]
    return line, ""


def parse_asm(text: str, dialect: str = "masm") -> AsmParseResult:
    """Parse one assembly file."""
    lines = text.split("\n")
    procs: list[AsmProc] = []
    labels: list[dict] = []
    imports: list[dict] = []
    exports: list[str] = []
    macros: list[dict] = []

    code_lines: list[str] = []
    for line in lines:
        code, _comment = _strip_comment(line, dialect)
        code_lines.append(code)

    cond_stack: list[str] = []
    cond_at: dict[int, list[str]] = {}
    in_macro = False
    current: AsmProc | None = None
    current_exported = False
    pending_proc_line = 0

    for number, code in enumerate(code_lines, start=1):
        stripped = code.strip()
        cond_at[number] = list(cond_stack)
        if not stripped:
            continue

        # --- macro bodies and definitions --------------------------------
        if in_macro:
            if ENDM_RE.match(code):
                in_macro = False
            continue
        macro_match = MACRO_RE.match(code)
        if macro_match and macro_match.group(1).lower() not in {"endm"}:
            macros.append(
                {
                    "name": macro_match.group(1),
                    "params": [p.strip() for p in macro_match.group(2).split(",") if p.strip()],
                    "line": number,
                }
            )
            in_macro = True
            continue

        # --- conditional assembly ---------------------------------------
        if COND_OPEN_RE.match(code):
            cond_stack.append(COND_OPEN_RE.match(code).group(0).strip())
            cond_at[number] = list(cond_stack)
            continue
        if COND_ELSE_RE.match(code):
            if cond_stack:
                cond_stack[-1] = "else(%s)" % cond_stack[-1]
            continue
        if COND_END_RE.match(code):
            if cond_stack:
                cond_stack.pop()
            continue

        # --- declarations -------------------------------------------------
        public = PUBLIC_RE.match(code)
        if public:
            for name in public.group(1).split(","):
                name = name.strip().split()[0] if name.strip() else ""
                if name and re.fullmatch(r"[A-Za-z_?@$][\w?@$]*", name):
                    exports.append(name)
            continue
        extern = EXTRN_RE.match(code)
        if extern:
            for name in extern.group(1).split(","):
                token = name.strip().split(":")[0].strip()
                if token and re.fullmatch(r"[A-Za-z_?@$][\w?@$]*", token):
                    imports.append({"name": token, "line": number, "kind": "extrn"})
            continue
        extern_macro = EXTERN_MACRO_RE.match(code)
        if extern_macro:
            for name in extern_macro.group(2).split(","):
                token = name.strip()
                if token and re.fullmatch(r"[A-Za-z_?@$][\w?@$]*", token):
                    imports.append({"name": token, "line": number, "kind": "extern" + extern_macro.group(1).lower()})
            continue
        gas_type = GAS_TYPE_RE.match(code)
        if gas_type:
            exports.append(gas_type.group(1))
            continue

        # --- procedure end -------------------------------------------------
        endproc = ENDPROC_RE.match(code)
        if endproc:
            if current is not None:
                current.end_line = number
                procs.append(current)
                current = None
                current_exported = False
            continue
        if re.match(r"^\s*cEnd\b", code, re.I):
            if current is not None:
                current.end_line = number
                procs.append(current)
                current = None
            continue

        # --- procedure start ------------------------------------------------
        cproc = CPROC_RE.match(code)
        if cproc and cproc.group(1).lower() != "macro":
            if current is not None:
                current.end_line = number - 1
                procs.append(current)
            attrs = _split_attrs(cproc.group(2) or "")
            registers = _split_attrs(cproc.group(3) or "")
            exported = any(a in {"PUBLIC", "GLOBAL", "FAR", "NEAR"} for a in attrs)
            current = AsmProc(
                name=cproc.group(1),
                start_line=number,
                end_line=number,
                attrs=attrs,
                registers=registers,
                conditions=list(cond_stack),
                dialect=dialect,
                style="cProc",
                exported=exported or not attrs,
                raw_header=stripped,
            )
            current_exported = current.exported
            pending_proc_line = number
            continue

        proc = PROC_RE.match(code)
        if proc and proc.group(1).lower() not in {"endp", "macro"}:
            if current is not None:
                current.end_line = number - 1
                procs.append(current)
            attrs = _split_attrs(proc.group(2) or "")
            current = AsmProc(
                name=proc.group(1),
                start_line=number,
                end_line=number,
                attrs=attrs,
                conditions=list(cond_stack),
                dialect=dialect,
                style="PROC",
                exported=True,
                raw_header=stripped,
            )
            current_exported = True
            pending_proc_line = number
            continue

        # --- parameters -------------------------------------------------------
        parm = PARM_RE.match(code)
        if parm and current is not None:
            size = parm.group(1).lower()
            ptype = {
                "parmw": "WORD", "parmd": "DWORD", "parmb": "BYTE", "parmq": "QWORD",
                "parmptr": "pointer", "localw": "WORD", "locald": "DWORD",
                "localb": "BYTE", "localq": "QWORD", "localptr": "pointer",
            }.get(size, size)
            is_local = size.startswith("local")
            current.params.append(
                {
                    "name": parm.group(2),
                    "type": ptype,
                    "decl": stripped,
                    "local": is_local,
                }
            )
            continue

        # --- labels ------------------------------------------------------------
        label = LABEL_RE.match(code)
        if label and not re.match(r"^\s*\.", code):
            name = label.group(1)
            rest = label.group(2).strip()
            if current is not None:
                labels.append(
                    {
                        "name": name,
                        "line": number,
                        "kind": "local",
                        "proc": current.name,
                        "module": "",
                    }
                )
            else:
                exported = name in exports or name.startswith("_") and dialect == "gas"
                labels.append(
                    {"name": name, "line": number, "kind": "global" if exported else "local",
                     "proc": "", "module": ""}
                )
                if exported and not rest:
                    pass
            continue

        # --- calls / references inside a procedure ------------------------------
        if current is not None:
            for match in CALL_RE.finditer(code):
                mnemonic = match.group(1).lower()
                target = match.group(2)
                current.calls.append(
                    {
                        "target": target,
                        "line": number,
                        "kind": "call" if mnemonic in {"call", "ccall", "bl", "invoke", "cinvoke"} else "jump",
                        "mnemonic": mnemonic,
                    }
                )
            data_ref = DATA_REF_RE.match(code)
            if data_ref:
                current.refs.append(
                    {"target": data_ref.group(1), "line": number, "kind": "data-pointer"}
                )
        else:
            data_ref = DATA_REF_RE.match(code)
            if data_ref:
                labels.append(
                    {
                        "name": data_ref.group(1),
                        "line": number,
                        "kind": "data-reference",
                        "proc": "",
                        "module": "",
                    }
                )

    if current is not None:
        current.end_line = len(lines)
        procs.append(current)

    # Attach comments and resolve label visibility.
    export_set = set(exports)
    for proc in procs:
        proc.comment = _comment_above(lines, proc.start_line, dialect)
        if proc.name in export_set:
            proc.exported = True
        if not proc.params and proc.style == "cProc":
            proc.params = _params_from_cproc(proc.raw_header)
    for label in labels:
        if label["name"] in export_set:
            label["kind"] = "global"

    stats = {
        "style_cproc": sum(1 for p in procs if p.style == "cProc"),
        "style_proc": sum(1 for p in procs if p.style == "PROC"),
        "labels": len(labels),
        "exports": len(exports),
        "imports": len(imports),
        "macros": len(macros),
    }
    return AsmParseResult(procs, labels, imports, exports, macros, stats)


def _params_from_cproc(header: str) -> list[dict]:
    """``cProc Foo,<PUBLIC>,<SI,DI>`` third group is registers, not parameters."""
    return []


def _split_attrs(text: str) -> list[str]:
    return [part.strip() for part in re.split(r"[, ]+", text) if part.strip()]


def _comment_above(lines: list[str], start_line: int, dialect: str) -> str:
    """Collect the comment block above a procedure header."""
    idx = start_line - 2
    collected: list[str] = []
    while idx >= 0 and len(collected) < 12:
        code, comment = _strip_comment(lines[idx], dialect)
        raw = lines[idx]
        if code.strip():
            break                      # real instruction: stop
        if not raw.strip():
            break                      # blank line: stop
        text = comment.strip().strip(";-#*=/ ")
        if text:
            collected.insert(0, text)
        idx -= 1
    return " ".join(collected).strip()


def asm_symbol_id(relpath: str, name: str, start_line: int) -> str:
    return source_hash("%s|%s|%d" % (relpath, name.lower(), start_line))
