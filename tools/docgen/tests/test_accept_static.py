"""Tests for merged HTML metadata, navigation, and rendered-source audits."""
from __future__ import annotations

import json
import os
import tempfile
import unittest

from docgen.accept_static import audit_static_site
from docgen.config import load_config


ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))


class AcceptStaticTests(unittest.TestCase):
    def test_merged_metadata_navigation_snippets_and_search(self):
        with tempfile.TemporaryDirectory() as temporary:
            output = os.path.join(temporary, "output")
            generated = os.path.join(temporary, "generated")
            os.makedirs(os.path.join(output, "a"))
            os.makedirs(os.path.join(generated, "static"))
            cfg = load_config(os.path.join(ROOT, "docgen.yaml"))
            cfg.site_url = "https://example.test"
            cfg.base_url = "/docs/"
            nav = "".join('<a href="/docs/%s">nav</a>' % route for route in
                          ("getting-started/", "architecture/", "a-z/", "coverage/", "search/"))
            pages = [
                {"route": "/", "title": "Home", "description": "Home description", "snippets": []},
                {"route": "/a", "title": "A", "description": "A description",
                 "snippets": [{"code": "first\nsecond", "source_file": "a.c", "source_line": 2}]},
            ]
            for route, title, description, body in (
                ("index.html", "Home", "Home description", "<p>Home</p>"),
                ("a/index.html", "A", "A description", "<pre>first<br>second</pre>"),
            ):
                path = os.path.join(output, route)
                with open(path, "w", encoding="utf-8") as fh:
                    fh.write('<html><head><title>%s</title><meta name="description" content="%s"></head>'
                             '<body>%s%s</body></html>' % (title, description, nav, body))
            os.makedirs(os.path.join(output, "search"))
            with open(os.path.join(output, "search", "index.html"), "w", encoding="utf-8") as fh:
                fh.write('<html><body>%s<input id="docgen-search"><p role="status"></p>'
                         '<script src="../search.js"></script></body></html>' % nav)
            search_entries = [{"title": "Home", "url": "/", "text": "home"},
                              {"title": "A", "url": "/a", "text": "first second"}]
            for directory in (output, os.path.join(generated, "static")):
                with open(os.path.join(directory, "search-index.json"), "w", encoding="utf-8") as fh:
                    json.dump(search_entries, fh)
                with open(os.path.join(directory, "reference-data.json"), "w", encoding="utf-8") as fh:
                    json.dump({"stats": {"uses": 0}, "unresolved": [], "uses_by_target": {}}, fh)
                with open(os.path.join(directory, "search.js"), "w", encoding="utf-8") as fh:
                    fh.write("// search\n")
            with open(os.path.join(output, "sitemap.xml"), "w", encoding="utf-8") as fh:
                fh.write('<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">'
                         '<url><loc>https://example.test/docs/</loc></url>'
                         '<url><loc>https://example.test/docs/a/</loc></url>'
                         '<url><loc>https://example.test/docs/search/</loc></url></urlset>')
            result = audit_static_site(output, pages, cfg, generated)
            self.assertTrue(result["passed"], result["errors"])
            self.assertEqual(result["snippets_checked"], 1)
            self.assertEqual(result["navigation_checked"], 2)
            self.assertTrue(result["reference_data_checked"])
            self.assertEqual(set(result["static_data_matches"]), {"search-index.json", "reference-data.json", "search.js"})
            with open(os.path.join(output, "reference-data.json"), "w", encoding="utf-8") as fh:
                fh.write("{}\n")
            result = audit_static_site(output, pages, cfg, generated)
            self.assertFalse(result["passed"])
            self.assertTrue(any("reference-data.json" in item and "differs" in item for item in result["errors"]))
            with open(os.path.join(output, "reference-data.json"), "w", encoding="utf-8") as fh:
                json.dump({"stats": {"uses": 0}, "unresolved": [], "uses_by_target": {}}, fh)
            path = os.path.join(output, "a", "index.html")
            with open(path, encoding="utf-8") as fh:
                changed = fh.read().replace("<pre>first<br>second</pre>", "")
            with open(path, "w", encoding="utf-8") as fh:
                fh.write(changed)
            # The audit reads the HTML, not a cached copy of the source snippet.
            result = audit_static_site(output, pages, cfg)
            self.assertFalse(result["passed"])
            self.assertTrue(any("missing rendered snippet" in item for item in result["errors"]))


if __name__ == "__main__":
    unittest.main()
