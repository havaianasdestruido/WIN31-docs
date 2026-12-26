"""Tests for bounded batch planning and static-site merging."""
from __future__ import annotations

import os
import subprocess
import tempfile
import unittest

from docgen.build_site import (check_static_site, merge_batches, normalize_404_metadata, plan_batches,
                               write_complete_sitemap)
from docgen.config import load_config


ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))


class BuildSiteTests(unittest.TestCase):
    def test_batches_are_disjoint_and_keep_shell_first(self):
        with tempfile.TemporaryDirectory() as temporary:
            pages = []
            for index, size in enumerate((20, 8, 7, 6, 5, 4)):
                relative = "docs/index.mdx" if index == 0 else "docs/page%d.mdx" % index
                path = os.path.join(temporary, relative)
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "wb") as fh:
                    fh.write(b"x" * size)
                pages.append({"path": relative, "route": "/page%d" % index})
            batches = plan_batches(pages, temporary, max_pages=2, max_bytes=12)
            flattened = [p["path"] for batch in batches for p in batch]
            self.assertEqual(batches[0][0]["path"], "docs/index.mdx")
            self.assertEqual(len(flattened), len(set(flattened)))
            self.assertEqual(set(flattened), {p["path"] for p in pages})

    def test_sitemap_uses_configured_base_once(self):
        with tempfile.TemporaryDirectory() as temporary:
            for relative in ("index.html", "a/index.html", "404.html"):
                path = os.path.join(temporary, relative)
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "w") as fh:
                    fh.write("<html></html>")
            cfg = load_config(os.path.join(ROOT, "docgen.yaml"))
            count = write_complete_sitemap(temporary, cfg)
            self.assertEqual(count, 2)
            with open(os.path.join(temporary, "sitemap.xml")) as fh:
                text = fh.read()
            self.assertIn("https://havaianasdestruido.github.io/WIN31-docs/a/", text)
            self.assertNotIn("WIN31-docs/WIN31-docs", text)
            self.assertNotIn("404", text)

    def test_incremental_merge_matches_single_merge(self):
        with tempfile.TemporaryDirectory() as temporary:
            source = os.path.join(temporary, "source")
            os.makedirs(os.path.join(source, "static"))
            for name in ("search-index.json", "reference-data.json", "search.js"):
                with open(os.path.join(source, "static", name), "w") as fh:
                    fh.write("{}\n" if name.endswith(".json") else "// search\n")
            batch_dirs = []
            for index in range(2):
                batch = os.path.join(temporary, "batch%d" % index)
                batch_dirs.append(batch)
                os.makedirs(os.path.join(batch, "build", "search"), exist_ok=True)
                with open(os.path.join(batch, "build", "search", "index.html"), "w") as fh:
                    fh.write('<html><body><script src="/WIN31-docs/assets/js/main.js"></script></body></html>')
                with open(os.path.join(batch, "build", "page%d.html" % index), "w") as fh:
                    fh.write('<html><body><a href="/WIN31-docs/page%d.html">page</a></body></html>' % index)
            single = os.path.join(temporary, "single")
            incremental = os.path.join(temporary, "incremental")
            merge_batches(batch_dirs, source, single)
            aggregate = {"html_files": 0, "external_scripts_removed": 0,
                         "asset_conflicts": [], "duplicate_html": []}
            for index, batch in enumerate(batch_dirs):
                result = merge_batches([batch], source, incremental, append=index > 0,
                                       batch_offset=index, copy_static=False)
                aggregate["html_files"] += result["html_files"]
                aggregate["external_scripts_removed"] += result["external_scripts_removed"]
                aggregate["asset_conflicts"].extend(result["asset_conflicts"])
                aggregate["duplicate_html"].extend(result["duplicate_html"])
            from docgen.build_site import copy_static_data
            copy_static_data(source, incremental, aggregate["asset_conflicts"])
            self.assertEqual(aggregate["asset_conflicts"], [])
            self.assertEqual(aggregate["duplicate_html"], [])
            for root, dirs, files in os.walk(single):
                for name in files:
                    relative = os.path.relpath(os.path.join(root, name), single)
                    with open(os.path.join(single, relative), "rb") as fh:
                        expected = fh.read()
                    with open(os.path.join(incremental, relative), "rb") as fh:
                        actual = fh.read()
                    self.assertEqual(actual, expected, relative)

    def test_404_url_metadata_has_no_route_slash(self):
        source = '<link href="https://example.test/docs/404.html/"><meta content="https://example.test/docs/404.html/">'
        self.assertEqual(normalize_404_metadata(source),
                         '<link href="https://example.test/docs/404.html"><meta content="https://example.test/docs/404.html">')

    def test_front_matter_serializer_preserves_backslashes(self):
        script = r"""
const assert = require('assert');
const path = require('path');
const vm = require('vm');
require(process.argv[1]);
const stringify = require('stringify-object');
const value = {
  description: String.raw`} dely48 = { "\033V" }; /* \n and C:\foo */`,
  nested: {label: String.raw`literal \u1234 and \033`},
};
const emitted = stringify(value);
const actual = vm.runInNewContext('(' + emitted + ')');
assert.strictEqual(JSON.stringify(actual), JSON.stringify(value));
"""
        hook = os.path.join(ROOT, "tools", "docgen", "docusaurus_safe_front_matter.js")
        result = subprocess.run(["node", "-e", script, hook], cwd=os.path.join(ROOT, "docs-site"),
                                text=True, capture_output=True)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_merge_checks_routes_assets_and_anchors(self):
        with tempfile.TemporaryDirectory() as temporary:
            source = os.path.join(temporary, "source")
            os.makedirs(os.path.join(source, "static"))
            for name in ("search-index.json", "reference-data.json", "search.js"):
                with open(os.path.join(source, "static", name), "w") as fh:
                    fh.write("{}\n" if name.endswith(".json") else "// search\n")
            batch0 = os.path.join(temporary, "batch0")
            batch1 = os.path.join(temporary, "batch1")
            for batch in (batch0, batch1):
                os.makedirs(os.path.join(batch, "build", "search"), exist_ok=True)
                with open(os.path.join(batch, "build", "search", "index.html"), "w") as fh:
                    fh.write('<html><head><script src="/docs/assets/js/main.js"></script></head></html>')
            os.makedirs(os.path.join(batch0, "build", "assets", "js"))
            os.makedirs(os.path.join(batch0, "build", "assets", "css"))
            for relative, content in (("assets/js/main.js", "main"), ("assets/css/styles.css", "css")):
                with open(os.path.join(batch0, "build", relative), "w") as fh:
                    fh.write(content)
            pages_html = {
                batch0: {
                    "index.html": '<a href="/docs/a/">A</a><script src="/docs/assets/js/main.js"></script>',
                    "a/index.html": '<a href="/docs/b/#target">B</a>',
                },
                batch1: {
                    "b/index.html": '<a href="/docs/a/">A</a><h2 id="target">Target</h2>',
                },
            }
            for batch, files in pages_html.items():
                for relative, text in files.items():
                    path = os.path.join(batch, "build", relative)
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    with open(path, "w") as fh:
                        fh.write(text)
            output = os.path.join(temporary, "output")
            merge = merge_batches([batch0, batch1], source, output)
            self.assertEqual(merge["asset_conflicts"], [])
            self.assertEqual(merge["duplicate_html"], [])
            pages = [{"route": "/"}, {"route": "/a/"}, {"route": "/b/"}]
            cfg = load_config(os.path.join(ROOT, "docgen.yaml"))
            cfg.site_url = "https://example.test"
            cfg.base_url = "/docs/"
            result = check_static_site(output, pages, cfg)
            self.assertTrue(result["passed"], result["errors"])
            with open(os.path.join(output, "a", "index.html")) as fh:
                self.assertNotIn("<script src=", fh.read())
            with open(os.path.join(output, "search", "index.html")) as fh:
                search_html = fh.read()
                self.assertIn('src="../search.js"', search_html)
                self.assertNotIn("assets/js/", search_html)
            with open(os.path.join(output, "search.js")) as fh:
                self.assertEqual(fh.read(), "// search\n")
            with open(os.path.join(output, "b", "index.html"), "a") as fh:
                fh.write('<a href="/docs/missing/">missing</a>')
            self.assertFalse(check_static_site(output, pages, cfg)["passed"])
            with open(os.path.join(output, "b", "index.html"), "a") as fh:
                fh.write('<script>const fake = \'id="target"\';</script><a href="#not-real">bad anchor</a>')
            result = check_static_site(output, pages, cfg)
            self.assertFalse(result["passed"])
            self.assertTrue(any("broken anchor" in item and "not-real" in item for item in result["errors"]))


if __name__ == "__main__":
    unittest.main()
