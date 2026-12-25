"""Dataclasses shared by parsers, indexer, describer and generator."""
from __future__ import annotations

from dataclasses import asdict, dataclass, field


@dataclass
class Parameter:
    name: str = ""
    type: str = ""
    raw: str = ""

    def label(self) -> str:
        bits = [b for b in (self.type.strip(), self.name.strip()) if b]
        return " ".join(bits) or self.raw.strip()


@dataclass
class Symbol:
    name: str
    qualified_name: str
    signature: str
    file: str  # repo-relative posix path
    start_line: int
    end_line: int
    language: str  # C | C++ | Assembly (MASM) | Assembly (GAS)
    module: str
    kind: str = "function"  # function|method|prototype|asm-proc|external
    return_type: str = ""
    linkage: str = ""
    namespace: str = ""
    class_name: str = ""
    params: list = field(default_factory=list)  # list[Parameter]
    definition: str = ""
    comment: str = ""
    preproc: list = field(default_factory=list)
    usr: str = ""
    degraded: bool = False
    asm_registers: list = field(default_factory=list)
    asm_public: bool = False

    @property
    def source_hash(self) -> str:
        from .util import sha256_text

        return sha256_text(self.definition or self.signature)

    @property
    def symbol_id(self) -> str:
        from .util import short_hash

        # start_line is part of the key: the same signature can legitimately
        # appear twice in one file (a prototype and its definition, or an
        # implementation inside "#if 0" next to the active one).
        key = f"{self.qualified_name}|{self.signature}|{self.file}|{self.start_line}"
        return f"{self.name}-{short_hash(key)}"

    def lookup_keys(self) -> set:
        keys = {self.name.lower(), self.qualified_name.lower()}
        if self.name.startswith("_"):
            keys.add(self.name.lstrip("_").lower())
        else:
            keys.add("_" + self.name.lower())  # C symbol referenced as _name in ASM
        return keys

    def to_dict(self) -> dict:
        d = asdict(self)
        d["params"] = [asdict(p) for p in self.params]
        d["id"] = self.symbol_id
        d["source_hash"] = self.source_hash
        return d


@dataclass
class Reference:
    target_key: str  # lowercase lookup key of the referenced symbol
    source_file: str
    line: int
    enclosing: str = ""  # symbol name containing the use site ("" = file scope)
    enclosing_id: str = ""
    kind: str = "call"  # call|address|asm-call|asm-jmp|extern|macro|registration
    confidence: str = "confirmed"  # confirmed | possible

    def to_dict(self) -> dict:
        return asdict(self)


@dataclass
class FileFacts:
    """Non-function facts collected per file for file pages."""
    path: str
    language: str
    globals: list = field(default_factory=list)
    structs: list = field(default_factory=list)
    enums: list = field(default_factory=list)
    macros: list = field(default_factory=list)  # list of {name, line, replacement}
    externs: list = field(default_factory=list)
    comments_header: str = ""
    degraded: bool = False
    parse_method: str = ""
