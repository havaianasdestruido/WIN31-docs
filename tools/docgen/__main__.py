"""Command-line entry point for the documentation pipeline."""
from __future__ import annotations

import argparse
import json
import os
import re
import sys
from typing import List, Optional, Sequence

from .config import Config, load_config, short_hash
from .describe import describe_all
from .generate import SiteGenerator
from .inventory import (classify, inventory, iter_files, module_of, resolve_include_dirs,
                        synthesize_compile_commands, write_inventory_md)
from .parse_asm import parse_asm_files
from .parse_c import parse_c_files
from .symbols import (FILE_ROLE_ASM, FILE_ROLE_C, FILE_ROLE_H, FILE_ROLE_INC, FUNCTION_KINDS, LANG_ASM, FileInfo,
                      Symbol)
from .util import decode_source
from .validate import validate as validate_site
from .validate import main as validate_main


def dump_json(path: str, value) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(value, fh, ensure_ascii=False, sort_keys=True, indent=1)
        fh.write("\n")


def selected_paths(cfg: Config, only: Sequence[str]) -> List[str]:
    paths = iter_files(cfg)
    if cfg.modules:
        only = list(only) + list(cfg.modules)
    if not only:
        return paths
    result = []
    for path in paths:
        mod = module_of(path)
        for item in only:
            item = item.strip("/")
            if path == item or path.startswith(item + "/") or mod == item or mod.startswith(item + "/"):
                result.append(path)
                break
    return sorted(set(result))


def _reconcile_definition_ids(symbols: List[Symbol]) -> List[Symbol]:
    """Keep mutually exclusive definitions which have the same qualified signature.

    The base ID intentionally follows the specification (qualified name + signature + path hash).
    Conditional branches can nevertheless contain two different definitions with that same ID.  Collapse
    duplicate parser results at one source location, then add a deterministic source-location suffix only
    to the colliding variants.  This avoids both lost coverage and arbitrary first-one-wins behavior.
    """
    groups: dict = {}
    duplicate_objects = set()
    for symbol in symbols:
        if not symbol.external:
            groups.setdefault(symbol.id, []).append(symbol)
    for base_id, group in groups.items():
        if len(group) < 2:
            continue
        locations: dict = {}
        for symbol in group:
            key = (symbol.file, symbol.line, symbol.name, symbol.signature)
            locations.setdefault(key, []).append(symbol)
        variants = []
        for location_group in locations.values():
            # Tree-sitter has richer declarator information; the lexical pass is a fallback for the
            # same source location, not a second function.
            location_group.sort(key=lambda s: (0 if "tree-sitter" in s.parsers else 1, s.id))
            chosen = location_group[0]
            duplicate_objects.update(id(item) for item in location_group[1:])
            chosen.parsers = sorted({p for item in location_group for p in item.parsers})
            chosen.degraded = all(item.degraded for item in location_group)
            variants.append(chosen)
        if len(variants) > 1:
            for symbol in variants:
                symbol.id = base_id + "#L" + short_hash(symbol.file, str(symbol.line), symbol.signature, n=8)
    return [symbol for symbol in symbols if id(symbol) not in duplicate_objects]


def combine_symbols(c_symbols: Sequence[Symbol], asm_symbols: Sequence[Symbol]) -> List[Symbol]:
    """Reconcile declarations with definitions across C and assembly without dropping overloads."""
    all_symbols = _reconcile_definition_ids(list(c_symbols) + list(asm_symbols))
    definitions = [s for s in all_symbols if not s.external]
    by_norm: dict = {}
    for s in definitions:
        by_norm.setdefault(s.name.lower().lstrip("_"), []).append(s)
    result: List[Symbol] = []
    seen_ids = set()
    seen_external = set()
    for s in sorted(all_symbols, key=lambda x: (x.external, x.file, x.line, x.id)):
        if s.id in seen_ids:
            # Prefer a definition if two parsers produced the same stable ID.
            if s.external and any(not x.external and x.id == s.id for x in result):
                continue
            if not s.external:
                result = [x for x in result if x.id != s.id]
            else:
                continue
        if s.external:
            norm = s.name.lower().lstrip("_")
            # A declaration is not a second function page when a definition with the same source name exists.
            # C++ overload signatures are retained when their parameter lists differ.
            candidates = by_norm.get(norm, [])
            if candidates:
                if s.language != LANG_ASM and any(x.language != LANG_ASM for x in candidates):
                    continue
                if s.language == LANG_ASM and any(x.language == LANG_ASM for x in candidates):
                    continue
            key = (norm, s.language, re.sub(r"\s+", "", s.signature))
            if key in seen_external:
                continue
            seen_external.add(key)
        seen_ids.add(s.id)
        result.append(s)
    return sorted(result, key=lambda s: (s.file, s.line, s.id))


