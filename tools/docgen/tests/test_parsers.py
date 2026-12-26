"""Regression tests for the source parsers.

Run from the repository root with:
    PYTHONPATH=tools python -m unittest discover -s tools/docgen/tests -p 'test_*.py'

The fixtures are deliberately small, but exercise the legacy Microsoft C and MASM forms which
are common in this repository as well as modern C++ constructs.
"""
from __future__ import annotations

import os
import unittest

from docgen.config import load_config
from docgen.parse_asm import parse_asm_file
from docgen.parse_c import parse_c_file
from docgen.xref import build_xref


ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
FIXTURES = os.path.join("tools", "docgen", "tests", "fixtures")


class ParserFixtures(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cfg = load_config(os.path.join(ROOT, "docgen.yaml"))
        cls.cfg.use_libclang = False
        cls.c_symbols = []
        cls.files = []
        for name in ("sample.c", "legacy.c", "sample.cpp"):
            definitions, _prototypes, info, _view = parse_c_file(cls.cfg, os.path.join(FIXTURES, name))
            cls.c_symbols.extend(definitions)
            cls.files.append(info)
        cls.asm_symbols = []
        for name in ("sample.asm", "sample_gas.s", "sample_nasm.asm"):
            definitions, externals, info = parse_asm_file(cls.cfg, os.path.join(FIXTURES, name))
            cls.asm_symbols.extend(definitions + externals)
            cls.files.append(info)

    def c_symbol(self, name):
        return next(s for s in self.c_symbols if s.name == name)

    def test_modern_c_calls_and_address_taken(self):
        caller = self.c_symbol("call_add")
        self.assertEqual([x["name"] for x in caller.callee_tokens], ["add"])
        self.assertEqual(caller.indirect_calls, [{"expr": "operation", "line": 12}])
        self.assertEqual([(x["name"], x["line"]) for x in caller.addr_taken], [("add", 9)])
        # The comment and string contain not_a_call/add spellings, but no parser tokens.
        self.assertNotIn("not_a_call", caller.callee_names)

    def test_legacy_kr_and_inline_assembly(self):
        kr = self.c_symbol("FWordCp")
        self.assertEqual([(p.name, p.type) for p in kr.params], [("cp", "typeCP"), ("dcp", "typeCP")])
        self.assertTrue(kr.degraded)
        before = self.c_symbol("before")
        self.assertEqual(len(before.inline_asm), 1)
        self.assertEqual(before.inline_asm[0].referenced, ["ExternalHelper", "ExternalData"])
        self.assertEqual([x["name"] for x in before.inline_asm[0].references],
                         ["ExternalHelper", "ExternalData"])
        self.assertNotIn("mov", before.inline_asm[0].referenced)
        self.assertNotIn("ax", before.inline_asm[0].referenced)

    def test_cpp_classification_and_lambda_parent(self):
        widget = self.c_symbol("Widget")
        destructor = self.c_symbol("~Widget")
        method = self.c_symbol("method")
        self.assertEqual(widget.kind, "constructor")
        self.assertEqual(widget.qualified_name, "demo::Widget::Widget")
        self.assertEqual(destructor.kind, "destructor")
        self.assertEqual(method.kind, "method")
        self.assertEqual(method.qualified_name, "demo::Widget::method")
        apply = self.c_symbol("apply")
        self.assertEqual(len(apply.lambdas), 1)
        lambda_symbol = next(s for s in self.c_symbols if s.kind == "lambda")
        self.assertEqual(lambda_symbol.parent, apply.id)
        self.assertEqual(lambda_symbol.params[0].name, "item")
        self.assertEqual(apply.indirect_calls, [{"expr": "lambda", "line": 18}])
        self.assertEqual(apply.callee_tokens, [])

    def test_asm_dialects_and_declarations(self):
        masm = next(s for s in self.asm_symbols if s.name == "AddOne")
        self.assertEqual(masm.kind, "asm-procedure")
        self.assertEqual([(p.name, p.comment) for p in masm.params], [("AX", "AX = value to increment")])
        self.assertEqual([x["name"] for x in masm.callee_tokens], ["Helper"])
        helper = next(s for s in self.asm_symbols if s.name == "Helper")
        self.assertTrue(helper.external)
        info = next(f for f in self.files if f.path.endswith("sample.asm"))
        self.assertIn("ExternalData", [x["name"] for x in info.data_labels])
        self.assertNotIn("ExternalData", [s.name for s in self.asm_symbols if s.kind.startswith("asm-")])
        self.assertEqual(next(s for s in self.asm_symbols if s.name == "gas_add").kind, "asm-routine")
        self.assertEqual(next(s for s in self.asm_symbols if s.name == "nasm_add").kind, "asm-routine")

    def test_xref_separates_direct_indirect_and_inline_uses(self):
        symbols = self.c_symbols + self.asm_symbols
        xref = build_xref(symbols, self.files)
        add = self.c_symbol("add")
        add_uses = xref["uses_by_target"].get(add.id, [])
        self.assertEqual({(u["caller_name"], u["use_type"]) for u in add_uses},
                         {("call_add", "direct call"), ("call_add", "address taken")})
        self.assertTrue(all(u["confidence"] == "confirmed" for u in add_uses))
        helper = next(s for s in self.asm_symbols if s.name == "Helper")
        helper_uses = xref["uses_by_target"].get(helper.id, [])
        self.assertEqual([(u["caller_name"], u["use_type"]) for u in helper_uses],
                         [("AddOne", "direct call")])
        self.assertEqual(xref["stats"]["indirect_calls"], 2)
        self.assertFalse(any(u["name"] == "operation" for u in xref["unresolved"]))


if __name__ == "__main__":
    unittest.main()
