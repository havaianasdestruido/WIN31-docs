"""Best-effort libclang pass for C and C++ translation units.

The original Microsoft toolchain is not available on Linux.  libclang therefore uses
synthesised, explicitly reported flags and may diagnose legacy Microsoft extensions.  Its
results supplement (rather than replace) the tree-sitter and lexical parsers.
"""
from __future__ import annotations

import os
import re
from dataclasses import dataclass, field
from typing import List, Sequence, Tuple

from .config import Config, short_hash
from .parse_c import clean_ws
from .symbols import (K_FUNC, K_PROTO, LANG_C, LANG_CPP, Param, Symbol)
from .util import read_source


@dataclass
class ClangResult:
    symbols: List[Symbol] = field(default_factory=list)
    diagnostics: List[dict] = field(default_factory=list)
    error_count: int = 0
    available: bool = True
    note: str = ""


def _same_file(location_file: object, full: str) -> bool:
    if location_file is None:
        return False
    try:
        return os.path.realpath(location_file.name) == os.path.realpath(full)
    except Exception:
        return False


def _symbol_id(name: str, signature: str, path: str) -> str:
    return name + "#" + short_hash(path, name, signature, n=12)


def _declaration_text(raw: str, start: int, end: int) -> str:
    """Return a bounded declaration/signature from libclang's source extent."""
    if start < 0 or end <= start or start >= len(raw):
        return ""
    end = min(end, len(raw))
    text = raw[start:end]
    # A function definition extent includes its body.  The signature ends at the
    # first top-level body opener or semicolon; this is only a display fallback.
    depth = 0
    for i, ch in enumerate(text):
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth = max(0, depth - 1)
        elif depth == 0 and ch in "{;":
            text = text[:i]
            break
    return clean_ws(text)


