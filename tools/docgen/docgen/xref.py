"""Phase 3 - cross references.

Every reference is classified as **confirmed** (the name appears as the direct
callee of a call, jump, import or table entry we can read) or **possible**
(indirect dispatch: virtual calls, calls through pointers, C++ member calls we
can only match by name).  The two are never mixed.
"""

from __future__ import annotations

import re
from dataclasses import dataclass, field

from . import cparse
from .util import read_text

CALL_RE = re.compile(r"([A-Za-z_$?@][\w$?@]*)\s*\(")
ADDR_RE = re.compile(r"&\s*([A-Za-z_$?@][\w$?@]*)")
DEFINE_USE_RE = re.compile(r"\b([A-Z][A-Z0-9_]{2,})\b")


@dataclass
class Edge:
    source_id: str          # caller / referencing symbol
    target_id: str          # callee / referenced symbol
    file: str
    line: int
    use_type: str           # call | tail-call | address-taken | import | virtual-call | macro
    confidence: str         # confirmed | possible
    resolution: str = "exact"   # exact | ambiguous | external

    def to_dict(self) -> dict:
        return self.__dict__


@dataclass
class RefIndex:
    edges: list[Edge] = field(default_factory=list)
    unresolved: dict[str, int] = field(default_factory=dict)
    stats: dict = field(default_factory=dict)

    def callers_of(self, symbol_id: str) -> list[Edge]:
        return [e for e in self.edges if e.target_id == symbol_id]

    def callees_of(self, symbol_id: str) -> list[Edge]:
        return [e for e in self.edges if e.source_id == symbol_id]

    def to_dict(self) -> dict:
        return {
            "edges": [e.to_dict() for e in self.edges],
            "unresolved": dict(sorted(self.unresolved.items())),
            "stats": self.stats,
        }


class SymbolTable:
    """Name -> symbol lookup with file-local preference."""

    def __init__(self) -> None:
        self.by_name: dict[str, list[str]] = {}
        self.by_id: dict[str, dict] = {}
        self.file_of: dict[str, str] = {}
        self.kind_of: dict[str, str] = {}

    def add(self, symbol: dict) -> None:
        name = symbol["name"]
        symbol.setdefault("kind", "macro")
        symbol.setdefault("file", "")
        self.by_name.setdefault(name, []).append(symbol["id"])
        self.by_name.setdefault(name.lower(), []) if name.lower() != name else None
        self.by_id[symbol["id"]] = symbol
        self.file_of[symbol["id"]] = symbol["file"]
        self.kind_of[symbol["id"]] = symbol["kind"]

    def add_alias(self, alias: str, symbol_id: str) -> None:
        self.by_name.setdefault(alias, []).append(symbol_id)

    def resolve(self, name: str, file: str, case_sensitive: bool = True) -> tuple[str | None, str]:
        """Return (symbol_id, resolution) for ``name`` used in ``file``."""
        candidates = list(self.by_name.get(name, []))
        if not case_sensitive:
            for key, ids in self.by_name.items():
                if key.lower() == name.lower():
                    candidates.extend(ids)
        # de-duplicate, keep deterministic order
        seen: list[str] = []
        for cid in candidates:
            if cid not in seen:
                seen.append(cid)
        if not seen:
            return None, "unresolved"
        local = [cid for cid in seen if self.file_of.get(cid) == file]
        if local:
            return sorted(local)[0], "exact"
        if len(seen) == 1:
            return seen[0], "exact"
        return sorted(seen)[0], "ambiguous"


def build_symbol_table(symbols: list[dict], macros: list[dict]) -> SymbolTable:
    table = SymbolTable()
    for symbol in symbols:
        table.add(symbol)
    for macro in macros:
        table.add(macro)
    return table


# ---------------------------------------------------------------------------
# Per-file scanning
# ---------------------------------------------------------------------------


def mask_for_scan(text: str) -> str:
    """Mask comments and string literals, keep preprocessor lines visible."""
    return cparse.mask_comments_and_strings(text)