def attach_callback_sources(cfg: Config, files: Sequence[FileInfo]) -> None:
    """Attach source only to files which can contain callback/table references.

    Avoiding a second full-tree copy in memory keeps the whole-repository run bounded.  The xref stage still uses
    every parsed symbol and file's metadata for ordinary direct references.
    """
    pattern = re.compile(r"FARPROC|NEARPROC|MakeProcInstance|signal\s*\(|SetWindowLong|CreateDialog", re.I)
    for fi in files:
        try:
            with open(os.path.join(cfg.root, fi.path), "rb") as fh:
                text = decode_source(fh.read())[0]
            if pattern.search(text):
                fi._source_text = text
        except Exception:
            fi._source_text = ""


def run(cfg: Config, only: Sequence[str], stage: str = "all", skip_generate: bool = False,
        skip_validation: bool = False, reuse_xref: bool = False) -> int:
    paths = selected_paths(cfg, only)
    cpaths = [p for p in paths if classify(p)[0] in (FILE_ROLE_C, FILE_ROLE_H)]
    apaths = [p for p in paths if classify(p)[0] in (FILE_ROLE_ASM, FILE_ROLE_INC)]
    print("Discovered %d source files (%d C/C++, %d assembly)" % (len(paths), len(cpaths), len(apaths)), flush=True)
    inv = inventory(cfg)
    include_resolution = resolve_include_dirs(cfg, inv)
    inv["include_dirs_resolved"] = include_resolution["resolved"]
    inv["include_dirs_unresolved"] = include_resolution["unresolved"]
    dump_json(os.path.join(cfg.out_dir_abs, "inventory.json"), inv)
    parse_stats = {"C/C++ files selected": len(cpaths), "assembly files selected": len(apaths)}
    inventory_md = write_inventory_md(cfg, inv, parse_stats)
    # Generated inventory belongs with the other sidecars.  Never write a new
    # root-level file into the source tree during a full or partial run.
    with open(os.path.join(cfg.out_dir_abs, "INVENTORY.md"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write(inventory_md)
    if stage == "discover":
        return 0
    include_dirs = include_resolution["resolved"]
    if stage == "generate":
        # Resume from the deterministic parse sidecars.  This is useful after a generator
        # fix and avoids changing any parser results during a generation-only rerun.
        with open(os.path.join(cfg.out_dir_abs, "symbols.json"), encoding="utf-8") as fh:
            symbols = [Symbol.from_dict(x) for x in json.load(fh)]
        with open(os.path.join(cfg.out_dir_abs, "files.json"), encoding="utf-8") as fh:
            files = [FileInfo.from_dict(x) for x in json.load(fh)]
        attach_callback_sources(cfg, files)
        print("Loaded %d function/routine symbols in %d files from sidecars" % (len(symbols), len(files)), flush=True)
    else:
        print("Parsing C/C++...", flush=True)
        c_symbols, _, c_files = parse_c_files(cfg, cpaths, include_dirs)
        print("Parsing assembly...", flush=True)
        asm_symbols, _, asm_files = parse_asm_files(cfg, apaths)
        files = c_files + asm_files
        symbols = combine_symbols(c_symbols, asm_symbols)
        attach_callback_sources(cfg, files)
        print("Indexed %d function/routine symbols in %d files" % (len(symbols), len(files)), flush=True)
        if not only and not cfg.modules:
            synthesize_compile_commands(cfg, c_files, include_dirs)
        dump_json(os.path.join(cfg.out_dir_abs, "symbols.json"), [s.to_dict() for s in symbols])
        dump_json(os.path.join(cfg.out_dir_abs, "files.json"), [f.to_dict() for f in files])
        if stage == "parse":
            return 0
    if reuse_xref:
        if stage != "generate":
            raise ValueError("--reuse-xref is only valid with --stage generate")
        from .xref import apply_global_facts
        xref_path = os.path.join(cfg.out_dir_abs, "xref.json")
        print("Loading cross references from %s..." % xref_path, flush=True)
        with open(xref_path, encoding="utf-8") as fh:
            xref = json.load(fh)
        # build_xref derives these fields on symbol objects; xref.json stores
        # the graph but not those object fields.  Restore them before describing.
        apply_global_facts(symbols, files)
    else:
        print("Building cross references...", flush=True)
        from .xref import build_xref
        xref = build_xref(symbols, files)
        dump_json(os.path.join(cfg.out_dir_abs, "xref.json"), xref)
    print("Merging descriptions...", flush=True)
    description_result = describe_all(symbols, xref, cfg.descriptions_dir, os.path.join(cfg.out_dir_abs, "descriptions.json"))
    generation = {"skipped": True}
    if not skip_generate:
        print("Generating Docusaurus pages...", flush=True)
        generator = SiteGenerator(cfg, symbols, files, xref, description_result["descriptions"])
        generation = generator.generate({"xref": xref})
    degraded = sorted(f.path for f in files if f.degraded)
    report = {
        "project": cfg.project_name,
        "commit": cfg.commit_hash,
        "selected_files": len(paths),
        "symbols": len(symbols),
        "files": len(files),
        "libclang": {
            "enabled": cfg.use_libclang,
            "files_with_errors": sum(1 for f in files if f.libclang_errors),
            "diagnostics": sum(f.libclang_diagnostics for f in files),
            "confirmed_definitions": sum(f.libclang_confirmed for f in files),
            "unavailable_files": sum(1 for f in files if "libclang unavailable" in " ".join(f.notes)),
        },
        "parser_errors": {
            "files_with_error_nodes": sum(1 for f in files if f.error_lines),
            "error_nodes": sum(f.error_lines for f in files),
        },
        "include_dirs": {
            "resolved": include_resolution["resolved"],
            "unresolved_count": len(include_resolution["unresolved"]),
            "unresolved": include_resolution["unresolved"],
        },
        "xref": xref["stats"],
        "descriptions": {k: v for k, v in description_result.items() if k != "descriptions"},
        "generation": generation,
        "degraded_files": degraded,
        "lighthouse": {"measured": False, "note": "No browser/Lighthouse measurement was run"},
        "limitations": "Source-derived fallback descriptions are used where no authored JSON override exists.",
    }
    dump_json(os.path.join(cfg.out_dir_abs, "report.json"), report)
    if skip_validation:
        print("Validation skipped by request", flush=True)
        return 0
    print("Validating generated site...", flush=True)
    result = validate_site(cfg, symbols, files, xref, report)
    print(json.dumps({"validation_passed": result["passed"], "errors": len(result["errors"]),
                      "warnings": len(result["warnings"]), "stats": result["stats"]}, indent=2, sort_keys=True), flush=True)
    for error in result["errors"][:80]:
        print("ERROR:", error, flush=True)
    return 0 if result["passed"] else 1


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(prog="python -m docgen", description=__doc__)
    parser.add_argument("--config", default="docgen.yaml", help="pipeline YAML configuration")
    parser.add_argument("--only", action="append", default=[], help="limit to a module directory (repeatable)")
    parser.add_argument("--out-dir", help="intermediate output directory (default: build/docgen)")
    parser.add_argument("--site-dir", help="Docusaurus project directory (default: docs-site)")
    parser.add_argument("--stage", choices=["all", "discover", "parse", "generate"], default="all",
                        help="generate resumes from symbols.json/files.json in --out-dir")
    parser.add_argument("--skip-generate", action="store_true", help="parse/index without writing pages")
    parser.add_argument("--skip-validation", action="store_true", help="do not run validation (not for acceptance runs)")
    parser.add_argument("--skip-libclang", action="store_true", help="disable the best-effort libclang pass (reported in the run report)")
    parser.add_argument("--bounded-output", action="store_true", help="diagnostic mode: bound inline references/examples (not full fidelity)")
    parser.add_argument("--reuse-xref", action="store_true", help="with --stage generate, load existing xref.json instead of rebuilding it")
    parser.add_argument("--validate-only", action="store_true", help="validate existing sidecar data and pages")
    args = parser.parse_args(argv)
    cfg = load_config(args.config)
    if args.out_dir:
        cfg.out_dir_abs = os.path.abspath(os.path.join(cfg.root, args.out_dir))
    if args.site_dir:
        cfg.docs_site_abs = os.path.abspath(os.path.join(cfg.root, args.site_dir))
    if args.skip_libclang:
        cfg.use_libclang = False
    if args.bounded_output:
        cfg.bounded_output = True
    if args.validate_only:
        return validate_main(cfg)
    return run(cfg, args.only, stage=args.stage, skip_generate=args.skip_generate,
               skip_validation=args.skip_validation, reuse_xref=args.reuse_xref)


if __name__ == "__main__":
    raise SystemExit(main())