def parse_clang_file(cfg: Config, rel: str, include_dirs: Sequence[str] = ()) -> ClangResult:
    from clang import cindex

    full = os.path.join(cfg.root, rel)
    raw, _, sha1 = read_source(full)
    language = LANG_CPP if os.path.splitext(rel)[1].lower() in {
        ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx", ".inl", ".ipp",
    } else LANG_C
    args = ["-x", "c++" if language == LANG_CPP else "c",
            "-std=gnu++98" if language == LANG_CPP else "-std=gnu89",
            "-fsyntax-only", "-ferror-limit=20"]
    args += ["-I" + os.path.dirname(full)]
    for directory in include_dirs:
        candidate = directory if os.path.isabs(directory) else os.path.join(cfg.root, directory)
        if os.path.isdir(candidate):
            args.append("-I" + candidate)
    result = ClangResult()
    try:
        index = cindex.Index.create()
        tu = index.parse(full, args=args)
    except Exception as exc:
        result.available = False
        result.note = "%s: %s" % (type(exc).__name__, str(exc))
        return result

    for diagnostic in tu.diagnostics:
        # libclang severity: Ignored=0, Note=1, Warning=2, Error=3, Fatal=4.
        item = {
            "severity": int(diagnostic.severity),
            "message": diagnostic.spelling,
            "file": rel,
            "line": diagnostic.location.line or 0,
            "column": diagnostic.location.column or 0,
        }
        result.diagnostics.append(item)
        if diagnostic.severity >= cindex.Diagnostic.Error:
            result.error_count += 1

    function_kinds = {
        cindex.CursorKind.FUNCTION_DECL,
        cindex.CursorKind.CXX_METHOD,
        cindex.CursorKind.CONSTRUCTOR,
        cindex.CursorKind.DESTRUCTOR,
        cindex.CursorKind.FUNCTION_TEMPLATE,
    }
    for cursor in tu.cursor.walk_preorder():
        if cursor.kind not in function_kinds or not _same_file(cursor.location.file, full):
            continue
        name = cursor.spelling or cursor.displayname
        if not name:
            continue
        start = cursor.extent.start.offset
        end = cursor.extent.end.offset
        # Some libclang versions do not expose useful offsets for macro-generated
        # cursors.  Fall back to the complete source rather than inventing text.
        if start < 0 or end <= start or end > len(raw):
            start, end = 0, len(raw)
        definition = raw[start:end] if cursor.is_definition() else ""
        signature = _declaration_text(raw, start, end) or clean_ws(cursor.displayname)
        line = cursor.location.line or cursor.extent.start.line or 1
        decl_line = cursor.extent.start.line or line
        end_line = cursor.extent.end.line or line
        params = []
        try:
            arguments = list(cursor.get_arguments())
        except Exception:
            arguments = []
        for argument in arguments:
            params.append(Param(name=argument.spelling or "", type=argument.type.spelling or "",
                                line=argument.location.line or line, source="libclang"))
        parent = cursor.semantic_parent
        qualified = name
        if parent is not None and parent.kind in {
            cindex.CursorKind.CLASS_DECL, cindex.CursorKind.STRUCT_DECL,
            cindex.CursorKind.NAMESPACE, cindex.CursorKind.CLASS_TEMPLATE,
        }:
            qualified = (parent.spelling + "::" + name) if parent.spelling else name
        kind = K_FUNC
        if cursor.kind == cindex.CursorKind.CONSTRUCTOR:
            kind = "constructor"
        elif cursor.kind == cindex.CursorKind.DESTRUCTOR:
            kind = "destructor"
        elif cursor.kind in {cindex.CursorKind.CXX_METHOD, cindex.CursorKind.FUNCTION_TEMPLATE}:
            kind = "method" if cursor.kind == cindex.CursorKind.CXX_METHOD else K_FUNC
        return_type = cursor.result_type.spelling if cursor.kind not in {
            cindex.CursorKind.CONSTRUCTOR, cindex.CursorKind.DESTRUCTOR,
        } else ""
        declaration = _declaration_text(raw, start, end) or signature
        storage = "static" if re.search(r"\bstatic\b", declaration) else "external"
        symbol = Symbol(
            id=_symbol_id(qualified, signature, rel), name=name.split("::")[-1], qualified_name=qualified,
            kind=kind, language=language, file=rel, line=line, end_line=end_line, decl_line=decl_line,
            decl=declaration, signature=signature, definition=definition,
            linkage="internal" if storage == "static" else "external",
            params=params, return_type=return_type, source_hash=sha1,
            external=not cursor.is_definition(), parsers=["libclang"],
        )
        result.symbols.append(symbol)
    if result.error_count:
        result.note = "%d libclang error diagnostic(s); legacy Microsoft extensions may be unsupported" % result.error_count
    return result


def merge_clang_symbols(existing: List[Symbol], incoming: Sequence[Symbol], allow_new: bool = True) -> Tuple[List[Symbol], int]:
    """Merge libclang results without promoting uncertain legacy declarations.

    Returns the merged list and the number of definitions confirmed by libclang.
    Existing tree-sitter/lexical symbols remain authoritative for rich metadata.
    When ``allow_new`` is false (a translation unit has errors), libclang can only
    confirm existing symbols; it cannot introduce a new function from a malformed
    declaration such as a return type or a Microsoft extension.
    """
    merged = list(existing)
    confirmed = 0
    for symbol in incoming:
        if symbol.external or not allow_new and not any(
            not old.external and old.file == symbol.file and old.name == symbol.name and old.kind == symbol.kind
            and (old.line == symbol.line or abs(old.line - symbol.line) <= 1
                 or (old.line <= symbol.line <= old.end_line)) for old in existing
        ):
            continue
        match = next((old for old in merged if not old.external and old.file == symbol.file
                      and old.name == symbol.name and old.kind == symbol.kind
                      and (old.line == symbol.line or abs(old.line - symbol.line) <= 1
                           or (old.line <= symbol.line <= old.end_line))),
                     None)
        if match is not None:
            confirmed += 1
            if "libclang" not in match.parsers:
                match.parsers = sorted(match.parsers + ["libclang"])
            continue
        merged.append(symbol)
    return merged, confirmed
