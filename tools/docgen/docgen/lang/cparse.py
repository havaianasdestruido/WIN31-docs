"""libclang front-end.

Runs with the synthesised flags from `docgen.flags`.  Where the translation unit
has zero errors it provides authoritative USRs, real parameter types, macro
expansion call sites and inline-asm statements.  Where it does not, the file is
recorded as parsed in degraded mode and tree-sitter remains authoritative.
"""
from __future__ import annotations

import os
from typing import Any

import clang.cindex as ci

from .tsparse import TsResult  # noqa: F401  (typing convenience)


class ClangFileResult:
    def __init__(self) -> None:
        self.ok = False
        self.errors = 0
        self.warnings = 0
        self.diagnostics: list[str] = []
        self.functions: list[dict[str, Any]] = []
        self.calls: list[dict[str, Any]] = []
        self.macros: list[dict[str, Any]] = []
        self.types: list[dict[str, Any]] = []
        self.globals: list[dict[str, Any]] = []
        self.inline_asm: list[dict[str, Any]] = []
        self.message = ""


_index = ci.Index.create()
_MAX_DIAGS = 12


def _loc_file(cursor) -> str:
    try:
        f = cursor.location.file
        return f.name if f is not None else ""
    except Exception:
        return ""


def parse(rel_path: str, abs_path: str, args: list[str], root: str) -> ClangFileResult:
    res = ClangFileResult()
    try:
        tu = _index.parse(abs_path, args=args,
                          options=ci.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD
                          | ci.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES * 0)
    except ci.TranslationUnitLoadError as exc:  # pragma: no cover - environment issue
        res.message = f"TranslationUnitLoadError: {exc}"
        return res
    main = os.path.abspath(abs_path)
    diags = list(tu.diagnostics)
    res.errors = sum(1 for d in diags if d.severity >= ci.Diagnostic.Error)
    res.warnings = sum(1 for d in diags if d.severity == ci.Diagnostic.Warning)
    res.diagnostics = [d.spelling for d in diags[:_MAX_DIAGS]]
    res.ok = res.errors == 0

    instantiation_extents: list[tuple[int, int, int, str]] = []

    def walk(cursor, owner: dict | None = None):
        kind = cursor.kind
        loc_file = _loc_file(cursor)
        in_main = os.path.abspath(loc_file) == main if loc_file else False
        if kind in (ci.CursorKind.FUNCTION_DECL, ci.CursorKind.CXX_METHOD,
                    ci.CursorKind.CONSTRUCTOR, ci.CursorKind.DESTRUCTOR,
                    ci.CursorKind.FUNCTION_TEMPLATE):
            if in_main:
                try:
                    params = [{"name": a.spelling or f"arg{i}", "type": a.type.spelling,
                               "index": i} for i, a in enumerate(cursor.get_arguments())]
                except Exception:
                    params = []
                entry = {
                    "name": cursor.spelling,
                    "usr": cursor.get_usr(),
                    "line_start": cursor.extent.start.line,
                    "line_end": cursor.extent.end.line,
                    "return_type": cursor.result_type.spelling if kind != ci.CursorKind.CONSTRUCTOR else "",
                    "params": params,
                    "defined": cursor.is_definition(),
                    "linkage": str(cursor.linkage).split(".")[-1].lower(),
                    "mangled": getattr(cursor, "mangling", ""),
                }
                res.functions.append(entry)
                if cursor.is_definition():
                    walk_children(cursor, entry)
                    return
        elif kind == ci.CursorKind.MACRO_DEFINITION and in_main:
            toks = [t.spelling for t in cursor.get_tokens()]
            res.macros.append({
                "name": cursor.spelling,
                "line": cursor.extent.start.line,
                "line_end": cursor.extent.end.line,
                "tokens": toks[:80],
            })
        elif kind == ci.CursorKind.MACRO_INSTANTIATION and in_main:
            ext = cursor.extent
            instantiation_extents.append((ext.start.line, ext.start.column,
                                         ext.end.line, cursor.spelling))
        elif kind in (ci.CursorKind.ASM_STMT, ci.CursorKind.MS_ASM_STMT) and in_main and owner:
            text = " ".join(t.spelling for t in cursor.get_tokens())
            res.inline_asm.append({"owner": owner.get("name", ""), "line": cursor.extent.start.line,
                                   "text": text[:300]})
        elif kind in (ci.CursorKind.STRUCT_DECL, ci.CursorKind.UNION_DECL,
                      ci.CursorKind.ENUM_DECL, ci.CursorKind.CLASS_DECL,
                      ci.CursorKind.TYPEDEF_DECL) and in_main:
            if cursor.spelling:
                res.types.append({
                    "name": cursor.spelling,
                    "kind": kind.name.lower(),
                    "usr": cursor.get_usr(),
                    "line": cursor.extent.start.line,
                    "line_end": cursor.extent.end.line,
                    "is_definition": cursor.is_definition(),
                })
        elif kind == ci.CursorKind.VAR_DECL and in_main and owner is None:
            if cursor.spelling:
                res.globals.append({
                    "name": cursor.spelling,
                    "usr": cursor.get_usr(),
                    "type": cursor.type.spelling,
                    "line": cursor.extent.start.line,
                    "storage": str(cursor.storage_class).split(".")[-1].lower(),
                    "defined": cursor.is_definition(),
                })
        walk_children(cursor, owner)

    def walk_children(cursor, owner):
        for child in cursor.get_children():
            if child.kind in (ci.CursorKind.CALL_EXPR,):
                if os.path.abspath(_loc_file(child)) != main:
                    continue
                ref = child.referenced
                name = ref.spelling if ref is not None and ref.spelling else ""
                if not name:
                    continue
                line = child.location.line
                macro = ""
                for s_line, s_col, e_line, mname in instantiation_extents:
                    if (line, child.location.column) >= (s_line, s_col) and line <= e_line:
                        macro = mname
                res.calls.append({
                    "from_name": owner.get("name", "") if owner else "",
                    "from_usr": owner.get("usr", "") if owner else "",
                    "name": name,
                    "path": rel_path,
                    "line": line,
                    "col": child.location.column,
                    "indirect": ref is None or not ref.spelling,
                    "macro": macro,
                    "usr": ref.get_usr() if ref is not None else "",
                })
            walk(child, owner)

    try:
        walk(tu.cursor, None)
    except Exception as exc:  # libclang can throw on pathological input
        res.message = f"{type(exc).__name__}: {exc}"
        res.ok = False
        res.errors = max(res.errors, 1)
    return res
