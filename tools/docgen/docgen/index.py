"""Discovery + parsing + symbol index construction (Phases 1-3 plumbing)."""
from __future__ import annotations

import json
import os
import re
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Iterable

from .config import Config
from .flags import IncludeResolver, write_compile_commands
from .lang import asmparse, cparse, tsparse
from .model import (
    ASM_MACRO, ASM_PROC, CONFIRMED, CONSTANT, GLOBAL, MACRO, PROTOTYPE, TYPEDEF,
    USE_ADDRESS, USE_ASM_CALL, USE_ASM_JUMP, USE_CALL, USE_EXTERN, USE_INDIRECT, USE_MACRO,
    FileInfo, Symbol, Use,
)
from .util import posix, short_hash, slugify

PARSER_VERSION = 15
C_EXTS = {".c", ".cc", ".cpp", ".cxx"}
CXX_EXTS = {".cc", ".cpp", ".cxx", ".hpp", ".hh", ".hxx", ".ipp", ".inl"}
H_EXTS = {".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp"}
ASM_EXTS = {".asm", ".s", ".S", ".mas", ".a51"}
INC_EXTS = {".inc"}
SOURCE_EXTS = C_EXTS | H_EXTS | ASM_EXTS | INC_EXTS
BUILD_FILE_NAMES = {
    "makefile", "build.bat", "bld_mk.bat", "mk.bat", "makefile.inc", "build.mak",
    "nmake", "makefile.mak",
}
BUILD_EXT = {".mak", ".bat", ".mk", ".cmd"}

_ASM_MARKERS = re.compile(
    r"^\s*(?:(?:cproc|cbegin|cend|endm|endp)\b|\w+\s+(?:proc|macro|segment|ends)\b|"
    r"\.model\b|\.286|\.386|assume\b|include\s+\w+\.inc)",
    re.I | re.M,
)
_C_MARKERS = re.compile(r"^\s*#\s*(?:include|define|ifdef|ifndef|pragma|if)\b", re.M)


# ---------------------------------------------------------------------------
# discovery
# ---------------------------------------------------------------------------

@dataclass
class Discovery:
    files: list[str] = field(default_factory=list)
    build_files: list[str] = field(default_factory=list)
    docs: list[str] = field(default_factory=list)
    by_ext: dict[str, int] = field(default_factory=dict)
    total_bytes: int = 0
    total_lines: int = 0
    skipped: int = 0


def discover(config: Config) -> Discovery:
    disc = Discovery()
    for src in config.source_dirs:
        base = (config.root / src).resolve()
        if not base.exists():
            continue
        for dirpath, dirnames, filenames in os.walk(base):
            dirnames.sort()
            for name in sorted(filenames):
                abs_path = os.path.join(dirpath, name)
                rel = posix(os.path.relpath(abs_path, config.root))
                if config.is_excluded(rel):
                    disc.skipped += 1
                    continue
                ext = os.path.splitext(name)[1]
                low_ext = ext.lower()
                if low_ext in SOURCE_EXTS:
                    disc.files.append(rel)
                elif name.lower() in BUILD_FILE_NAMES or low_ext in BUILD_EXT:
                    disc.build_files.append(rel)
                elif low_ext in (".txt", ".doc", ".rtf", ".md", ".opt", ".ini"):
                    disc.docs.append(rel)
                disc.by_ext[low_ext or "<none>"] = disc.by_ext.get(low_ext or "<none>", 0) + 1
    disc.files.sort()
    disc.build_files.sort()
    disc.docs.sort()
    return disc


def classify_language(rel: str, text: str) -> str:
    ext = os.path.splitext(rel)[1].lower()
    if ext in C_EXTS:
        return "cpp" if ext == ".cpp" or ext == ".cc" or ext == ".cxx" else "c"
    if ext in (".hpp", ".hh", ".hxx", ".ipp", ".inl"):
        return "cpp"
    if ext in ASM_EXTS:
        return "asm"
    if ext in INC_EXTS:
        asm_hits = len(_ASM_MARKERS.findall(text))
        c_hits = len(_C_MARKERS.findall(text))
        return "asm" if asm_hits >= c_hits else "c"
    if ext in H_EXTS:
        # a .h that is really an include-able assembly file (rare) stays C
        return "c"
    return "c"


