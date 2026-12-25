"""Phase 1: repository inventory (counts every source file, case-insensitive)."""
from __future__ import annotations

import os
from collections import Counter
from pathlib import Path

SOURCE_EXTS = {
    ".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx",
    ".inl", ".ipp", ".s", ".asm", ".inc",
}
BUILD_NAMES = {"makefile", "cmakelists.txt"}
BUILD_EXTS = {".mak", ".mk", ".bat", ".cmd", ".def", ".lnk"}


def iter_files(root: Path, exclude: list[str]):
    exclude_abs = []
    for pat in exclude:
        p = (root / pat.rstrip("/")).resolve() if not pat.startswith(".git") else None
        if p is not None:
            exclude_abs.append(p)
    for dirpath, dirnames, filenames in os.walk(root):
        current = Path(dirpath).resolve()
        dirnames[:] = [
            d for d in dirnames
            if d != ".git"
            and not any(current / d == e or str(current / d).startswith(str(e)) for e in exclude_abs)
            and (current / d).name not in {"node_modules", ".docusaurus", "build"}
        ]
        for name in filenames:
            yield Path(dirpath) / name


def inventory(root: Path, source_dirs: list[str], exclude: list[str]) -> dict:
    """Count source/build/doc files under each source_dir (repo-relative)."""
    ext_counts: Counter = Counter()
    ext_lines: Counter = Counter()
    ext_files: Counter = Counter()
    build_files: list[str] = []
    doc_files: list[str] = []
    total_files = 0
    per_top: Counter = Counter()
    for base in source_dirs:
        base_path = (root / base).resolve() if base != "." else root
        for path in iter_files(base_path, exclude):
            total_files += 1
            rel = path.relative_to(root).as_posix()
            per_top[rel.split("/")[0]] += 1
            ext = path.suffix.lower()
            if ext in SOURCE_EXTS:
                ext_files[ext] += 1
                try:
                    with open(path, "rb") as fh:
                        ext_lines[ext] += sum(1 for _ in fh)
                except OSError:
                    pass
            if path.name.lower() in BUILD_NAMES or ext in BUILD_EXTS:
                build_files.append(rel)
            elif ext in {".md", ".txt", ".rtf"}:
                doc_files.append(rel)
    for ext in SOURCE_EXTS:
        ext_counts[ext] = ext_files.get(ext, 0)
    return {
        "total_files_scanned": total_files,
        "by_extension": {k: {"files": ext_files.get(k, 0), "lines": ext_lines.get(k, 0)}
                         for k in sorted(SOURCE_EXTS)},
        "source_files": sum(ext_files.values()),
        "source_lines": sum(ext_lines.values()),
        "per_top_level": dict(sorted(per_top.items())),
        "build_files": sorted(build_files),
        "doc_files": sorted(doc_files),
    }
