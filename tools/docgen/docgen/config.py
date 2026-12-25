"""Config loading: PyYAML when available, else a subset parser for our config."""
from __future__ import annotations

import re
from pathlib import Path


def _mini_yaml(text: str) -> dict:
    """Parse the flat subset used by docgen.yaml (scalars, flow/block lists)."""
    cfg: dict = {}
    current_key = None
    for raw in text.splitlines():
        stripped = raw.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if raw.startswith(" ") and current_key and stripped.startswith("-"):
            item = stripped[1:].strip().strip('"').strip("'")
            cfg.setdefault(current_key, [])
            if isinstance(cfg[current_key], list):
                cfg[current_key].append(item)
            continue
        current_key = None
        m = re.match(r"^([A-Za-z_][\w-]*)\s*:\s*(.*)$", stripped)
        if not m:
            continue
        key, value = m.group(1), m.group(2).strip()
        if value == "":
            cfg[key] = []
            current_key = key
        elif value.startswith("[") and value.endswith("]"):
            inner = value[1:-1].strip()
            cfg[key] = (
                [v.strip().strip('"').strip("'") for v in inner.split(",") if v.strip()]
                if inner
                else []
            )
        elif value.lower() in ("true", "false"):
            cfg[key] = value.lower() == "true"
        else:
            cfg[key] = value.strip('"').strip("'")
    return cfg


def load_config(path: Path) -> dict:
    text = path.read_text(encoding="utf-8")
    try:
        import yaml  # type: ignore

        cfg = yaml.safe_load(text) or {}
    except ImportError:
        cfg = _mini_yaml(text)
    return cfg


def find_repo_root(start: Path) -> Path:
    """Walk upward from start until a .git entry is found."""
    here = start.resolve()
    if here.is_file():
        here = here.parent
    for parent in [here, *here.parents]:
        if (parent / ".git").exists():
            return parent
    return here
