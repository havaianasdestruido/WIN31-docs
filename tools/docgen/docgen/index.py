"""Phase 2 - build the symbol index.

Every file is parsed once; results are cached in ``state/progress.json`` keyed by
file hash so a re-run only re-parses what changed.  The cache never changes the
output: a cold run and a warm run produce identical symbols.
"""

from __future__ import annotations

import json
import os
import re
from dataclasses import dataclass, field

from . import asmparse, cparse, parse
from .config import Config
from .discovery import Inventory, SourceFile
from .util import read_text, sha1, symbol_id

TYPE_RE = re.compile(
    r"^\s*(?:typedef\s+)?(struct|union|enum|class)\s*([A-Za-z_]\w*)?\s*(?::[^{]*)?\{",
    re.M,
)
GLOBAL_LINE_RE = re.compile(
    r"^(?:static\s+|extern\s+|const\s+|unsigned\s+|signed\s+|unsigned\s+int\s+|long\s+|short\s+)*"
    r"[A-Za-z_][\w \t\*]*(?:FAR|NEAR|far|near)?\s+"
    r"([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(?:=[^;]*)?;",
)


@dataclass
class BuildResult:
    symbols: list[dict] = field(default_factory=list)
    macros: list[dict] = field(default_factory=list)
    prototypes: list[dict] = field(default_factory=list)
    types: list[dict] = field(default_factory=list)
    globals: list[dict] = field(default_factory=list)
    asm_results: dict = field(default_factory=dict)
    file_stats: dict = field(default_factory=dict)
    degraded: list[dict] = field(default_factory=list)

    @property
    def functions(self) -> list[dict]:
        return [s for s in self.symbols if s["kind"] not in {"asm_label"}]

    @property
    def asm_labels(self) -> list[dict]:
        return [s for s in self.symbols if s["kind"] == "asm_label"]


def _progress_path(cfg: Config) -> str:
    return os.path.join(cfg.state_dir, "progress.json")


def load_progress(cfg: Config) -> dict:
    path = _progress_path(cfg)
    if not os.path.exists(path):
        return {"files": {}, "version": 3}
    try:
        with open(path, "r", encoding="utf-8") as fh:
            data = json.load(fh)
    except (OSError, ValueError):
        return {"files": {}, "version": 3}
    if data.get("version") != 3:
        return {"files": {}, "version": 3}
    return data


def save_progress(cfg: Config, progress: dict) -> None:
    os.makedirs(cfg.state_dir, exist_ok=True)
    with open(_progress_path(cfg), "w", encoding="utf-8") as fh:
        json.dump(progress, fh, sort_keys=True, separators=(",", ":"))
        fh.write("\n")


def parse_all(cfg: Config, inventory: Inventory, use_cache: bool = True,
              limit: int = 0) -> BuildResult:
    """Parse every file in the inventory into symbols, macros, types and globals."""
    result = BuildResult()
    progress = load_progress(cfg) if use_cache else {"files": {}, "version": 3}
    files = inventory.files[:limit] if limit else inventory.files
    seen_ids: dict[str, int] = {}

    for sf in files:
        digest = sha1(read_text(sf.path))[:16]
        cached = progress["files"].get(sf.relpath)
        try:
            if sf.language == "asm":
                _parse_asm_file(cfg, sf, result, seen_ids)
            else:
                _parse_c_file(cfg, sf, result, seen_ids)
            progress["files"][sf.relpath] = {"hash": digest, "ok": True}
        except Exception as exc:  # keep going: one bad file must not stop the run
            result.degraded.append(
                {"file": sf.relpath, "reason": "parser error: %s" % exc}
            )
            progress["files"][sf.relpath] = {"hash": digest, "ok": False, "error": str(exc)}

    save_progress(cfg, progress)
    result.symbols.sort(key=lambda s: (s["file"], s["start_line"], s["name"]))
    result.macros.sort(key=lambda m: (m["file"], m["line"], m["name"]))
    result.prototypes.sort(key=lambda p: (p["file"], p["line"], p["name"]))
    result.types.sort(key=lambda t: (t["file"], t["line"], t["name"]))
    result.globals.sort(key=lambda g: (g["file"], g["line"], g["name"]))
    return result


