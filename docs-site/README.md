# WIN31-docs site

Docusaurus site (classic preset, TypeScript config, pinned 3.10.x) generated
by the pipeline in `../tools/docgen/`. Docs are served from the site root
(`routeBasePath: '/'`) so generated page slugs map directly to URLs under
`https://havaianasdestruido.github.io/WIN31-docs/`.

## Develop / build

```bash
npm ci
npm start    # dev server with live reload
npm run build
npm run serve -- --host 0.0.0.0 --port 3000
```

## Regenerating the documentation

Do not edit generated pages by hand (they are overwritten on regeneration):

- `docs/functions/**`, `docs/files/**`, `docs/modules/**`
- `docs/architecture.md`, `docs/a-z-index.md`, `docs/coverage.md`

Curated pages (`docs/intro.md`, `docs/getting-started.md`) are preserved by
the generator. Regenerate with:

```bash
cd ../tools/docgen
python -m docgen --config docgen.yaml
python -m docgen.validate --config docgen.yaml
```

See `../tools/docgen/README.md` and `../tools/docgen/ASSUMPTIONS.md`.
