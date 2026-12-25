# WIN31 source documentation pipeline

This repository contains a deterministic Python pipeline that generates a
Docusaurus site for the original Windows 3.1 C and assembly corpus. It does not
modify any original source file.

## Generate

```bash
python3 -m venv .venv
. .venv/bin/activate
pip install -r tools/docgen/requirements.txt
python -m docgen --config docgen.yaml
```

The command performs discovery, parsing/indexing, cross-references, cached
descriptions, page generation, reports and validation. Output is deterministic;
rerunning with unchanged inputs produces the same generated files.

## Build the site

```bash
npm --prefix docs-site ci
npm --prefix docs-site run build
```

`npm run build` runs the generator and validator through npm's `prebuild` script,
then builds Docusaurus with broken links set to throw. Generated Markdown and
search data are ignored by Git and recreated locally and in CI.

## Tests and reports

```bash
. .venv/bin/activate
pytest -q tools/docgen/tests
```

See `INVENTORY.md`, `COVERAGE.md`, `ASSUMPTIONS.md`, and the generated coverage
page for counts, degraded files, reference confidence and limitations. The
pipeline uses a deterministic lexical scanner, with optional Python tree-sitter
recovery when the pinned wheels are installed. libclang and ctags are not
integrated; the independent validation counter remains a regex fallback.
