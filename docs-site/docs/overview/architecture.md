---
title: "Windows 3.1 Source architecture overview"
description: "How the tree is organised: top-level areas, modules and the call relationships the pipeline measured between them. Signature, definition, callers and call…"
keywords:
  - "Windows 3.1 Source"
  - "architecture"
  - "module map"
  - "call graph"
slug: "/overview/architecture"
sidebar_label: "Architecture"
sidebar_position: 2
kind: "overview"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"How the tree is organised: top-level areas, modules and the call relationships the pipeline measured between them. Signature, definition, callers and call\\u2026\",\"headline\":\"Windows 3.1 Source architecture overview\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Windows 3.1 Source, architecture, module map, call graph\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/overview/architecture\"}]"}} />
</Head>

# Windows 3.1 Source architecture overview

How the tree is organised: top-level areas, modules and the call relationships the pipeline measured between them.

## Top-level areas

| Area | Lines | Functions |
| --- | --- | --- |
| [WIN31](/modules/win31) | 74464 | 950 |

## Module call graph

Edges are calls the pipeline resolved between functions in different modules. Only the 40 strongest relationships are drawn so the diagram stays readable; the full edge list is in `tools/docgen/state/references.json`.

```mermaid
graph LR
```

## Largest modules

| Module | Functions | Files |
| --- | --- | --- |
| [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 944 | 77 |
| [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 6 | 1 |