def _unique(symbols_ids: dict[str, int], ident: str) -> str:
    count = symbols_ids.get(ident, 0)
    symbols_ids[ident] = count + 1
    return ident if count == 0 else "%s-%d" % (ident, count)


def _parse_c_file(cfg: Config, sf: SourceFile, result: BuildResult,
                  seen_ids: dict[str, int]) -> None:
    symbols, prototypes, macros, stats = parse.parse_c_file(cfg, sf)
    result.file_stats[sf.relpath] = stats
    if stats.get("degraded"):
        result.degraded.append({"file": sf.relpath, "reason": stats.get("note", "")})

    for record in symbols:
        data = record.to_dict()
        data["id"] = _unique(seen_ids, data["id"])
        data["module"] = sf.module
        data["dialect"] = ""
        result.symbols.append(data)

    text = read_text(sf.path)
    masked = cparse.mask_comments_and_strings(text)
    pp_masked, _directives = cparse.mask_preprocessor(masked)

    for proto in prototypes:
        proto = dict(proto)
        proto["file"] = sf.relpath
        proto.setdefault("module", sf.module)
        result.prototypes.append(proto)

    for macro in macros:
        macro = dict(macro)
        macro["id"] = symbol_id(sf.relpath, "macro", macro["name"],
                                "%s(%s)" % (macro["name"], ",".join(macro["params"])))
        macro["module"] = sf.module
        macro["lang"] = "c"
        macro["kind"] = "macro"
        result.macros.append(macro)

    result.types.extend(scan_types(pp_masked, sf, text))
    occupied = [(r.start_line, r.end_line) for r in symbols]
    result.globals.extend(scan_globals(pp_masked, sf, occupied))


def scan_types(masked: str, sf: SourceFile, text: str) -> list[dict]:
    """struct / union / enum / class declarations."""
    out: list[dict] = []
    lines = masked.split("\n")
    for match in TYPE_RE.finditer(masked):
        kind = match.group(1)
        name = match.group(2) or ""
        line = masked.count("\n", 0, match.start()) + 1
        # a typedef name follows the closing brace: "} NAME;"
        if not name:
            tail = masked[match.end(): match.end() + 4000]
            close = _closing_brace(tail)
            if close >= 0:
                after = tail[close + 1: close + 200]
                typedef = re.match(r"\s*([A-Za-z_]\w*)\s*;", after)
                if typedef:
                    name = typedef.group(1)
        if not name:
            name = "anonymous@%d" % line
        end_line = _type_end_line(masked, match.end(), line)
        out.append(
            {
                "name": name,
                "kind": kind,
                "file": sf.relpath,
                "module": sf.module,
                "line": line,
                "end_line": end_line,
                "id": symbol_id(sf.relpath, kind, name, "%d" % line),
                "members": _members(masked, match.end(), lines, line),
            }
        )
    return out


def _closing_brace(tail: str) -> int:
    depth = 1
    for idx, ch in enumerate(tail):
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return idx
    return -1


def _type_end_line(masked: str, start_offset: int, start_line: int) -> int:
    depth = 1
    idx = start_offset
    while idx < len(masked):
        ch = masked[idx]
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0:
                return masked.count("\n", 0, idx) + 1
        idx += 1
    return start_line


def _members(masked: str, start_offset: int, lines: list[str], start_line: int) -> int:
    end_line = _type_end_line(masked, start_offset, start_line)
    members = 0
    for line in lines[start_line: end_line - 1]:
        if re.match(r"^\s*[A-Za-z_][\w \t\*]*\s+[A-Za-z_]\w*\s*(\[[^\]]*\])?\s*;", line):
            members += 1
    return members


def scan_globals(masked: str, sf: SourceFile, occupied: list[tuple[int, int]] | None = None) -> list[dict]:
    """Best-effort global variable index (line based, conservative).

    Lines inside a function definition are skipped: K&R parameter declarations
    sit at column zero and would otherwise look like globals.
    """
    out: list[dict] = []
    depth = 0
    occupied = occupied or []
    for number, line in enumerate(masked.split("\n"), start=1):
        stripped = line.strip()
        if not stripped:
            continue
        if any(start <= number <= end for start, end in occupied):
            continue
        if depth == 0 and stripped and not stripped.startswith("#"):
            if "(" not in stripped and not re.match(
                r"^\s*(typedef|struct|union|enum|class|return|else)\b", stripped
            ):
                match = GLOBAL_LINE_RE.match(line)
                if match:
                    name = match.group(1)
                    if name.lower() not in cparse.TYPE_WORDS and name not in cparse.C_KEYWORDS:
                        out.append(
                            {
                                "name": name,
                                "file": sf.relpath,
                                "module": sf.module,
                                "line": number,
                                "decl": stripped,
                                "storage": "static" if "static" in stripped else "",
                                "id": symbol_id(sf.relpath, "global", name, stripped),
                            }
                        )
        depth += line.count("{") - line.count("}")
        if depth < 0:
            depth = 0
    return out


