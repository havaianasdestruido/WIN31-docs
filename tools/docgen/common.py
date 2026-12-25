"""Shared data structures and helpers for the docgen pipeline.

Everything here is dependency-free so the parsers, indexer and generator can
import it without pulling in optional native libraries.
"""
from __future__ import annotations

import hashlib
import re
from dataclasses import dataclass, field
from enum import Enum
from pathlib import Path
from typing import Optional


class Language(str, Enum):
    C = "C"
    CPP = "C++"
    ASM = "Assembly"
    ASM_INC = "Assembly include"
    UNKNOWN = "Unknown"


class SymbolKind(str, Enum):
    FUNCTION = "function"
    METHOD = "method"
    STATIC_FUNCTION = "static function"
    INLINE_FUNCTION = "inline function"
    CONSTRUCTOR = "constructor"
    DESTRUCTOR = "destructor"
    OPERATOR = "operator"
    LAMBDA = "lambda"
    MACRO = "function-like macro"
    PROTOTYPE = "external prototype"
    LABEL = "assembly label"
    STRUCT = "struct"
    CLASS = "class"
    ENUM = "enum"
    GLOBAL = "global variable"
    MODULE = "module"
    FILE = "file"


class UseKind(str, Enum):
    CALL = "call"
    VIRTUAL_CALL = "virtual call"
    MACRO_EXPANSION = "macro expansion"
    ADDRESS_TAKEN = "address-taken"
    FUNC_PTR_TABLE = "function pointer table"
    CALLBACK = "callback"
    CONSTRUCTOR_CALL = "constructor call"
    ASM_TO_C = "asm->c reference"
    C_TO_ASM = "c->asm reference"
    JUMP = "jump"
    INTERRUPT = "interrupt"
    VECTOR = "vector table"


class Confidence(str, Enum):
    CONFIRMED = "confirmed"
    POSSIBLE = "possible"


@dataclass
class Parameter:
    name: str
    type: str = ""
    comment: str = ""


@dataclass
class Symbol:
    """A single indexed symbol (function, macro, struct, global, ...)."""

    id: str
    name: str
    kind: SymbolKind
    language: Language
    file: str  # repo-relative path
    line_start: int
    line_end: int
    dialect: str = ""
    signature: str = ""
    definition: str = ""
    namespace: str = ""
    linkage: str = ""  # public / static / extern / global / unknown
    params: list = field(default_factory=list)
    return_type: str = ""
    comments: str = ""
    conditions: list = field(default_factory=list)  # preprocessor #if/#ifdef nesting
    source_hash: str = ""
    qualified_name: str = ""
    is_definition: bool = True
    # Populated by the cross-reference pass:
    callers: list = field(default_factory=list)  # list[(symbol_id, file, line, use, confidence)]
    callees: list = field(default_factory=list)
    external: bool = False  # prototype with no body found in corpus
    # Additional declarations/variants are retained when repeated source files
    # describe the same external symbol. Definitions themselves are never merged.
    declarations: list = field(default_factory=list)
    variants: list = field(default_factory=list)

    def to_dict(self) -> dict:
        return {
            "id": self.id,
            "name": self.name,
            "kind": self.kind.value,
            "language": self.language.value,
            "dialect": self.dialect,
            "file": self.file,
            "line_start": self.line_start,
            "line_end": self.line_end,
            "signature": self.signature,
            "definition": self.definition,
            "namespace": self.namespace,
            "linkage": self.linkage,
            "params": [vars(p) for p in self.params],
            "return_type": self.return_type,
            "comments": self.comments,
            "conditions": self.conditions,
            "source_hash": self.source_hash,
            "qualified_name": self.qualified_name,
            "is_definition": self.is_definition,
            "external": self.external,
            "declarations": self.declarations,
            "variants": self.variants,
        }


@dataclass
class Reference:
    caller_id: Optional[str]
    caller_name: str
    callee_name: str
    file: str
    line: int
    use: UseKind
    confidence: Confidence
    raw: str = ""
    callee_id: Optional[str] = None


# --------------------------------------------------------------------------- #
# Hashing / identity helpers
# --------------------------------------------------------------------------- #

IDENT_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_@]*")


def sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8", "replace")).hexdigest()


def short_hash(text: str, length: int = 12) -> str:
    return sha256_text(text)[:length]


def path_hash(rel_path: str, length: int = 8) -> str:
    return short_hash(rel_path.replace("\\", "/"), length)


def stable_symbol_id(name: str, rel_path: str, signature: str = "") -> str:
    """Deterministic, collision-resistant id for a symbol."""
    normalized_path = rel_path.replace("\\", "/")
    key = f"{normalized_path}::{name}::{signature}"
    return f"{path_hash(rel_path)}-{short_hash(key, 12)}"


# --------------------------------------------------------------------------- #
# Slug helpers
# --------------------------------------------------------------------------- #

_SLUG_STRIP = re.compile(r"[^A-Za-z0-9]+")
_SLUG_COLLISION: dict = {}


def make_slug(text: str, max_len: int = 80) -> str:
    """Readable, filesystem-safe slug. Not globally unique by itself."""
    s = text.strip().lower()
    s = s.replace("::", "-").replace("/", "-").replace("\\", "-")
    s = _SLUG_STRIP.sub("-", s)
    s = re.sub(r"-+", "-", s).strip("-")
    return s[:max_len].strip("-")


def unique_slug(text: str, namespace: str = "") -> str:
    """Collision-free slug within a run (resets each process)."""
    base = make_slug(text) or "item"
    key = f"{namespace}:{base}"
    if key not in _SLUG_COLLISION:
        _SLUG_COLLISION[key] = 0
        return base
    _SLUG_COLLISION[key] += 1
    return f"{base}-{_SLUG_COLLISION[key]}"


def reset_slug_state() -> None:
    _SLUG_COLLISION.clear()


# --------------------------------------------------------------------------- #
# Source extraction helpers
# --------------------------------------------------------------------------- #


def extract_lines(text: str, start: int, end: int) -> str:
    """Return lines [start, end] (1-indexed, inclusive) from text."""
    lines = text.splitlines()
    if start < 1:
        start = 1
    lo = start - 1
    hi = end if end <= len(lines) else len(lines)
    return "\n".join(lines[lo:hi])


def read_text(path: Path) -> str:
    """Read a file as (best-effort) utf-8; fall back to latin-1."""
    raw = path.read_bytes()
    for enc in ("utf-8", "cp1252", "latin-1"):
        try:
            return raw.decode(enc)
        except UnicodeDecodeError:
            continue
    return raw.decode("utf-8", "replace")


def comment_marker(language: Language) -> str:
    return "//" if language in (Language.C, Language.CPP) else ";"