def module_of(rel: str, build_dirs: set[str]) -> str:
    """Deepest ancestor directory that owns a build file, else a stable slice."""
    parts = rel.split("/")
    for i in range(len(parts) - 1, 0, -1):
        cand = "/".join(parts[:i])
        if cand in build_dirs:
            return cand
    # deterministic fallback: three components under a top-level project dir
    if len(parts) >= 4 and parts[0].upper() in ("WIN31", "SONIC", "WINHELP", "DOS"):
        return "/".join(parts[:3])
    if len(parts) >= 2:
        return "/".join(parts[:2])
    return "."


# ---------------------------------------------------------------------------
# per-file parsing (worker)
# ---------------------------------------------------------------------------

def _file_cache_path(cache: Path, rel: str, kind: str) -> Path:
    return cache / "files" / f"{short_hash(rel + '|' + kind, 20)}.json"


def parse_one(args: tuple) -> dict[str, Any]:
    """Parse one file: tree-sitter (+ libclang for C/C++).  Runs in a worker."""
    (root_str, rel, lang, module, cache_str, enable_clang, version) = args
    root = Path(root_str)
    cache = Path(cache_str)
    abs_path = root / rel
    text = abs_path.read_bytes().decode("latin-1", "replace")
    fhash = short_hash(text, 16)
    cache_file = _file_cache_path(cache, rel, lang)
    if cache_file.exists():
        try:
            cached = json.loads(cache_file.read_text(encoding="utf-8"))
            if cached.get("hash") == fhash and cached.get("version") == version:
                return cached
        except (OSError, ValueError):
            pass

    payload: dict[str, Any] = {"path": rel, "lang": lang, "module": module,
                               "hash": fhash, "version": version}
    if lang == "asm":
        scan, info = asmparse.parse(rel, text, module)
        payload["symbols"] = [s.to_dict() for s in scan.symbols]
        payload["calls"] = scan.calls
        payload["includes"] = scan.includes
        payload["info"] = info.to_dict()
        payload["externs"] = sorted(scan.externs)
        payload["public"] = sorted(scan.public)
        payload["labels"] = sorted(scan.labels)
        payload["macros"] = sorted(scan.macros)
        payload["ok"] = True
    else:
        tres, info = tsparse.parse(rel, text, lang, module)
        symbols = [s.to_dict() for s in tres.symbols]
        calls = list(tres.calls)
        clang_info: dict[str, Any] = {"ok": False, "errors": 0, "diagnostics": [], "message": ""}
        if enable_clang:
            resolver_args = json.loads(cache.joinpath("flags", short_hash(rel, 20) + ".json").read_text(encoding="utf-8")) \
                if cache.joinpath("flags", short_hash(rel, 20) + ".json").exists() else None
            if resolver_args is not None:
                cr = cparse.parse(rel, str(abs_path), resolver_args, str(root))
                clang_info = {"ok": cr.ok, "errors": cr.errors, "warnings": cr.warnings,
                              "diagnostics": cr.diagnostics, "message": cr.message}
                payload["clang"] = {
                    "functions": cr.functions, "calls": cr.calls, "types": cr.types,
                    "globals": cr.globals, "inline_asm": cr.inline_asm,
                    "macros": [{"name": m["name"], "line": m["line"], "line_end": m["line_end"]}
                               for m in cr.macros],
                }
                info.clang_errors = cr.errors
                info.degraded = not cr.ok
        payload["clang_info"] = clang_info
        payload["symbols"] = symbols
        payload["calls"] = calls
        payload["includes"] = tres.includes
        info.lines = info.lines or len(text.splitlines())
        payload["info"] = info.to_dict()
        payload["ok"] = not tres.has_error
        payload["error_nodes"] = tres.error_nodes
        payload["lambdas"] = tres.lambdas
        payload["routine_notes"] = tres.routine_notes
        payload["ok"] = not tres.has_error
    cache_file.parent.mkdir(parents=True, exist_ok=True)
    tmp = cache_file.with_suffix(".tmp")
    tmp.write_text(json.dumps(payload), encoding="utf-8")
    os.replace(tmp, cache_file)
    return payload


