"""Command line interface: the whole pipeline behind one command."""
from __future__ import annotations

import argparse
import sys
import time
from pathlib import Path

from .config import load_config


def build_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(
        prog="python -m docgen",
        description="Generate a Docusaurus documentation site from C/C++/Assembly sources.",
    )
    p.add_argument("--config", default="docgen.yaml", help="path to docgen.yaml")
    p.add_argument("--jobs", type=int, default=2, help="worker processes for parsing")
    p.add_argument("--all", action="store_true",
                   help="document every parsed file instead of the configured doc_scope")
    p.add_argument("--scope", action="append", default=[], metavar="DIR",
                   help="document only this directory (repeatable)")
    p.add_argument("--stage", default="all",
                   choices=["all", "index", "render", "site", "validate", "report"],
                   help="run a single pipeline stage (default: all)")
    p.add_argument("--no-cache", action="store_true", help="ignore the parse cache")
    p.add_argument("--quiet", action="store_true")
    p.add_argument("--emit-curated", action="store_true",
                   help="write descriptions/_skeleton.json for hand-written descriptions")
    p.add_argument("--require-descriptions", action="store_true",
                   help="fail validation when a curated description is missing")
    return p


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    started = time.time()
    config = load_config(args.config)
    if args.all:
        config.doc_scope = []
        config.scope_label = "every parsed file"
    if args.scope:
        config.doc_scope = [s.rstrip("/") for s in args.scope]
        config.scope_label = ", ".join(config.doc_scope)

    verbose = not args.quiet
    from .index import build_index

    idx_path = config.cache_path / "index.json"
    if args.stage in ("all", "index") or not idx_path.exists() or args.no_cache:
        if verbose:
            print(f"docgen {config.project_name}: indexing {', '.join(config.source_dirs)}")
        idx = build_index(config, jobs=args.jobs, verbose=verbose)
        idx.save(idx_path)
    else:
        from .index import Index
        idx = Index.load(idx_path).reindex()
        if verbose:
            print(f"[index] loaded {len(idx.symbols)} symbols from cache")

    if args.emit_curated:
        from . import describe
        path = describe.emit_skeleton(config, idx)
        print(f"[describe] wrote {path}")
        return 0
    if args.stage in ("all", "render", "site", "validate", "report"):
        from . import describe
        stats = describe.run(config, idx, verbose=verbose)
        if verbose:
            print(f"[describe] curated {stats['curated']}, derived {stats['derived']}, "
                  f"stale {stats['stale']}")
    if args.stage in ("all", "render", "site"):
        from . import render
        written = render.run(config, idx, verbose=verbose)
        if verbose:
            print(f"[render] {written} pages written")
    if args.stage in ("all", "render", "site"):
        from . import sitegen
        sitegen.run(config, idx, verbose=verbose)
    if args.stage in ("all", "validate", "report"):
        from . import validate
        problems = validate.run(config, idx, verbose=verbose,
                                require_curated=args.require_descriptions)
        if problems:
            print(f"[validate] {len(problems)} problem(s) found", file=sys.stderr)
            for problem in problems[:40]:
                print(f"  - {problem}", file=sys.stderr)
            return 1
        if verbose:
            print("[validate] all checks passed")
    if args.stage in ("all", "report"):
        from . import report
        report.write_reports(config, idx, verbose=verbose)
    if verbose:
        print(f"[done] {time.time() - started:.1f}s")
    return 0
