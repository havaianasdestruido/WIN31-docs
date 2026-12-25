"""Optional libclang enrichment pass (Phase 2).

Runs libclang with synthesized flags. Historic 16-bit MS C (FAR PASCAL,
the repo's own WINDOWS.H, __based pointers) is largely rejected by modern
clang, so most files come back degraded — that outcome is recorded rather
than hidden. When libclang is not installed the pass is a no-op and every
C file is reported as parsed by the fallback/tree-sitter passes only.
"""
from __future__ import annotations

from pathlib import Path


def libclang_available() -> bool:
    try:
        import clang.cindex  # noqa: F401

        return True
    except Exception:
        return False


def clang_definitions(path: Path, include_dirs: list[str], language: str) -> dict[str, str]:
    """Return {function_name: USR} for definitions libclang can see in a file."""
    try:
        from clang.cindex import CursorKind, Index
    except Exception:
        return {}
    args = ["-x", "c++" if language == "C++" else "c",
            "-std=c++17" if language == "C++" else "-std=c89",
            "-Wno-everything", "-ferror-limit=0"]
    for inc in include_dirs:
        args.append(f"-I{inc}")
    try:
        index = Index.create()
        tu = index.parse(str(path), args=args)
    except Exception:
        return {}
    found: dict[str, str] = {}
    fname = str(path.resolve())
    for cursor in tu.cursor.walk_preorder():
        if cursor.kind != CursorKind.FUNCTION_DECL or not cursor.is_definition():
            continue
        loc = cursor.location
        if loc.file is None or str(loc.file.name) != fname:
            continue
        try:
            found[cursor.spelling] = cursor.get_usr()
        except Exception:
            found[cursor.spelling] = ""
    return found