def prepare_flags(config: Config, files: list[str]) -> IncludeResolver:
    """Materialise the include resolver and per-file clang flag files."""
    cache = config.cache_path
    resolver = IncludeResolver(config.root, files, cache)
    flags_dir = cache / "flags"
    flags_dir.mkdir(parents=True, exist_ok=True)
    cpp_files = [f for f in files if os.path.splitext(f)[1].lower() in (C_EXTS | H_EXTS)]
    for rel in cpp_files:
        target = flags_dir / (short_hash(rel, 20) + ".json")
        if target.exists():
            continue
        target.write_text(json.dumps(resolver.clang_args(rel)), encoding="utf-8")
    return resolver


# ---------------------------------------------------------------------------
# index
# ---------------------------------------------------------------------------

@dataclass
class Index:
    symbols: list[Symbol] = field(default_factory=list)
    files: dict[str, FileInfo] = field(default_factory=dict)
    uses: list[Use] = field(default_factory=list)
    modules: dict[str, dict[str, Any]] = field(default_factory=dict)
    stats: dict[str, Any] = field(default_factory=dict)
    declared_in: dict[str, list[str]] = field(default_factory=dict)
    externs: dict[str, list[dict[str, Any]]] = field(default_factory=dict)
    unresolved: list[dict[str, Any]] = field(default_factory=list)
    address_taken: list[dict[str, Any]] = field(default_factory=list)
    commit: str = ""

    # --- lookup tables (built lazily) -------------------------------------
    def __post_init__(self) -> None:
        self._by_id: dict[str, Symbol] = {}
        self._by_name: dict[str, list[Symbol]] = {}
        self._by_usr: dict[str, Symbol] = {}
        self._uses_by_target: dict[str, list[Use]] = {}
        self._uses_by_source: dict[str, list[Use]] = {}

    def reindex(self) -> "Index":
        self._by_id = {s.id: s for s in self.symbols}
        self._by_name = {}
        self._by_usr = {}
        for s in self.symbols:
            self._by_name.setdefault(s.name, []).append(s)
        for s in self.symbols:
            if s.usr and s.usr not in self._by_usr:
                self._by_usr[s.usr] = s
        self._uses_by_target = {}
        self._uses_by_source = {}
        for u in self.uses:
            if u.to_id:
                self._uses_by_target.setdefault(u.to_id, []).append(u)
            if u.from_id:
                self._uses_by_source.setdefault(u.from_id, []).append(u)
        return self

    @property
    def by_id(self) -> dict[str, Symbol]:
        return self._by_id

    @property
    def by_name(self) -> dict[str, list[Symbol]]:
        return self._by_name

    @property
    def by_usr(self) -> dict[str, Symbol]:
        return self._by_usr

    def uses_to(self, sid: str) -> list[Use]:
        return self._uses_by_target.get(sid, [])

    def uses_from(self, sid: str) -> list[Use]:
        return self._uses_by_source.get(sid, [])

    def callers(self, sid: str) -> list[Use]:
        return self.uses_to(sid)

    def callees(self, sid: str) -> list[Use]:
        return self.uses_from(sid)

    def get(self, sid: str) -> Symbol | None:
        return self._by_id.get(sid)

    # --- persistence -------------------------------------------------------
    def to_dict(self) -> dict[str, Any]:
        return {
            "commit": self.commit,
            "symbols": [s.to_dict() for s in self.symbols],
            "files": {k: v.to_dict() for k, v in self.files.items()},
            "uses": [u.to_dict() for u in self.uses],
            "modules": self.modules,
            "stats": self.stats,
            "declared_in": self.declared_in,
            "externs": self.externs,
            "unresolved": self.unresolved,
            "address_taken": self.address_taken,
        }

    @staticmethod
    def from_dict(d: dict[str, Any]) -> "Index":
        idx = Index(
            symbols=[Symbol.from_dict(s) for s in d.get("symbols", [])],
            files={k: FileInfo.from_dict(v) for k, v in d.get("files", {}).items()},
            uses=[Use(**u) for u in d.get("uses", [])],
            modules=d.get("modules", {}),
            stats=d.get("stats", {}),
            declared_in=d.get("declared_in", {}),
            externs=d.get("externs", {}),
            unresolved=d.get("unresolved", []),
            address_taken=d.get("address_taken", []),
            commit=d.get("commit", ""),
        )
        return idx.reindex()

    def save(self, path: Path) -> None:
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(".tmp")
        tmp.write_text(json.dumps(self.to_dict(), sort_keys=True), encoding="utf-8")
        os.replace(tmp, path)

    @staticmethod
    def load(path: Path) -> "Index":
        return Index.from_dict(json.loads(path.read_text(encoding="utf-8")))


