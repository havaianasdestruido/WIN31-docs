"""Configuration loading for the documentation pipeline."""

from __future__ import annotations

import os
import subprocess
from dataclasses import dataclass, field
from typing import Any

import yaml

DEFAULTS: dict[str, Any] = {
    "project_name": None,
    "source_dirs": ["."],
    "exclude": ["build/", "third_party/", "vendor/", ".git/", "docs-site/"],
    "site_url": "https://example.github.io",
    "base_url": "/",
    "repo_url": "",
    "branch": "main",
    "site_language": "en",
    "build_command": "unknown",
    # pipeline knobs (documented in ASSUMPTIONS.md)
    "docs_dir": "../docs-site/docs",
    "data_dir": "state",
    "descriptions_dir": "descriptions",
    "site_dir": "../docs-site",
    "source_extensions": {
        "c": ["c"],
        "cpp": ["cc", "cpp", "cxx", "hpp", "hh", "hxx", "inl", "ipp"],
        "header": ["h"],
        "asm": ["asm", "a", "s", "inc"],
    },
    "max_pages": 0,          # 0 = no limit; a positive value caps the scope
    "scope": [],             # optional list of path prefixes to restrict to
    "curated_descriptions": "descriptions/curated.json",
    "usage_context_lines": 2,  # lines of context above and below a use site
    "commit": None,          # filled from git when omitted
}

REQUIRED = ("project_name", "source_dirs", "site_url", "base_url", "repo_url")


@dataclass
class Config:
    project_name: str
    source_dirs: list[str]
    exclude: list[str]
    site_url: str
    base_url: str
    repo_url: str
    branch: str
    site_language: str
    build_command: str
    docs_dir: str
    data_dir: str
    descriptions_dir: str
    site_dir: str
    source_extensions: dict[str, list[str]]
    max_pages: int
    scope: list[str]
    curated_descriptions: str
    usage_context_lines: int
    commit: str
    root: str = field(default=".")
    tool_dir: str = field(default=".")

    # -- derived paths -----------------------------------------------------
    @property
    def state_dir(self) -> str:
        return os.path.join(self.tool_dir, self.data_dir)

    @property
    def descriptions_path(self) -> str:
        return os.path.join(self.tool_dir, self.descriptions_dir)

    @property
    def curated_path(self) -> str:
        return os.path.join(self.tool_dir, self.curated_descriptions)

    @property
    def docs_path(self) -> str:
        return os.path.normpath(os.path.join(self.tool_dir, self.docs_dir))

    @property
    def site_path(self) -> str:
        return os.path.normpath(os.path.join(self.tool_dir, self.site_dir))

    @property
    def short_commit(self) -> str:
        return self.commit[:10] if self.commit else ""

    @property
    def repo_blob_url(self) -> str:
        """Base URL for linking a file at the recorded commit."""
        if not self.repo_url:
            return ""
        ref = self.commit or self.branch
        return "%s/blob/%s/" % (self.repo_url.rstrip("/"), ref)

    def extensions_for(self, language: str) -> list[str]:
        return [e.lower() for e in self.source_extensions.get(language, [])]

    def language_of(self, ext: str) -> str | None:
        ext = ext.lower()
        for language, exts in self.source_extensions.items():
            if ext in [e.lower() for e in exts]:
                return language
        return None


def _git(root: str, *args: str) -> str:
    try:
        out = subprocess.run(
            ["git", *args], cwd=root, capture_output=True, text=True, check=False
        )
        return out.stdout.strip()
    except OSError:  # pragma: no cover - git missing
        return ""


def load(path: str) -> Config:
    """Load and validate ``docgen.yaml``."""
    with open(path, "r", encoding="utf-8") as fh:
        raw = yaml.safe_load(fh) or {}
    if not isinstance(raw, dict):
        raise SystemExit("docgen.yaml must contain a mapping at the top level")

    values = dict(DEFAULTS)
    values.update({k: v for k, v in raw.items() if v is not None})

    missing = [key for key in REQUIRED if not values.get(key)]
    if missing:
        raise SystemExit("docgen.yaml is missing required keys: %s" % ", ".join(missing))

    tool_dir = os.path.dirname(os.path.abspath(path))
    root = os.path.normpath(os.path.join(tool_dir, raw.get("repo_root", "../..")))
    if not values.get("commit"):
        values["commit"] = (
            _git(root, "rev-parse", "HEAD") or raw.get("assumed_commit", "0000000")
        )

    cfg = Config(root=root, tool_dir=tool_dir, **values)
    cfg.source_dirs = list(cfg.source_dirs)
    cfg.exclude = list(cfg.exclude)
    cfg.scope = list(cfg.scope or [])
    return cfg
