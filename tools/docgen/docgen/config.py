"""Configuration loading for the docgen pipeline."""
from __future__ import annotations

import os
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

import yaml


@dataclass
class Config:
    # identity / SEO
    project_name: str
    site_url: str
    base_url: str
    repo_url: str
    branch: str
    site_language: str
    # source tree
    source_dirs: list[str]
    exclude: list[str]
    build_command: str = "unknown"
    # output
    docs_dir: str = "docs-site/docs"
    tools_dir: str = "tools/docgen"
    # documentation scope: directories that receive per-symbol pages.
    # An empty list means "every parsed file".
    doc_scope: list[str] = field(default_factory=list)
    scope_label: str = "full source tree"
    # parser tuning
    clang_degraded_after: int = 0          # >0 tolerated errors before falling back
    max_inline_uses: int = 20              # uses rendered inline before <details>
    snippet_context: int = 2               # context lines around a use
    enable_libclang: bool = True
    # repo layout
    root: Path = field(default_factory=Path)
    config_path: Path = field(default_factory=Path)
    raw: dict[str, Any] = field(default_factory=dict)

    # derived absolute paths -------------------------------------------------
    @property
    def docs_path(self) -> Path:
        return self.root / self.docs_dir

    @property
    def tools_path(self) -> Path:
        return self.root / self.tools_dir

    @property
    def cache_path(self) -> Path:
        return self.tools_path / ".cache"

    @property
    def descriptions_path(self) -> Path:
        return self.tools_path / "descriptions"

    @property
    def reports_path(self) -> Path:
        return self.tools_path / "reports"

    @property
    def site_path(self) -> Path:
        return self.root / "docs-site"

    def in_scope(self, rel_path: str) -> bool:
        if not self.doc_scope:
            return True
        rel_path = rel_path.replace(os.sep, "/")
        return any(
            rel_path == s or rel_path.startswith(s.rstrip("/") + "/")
            for s in self.doc_scope
        )

    def is_excluded(self, rel_path: str) -> bool:
        rel = rel_path.replace(os.sep, "/")
        parts = rel.split("/")
        for pattern in self.exclude:
            pat = pattern.replace(os.sep, "/").rstrip("/")
            if rel == pat or rel.startswith(pat + "/"):
                return True
            if pat in parts:
                return True
            if pat.endswith("/*") and rel.startswith(pat[:-1]):
                return True
        return False


DEFAULTS: dict[str, Any] = {
    "project_name": "Untitled Project",
    "source_dirs": ["."],
    "exclude": ["build/", "third_party/", "vendor/", ".git/", "docs-site/"],
    "site_url": "https://example.github.io",
    "base_url": "/",
    "repo_url": "",
    "branch": "main",
    "site_language": "en",
    "build_command": "unknown",
    "docs_dir": "docs-site/docs",
    "tools_dir": "tools/docgen",
    "doc_scope": [],
    "scope_label": "",
    "clang_degraded_after": 0,
    "max_inline_uses": 20,
    "snippet_context": 2,
    "enable_libclang": True,
}


def load_config(config_path: str | Path) -> Config:
    path = Path(config_path).resolve()
    with open(path, "r", encoding="utf-8") as fh:
        raw = yaml.safe_load(fh) or {}
    merged = {**DEFAULTS, **raw}
    tools_dir = str(merged["tools_dir"]).rstrip("/")
    root = path.parent
    if tools_dir and path.parent.name == Path(tools_dir).name:
        root = path.parent.parent.parent if path.parent.parent.name == "tools" else path.parent.parent
    # allow an explicit override
    if merged.get("repo_root"):
        root = (path.parent / str(merged["repo_root"])).resolve()
    merged["source_dirs"] = [str(s) for s in merged["source_dirs"]]
    merged["exclude"] = [str(s) for s in merged["exclude"]]
    merged["doc_scope"] = [str(s).rstrip("/") for s in (merged.get("doc_scope") or [])]
    known = {k: merged[k] for k in DEFAULTS if k in merged}
    return Config(root=Path(root), config_path=path, raw=raw, **known)