def _normalise_signature(sig: str) -> str:
    s = re.sub(r"\s+", " ", sig or "").strip()
    s = re.sub(r"\b(?:far|near|_far|_near|static|extern|inline|register|API|APIENTRY|PASCAL|WINAPI|LOADDS)\b",
               "", s, flags=re.I)
    s = re.sub(r"\(\s*void\s*\)", "()", s)
    s = re.sub(r"\s*,\s*", ",", s)
    return s.strip()


def build_index(config: Config, jobs: int = 2, verbose: bool = True) -> Index:
    disc = discover(config)
    if verbose:
        print(f"[discover] {len(disc.files)} source files, {len(disc.build_files)} build files")
    build_dirs = {os.path.dirname(b) for b in disc.build_files}
    prepare_flags(config, disc.files)

    jobs_list: list[tuple] = []
    for rel in disc.files:
        text = (config.root / rel).read_bytes().decode("latin-1", "replace")
        lang = classify_language(rel, text)
        module = module_of(rel, build_dirs)
        jobs_list.append((str(config.root), rel, lang, module, str(config.cache_path),
                          config.enable_libclang, PARSER_VERSION))

    payloads: list[dict[str, Any]] = []
    if jobs > 1:
        with ProcessPoolExecutor(max_workers=jobs) as pool:
            for payload in pool.map(parse_one, jobs_list, chunksize=8):
                payloads.append(payload)
    else:
        for job in jobs_list:
            payloads.append(parse_one(job))
    payloads.sort(key=lambda p: p["path"])
    if verbose:
        print(f"[parse] {len(payloads)} files parsed")

    idx = assemble(config, disc, payloads, build_dirs)
    idx.commit = git_commit(config.root)
    if verbose:
        print(f"[index] {len(idx.symbols)} symbols, {len(idx.uses)} uses")
    return idx


def git_commit(root: Path) -> str:
    import subprocess
    try:
        out = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"],
                             capture_output=True, text=True, timeout=20)
        return out.stdout.strip() if out.returncode == 0 else ""
    except (OSError, subprocess.SubprocessError):
        return ""


