"""Unit tests for the C/C++/ASM parsers and the indexer (fixtures only)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from docgen.asmparser import parse_asm_file  # noqa: E402
from docgen.cparser import parse_c_file, parse_fallback, parse_with_tree_sitter  # noqa: E402

FIXTURES = Path(__file__).resolve().parent / "fixtures"
BASE = "tests/fixtures"


def names(symbols):
    return [s.name for s in symbols]


class TestCParserTreeSitter(unittest.TestCase):
    def setUp(self):
        self.result = parse_with_tree_sitter(FIXTURES / "sample.c", f"{BASE}/sample.c", "fixtures", "C")

    def test_available_or_skip(self):
        if self.result is None:
            self.skipTest("tree-sitter not installed")

    def test_definitions_found(self):
        symbols, _facts = self.result
        defs = [s for s in symbols if s.kind == "function"]
        found = names(defs)
        for expected in ("AddInts", "HelperDouble", "MultiplyKR", "RegisterAndCall"):
            self.assertIn(expected, found)

    def test_comment_attached(self):
        symbols, _ = self.result
        add = next(s for s in symbols if s.name == "AddInts")
        self.assertIn("Add two integers", add.comment)

    def test_kr_params(self):
        symbols, _ = self.result
        kru = next(s for s in symbols if s.name == "MultiplyKR")
        self.assertEqual([p.name for p in kru.params], ["a", "b"])


class TestCParserFallback(unittest.TestCase):
    def test_fallback_definitions(self):
        symbols, _facts = parse_fallback(FIXTURES / "sample.c", f"{BASE}/sample.c", "fixtures", "C")
        found = names([s for s in symbols if s.kind == "function"])
        for expected in ("AddInts", "HelperDouble", "RegisterAndCall"):
            self.assertIn(expected, found)

    def test_fallback_header_facts(self):
        symbols, facts = parse_fallback(FIXTURES / "sample.h", f"{BASE}/sample.h", "fixtures", "C")
        self.assertIn("Point", facts.structs)
        self.assertIn("Colour", facts.enums)


class TestCppParser(unittest.TestCase):
    def test_methods_and_overloads(self):
        result = parse_with_tree_sitter(FIXTURES / "sample.cpp", f"{BASE}/sample.cpp", "fixtures", "C++")
        if result is None:
            self.skipTest("tree-sitter-cpp not installed; regex fallback is not expected to parse class bodies")
        symbols, _ = result
        found = names(symbols)
        self.assertIn("SetWidth", found)
        self.assertIn("GetWidth", found)
        self.assertEqual(found.count("Scale"), 2)


class TestAsmParser(unittest.TestCase):
    def test_cproc_and_proc(self):
        symbols, _facts = parse_asm_file(FIXTURES / "sample.asm", f"{BASE}/sample.asm", "fixtures")
        found = names(symbols)
        self.assertIn("AddWords", found)
        self.assertIn("HelperProc", found)
        add = next(s for s in symbols if s.name == "AddWords")
        self.assertEqual([p.name for p in add.params], ["wA", "wB"])
        self.assertIn("add two words", add.comment.lower())

    def test_local_label_not_a_symbol(self):
        symbols, _ = parse_asm_file(FIXTURES / "sample.asm", f"{BASE}/sample.asm", "fixtures")
        self.assertNotIn("AddDone", names(symbols))


class TestDispatcher(unittest.TestCase):
    def test_parse_c_file(self):
        symbols, facts = parse_c_file(FIXTURES / "sample.c", f"{BASE}/sample.c", BASE)
        self.assertTrue(symbols)
        self.assertIn(facts.parse_method, ("tree-sitter", "regex-fallback"))


if __name__ == "__main__":
    unittest.main()
