"""Configuration loading for the docgen pipeline."""
from __future__ import annotations

import hashlib
import os
import subprocess
from dataclasses import dataclass, field
from typing import List, Optional

import yaml

SOURCE_EXTS = [".c", ".h", ".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx", ".inl", ".ipp", ".s", ".S", ".asm",
               ".inc", ".equ"]

C_EXTS = {".c", ".cc", ".cpp", ".cxx"}
HEADER_EXTS = {".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp"}
CPP_EXTS = {".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx", ".inl", ".ipp"}
ASM_EXTS = {".asm", ".s"}
ASM_INCLUDE_EXTS = {".inc", ".equ"}


@dataclass
class Config:
    root: str = "."
    project_name: str = "Project"
    project_short_name: str = "Project"
    source_dirs: List[str] = field(default_factory=lambda: ["."])
    exclude: List[str] = field(default_factory=lambda: ["build/", "third_party/", "vendor/", ".git/", "docs-site/"])
    site_url: str = "https://example.github.io"
    base_url: str = "/repo/"
    repo_url: str = "https://github.com/example/repo"
    branch: str = "main"
    site_language: str = "en"
    build_command: str = "unknown"
    commit: Optional[str] = None
    out_dir: str = "build/docgen"
    docs_site_dir: str = "docs-site"
    # optional limits
    modules: List[str] = field(default_factory=list)  # empty = all modules
    use_libclang: bool = True
    # Full source fidelity is the default.  Bounded inline rendering is an
    # explicit diagnostic mode for constrained build machines, never a silent
    # acceptance substitute.
    bounded_output: bool = False

    def __post_init__(self) -> None:
        self.root = os.path.abspath(self.root)
        self.out_dir_abs = os.path.join(self.root, self.out_dir)
        self.docs_site_abs = os.path.join(self.root, self.docs_site_dir)
        self.tool_dir = os.path.join(self.root, "tools", "docgen")
        self.descriptions_dir = os.path.join(self.tool_dir, "descriptions")
        self._commit: Optional[str] = self.commit

    @property
    def url(self) -> str:
        return self.site_url.rstrip("/") + "/" + self.base_url.strip("/") + "/"

    @property
    def commit_hash(self) -> str:
        if self._commit:
            return self._commit
        try:
            out = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=self.root, stderr=subprocess.DEVNULL)
            self._commit = out.decode().strip()
        except Exception:
            self._commit = "HEAD"
        return self._commit

    def is_excluded(self, relpath: str) -> bool:
        rp = relpath.replace("\\", "/")
        for ex in self.exclude:
            exn = ex.replace("\\", "/").strip("/")
            if not exn:
                continue
            if rp == exn or rp.startswith(exn + "/") or ("/" + exn + "/") in ("/" + rp + "/"):
                return True
        return False


def load_config(path: str) -> Config:
    with open(path, "r", encoding="utf-8") as fh:
        data = yaml.safe_load(fh) or {}
    known = {f.name for f in Config.__dataclass_fields__.values()}  # type: ignore[attr-defined]
    cfg = Config(**{k: v for k, v in data.items() if k in known})
    cfg.root = os.path.abspath(data.get("_root") or os.path.dirname(os.path.abspath(path)))
    # __post_init__ ran before the config-file directory was known; recompute all derived paths.
    cfg.out_dir_abs = os.path.join(cfg.root, cfg.out_dir)
    cfg.docs_site_abs = os.path.join(cfg.root, cfg.docs_site_dir)
    cfg.tool_dir = os.path.join(cfg.root, "tools", "docgen")
    cfg.descriptions_dir = os.path.join(cfg.tool_dir, "descriptions")
    return cfg


def short_hash(*parts: str, n: int = 8) -> str:
    h = hashlib.sha1("\x00".join(parts).encode("utf-8")).hexdigest()
    return h[:n]