def assemble(config: Config, disc: Discovery, payloads: list[dict[str, Any]],
             build_dirs: set[str]) -> Index:
    from . import inventory as inventory_mod
    from . import xref as xref_mod

    idx = Index()
    raw_calls: list[dict[str, Any]] = []
    raw_symbols: list[Symbol] = []
    addr_taken: list[dict[str, Any]] = []
    externs: dict[str, list[dict[str, Any]]] = {}

    for payload in payloads:
        rel = payload["path"]
        info = FileInfo.from_dict(payload["info"])
        info.module = payload["module"]
        info.module_slug = slugify(payload["module"].replace("/", "-"), 40)
        info.root_segment = rel.split("/")[0]
        info.hash = payload["hash"]
        info.dialect = info.dialect or ""
        info.build_file = _build_file_for(rel, disc.build_files)
        if payload.get("clang_info") and not payload["clang_info"].get("ok", True):
            info.degraded = True
        idx.files[rel] = info

        for sd in payload["symbols"]:
            sym = Symbol.from_dict(sd)
            sym.parsed_by = list(sym.parsed_by or ["treesitter"])
            raw_symbols.append(sym)

        for call in payload["calls"]:
            call.setdefault("source", "asm" if payload["lang"] == "asm" else "treesitter")
            raw_calls.append(call)

        for name in payload.get("externs") or []:
            externs.setdefault(name.lower(), []).append({"path": rel, "line": 0,
                                                        "low": name.lower(), "name": name})
        for lam in payload.get("lambdas") or []:
            addr_taken.append({"kind": "lambda", **lam})

    # ---- merge libclang enrichment ---------------------------------------
    for payload in payloads:
        clang = payload.get("clang")
        if not clang:
            continue
        rel = payload["path"]
        file_syms = [s for s in raw_symbols if s.path == rel]
        by_line: dict[int, list[Symbol]] = {}
        for s in file_syms:
            by_line.setdefault(s.line_start, []).append(s)
        for cf in clang["functions"]:
            target = _match_symbol(by_line, cf["name"], cf["line_start"])
            if target is None:
                continue
            if cf.get("usr"):
                target.usr = cf["usr"]
            if not target.return_type and cf.get("return_type"):
                target.return_type = cf["return_type"]
            if cf.get("params") and (not target.params or all(not p.type for p in target.params)):
                target.params = [tsparse.Param(name=p["name"], type=p["type"], index=p["index"])
                                 for p in cf["params"]]
            target.parsed_by = sorted(set(target.parsed_by + ["libclang"]))
        call_by_site = {(c["path"], c["line"], c["name"].lower()): c for c in raw_calls if c["path"] == rel}
        for cc in clang["calls"]:
            key = (cc["path"], cc["line"], (cc["name"] or "").lower())
            existing = call_by_site.get(key)
            if existing is not None:
                existing["source"] = "libclang"
                existing["usr"] = cc.get("usr") or existing.get("usr", "")
                if cc.get("macro"):
                    existing["macro"] = cc["macro"]
                if cc.get("indirect"):
                    existing["indirect"] = True
            elif cc["name"]:
                raw_calls.append({"from_id": "", "from_name": cc.get("from_name", ""),
                                  "name": cc["name"], "raw": cc["name"], "path": cc["path"],
                                  "line": cc["line"], "col": cc.get("col", 0),
                                  "indirect": cc.get("indirect", False),
                                  "macro": cc.get("macro", ""), "usr": cc.get("usr", ""),
                                  "source": "libclang"})
        for asm in clang.get("inline_asm", []):
            for s in file_syms:
                if s.name == asm["owner"] and s.line_start <= asm["line"] <= s.line_end:
                    s.has_inline_asm = True
                    note = s.asm_note if hasattr(s, "asm_note") else ""
                    break

    idx.symbols = _dedupe(raw_symbols, idx)
    idx.reindex()
    idx.externs = externs
    idx.modules = _module_summary(config, idx)
    idx.stats = _basic_stats(config, idx)
    xref_mod.resolve(config, idx, raw_calls)
    idx.reindex()
    idx.stats.update(_xref_stats(config, idx))
    inventory_mod.write_inventory(config, disc, idx)
    write_compile_commands(IncludeResolver(config.root, disc.files, config.cache_path),
                           [f for f in disc.files if os.path.splitext(f)[1].lower() in (C_EXTS | H_EXTS)],
                           config.tools_path / "compile_commands.json")
    return idx


def _build_file_for(rel: str, build_files: list[str]) -> str:
    folder = os.path.dirname(rel)
    for bf in build_files:
        if os.path.dirname(bf) == folder:
            return bf
    return ""


def _match_symbol(by_line: dict[int, list[Symbol]], name: str, line: int) -> Symbol | None:
    for delta in (0, -1, 1, -2, 2, -3, 3):
        for cand in by_line.get(line + delta, []):
            if cand.name == name and cand.defined:
                return cand
    return None


