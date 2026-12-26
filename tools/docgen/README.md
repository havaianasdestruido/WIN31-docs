# WIN31 deterministic documentation pipeline

## Generate and validate

```sh
python -m pip install -r tools/docgen/requirements.txt
PYTHONPATH=tools python -m docgen --config docgen.yaml --skip-libclang
```

The command writes sidecars and reports below `build/docgen/` and generated MDX below `docs-site/`. It never writes into the C, C++, assembly, or other original source files. Use `--out-dir` and `--site-dir` to keep separate runs. `--stage generate` resumes from existing `symbols.json` and `files.json`; `--validate-only` rechecks an existing run. With `--reuse-xref`, the generation stage restores the lexical global read/write fields before describing symbols, so its descriptions match a fresh full xref build. For independent determinism evidence, run the default full parse/index/generate stage twice rather than treating two generation-only runs as independent parser evidence.

## Build the website

```sh
npm --prefix docs-site ci
PYTHON=/path/to/python npm --prefix docs-site run build
```

`PYTHON` defaults to `python` and can be set to the environment containing the Python requirements. The build script runs generation, validation, bounded Docusaurus batches, and a final static-site check. `npm --prefix docs-site run build:single` is only a diagnostic for machines with enough memory; it is not the acceptance path for this large tree.

The batch driver uses disjoint page sets, at most 3,000 pages and 20 MB of MDX per batch by default, one SSG worker, no webpack cache, and a 2 GB Node heap. The first shell batch performs the normal client/server build; later batches compile only the server bundle for static rendering and reuse its global manifest. These are memory limits, not coverage limits. Every generated route is retained. Documentation HTML is static after merging; unused hydration JavaScript is removed, while a standalone relative-URL search script remains on the search page. Navigation uses normal full-page links.

Every batch preloads `docusaurus_safe_front_matter.js`. Docusaurus 3.10's `stringify-object` dependency does not escape ordinary backslashes in single-quoted JavaScript strings; the preload replaces that serializer with a recursive JSON-safe equivalent so literal source text such as `\\033` remains data rather than becoming an invalid octal literal. The MDX front matter itself is not rewritten. If a batch fails, preserve its log and rerun the same command with `--resume`; contiguous preserved batch logs identify the merged prefix, and the failed/partial batch is rebuilt.

## Reports and acceptance evidence

- `build/docgen/report.json`: functions, references, degraded files, parser limitations, and generation counts.
- `build/docgen/validation.json`: coverage, snippet fidelity, independent lexical scan, metadata, and source-link validation.
- `build/docgen/static-build-report.json`: batch count, merged HTML count, internal links/anchors checked, and any final errors.
- `build/docgen/static-content-report.json`: merged metadata/navigation and rendered-source snippet audit.
- `build/docgen/browser-report.json` and `build/docgen/lighthouse-*.json`: browser and Lighthouse measurements, when run.
- `docs-site/static/reference-data.json`: all target-use records and unresolved direct references, including records not expanded inline.
- `docs-site/static/search-index.json`: deterministic full-text search data.

A function has exactly one page; lambdas remain in their parent page. Full-fidelity mode renders all indexed use sites and source examples inline; `--bounded-output` is an explicit diagnostic mode, not an acceptance substitute. The complete target-use graph remains in `reference-data.json`. No Lighthouse score is claimed unless a browser measurement is recorded separately.

To audit the merged HTML after a build:

```sh
PYTHONPATH=tools python -m docgen.accept_static \
  --config docgen.yaml \
  --pages build/docgen/full-parse9/pages.json \
  --output-dir build/docgen/full-static \
  --generated-site build/docgen/full-current-site6 \
  --report build/docgen/static-content-report.json
```

The audit checks every generated route's metadata and global navigation, every recorded source snippet in the rendered HTML, and search-index coverage. With `--generated-site`, it also requires the merged search index, reference data, and search script to be byte-identical to the validated scaffold. `build_site.py` separately checks internal links and anchors across batch boundaries.
