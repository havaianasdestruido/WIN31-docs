"""Canonical data model for files, symbols and cross-references."""
from __future__ import annotations

from dataclasses import dataclass, field, asdict
from typing import Any

# Symbol kinds ------------------------------------------------------------
FUNCTION = "function"
METHOD = "method"
CTOR = "constructor"
DTOR = "destructor"
OPERATOR = "operator"
TEMPLATE = "template"
TEMPLATE_SPEC = "template_specialization"
LAMBDA = "lambda"
PROTOTYPE = "prototype"
MACRO = "macro"
ASM_PROC = "asm_proc"
ASM_MACRO = "asm_macro"
STRUCT = "struct"
UNION = "union"
ENUM = "enum"
CLASS = "class"
TYPEDEF = "typedef"
GLOBAL = "global"
CONSTANT = "constant"

CALLABLE_KINDS = {FUNCTION, METHOD, CTOR, DTOR, OPERATOR, TEMPLATE, TEMPLATE_SPEC, ASM_PROC}
TYPE_KINDS = {STRUCT, UNION, ENUM, CLASS, TYPEDEF}
DATA_KINDS = {GLOBAL, CONSTANT}
MACRO_KINDS = {MACRO, ASM_MACRO}

# Use (cross-reference) types ---------------------------------------------
USE_CALL = "direct call"
USE_INDIRECT = "indirect / virtual call"
USE_ADDRESS = "address taken"
USE_ASM_CALL = "assembly call"
USE_ASM_JUMP = "assembly jump"
USE_MACRO = "macro expansion"
USE_CTOR = "implicit constructor"
USE_EXTERN = "external declaration"
USE_VECTOR = "vector/interrupt table"
USE_CALLBACK = "callback registration"
USE_REF = "reference"

CONFIRMED = "confirmed"
POSSIBLE = "possible"


@dataclass
class Param:
    name: str
    type: str = ""
    index: int = 0
    comment: str = ""

    def to_dict(self) -> dict[str, Any]:
        return {"name": self.name, "type": self.type, "index": self.index,
                "comment": self.comment}


@dataclass
class AsmInfo:
    dialect: str = "masm"
    convention: str = ""
    saved_regs: list[str] = field(default_factory=list)
    regs_read: list[str] = field(default_factory=list)
    regs_written: list[str] = field(default_factory=list)
    clobbers: list[str] = field(default_factory=list)
    return_insn: str = ""
    stack_adjust: int = 0
    has_frame: bool = False
    locals_: list[str] = field(default_factory=list)
    externs: list[str] = field(default_factory=list)
    labels: list[str] = field(default_factory=list)

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


@dataclass
class Symbol:
    id: str
    name: str
    kind: str
    lang: str                      # c, cpp, asm
    path: str                      # repo-relative
    line_start: int
    line_end: int
    signature: str = ""
    qualified: str = ""
    owner: str = ""                # enclosing class/struct/namespace
    namespace: str = ""
    return_type: str = ""
    params: list[Param] = field(default_factory=list)
    linkage: str = "external"      # external | internal (static) | local
    conditions: list[str] = field(default_factory=list)
    comment: str = ""
    header_comment: str = ""       # module header routine note, if any
    hash: str = ""
    body_hash: str = ""
    usr: str = ""
    defined: bool = True
    dialect: str = ""
    asm: AsmInfo | None = None
    doc_id: str = ""               # site document id
    slug: str = ""
    title: str = ""
    description: str = ""
    summary: str = ""
    macros_used: list[str] = field(default_factory=list)
    has_inline_asm: bool = False
    parsed_by: list[str] = field(default_factory=list)

    def to_dict(self) -> dict[str, Any]:
        d = asdict(self)
        d["params"] = [p.to_dict() if isinstance(p, Param) else p for p in self.params]
        if self.asm is not None:
            d["asm"] = self.asm.to_dict()
        return d

    @staticmethod
    def from_dict(d: dict[str, Any]) -> "Symbol":
        d = dict(d)
        d["params"] = [Param(**p) for p in d.get("params") or []]
        asm = d.get("asm")
        d["asm"] = AsmInfo(**asm) if asm else None
        return Symbol(**d)

    @property
    def is_callable(self) -> bool:
        return self.kind in CALLABLE_KINDS


@dataclass
class Use:
    to_name: str                   # callee / referenced symbol name as written
    to_id: str = ""                # resolved symbol id, empty when unresolved
    from_id: str = ""              # caller symbol id
    path: str = ""
    line: int = 0
    type: str = USE_CALL
    confidence: str = CONFIRMED
    source: str = "treesitter"     # treesitter | libclang | asm
    macro: str = ""                # macro that produced the call, if any
    note: str = ""

    def key(self) -> tuple:
        return (self.from_id, self.to_id or self.to_name.lower(), self.path, self.line, self.type)

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)


@dataclass
class FileInfo:
    path: str
    lang: str
    module: str
    module_slug: str
    lines: int = 0
    bytes: int = 0
    hash: str = ""
    dialect: str = ""
    degraded: bool = False
    clang_errors: int = 0
    parse_error: str = ""
    includes: list[str] = field(default_factory=list)
    build_file: str = ""
    encoding: str = "latin-1"
    doc_id: str = ""
    slug: str = ""
    root_segment: str = ""

    def to_dict(self) -> dict[str, Any]:
        return asdict(self)

    @staticmethod
    def from_dict(d: dict[str, Any]) -> "FileInfo":
        return FileInfo(**d)