def _dedupe(symbols: list[Symbol], idx: Index) -> list[Symbol]:
    """Collapse duplicate definitions and identical prototypes.

    * identical prototypes (same name and normalised signature) are merged into
      one symbol; every location is kept in `Idx.declared_in`;
    * a prototype that has exactly one definition in the tree is folded into the
      definition (the definition lists where it is declared);
    * prototypes with no definition anywhere stay as documented "external"
      symbols, as required by the spec.
    """
    seen: dict[tuple, Symbol] = {}
    unique: list[Symbol] = []
    for s in sorted(symbols, key=lambda x: (x.path, x.line_start, x.name)):
        key = (s.kind, s.name, s.path, s.line_start, _normalise_signature(s.signature))
        if key in seen:
            continue
        seen[key] = s
        unique.append(s)

    proto_locations: dict[str, list[str]] = {}
    kept: list[Symbol] = []
    for s in unique:
        if s.kind == PROTOTYPE:
            proto_locations.setdefault(s.name, []).append(f"{s.path}:{s.line_start}")
            continue
        kept.append(s)

    definitions: dict[str, list[Symbol]] = {}
    for s in kept:
        if s.defined and s.is_callable:
            definitions.setdefault(s.name, []).append(s)

    externals: list[Symbol] = []
    for s in unique:
        if s.kind != PROTOTYPE:
            continue
        defs = definitions.get(s.name, [])
        if len(defs) == 1:
            idx.declared_in[defs[0].id] = sorted(set(proto_locations.get(s.name, [])))
        elif not defs:
            externals.append(s)
            s.linkage = "external"
            s.defined = False
            idx.declared_in[s.id] = sorted(set(proto_locations.get(s.name, [])))
        # multiple definitions and a prototype: the prototype is redundant

    result = sorted(kept + externals, key=lambda x: (x.path, x.line_start, x.name))
    for s in result:
        if s.kind == PROTOTYPE:
            s.declared_in = sorted(set(proto_locations.get(s.name, []))) if hasattr(s, "declared_in") else []
    return result


def _module_summary(config: Config, idx: Index) -> dict[str, dict[str, Any]]:
    modules: dict[str, dict[str, Any]] = {}
    for rel, info in idx.files.items():
        mod = info.module
        entry = modules.setdefault(mod, {
            "name": mod.split("/")[-1] or mod,
            "path": mod,
            "slug": slugify(mod.replace("/", "-"), 40),
            "files": [],
            "languages": {},
            "lines": 0,
            "in_scope": config.in_scope(rel),
        })
        entry["files"].append(rel)
        entry["languages"][info.lang] = entry["languages"].get(info.lang, 0) + 1
        entry["lines"] += info.lines
    for mod in modules.values():
        mod["files"].sort()
        mod["degraded"] = sum(1 for f in mod["files"] if idx.files[f].degraded)
    return dict(sorted(modules.items()))


def _basic_stats(config: Config, idx: Index) -> dict[str, Any]:
    by_kind: dict[str, int] = {}
    by_lang: dict[str, int] = {}
    scoped = 0
    for s in idx.symbols:
        by_kind[s.kind] = by_kind.get(s.kind, 0) + 1
        by_lang[s.lang] = by_lang.get(s.lang, 0) + 1
        if config.in_scope(s.path):
            scoped += 1
    return {
        "files": len(idx.files),
        "lines": sum(f.lines for f in idx.files.values()),
        "symbols": len(idx.symbols),
        "symbols_in_scope": scoped,
        "by_kind": dict(sorted(by_kind.items())),
        "by_lang": dict(sorted(by_lang.items())),
        "degraded_files": sorted(p for p, f in idx.files.items() if f.degraded),
        "modules": len(idx.modules),
    }


def _xref_stats(config: Config, idx: Index) -> dict[str, Any]:
    confirmed = sum(1 for u in idx.uses if u.confidence == CONFIRMED)
    return {
        "uses": len(idx.uses),
        "uses_confirmed": confirmed,
        "uses_possible": len(idx.uses) - confirmed,
        "uses_unresolved": len(idx.unresolved),
        "functions_without_references": sum(
            1 for s in idx.symbols
            if s.is_callable and s.defined and config.in_scope(s.path) and not idx.uses_to(s.id)
        ),
    }