def scan_c_file(text: str, relpath: str, symbols: list[dict], table: SymbolTable) -> list[Edge]:
    """Scan a C/C++ file for the references that originate inside each symbol."""
    masked = cparse.mask_comments_and_strings(text)
    lines = masked.split("\n")
    edges: list[Edge] = []
    for symbol in symbols:
        start, end = symbol["start_line"], symbol["end_line"]
        body = "\n".join(lines[start - 1:end])
        if not body.strip():
            continue
        offset = 0
        for match in CALL_RE.finditer(body):
            name = match.group(1)
            prefix = body[max(0, match.start() - 2): match.start()]
            if name in cparse.C_KEYWORDS:
                continue
            target, resolution = table.resolve(name, relpath)
            if target is None:
                continue
            if target == symbol["id"]:
                continue
            line = start + body.count("\n", 0, match.start())
            if prefix.endswith(".") or prefix.endswith("->"):
                edges.append(Edge(symbol["id"], target, relpath, line, "virtual-call", "possible", resolution))
            else:
                edges.append(Edge(symbol["id"], target, relpath, line, "call", "confirmed", resolution))
        for match in ADDR_RE.finditer(body):
            name = match.group(1)
            target, resolution = table.resolve(name, relpath)
            if target is None or target == symbol["id"]:
                continue
            line = start + body.count("\n", 0, match.start())
            edges.append(Edge(symbol["id"], target, relpath, line, "address-taken", "confirmed", resolution))
    return edges


def scan_asm_file(result, relpath: str, table: SymbolTable) -> list[Edge]:
    """Convert parsed assembly references into edges."""
    edges: list[Edge] = []
    for proc in result.procs:
        source_id = proc.symbol_id  # type: ignore[attr-defined]
        for call in proc.calls:
            target, resolution = table.resolve(call["target"], relpath, case_sensitive=False)
            if target is None or target == source_id:
                continue
            use_type = "call" if call["kind"] == "call" else "tail-call"
            edges.append(Edge(source_id, target, relpath, call["line"], use_type, "confirmed", resolution))
        for ref in proc.refs:
            target, resolution = table.resolve(ref["target"], relpath, case_sensitive=False)
            if target is None or target == source_id:
                continue
            edges.append(Edge(source_id, target, relpath, ref["line"], "address-taken", "confirmed", resolution))
    for item in result.imports:
        target, resolution = table.resolve(item["name"], relpath, case_sensitive=False)
        if target is None:
            continue
        edges.append(
            Edge("", target, relpath, item["line"], "import", "confirmed", resolution)
        )
    return edges


def build_ref_index(cfg, inventory, symbols: list[dict], asm_results: dict, table: SymbolTable) -> RefIndex:
    """Build the whole edge set."""
    index = RefIndex()
    by_file: dict[str, list[dict]] = {}
    for symbol in symbols:
        by_file.setdefault(symbol["file"], []).append(symbol)

    for sf in inventory.files:
        rel = sf.relpath
        file_symbols = by_file.get(rel, [])
        if sf.language == "asm":
            result = asm_results.get(rel)
            if result is None:
                continue
            index.edges.extend(scan_asm_file(result, rel, table))
        else:
            if not file_symbols:
                continue
            text = read_text(sf.path)
            index.edges.extend(scan_c_file(text, rel, file_symbols, table))

    # de-duplicate identical edges (same source, target, line, type)
    seen: set[tuple] = set()
    unique: list[Edge] = []
    for edge in index.edges:
        key = (edge.source_id, edge.target_id, edge.file, edge.line, edge.use_type, edge.confidence)
        if key in seen:
            continue
        seen.add(key)
        unique.append(edge)
    unique.sort(key=lambda e: (e.file, e.line, e.source_id, e.target_id, e.use_type))
    index.edges = unique

    index.stats = {
        "edges": len(unique),
        "confirmed": sum(1 for e in unique if e.confidence == "confirmed"),
        "possible": sum(1 for e in unique if e.confidence == "possible"),
        "ambiguous": sum(1 for e in unique if e.resolution == "ambiguous"),
        "call_edges": sum(1 for e in unique if e.use_type in {"call", "tail-call"}),
        "address_taken": sum(1 for e in unique if e.use_type == "address-taken"),
        "imports": sum(1 for e in unique if e.use_type == "import"),
    }
    return index


