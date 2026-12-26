"""Symbol model shared by every stage of the pipeline."""
from __future__ import annotations

from dataclasses import dataclass, field, asdict
from typing import Dict, List, Optional

# Symbol kinds
K_FUNC = "function"                 # C/C++ function with a definition
K_PROTO = "prototype"               # declaration / prototype with no definition in the tree (external)
K_METHOD = "method"
K_CTOR = "constructor"
K_DTOR = "destructor"
K_OPERATOR = "operator"
K_ASM_PROC = "asm-procedure"        # MASM PROC .. ENDP, NASM/GAS global entry point
K_ASM_ROUTINE = "asm-routine"       # bare label that is the target of CALL/FAR jumps -> real entry point
K_ASM_LABEL = "asm-label"           # local jump label inside a routine (documented inside the parent page)
K_MACRO_FUNC = "function-macro"     # function-like preprocessor macro
K_ASM_MACRO = "asm-macro"           # assembler MACRO definition
K_LAMBDA = "lambda"                 # C++ lambda, documented inside the parent page

FUNCTION_KINDS = {K_FUNC, K_PROTO, K_METHOD, K_CTOR, K_DTOR, K_OPERATOR, K_ASM_PROC, K_ASM_ROUTINE, K_MACRO_FUNC,
                  K_ASM_MACRO}
NON_FUNCTION_KINDS = {K_ASM_LABEL, K_LAMBDA}

LANG_C = "c"
LANG_CPP = "c++"
LANG_ASM = "assembly"

FILE_ROLE_C = "c-source"
FILE_ROLE_H = "c-header"
FILE_ROLE_ASM = "assembly-source"
FILE_ROLE_INC = "assembly-include"


@dataclass
class Param:
    name: str
    type: str
    line: int = 0
    comment: str = ""
    source: str = ""  # 'prototype', 'k&r', 'none'


@dataclass
class InlineAsm:
    line: int
    text: str
    referenced: List[str] = field(default_factory=list)  # symbols referenced by the inline asm block
    references: List[dict] = field(default_factory=list)  # [{name, line, op}] instruction-level references


