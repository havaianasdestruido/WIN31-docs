---
title: "LDSEG.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDSEG.ASM in module WIN31/CORE/KERNEL, 1630 lines. Signature, definition, callers and call sites for LDSEG.ASM in the…"
keywords:
  - "LDSEG.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldseg-asm-2629933a"
sidebar_label: "LDSEG.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDSEG.ASM in module WIN31/CORE/KERNEL, 1630 lines. Signature, definition, callers and call sites for LDSEG.ASM in the\\u2026\",\"headline\":\"LDSEG.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDSEG.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldseg-asm-2629933a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldseg-asm-2629933a\",\"name\":\"LDSEG.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDSEG.ASM

x86 assembly file WIN31/CORE/KERNEL/LDSEG.ASM in module WIN31/CORE/KERNEL, 1630 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1630 |
| Bytes | 33991 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 7 |
| Link to source | [WIN31/CORE/KERNEL/LDSEG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSEG.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) | 139 | asm proc | external (PUBLIC) |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | 263 | asm proc | external (PUBLIC) |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | 691 | asm proc | external (PUBLIC) |
| [badsegread](/functions/win31-core-kernel/badsegread-8c681e4e) | 1022 | asm label | external (global label) |
| [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) | 1079 | asm proc | external (PUBLIC) |
| [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) | 1206 | asm proc | external (PUBLIC) |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | 1405 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `GETSEGLEN` | (segval) | 624 |
