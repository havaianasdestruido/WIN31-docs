"""Turn parsed definitions into symbol records with stable identifiers."""

from __future__ import annotations

import re
from dataclasses import dataclass, field

from . import cparse
from .config import Config
from .discovery import SourceFile
from .util import read_text, source_hash, symbol_id

IDENT = cparse.IDENT


@dataclass
class SymbolRecord:
    id: str
    name: str
    qualified_name: str
    kind: str                 # function | method | constructor | destructor | operator | asm_proc
    language: str             # c | cpp | asm
    file: str                 # repository-relative path
    module: str
    start_line: int
    end_line: int
    name_line: int
    signature: str
    source_hash: str
    linkage: str
    namespace: str = ""
    class_name: str = ""
    params: list[dict] = field(default_factory=list)
    return_type: str = ""
    comment: str = ""
    conditions: list[str] = field(default_factory=list)
    dialect: str = ""
    attrs: list[str] = field(default_factory=list)
    parser: str = "heuristic"
    extras: dict = field(default_factory=dict)

    def to_dict(self) -> dict:
        data = dict(self.__dict__)
        return data


def _normalise_signature(header: str) -> str:
    return " ".join(header.split())


def _return_type(header: str, name: str) -> str:
    idx = header.rfind(name)
    if idx <= 0:
        return ""
    prefix = header[:idx].strip()
    if prefix.endswith("(") or not prefix:
        return ""
    return " ".join(prefix.split())


def extract_comment(lines: list[str], start_line: int, max_lines: int = 14) -> str:
    """Collect the comment block that sits directly above a definition."""
    idx = start_line - 2
    collected: list[str] = []
    if idx < 0:
        return ""
    # block comment ending right above the definition
    if lines[idx].strip().endswith("*/"):
        depth = 0
        j = idx
        while j >= 0 and len(collected) < max_lines:
            line = lines[j]
            collected.insert(0, line.strip())
            if "/*" in line:
                depth += 1
                break
            j -= 1
        return _clean_comment("\n".join(collected))
    while idx >= 0 and len(collected) < max_lines:
        stripped = lines[idx].strip()
        if stripped.startswith("//"):
            collected.insert(0, stripped)
            idx -= 1
            continue
        break
    return _clean_comment("\n".join(collected))


def _clean_comment(text: str) -> str:
    text = text.replace("/*", " ").replace("*/", " ")
    lines = []
    for line in text.split("\n"):
        line = re.sub(r"^\s*(//+|[-=*]{2,})", " ", line).strip(" *\t")
        if line:
            lines.append(line)
    return " ".join(lines).strip()


def parse_c_file(cfg: Config, sf: SourceFile) -> tuple[list[SymbolRecord], list[dict], list[dict], dict]:
    """Parse one C/C++/header file.

    Returns ``(symbols, prototypes, macros, stats)``.
    """
    text = read_text(sf.path)
    lines = text.split("\n")
    masked = cparse.mask_comments_and_strings(text)
    pp_masked, directives = cparse.mask_preprocessor(masked)
    conditions = cparse.preprocessor_conditions(directives)

    stats = {"file": sf.relpath, "parser": "heuristic", "ts_errors": 0, "ts_defs": 0,
             "heuristic_defs": 0, "degraded": False, "note": ""}

    heuristic = cparse.scan_definitions(pp_masked)
    stats["heuristic_defs"] = len(heuristic)
    ts_defs, ts_errors = cparse.tree_sitter_pass(text, sf.language)
    stats["ts_defs"] = len(ts_defs)
    if ts_errors >= 0:
        stats["parser"] = "tree-sitter+heuristic"
        stats["ts_errors"] = ts_errors

    merged: list[dict] = []
    seen: dict[tuple[str, int], dict] = {}

    for raw in heuristic:
        key = (raw.name, raw.start_line)
        entry = {
            "name": raw.name,
            "class_path": "",
            "header": raw.header,
            "start_line": raw.start_line,
            "name_line": raw.name_line,
            "end_line": raw.end_line,
            "params_text": raw.params_text,
            "storage": raw.storage,
            "parser": "heuristic",
        }
        seen[key] = entry
        merged.append(entry)

    for ts in ts_defs:
        key = (ts["name"], ts["start_line"])
        matched = None
        for existing_key, entry in seen.items():
            if existing_key[0] == ts["name"] and abs(existing_key[1] - ts["start_line"]) <= 2:
                matched = entry
                break
        if matched is not None:
            matched["parser"] = "tree-sitter+heuristic"
            matched["class_path"] = ts["class_path"] or matched["class_path"]
            matched["end_line"] = max(matched["end_line"], ts["end_line"])
            if ts["params"]:
                matched["ts_params"] = ts["params"]
            continue
        if ts["name"] in cparse.C_KEYWORDS:
            continue
        merged.append(
            {
                "name": ts["name"],
                "class_path": ts["class_path"],
                "header": "",
                "start_line": ts["start_line"],
                "name_line": ts["start_line"],
                "end_line": ts["end_line"],
                "params_text": "",
                "storage": "",
                "parser": "tree-sitter",
                "ts_params": ts["params"],
            }
        )

    symbols: list[SymbolRecord] = []
    for entry in sorted(merged, key=lambda e: (e["start_line"], e["name"])):
        header = entry["header"]
        if not header:
            header = lines[entry["start_line"] - 1].strip() if lines else ""
        signature = _normalise_signature(header)
        class_name = entry.get("class_path", "")
        qualified = "%s::%s" % (class_name, entry["name"]) if class_name else entry["name"]
        kr = bool(entry["params_text"]) and not entry.get("ts_params")
        params = entry.get("ts_params") or cparse.parse_params(entry["params_text"], kr=kr)
        if kr:
            # K&R: enrich names with types from the declaration lines
            params = _kr_types(pp_masked, entry, params)
        kind = _classify_kind(entry["name"], class_name, header)
        record = SymbolRecord(
            id=symbol_id(sf.relpath, kind, qualified, signature),
            name=entry["name"],
            qualified_name=qualified,
            kind=kind,
            language=sf.language,
            file=sf.relpath,
            module=sf.module,
            start_line=entry["start_line"],
            end_line=entry["end_line"],
            name_line=entry["name_line"],
            signature=signature,
            source_hash=source_hash(
                "\n".join(lines[entry["start_line"] - 1: entry["end_line"]])
            ),
            linkage=cparse.detect_linkage(entry.get("storage", ""), header),
            namespace="",
            class_name=class_name,
            params=params,
            return_type=_return_type(header, entry["name"]),
            comment=extract_comment(lines, entry["start_line"]),
            conditions=conditions.get(entry["start_line"], []),
            dialect="",
            attrs=[a for a in ("inline", "static") if a in header.lower()],
            parser=entry["parser"],
        )
        symbols.append(record)

    prototypes = scan_prototypes(pp_masked, lines)
    macros = scan_macros(text, sf.relpath)
    if not symbols and sf.language in {"c", "cpp"} and len(text) > 400:
        stats["degraded"] = True
        stats["note"] = "no definition recognised; indexed via prototypes/macros only"
    return symbols, prototypes, macros, stats


