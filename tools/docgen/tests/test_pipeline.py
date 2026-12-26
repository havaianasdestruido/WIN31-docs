"""End-to-end tests on the small C/C++/ASM fixture tree."""
from __future__ import annotations

import json
import os
import re
import tempfile
import unittest

from docgen.__main__ import combine_symbols
from docgen.config import load_config
from docgen.describe import describe_all
from docgen.generate import SiteGenerator
from docgen.parse_asm import parse_asm_file
from docgen.parse_c import parse_c_file
from docgen.validate import validate
from docgen.xref import apply_global_facts, build_xref


ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
FIXTURES = os.path.join("tools", "docgen", "tests", "fixtures")


def fixture_data(cfg):
    c_symbols, prototypes, files = [], [], []
    for name in ("sample.c", "legacy.c", "sample.cpp"):
        definitions, decls, info, _view = parse_c_file(cfg, os.path.join(FIXTURES, name))
        c_symbols.extend(definitions)
        prototypes.extend(decls)
        files.append(info)
    for name in ("sample.asm", "sample_gas.s", "sample_nasm.asm"):
        definitions, externals, info = parse_asm_file(cfg, os.path.join(FIXTURES, name))
        c_symbols.extend(definitions)
        prototypes.extend(externals)
        files.append(info)
    symbols = combine_symbols(c_symbols, prototypes)
    return symbols, files


def generate_site(cfg, symbols, files, out_dir, site_dir):
    os.makedirs(site_dir, exist_ok=True)
    cfg.out_dir_abs = out_dir
    cfg.docs_site_abs = site_dir
    xref = build_xref(symbols, files)
    descriptions = describe_all(symbols, xref, os.path.join(out_dir, "authored"),
                                os.path.join(out_dir, "descriptions.json"))
    generator = SiteGenerator(cfg, symbols, files, xref, descriptions["descriptions"])
    generation = generator.generate({"xref": xref})
    return xref, descriptions, generation


def file_bytes(root):
    result = {}
    for directory, dirs, files in os.walk(root):
        dirs.sort()
        for name in sorted(files):
            path = os.path.join(directory, name)
            with open(path, "rb") as fh:
                result[os.path.relpath(path, root)] = fh.read()
    return result


class PipelineFixtures(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cfg = load_config(os.path.join(ROOT, "docgen.yaml"))
        cls.cfg.use_libclang = False
        cls.symbols, cls.files = fixture_data(cls.cfg)

    def test_reused_xref_restores_global_facts(self):
        symbols, files = fixture_data(self.cfg)
        build_xref(symbols, files)
        expected = {s.id: (list(s.globals_read), list(s.globals_written)) for s in symbols}
        for symbol in symbols:
            symbol.globals_read = []
            symbol.globals_written = []
        apply_global_facts(symbols, files)
        actual = {s.id: (s.globals_read, s.globals_written) for s in symbols}
        self.assertEqual(actual, expected)

    def test_generation_validation_jsonld_and_determinism(self):
        with tempfile.TemporaryDirectory() as temporary:
            out1 = os.path.join(temporary, "out1")
            site1 = os.path.join(temporary, "site1")
            xref, descriptions, generation = generate_site(self.cfg, self.symbols, self.files, out1, site1)
            result = validate(self.cfg, self.symbols, self.files, xref, {"descriptions": descriptions})
            self.assertTrue(result["passed"], result["errors"])
            self.assertEqual(result["warnings"], [])
            with open(os.path.join(out1, "pages.json"), encoding="utf-8") as fh:
                pages = json.load(fh)
            self.assertFalse(any(p.get("symbol_id") and "lambda@" in p["symbol_id"] for p in pages))
            apply_symbol = next(s for s in self.symbols if s.name == "apply")
            apply_page = next(p for p in pages if p.get("symbol_id") == apply_symbol.id)
            with open(os.path.join(site1, apply_page["path"]), encoding="utf-8") as fh:
                apply_text = fh.read()
            self.assertIn("### Lambda defined at", apply_text)
            self.assertIn("[](int item) { return item; }", apply_text)
            match = re.search(r'<script type="application/ld\+json">\{JSON\.stringify\((.*?)\)\}</script>',
                              apply_text, re.S)
            self.assertIsNotNone(match)
            ld = json.loads(match.group(1))
            self.assertEqual(ld["@graph"][0]["@type"], "TechArticle")
            self.assertNotIn('{\\"', apply_text)

            # A second run in different output directories must produce the same site bytes.
            out2 = os.path.join(temporary, "out2")
            site2 = os.path.join(temporary, "site2")
            generate_site(self.cfg, self.symbols, self.files, out2, site2)
            self.assertEqual(file_bytes(os.path.join(site1, "docs")), file_bytes(os.path.join(site2, "docs")))
            with open(os.path.join(out1, "pages.json"), "rb") as fh1, open(os.path.join(out2, "pages.json"), "rb") as fh2:
                self.assertEqual(fh1.read(), fh2.read())
            self.assertEqual(generation["function_pages"], 15)


if __name__ == "__main__":
    unittest.main()