# ---------------------------------------------------------------------------
# Body analysis used by the description generator
# ---------------------------------------------------------------------------


RETURN_RE = re.compile(r"\breturn\b\s*([^;]*);")
ASSIGN_RE = re.compile(r"([A-Za-z_$?@][\w$?@]*(?:->\w+|\.[\w]+)?)\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)")
BRANCH_RE = re.compile(r"\b(if|while|for|switch|do|case)\b")
INLINE_ASM_RE = re.compile(r"(?:^|[^\w])(_asm|__asm|asm)\b\s*\{?")


def analyze_body(text: str, start_line: int, end_line: int, globals_by_name: dict[str, dict],
                 allocators: set[str], frees: set[str]) -> dict:
    """Extract facts from a function body that descriptions are built from."""
    lines = text.split("\n")[start_line - 1:end_line]
    body = "\n".join(lines)
    masked = cparse.mask_comments_and_strings(body)
    facts: dict = {
        "returns": [],
        "globals_written": [],
        "globals_read": [],
        "assignments": 0,
        "branches": 0,
        "loops": 0,
        "calls_alloc": [],
        "calls_free": [],
        "inline_asm": False,
        "lines": len(lines),
        "pointer_param_writes": [],
    }
    for match in RETURN_RE.finditer(masked):
        expr = " ".join(match.group(1).split())
        facts["returns"].append(expr)
        if len(facts["returns"]) >= 12:
            break
    facts["branches"] = len(BRANCH_RE.findall(masked))
    facts["loops"] = len(re.findall(r"\b(while|for|do)\b", masked))
    facts["inline_asm"] = bool(INLINE_ASM_RE.search(masked))

    # Tokenise once and look the tokens up in the global index: iterating the
    # whole index per function would be O(functions x globals) on a tree this size.
    tokens = set(re.findall(r"[A-Za-z_$?@][\w$?@]*", masked))
    written: list[str] = []
    for match in ASSIGN_RE.finditer(masked):
        target = match.group(1)
        base = re.split(r"->|\.", target)[0]
        facts["assignments"] += 1
        entry = globals_by_name.get(base)
        if entry is not None and target not in written:
            written.append(target)
            facts["globals_written"].append(
                {"name": target, "id": entry.get("id"), "file": entry.get("file")}
            )

    for name in tokens:
        entry = globals_by_name.get(name)
        if entry is None:
            continue
        if name in written:
            continue
        facts["globals_read"].append({"name": name, "id": entry.get("id"), "file": entry.get("file")})
        if len(facts["globals_read"]) >= 12:
            break
    facts["globals_read"].sort(key=lambda g: g["name"])
    facts["globals_written"].sort(key=lambda g: g["name"])

    for name in sorted(allocators):
        if re.search(r"\b%s\s*\(" % re.escape(name), masked):
            facts["calls_alloc"].append(name)
    for name in sorted(frees):
        if re.search(r"\b%s\s*\(" % re.escape(name), masked):
            facts["calls_free"].append(name)
    return facts


ALLOCATORS = {
    "LocalAlloc", "GlobalAlloc", "malloc", "calloc", "realloc", "LocalReAlloc",
    "GlobalReAlloc", "HeapAlloc", "AllocSelector", "AllocCStoDSAlias",
    "AllocAlias", "MyAlloc", "GlobalCompact", "LocalCompact", "new",
}
FREES = {
    "LocalFree", "GlobalFree", "free", "delete", "LocalUnlock", "GlobalUnlock",
    "FreeSelector", "FreeProcInstance", "FreeAlias", "MyFree", "HeapFree",
}