def _kr_types(masked: str, entry: dict, params: list[dict]) -> list[dict]:
    names = [p["name"] for p in params if p.get("name")]
    if not names:
        return params
    tail = masked.split("\n")[entry["name_line"]: entry["end_line"]]
    decls = "\n".join(tail)
    typed = []
    for param in params:
        name = param.get("name", "")
        if not name:
            typed.append(param)
            continue
        match = re.search(r"(?:^|[\n;{])\s*([A-Za-z_][\w \t\*]*?)\b" + re.escape(name) + r"\s*(?:\[\s*\])?\s*;", decls)
        if match:
            ptype = " ".join(match.group(1).split())
            typed.append({"type": ptype, "name": name, "decl": "%s %s" % (ptype, name)})
        else:
            typed.append(param)
    return typed


def _classify_kind(name: str, class_name: str, header: str) -> str:
    if class_name:
        if name.startswith("~"):
            return "destructor"
        if name == class_name.split("::")[-1]:
            return "constructor"
        if name == "operator" or "operator" in header:
            return "operator"
        return "method"
    return "function"


# ---------------------------------------------------------------------------
# Prototypes and macros
# ---------------------------------------------------------------------------


def scan_prototypes(masked: str, lines: list[str]) -> list[dict]:
    """Collect declarations that have no body (external/prototype entries)."""
    out: list[dict] = []
    depth = 0
    chunk_start = 0
    i = 0
    n = len(masked)
    while i < n:
        ch = masked[i]
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth = max(0, depth - 1)
            if depth == 0:
                chunk_start = i + 1
        elif ch == ";" and depth == 0:
            chunk = masked[chunk_start:i]
            proto = _prototype_from_chunk(chunk, lines, masked.count("\n", 0, chunk_start) + 1)
            if proto:
                out.append(proto)
            chunk_start = i + 1
        i += 1
    return out


def _prototype_from_chunk(chunk: str, lines: list[str], start_line: int) -> dict | None:
    text = chunk.strip()
    if not text or "(" not in text or ")" not in text:
        return None
    flat = " ".join(text.split())
    if flat.startswith("typedef") or "=" in flat.split("(")[0]:
        return None
    if re.match(r"^(struct|union|enum|class)\b[^(]*$", flat):
        return None
    close = text.rfind(")")
    opener = text.rfind("(", 0, close)
    if opener < 0:
        return None
    name_match = re.search(r"([A-Za-z_$?@][\w$?@]*)\s*$", text[:opener])
    if not name_match:
        return None
    name = name_match.group(1)
    if name in cparse.C_KEYWORDS:
        return None
    if "(" in name_match.group(0):
        return None
    params_text = text[opener + 1: close]
    header = " ".join(text[: name_match.end()].split())
    resolved_line = start_line
    for offset, line in enumerate(lines[start_line - 1: start_line + 6]):
        if name in line:
            resolved_line = start_line + offset
            break
    return {
        "name": name,
        "signature": header,
        "params": cparse.parse_params(params_text),
        "line": resolved_line,
        "storage": "extern" if "extern" in flat.lower() else "",
    }


MACRO_RE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)\(([^)]*)\)", re.M)
MASM_MACRO_RE = re.compile(r"^([A-Za-z_?@$][\w?@$]*)[ \t]+MACRO\b(.*)$", re.M | re.I)


def scan_macros(text: str, relpath: str) -> list[dict]:
    """Function-like C macros (and MASM ``MACRO`` definitions)."""
    out = []
    for match in MACRO_RE.finditer(text):
        line = text.count("\n", 0, match.start()) + 1
        out.append(
            {
                "name": match.group(1),
                "params": [p.strip() for p in match.group(2).split(",") if p.strip()],
                "line": line,
                "lang": "c",
                "file": relpath,
            }
        )
    ext = relpath.rsplit(".", 1)[-1].lower()
    if ext in {"asm", "a", "inc", "s"}:
        for match in MASM_MACRO_RE.finditer(text):
            line = text.count("\n", 0, match.start()) + 1
            out.append(
                {
                    "name": match.group(1),
                    "params": [p.strip() for p in match.group(2).split(",") if p.strip()],
                    "line": line,
                    "lang": "asm",
                    "file": relpath,
                }
            )
    out.sort(key=lambda m: (m["line"], m["name"]))
    return out
