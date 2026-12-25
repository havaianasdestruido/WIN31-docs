"""Include resolution, case-insensitive header shims and compiler flags.

The DOS-era sources `#include "GDIMISC.H"`-style names that only resolve on a
case-insensitive file system, and there is no build system that runs on Linux
(NMAKE + MASM 5.1 + 16-bit CL).  So real compile flags cannot be exported.
This module therefore *synthesises* flags from the include graph and records
the fact in ASSUMPTIONS.md and INVENTORY.md: files parsed this way are reported
as parsed in degraded mode.
"""
from __future__ import annotations

import json
import os
import re
from pathlib import Path

from .util import sha1_hex

HEADER_EXTS = {".h", ".hh", ".hpp", ".hxx", ".inc", ".inl", ".ipp", ".def", ".mas"}
_INCLUDE_RE = re.compile(r'^\s*#\s*include\s+[<"]([^>"]+)[>"]', re.M)

# 16-bit Microsoft C / Windows SDK keywords that modern clang must be told about.
BASE_DEFINES = {
    "far": "", "_far": "", "near": "", "_near": "", "__far": "", "__near": "",
    "_huge": "", "huge": "", "_seg": "", "_based": "", "__based": "",
    "API": "", "APIENTRY": "", "WINAPI": "", "CALLBACK": "", "FARPROC_": "",
    "PASCAL": "", "_pascal": "", "pascal": "", "cddecl": "", "LOADDS": "",
    "CONVDLL": "", "_loadds": "", "FAR_": "", "NEAR_": "", "huge_ptr": "",
    "__stdcall": "", "_stdcall": "", "stdcall": "", "cdecl": "", "_cdecl": "", "__cdecl": "",
    "interrupt": "", "_interrupt": "",
}

CLANG_BASE_ARGS = [
    "-x", "c",
    "-std=gnu89",
    "-fms-extensions",
    "-fms-compatibility",
    "-Wno-everything",
    "-Wno-error",
    "-ferror-limit=0",
]

WINDOWS_SDK_INCLUDES = ("windows.h", "win.h", "dos.h", "bios.h", "conio.h", "io.h")


class IncludeResolver:
    """Resolve DOS-style `#include` names against the tree, case-insensitively."""

    def __init__(self, root: Path, files: list[str], cache_dir: Path):
        self.root = root
        self.cache_dir = cache_dir
        self.cache_dir.mkdir(parents=True, exist_ok=True)
        self.by_name: dict[str, list[str]] = {}
        for rel in files:
            ext = os.path.splitext(rel)[1].lower()
            if ext in HEADER_EXTS:
                self.by_name.setdefault(os.path.basename(rel).lower(), []).append(rel)
        for key in self.by_name:
            self.by_name[key].sort()
        self._shims: dict[str, Path] = {}

    def includes_of(self, rel_path: str) -> list[str]:
        text = (self.root / rel_path).read_bytes().decode("latin-1", "replace")
        out = []
        for name in _INCLUDE_RE.findall(text):
            name = name.replace("\\", "/").strip()
            if name and name not in out:
                out.append(name)
        return out

    def resolve(self, rel_path: str) -> list[str]:
        """Ordered include directories for one translation unit (repo-relative)."""
        src_dir = os.path.dirname(rel_path)
        dirs: list[str] = [src_dir] if src_dir else []
        for name in self.includes_of(rel_path):
            base = os.path.basename(name).lower()
            candidates = self.by_name.get(base, [])
            if not candidates:
                continue
            if "/" in name:
                tail = name.lower()
                exact = [c for c in candidates if c.lower().endswith(tail)]
                if exact:
                    candidates = exact
            def proximity(c: str) -> tuple:
                cdir = os.path.dirname(c)
                common = 0
                for a, b in zip(cdir.split("/"), src_dir.split("/")):
                    if a != b:
                        break
                    common += 1
                return (-common, len(cdir), cdir)
            for cand in sorted(candidates, key=proximity)[:2]:
                d = os.path.dirname(cand)
                if d and d not in dirs:
                    dirs.append(d)
        return dirs[:16]

    def shim(self, rel_dir: str) -> Path:
        """Case-insensitive symlink farm for one include directory (cached)."""
        if rel_dir in self._shims:
            return self._shims[rel_dir]
        target = self.cache_dir / "shim" / sha1_hex(rel_dir)[:12]
        marker = target / ".complete"
        if not marker.exists():
            target.mkdir(parents=True, exist_ok=True)
            abs_dir = (self.root / rel_dir) if rel_dir else self.root
            try:
                entries = sorted(os.listdir(abs_dir))
            except OSError:
                entries = []
            for name in entries:
                src = abs_dir / name
                if not src.is_file():
                    continue
                for alias in {name.lower(), name}:
                    link = target / alias
                    if link.exists() or link.is_symlink():
                        continue
                    try:
                        os.symlink(os.path.abspath(src), link)
                    except OSError:
                        pass
            marker.write_text("ok\n", encoding="utf-8")
        self._shims[rel_dir] = target
        return target

    def clang_args(self, rel_path: str, extra_defines: dict[str, str] | None = None,
                   absolute: bool = True) -> list[str]:
        args = list(CLANG_BASE_ARGS)
        if rel_path.lower().endswith((".h", ".hh", ".hpp", ".hxx", ".inc")):
            args[1] = "c-header"
        for d in self.resolve(rel_path):
            shim = self.shim(d)
            args.append(f"-I{os.path.abspath(shim) if absolute else shim}")
        defines = dict(BASE_DEFINES)
        if extra_defines:
            defines.update(extra_defines)
        for key in sorted(defines):
            args.append(f"-D{key}{('=' + defines[key]) if defines[key] else '='}")
        return args

    def relative_args(self, rel_path: str) -> list[str]:
        """Same flags but with repo-relative paths (for compile_commands.json)."""
        args = list(CLANG_BASE_ARGS)
        if rel_path.lower().endswith((".h", ".hh", ".hpp", ".hxx", ".inc")):
            args[1] = "c-header"
        for d in self.resolve(rel_path):
            args.append(f"-I./{d}" if d else "-I.")
        for key in sorted(BASE_DEFINES):
            args.append(f"-D{key}=")
        return args


def write_compile_commands(resolver: IncludeResolver, sources: list[str], out_path: Path) -> dict:
    """Synthesised compile database (deterministic, repo-relative)."""
    entries = []
    for rel in sorted(sources):
        entries.append({
            "directory": ".",
            "file": rel,
            "arguments": ["clang", rel, *resolver.relative_args(rel)],
            "output": rel + ".o",
        })
    out_path.parent.mkdir(parents=True, exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as fh:
        json.dump(entries, fh, indent=1, sort_keys=True)
        fh.write("\n")
    return {"entries": len(entries), "path": str(out_path)}