@dataclass
class Symbol:
    id: str                       # stable ID: qualified name + signature + path hash
    name: str
    qualified_name: str
    kind: str
    language: str
    file: str                     # repo-relative path with forward slashes
    line: int                     # function/routine identifier line (1-based)
    end_line: int                 # last line (inclusive)
    decl_line: int = 0            # first line of the complete declaration (may be above `line`)
    decl: str = ""                # declaration text
    signature: str = ""           # one line signature
    definition: str = ""          # full definition text, extracted from disk
    namespace: str = ""
    cls: str = ""
    linkage: str = "external"     # external | internal | none | static-data | global-symbol | local-label
    storage: List[str] = field(default_factory=list)   # static, inline, __inline, FAR, PASCAL, WINAPI, ...
    calling_convention: str = ""
    params: List[Param] = field(default_factory=list)
    return_type: str = ""
    comments: str = ""            # existing doc comment / comment block above the definition (raw text)
    trailing_comment: str = ""    # end-of-line comment on the signature line
    doc_fields: Dict[str, str] = field(default_factory=dict)  # ARGS/RETS/REGS parsed from ASM header comments
    conditions: List[str] = field(default_factory=list)     # preprocessor conditions (C #if..., ASM ifdef/if)
    cond_active: Optional[bool] = None  # None = unknown; tree-sitter pass records the branch condition text
    source_hash: str = ""
    parent: str = ""              # enclosing symbol id (labels inside routines, lambdas inside functions)
    lambdas: List[str] = field(default_factory=list)       # ids of lambdas defined inside this function
    inline_asm: List[InlineAsm] = field(default_factory=list)
    registers_used: List[str] = field(default_factory=list)  # asm: registers read
    registers_clobbered: List[str] = field(default_factory=list)  # asm: registers written / clobbered
    stack_effect: str = ""        # asm: bytes pushed/popped balance, ret n
    asm_flags: List[str] = field(default_factory=list)       # asm: near/far, interrupt, ...
    segment: str = ""             # asm: current segment name
    asm_calls: List[dict] = field(default_factory=list)     # parsed call/jmp targets with line/op (raw)
    asm_labels: List[dict] = field(default_factory=list)    # labels defined inside the routine
    static_locals: List[str] = field(default_factory=list)  # static locals in C function (persistent state)
    globals_read: List[str] = field(default_factory=list)   # identifiers that resolve to globals (filled by xref)
    globals_written: List[str] = field(default_factory=list)
    callee_names: List[str] = field(default_factory=list)  # raw names called (filled by parser)
    addr_taken: List[dict] = field(default_factory=list)    # [{name, line, context}] address taken / fn pointer table
    indirect_calls: List[dict] = field(default_factory=list)  # [{expr, line}] calls through pointers
    is_interrupt_handler: bool = False
    entry_point_hint: str = ""    # e.g. "WinMain", "window procedure", "interrupt vector 15h"
    parsers: List[str] = field(default_factory=list)       # which parsers produced/confirmed this symbol
    degraded: bool = False        # parsed in degraded mode
    external: bool = False        # prototype with no definition
    snippet_fixups: List[str] = field(default_factory=list)
    module: str = ""
    module_label: str = ""
    callee_tokens: List[dict] = field(default_factory=list)  # [{name, line}] raw call tokens for xref
    label_kind: str = ""          # asm: proc / call-target / far-jump-target / public / segment-entry / align-label
    jmp_targets: List[dict] = field(default_factory=list)   # [{name, line, far}]
    instruction_counts: Dict[str, int] = field(default_factory=dict)

    def to_dict(self) -> dict:
        return asdict(self)

    @staticmethod
    def from_dict(d: dict) -> "Symbol":
        d = dict(d)
        d["params"] = [Param(**p) for p in d.get("params", [])]
        d["inline_asm"] = [InlineAsm(**a) for a in d.get("inline_asm", [])]
        return Symbol(**d)


@dataclass
class Use:
    caller: str          # symbol id of the caller ("" when the use site is outside any function, e.g. global init)
    caller_name: str
    caller_file: str
    file: str            # file containing the use site
    line: int
    use_type: str        # direct call | virtual call | macro expansion | address taken | function pointer table | callback registration | implicit construction | C to ASM call | ASM to C call | interrupt vector | jump | tail call | reference
    confidence: str      # confirmed | possible
    note: str = ""

    def to_dict(self) -> dict:
        return asdict(self)

    @staticmethod
    def from_dict(d: dict) -> "Use":
        return Use(**d)


@dataclass
class FileInfo:
    path: str
    role: str
    language: str
    lines: int
    bytes: int
    encoding: str
    sha1: str
    module: str
    module_label: str
    parsed_by: List[str] = field(default_factory=list)
    degraded: bool = False
    notes: List[str] = field(default_factory=list)
    includes: List[str] = field(default_factory=list)   # resolved repo-relative includes (best effort)
    include_names: List[dict] = field(default_factory=list)  # [{name, line, kind}]
    conditions: List[str] = field(default_factory=list)   # #ifdef / ifdef names used in the file
    defines: List[dict] = field(default_factory=list)    # object-like macros: [{name, line, value}]
    typedefs: List[dict] = field(default_factory=list)
    structs: List[dict] = field(default_factory=list)    # [{name, kind, line, end_line, text, typedef}]
    enums: List[dict] = field(default_factory=list)
    globals: List[dict] = field(default_factory=list)    # [{name, type, line, linkage, is_extern, init, text, end_line}]
    data_labels: List[dict] = field(default_factory=list)  # asm data labels / equates: [{name, kind, line, segment}]
    asm_dialect: str = ""
    error_lines: int = 0
    libclang_errors: int = 0
    libclang_diagnostics: int = 0
    libclang_confirmed: int = 0
    libclang_note: str = ""

    def to_dict(self) -> dict:
        return asdict(self)

    @staticmethod
    def from_dict(d: dict) -> "FileInfo":
        return FileInfo(**d)
