"""Command line entry point: ``python -m docgen --config docgen.yaml``."""

from __future__ import annotations

import argparse
import json
import os
import sys
import time

from . import describe, discovery, index, report, site, validate, xref
from .config import Config, load
from .util import read_text


def _log(message: str) -> None:
    print("[docgen] %s" % message, flush=True)


def run(cfg: Config, phases: list[str], limit: int = 0, use_cache: bool = True) -> int:
    started = time.time()
    os.makedirs(cfg.state_dir, exist_ok=True)

    inventory_path = os.path.join(cfg.state_dir, "inventory.json")
    if "inventory" in phases or not os.path.exists(inventory_path):
        _log("phase 1: discovery")
        inventory = discovery.discover(cfg)
        discovery.write_inventory(cfg, inventory)
        _, compile_report = discovery.write_compile_commands(cfg, inventory)
        payload = inventory.to_dict()
        payload["compile_commands"] = compile_report
        payload["tree_sitter"] = {
            "available": index.cparse.ts_available(),
            "parser": "tree-sitter-c 0.24.2 / tree-sitter-cpp 0.23.4",
        }
        with open(inventory_path, "w", encoding="utf-8") as fh:
            json.dump(payload, fh, indent=1, sort_keys=True)
            fh.write("\n")
        _log(
            "indexed %d source files (%d lines) in %.1fs"
            % (inventory.totals["files"], inventory.totals["lines"], time.time() - started)
        )
    else:
        inventory = _load_inventory(cfg, inventory_path)
        _log("reused inventory: %d files" % len(inventory.files))

    build = index.parse_all(cfg, inventory, use_cache=use_cache, limit=limit)
    _log(
        "symbols: %d (%d functions, %d asm entry points) macros: %d prototypes: %d "
        "types: %d globals: %d"
        % (
            len(build.symbols),
            len(build.functions),
            len(build.asm_labels),
            len(build.macros),
            len(build.prototypes),
            len(build.types),
            len(build.globals),
        )
    )

    table = xref.build_symbol_table(build.symbols, build.macros)
    refs = xref.build_ref_index(cfg, inventory, build.symbols, build.asm_results, table)
    _log(
        "references: %d edges (%d confirmed, %d possible, %d ambiguous)"
        % (
            refs.stats["edges"],
            refs.stats["confirmed"],
            refs.stats["possible"],
            refs.stats["ambiguous"],
        )
    )

    if "describe" in phases or "render" in phases or "all" in phases:
        _log("phase 4: descriptions")
        describer = describe.Describer(cfg, build, refs)
        description_stats = describer.run()
        _log(
            "descriptions: %d fresh, %d reused, %d stale"
            % (
                description_stats["fresh"],
                description_stats["reused"],
                description_stats["stale"],
            )
        )
    else:
        description_stats = {"fresh": 0, "reused": 0, "stale": 0}

    pages = []
    if "render" in phases or "all" in phases:
        _log("phase 5: pages")
        pages = site.generate(cfg, inventory, build, refs, limit=limit)
        _log("pages: %d written under %s" % (len(pages), cfg.docs_path))

    status = 0
    validation = None
    if "validate" in phases or "all" in phases:
        _log("phase 7: validation")
        validation = validate.run(cfg, inventory, build, refs, pages)
        status = 0 if validation["ok"] else 1
        _log("validation %s" % ("passed" if validation["ok"] else "FAILED"))
        for failure in validation["failures"][:20]:
            print("  - %s" % failure)

    if pages:
        summary = report.write_reports(cfg, inventory, build, refs, pages, validation)
        _log(
            "reports: COVERAGE.md written (%d functions, %.2f%% symbol coverage)"
            % (summary["functions"], summary["coverage_percent"])
        )

    _log("done in %.1fs" % (time.time() - started))
    return status


def _load_inventory(cfg: Config, path: str) -> discovery.Inventory:
    with open(path, "r", encoding="utf-8") as fh:
        data = json.load(fh)
    files = [
        discovery.SourceFile(
            path=os.path.join(cfg.root, entry["path"]),
            relpath=entry["path"],
            language=entry["language"],
            ext=entry["ext"],
            size=entry["size"],
            lines=entry["lines"],
            dialect=entry.get("dialect", ""),
            module=entry.get("module", ""),
        )
        for entry in data["files"]
    ]
    inventory = discovery.Inventory(files=files, excluded=data.get("excluded", []))
    inventory.totals = data.get("totals", {})
    inventory.dialects = data.get("dialects", {})
    inventory.build_files = data.get("build_files", {})
    inventory.docs = data.get("docs", [])
    inventory.compilers = data.get("compilers", [])
    return inventory


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="docgen",
        description="Generate a Docusaurus site that documents a C/C++/Assembly codebase.",
    )
    parser.add_argument("--config", default="docgen.yaml", help="path to docgen.yaml")
    parser.add_argument(
        "--phase",
        action="append",
        choices=["inventory", "describe", "render", "validate", "all"],
        help="run a subset of the pipeline (default: all)",
    )
    parser.add_argument("--limit", type=int, default=0, help="parse at most N files")
    parser.add_argument("--no-cache", action="store_true", help="ignore the parse cache")
    args = parser.parse_args(argv)

    cfg = load(args.config)
    phases = args.phase or ["all"]
    if "all" in phases:
        phases = ["inventory", "describe", "render", "validate"]
    return run(cfg, phases, limit=args.limit, use_cache=not args.no_cache)


if __name__ == "__main__":
    sys.exit(main())
