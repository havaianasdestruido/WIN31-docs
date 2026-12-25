"""Tests for cross references and the validator."""

from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from docgen import validate, xref  # noqa: E402

FIXTURES = os.path.join(os.path.dirname(__file__), "fixtures")


def _symbols():
    return [
        {"id": "a1", "name": "Alpha", "file": "one.c", "kind": "function", "module": "one",
         "start_line": 1, "end_line": 10},
        {"id": "b1", "name": "Beta", "file": "two.c", "kind": "function", "module": "two",
         "start_line": 1, "end_line": 10},
        {"id": "c1", "name": "Beta", "file": "three.c", "kind": "function", "module": "three",
         "start_line": 1, "end_line": 10},
    ]


def test_resolution_prefers_same_file():
    table = xref.build_symbol_table(_symbols(), [])
    target, resolution = table.resolve("Beta", "two.c")
    assert target == "b1" and resolution == "exact"


def test_ambiguous_resolution_is_flagged():
    table = xref.build_symbol_table(_symbols(), [])
    target, resolution = table.resolve("Beta", "elsewhere.c")
    assert resolution == "ambiguous"


def test_confirmed_call_and_possible_virtual_call():
    table = xref.build_symbol_table(_symbols(), [])
    caller = {"id": "d1", "name": "Delta", "file": "two.c", "kind": "function",
              "module": "two", "start_line": 1, "end_line": 10}
    text = "void Delta()\n{\n    Alpha();\n    obj.Beta();\n}\n"
    edges = xref.scan_c_file(text, "two.c", [caller], table)
    kinds = {(e.target_id, e.confidence, e.use_type) for e in edges}
    assert ("a1", "confirmed", "call") in kinds
    assert ("b1", "possible", "virtual-call") in kinds


def test_address_taken_edge():
    table = xref.build_symbol_table(_symbols(), [])
    text = "void f()\n{\n    lpfn = &Alpha;\n}\n"
    edges = xref.scan_c_file(text, "two.c", [_symbols()[1]], table)
    assert any(e.use_type == "address-taken" and e.confidence == "confirmed" for e in edges)


def test_snippet_verification_accepts_matching_window():
    class Cfg:
        root = FIXTURES
        usage_context_lines = 2

    source = open(os.path.join(FIXTURES, "sample.c"), encoding="utf-8").read().split("\n")
    line = 33
    block = source[line - 3:line + 2]
    assert validate._verify_snippet(Cfg(), "sample.c", line, block) is None


def test_snippet_verification_rejects_wrong_text():
    class Cfg:
        root = FIXTURES
        usage_context_lines = 2

    source = open(os.path.join(FIXTURES, "sample.c"), encoding="utf-8").read().split("\n")
    line = 33
    block = list(source[line - 3:line + 2])
    block[2] = "not the source line"
    problem = validate._verify_snippet(Cfg(), "sample.c", line, block)
    assert problem and "mismatch" in problem


def test_fence_balance_check():
    assert validate._check_fences("```c\ncode\n```\n", "p.md") == []
    assert validate._check_fences("```c\ncode\n", "p.md")
