---
title: "Method, provenance and limitations"
description: "How every page is produced, which statements are inferred, and what the pipeline cannot see. Signature, definition, callers and call sites for methodology in…"
keywords:
  - "Windows 3.1 Source"
  - "methodology"
  - "provenance"
  - "limitations"
slug: "/overview/methodology"
sidebar_label: "Method and limitations"
sidebar_position: 5
kind: "overview"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"How every page is produced, which statements are inferred, and what the pipeline cannot see. Signature, definition, callers and call sites for methodology in\\u2026\",\"headline\":\"Method, provenance and limitations\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Windows 3.1 Source, methodology, provenance, limitations\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/overview/methodology\"}]"}} />
</Head>

# Method, provenance and limitations

How every page is produced, which statements are inferred, and what the pipeline cannot see.

## Pipeline phases

- **Discovery**: every `.c .h .cc .cpp .cxx .hpp .hh .hxx .inl .ipp .s .S .asm .a .inc` file is inventoried, its assembler dialect guessed and its toolchain noted.
- **Parsing**: C/C++ goes through tree-sitter *and* a brace-first scanner that understands K&R definitions and 16-bit keywords; assembly goes through a dialect-aware scanner.
- **Cross references**: calls, tail calls, imports, address-taken references and indirect dispatch, each classified confirmed or possible.
- **Descriptions**: generated from the body, the comments, the parameters and the call graph, stored keyed by symbol id and source hash.
- **Pages**: one page per function, plus file, module and type pages and the indexes.
- **Validation**: independent function counts, snippet verification against the source, uniqueness of titles, descriptions and slugs, and link checking.

## What the labels mean

| Label | Meaning |
| --- | --- |
| from source comment | The text comes from a comment that ships with the source. |
| curated | A hand-written entry in `tools/docgen/descriptions/curated.json`, written against the code. |
| **Inferred** | Derived by static analysis. The facts are observable in the code, but the wording is the pipeline's. |
| confirmed reference | The name appears as the direct callee of a call, jump or import. |
| possible reference | Indirect dispatch: a virtual call or a call through a pointer, matched by name only. |

## Known limitations

- Function pointers resolved at run time cannot be followed; those call sites appear only as address-taken references.
- Conditional compilation is recorded but not evaluated: a function inside an inactive `#ifdef` branch still gets a page, marked with its condition.
- Assembly analysis is structural: registers and stack effect are counted, not simulated, so data flow is not reconstructed.
- Symbols imported from libraries outside the tree (the Windows SDK, the C run time) are reported as external.
- Duplicate names across modules (a common pattern here, for example many static `MyAlloc` helpers) are resolved to the same-file definition when one exists; otherwise the edge is marked ambiguous.
