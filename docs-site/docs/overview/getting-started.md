---
title: "Getting started with the Windows 3.1 Source source"
description: "Orientation for a new reader: what the areas do, where to start reading, and how to use this reference. Signature, definition, callers and call sites for…"
keywords:
  - "Windows 3.1 Source"
  - "getting started"
  - "orientation"
slug: "/overview/getting-started"
sidebar_label: "Getting started"
sidebar_position: 3
kind: "overview"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Orientation for a new reader: what the areas do, where to start reading, and how to use this reference. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"Getting started with the Windows 3.1 Source source\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Windows 3.1 Source, getting started, orientation\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/overview/getting-started\"}]"}} />
</Head>

# Getting started with the Windows 3.1 Source source

Orientation for a new reader: what the areas do, where to start reading, and how to use this reference.

## The areas at a glance

| Area | What the source contains | Files |
| --- | --- | --- |
| [WIN31](/modules/win31) | Windows 3.1 itself: kernel, USER, GDI, shell, drivers, SDK, apps and the 386 enhanced-mode VxDs. | 96 |

## How to read a function page

- The **Metadata** table gives the language, the file and line range with a link to the original source at the documented commit, the module and the build conditions.
- **Signature** and **Full definition** are extracted verbatim from disk.
- **Description** shows the comment that ships with the source when there is one; anything derived by the pipeline is labelled **Inferred**.
- **Used by** lists every reference the pipeline found, with use type and confidence. An empty table never proves dead code.
- **Usage examples** show the call site with five lines of context and the exact file and line at the top of the block.
- **Calls** lists the callees, and **Related functions** links the rest of the file.

## Suggested reading order

- [WIN31/CORE/KERNEL](/modules/win31-core-kernel) — 950 functions