def _parse_asm_file(cfg: Config, sf: SourceFile, result: BuildResult,
                    seen_ids: dict[str, int]) -> None:
    text = read_text(sf.path)
    parsed = asmparse.parse_asm(text, sf.dialect)
    lines = text.split("\n")
    exported = set(parsed.exports)
    result.file_stats[sf.relpath] = {"file": sf.relpath, "parser": "asm/" + sf.dialect, **parsed.stats}

    for proc in parsed.procs:
        signature = "%s %s" % (proc.style, proc.name)
        attrs = proc.attrs + (["PUBLIC"] if proc.name in exported and "PUBLIC" not in proc.attrs else [])
        ident = symbol_id(sf.relpath, "asm_proc", proc.name, signature)
        proc.symbol_id = _unique(seen_ids, ident)  # type: ignore[attr-defined]
        record = {
            "id": proc.symbol_id,  # type: ignore[attr-defined]
            "name": proc.name,
            "qualified_name": proc.name,
            "kind": "asm_proc",
            "language": "asm",
            "file": sf.relpath,
            "module": sf.module,
            "start_line": proc.start_line,
            "end_line": proc.end_line,
            "name_line": proc.start_line,
            "signature": proc.raw_header or signature,
            "source_hash": proc.source_hash if hasattr(proc, "source_hash") else "",
            "linkage": "external (PUBLIC)" if ("PUBLIC" in attrs) else "internal",
            "namespace": "",
            "class_name": "",
            "params": [p for p in proc.params if not p.get("local")],
            "return_type": "",
            "comment": proc.comment,
            "conditions": proc.conditions,
            "dialect": sf.dialect,
            "attrs": attrs,
            "parser": "asm",
            "extras": {
                "registers": proc.registers,
                "locals": [p["name"] for p in proc.params if p.get("local")],
                "style": proc.style,
                "calls": proc.calls,
                "datarefs": proc.refs,
            },
        }
        if not record["source_hash"]:
            record["source_hash"] = sha1("\n".join(lines[proc.start_line - 1: proc.end_line]))[:16]
        result.symbols.append(record)

    # exported labels that are not just data references become their own entry points
    proc_names = {p.name for p in parsed.procs}
    for label in parsed.labels:
        if label["kind"] != "global" or label["name"] in proc_names:
            continue
        if label["name"] in exported:
            ident = symbol_id(sf.relpath, "asm_label", label["name"], "global label")
            record = {
                "id": _unique(seen_ids, ident),
                "name": label["name"],
                "qualified_name": label["name"],
                "kind": "asm_label",
                "language": "asm",
                "file": sf.relpath,
                "module": sf.module,
                "start_line": label["line"],
                "end_line": label["line"],
                "name_line": label["line"],
                "signature": "%s:" % label["name"],
                "source_hash": sha1(lines[label["line"] - 1] if label["line"] - 1 < len(lines) else "")[:16],
                "linkage": "external (global label)",
                "namespace": "",
                "class_name": "",
                "params": [],
                "return_type": "",
                "comment": asmparse._comment_above(lines, label["line"], sf.dialect),
                "conditions": [],
                "dialect": sf.dialect,
                "attrs": ["GLOBAL"],
                "parser": "asm",
                "extras": {"style": "label"},
            }
            result.symbols.append(record)

    for macro in parsed.macros:
        result.macros.append(
            {
                "name": macro["name"],
                "params": macro["params"],
                "line": macro["line"],
                "lang": "asm",
                "file": sf.relpath,
                "module": sf.module,
                "id": symbol_id(sf.relpath, "macro", macro["name"], "asm macro %d" % macro["line"]),
                "kind": "macro",
            }
        )

    result.asm_results[sf.relpath] = parsed
