"""Write the small, pinned Docusaurus project scaffold.

Generated Markdown and search data live under docs-site/docs and docs-site/static
and are intentionally reproducible; the scaffold itself is source-controlled.
"""
from __future__ import annotations

import json
from pathlib import Path


def _write(root: Path, relative: str, content: str):
    path = root / relative
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8", newline="\n")


def write_site(config: dict, root: Path):
    site = root / config["output"]["site_dir"]
    site.mkdir(parents=True, exist_ok=True)
    site_relative = Path(config["output"]["site_dir"])
    cd_prefix = "../" * len(site_relative.parts) or "./"
    config_path = config.get("_config_path", "docgen.yaml")
    generate_command = f"cd {cd_prefix} && .venv/bin/python -m docgen --config {config_path}"
    package = {
        "name": "win31-source-documentation",
        "version": "1.0.0",
        "private": True,
        "description": "Deterministic Docusaurus documentation for the WIN31 source corpus",
        "scripts": {
            "generate": generate_command,
            "validate": generate_command + " --validate-only",
            "prebuild": "npm run generate && npm run validate",
            "build": "docusaurus build",
            "start": "docusaurus start --host 0.0.0.0",
            "serve": "docusaurus serve --host 0.0.0.0",
        },
        "dependencies": {
            "@docusaurus/core": "3.10.2",
            "@docusaurus/preset-classic": "3.10.2",
            "@docusaurus/types": "3.10.2",
            "prism-react-renderer": "2.4.1",
            "react": "19.3.1",
            "react-dom": "19.3.1",
        },
        "devDependencies": {"typescript": "5.9.3"},
        "engines": {"node": ">=20"},
    }
    _write(root, f"{config['output']['site_dir']}/package.json",
           json.dumps(package, indent=2) + "\n")
    _write(root, f"{config['output']['site_dir']}/tsconfig.json", """{
  "compilerOptions": {
    "target": "ES2022",
    "module": "ESNext",
    "moduleResolution": "Bundler",
    "jsx": "react-jsx",
    "strict": true,
    "esModuleInterop": true,
    "skipLibCheck": true,
    "noEmit": true
  },
  "include": ["docusaurus.config.ts", "sidebars.ts", "src"]
}
""")
    _write(root, f"{config['output']['site_dir']}/sidebars.ts", """import type {SidebarsConfig} from '@docusaurus/plugin-content-docs';

const sidebars: SidebarsConfig = {
  mainSidebar: [
    'index',
    'getting-started',
    'architecture',
    'a-z',
    'coverage',
    {type: 'category', label: 'Indexes', items: ['files', 'modules']},
  ],
};

export default sidebars;
""")
    base_url = config["base_url"]
    site_url = config["site_url"].rstrip("/")
    repo_url = config["repo_url"].rstrip("/")
    _write(root, f"{config['output']['site_dir']}/docusaurus.config.ts", f"""import type {{Config}} from '@docusaurus/types';
import {{themes}} from 'prism-react-renderer';

const config: Config = {{
  title: {json.dumps(config['project_name'])},
  tagline: 'Deterministic documentation extracted from the WIN31 C and assembly sources',
  url: {json.dumps(site_url)},
  baseUrl: process.env.BASE_URL || {json.dumps(base_url)},
  trailingSlash: true,
  onBrokenLinks: 'throw',
  onDuplicateRoutes: 'throw',
  favicon: 'img/favicon.svg',
  i18n: {{defaultLocale: 'en', locales: ['en']}},
  presets: [
    ['classic', {{
      docs: {{
        routeBasePath: '/',
        sidebarPath: './sidebars.ts',
        editUrl: {json.dumps(repo_url + '/edit/main/')},
      }},
      blog: false,
      theme: {{customCss: './src/css/custom.css'}},
    }}],
  ],
  themeConfig: {{
    image: 'img/social-card.svg',
    metadata: [
      {{name: 'twitter:card', content: 'summary_large_image'}},
      {{property: 'og:site_name', content: {json.dumps(config['project_name'])}}},
    ],
    colorMode: {{
      defaultMode: 'light',
      disableSwitch: false,
      respectPrefersColorScheme: true,
    }},
    navbar: {{
      title: {json.dumps(config['project_name'])},
      items: [
        {{to: '/getting-started', label: 'Getting started', position: 'left'}},
        {{to: '/architecture', label: 'Architecture', position: 'left'}},
        {{to: '/a-z', label: 'A–Z index', position: 'left'}},
        {{to: '/coverage', label: 'Coverage', position: 'left'}},
        {{to: '/search', label: 'Search', position: 'right'}},
        {{href: {json.dumps(repo_url)}, label: 'Source on GitHub', position: 'right'}},
      ],
   }},
    footer: {{
      links: [
        {{title: 'Documentation', items: [
          {{label: 'Getting started', to: '/getting-started'}},
          {{label: 'A–Z index', to: '/a-z'}},
          {{label: 'Coverage', to: '/coverage'}},
        ]}},
        {{title: 'Source', items: [
          {{label: 'GitHub repository', href: {json.dumps(repo_url)}}},
        ]}},
      ],
      copyright: 'Generated from source; original source files are unchanged.',
   }},
    prism: {{
      theme: themes.github,
      darkTheme: themes.dracula,
      additionalLanguages: ['c', 'cpp', 'nasm'],
   }},
  }},
}};

export default config;
""")
    _write(root, f"{config['output']['site_dir']}/src/css/custom.css", """/* Accessible light/dark defaults and readable source tables. */
:root {
  --ifm-color-primary: #175cd3;
  --ifm-color-primary-dark: #1248a5;
  --ifm-color-primary-darker: #103b88;
  --ifm-color-primary-darkest: #0b2d69;
  --ifm-color-primary-light: #3274df;
  --ifm-color-primary-lighter: #4c88e5;
  --ifm-color-primary-lightest: #77a7ed;
  --ifm-background-color: #ffffff;
  --ifm-font-color-base: #172033;
}
[data-theme='dark'] {
  --ifm-color-primary: #8ab4ff;
  --ifm-color-primary-dark: #6b9df5;
  --ifm-color-primary-darker: #5288e8;
  --ifm-color-primary-darkest: #3c6fc4;
  --ifm-color-primary-light: #a9c7ff;
  --ifm-color-primary-lighter: #bfd4ff;
  --ifm-color-primary-lightest: #d9e6ff;
  --ifm-background-color: #111827;
  --ifm-font-color-base: #f3f4f6;
}
main { display: block; }
article img { max-width: 100%; height: auto; }
table { display: block; overflow-x: auto; }
a:focus-visible, button:focus-visible, input:focus-visible {
  outline: 3px solid #f79009;
  outline-offset: 3px;
}
.search-input { width: min(100%, 42rem); padding: .75rem; font-size: 1rem; }
.search-results li { margin: .5rem 0; }
""")
    _write(root, f"{config['output']['site_dir']}/src/pages/search.js", """import React, {useEffect, useMemo, useState} from 'react';
import Layout from '@theme/Layout';
import Link from '@docusaurus/Link';
import useBaseUrl from '@docusaurus/useBaseUrl';

export default function SearchPage() {
  const [query, setQuery] = useState('');
  const [items, setItems] = useState([]);
  const indexUrl = useBaseUrl('/search-index.json');
  useEffect(() => {
    let active = true;
    fetch(indexUrl)
      .then((response) => response.ok ? response.json() : [])
      .then((data) => { if (active) setItems(data); })
      .catch(() => { if (active) setItems([]); });
    return () => { active = false; };
  }, [indexUrl]);
  const results = useMemo(() => {
    const q = query.trim().toLowerCase();
    if (!q) return items.slice(0, 50);
    return items.filter((item) =>
      `${item.title} ${item.description} ${item.kind}`.toLowerCase().includes(q)).slice(0, 100);
  }, [items, query]);
  return (
    <Layout title="Search" description="Local full-text search of generated WIN31 source pages">
      <main className="container margin-vert--lg">
        <h1>Search source documentation</h1>
        <p>Search runs locally in your browser; no external search service is used.</p>
        <input
          className="search-input"
          type="search"
          aria-label="Search documentation"
          placeholder="Function, file, macro, or keyword"
          value={query}
          onChange={(event) => setQuery(event.target.value)}
        />
        <p aria-live="polite">{results.length} result(s)</p>
        <ul className="search-results">
          {results.map((item) => (
            <li key={item.url}>
              <Link to={item.url}>{item.title}</Link>
              <p>{item.description}</p>
            </li>
          ))}
        </ul>
      </main>
    </Layout>
  );
}
""")
    _write(root, f"{config['output']['site_dir']}/static/robots.txt",
           f"User-agent: *\nAllow: /\n\nSitemap: {site_url}{base_url}sitemap.xml\n")
    _write(root, f"{config['output']['site_dir']}/static/img/social-card.svg", """<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="630" viewBox="0 0 1200 630">
  <rect width="1200" height="630" fill="#111827"/>
  <rect x="48" y="48" width="1104" height="534" rx="24" fill="#172033" stroke="#8ab4ff" stroke-width="4"/>
  <text x="96" y="190" fill="#8ab4ff" font-family="sans-serif" font-size="42">WIN31 SOURCE DOCUMENTATION</text>
  <text x="96" y="300" fill="#ffffff" font-family="sans-serif" font-size="76" font-weight="bold">C · C++ · Assembly</text>
  <text x="96" y="390" fill="#f3f4f6" font-family="sans-serif" font-size="34">Functions, references, source excerpts and coverage</text>
  <text x="96" y="500" fill="#8ab4ff" font-family="sans-serif" font-size="28">Deterministic · Re-runnable · Source unchanged</text>
</svg>
""")
    _write(root, f"{config['output']['site_dir']}/static/img/favicon.svg", """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64">
  <rect width="64" height="64" rx="12" fill="#175cd3"/>
  <text x="32" y="43" text-anchor="middle" fill="white" font-family="sans-serif" font-size="30" font-weight="bold">W3</text>
</svg>
""")
    _write(root, f"{config['output']['site_dir']}/.gitignore", """node_modules/
build/
.docusaurus/
docs/
static/search-index.json
""")
