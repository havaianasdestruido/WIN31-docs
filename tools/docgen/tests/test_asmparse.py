"""Tests for the assembly parser."""

from __future__ import annotations

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

from docgen import asmparse, discovery  # noqa: E402

FIXTURES = os.path.join(os.path.dirname(__file__), "fixtures")


def _load(name: str) -> str:
    with open(os.path.join(FIXTURES, name), "r", encoding="utf-8") as fh:
        return fh.read()


def test_cproc_procedure_with_parameters():
    result = asmparse.parse_asm(_load("sample.asm"), "masm-win")
    names = {p.name: p for p in result.procs}
    assert "SampleInit" in names
    proc = names["SampleInit"]
    assert "PUBLIC" in proc.attrs and "FAR" in proc.attrs
    assert proc.registers == ["ds", "si", "di"]
    params = [p for p in proc.params if not p.get("local")]
    assert [(p["type"], p["name"]) for p in params] == [("WORD", "wSize")]
    locals_ = [p["name"] for p in proc.params if p.get("local")]
    assert locals_ == ["wCount"]
    assert proc.comment.startswith("Initialises the fixture table")


def test_masm_proc_and_local_labels():
    result = asmparse.parse_asm(_load("sample.asm"), "masm-win")
    names = {p.name for p in result.procs}
    assert {"SampleInit", "SampleLookup"} <= names
    local_labels = {l["name"] for l in result.labels if l["kind"] == "local"}
    assert {"init_done", "SampleExit"} <= local_labels
    assert "SampleEntry" in result.exports


def test_calls_are_recorded_with_lines():
    result = asmparse.parse_asm(_load("sample.asm"), "masm-win")
    by_name = {p.name: p for p in result.procs}
    targets = {c["target"] for c in by_name["SampleLookup"].calls}
    assert "SampleInit" in targets
    init_calls = by_name["SampleInit"].calls
    assert any(c["target"] == "LocalAlloc" and c["kind"] == "call" for c in init_calls)
    assert any(c["target"] == "init_done" and c["kind"] == "jump" for c in init_calls)


def test_imports_are_collected():
    result = asmparse.parse_asm(_load("sample.asm"), "masm-win")
    imported = {i["name"] for i in result.imports}
    assert {"pAtomTable", "LocalAlloc", "LocalFree"} <= imported


def test_gas_dialect_labels_are_global():
    text = "\t.globl _PaintBox\n_PaintBox:\n\tmove\tA0,A1\n\tret\n"
    assert discovery.detect_asm_dialect(text) == "gas-att"
    result = asmparse.parse_asm(text, "gas-att")
    assert "_PaintBox" in result.exports
    assert any(l["name"] == "_PaintBox" and l["kind"] == "global" for l in result.labels)


def test_dialect_detection_prefers_strongest_signature():
    assert discovery.detect_asm_dialect("cProc Foo,<PUBLIC,FAR>\ncBegin\ncEnd\n") == "masm-win"
    assert discovery.detect_asm_dialect("        global _start\nsection .text\n") == "nasm"
