---
title: "SWAP.C (SWAPPRO)"
description: "C file WIN31/CORE/KERNEL/SWAPPRO/SWAP.C in module WIN31/CORE/KERNEL/SWAPPRO, 758 lines. Signature, definition, callers and call sites for SWAP.C in the…"
keywords:
  - "SWAP.C"
  - "WIN31/CORE/KERNEL/SWAPPRO"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel-swappro/swap-c-423ea220"
sidebar_label: "SWAP.C"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"C file WIN31/CORE/KERNEL/SWAPPRO/SWAP.C in module WIN31/CORE/KERNEL/SWAPPRO, 758 lines. Signature, definition, callers and call sites for SWAP.C in the\\u2026\",\"headline\":\"SWAP.C (SWAPPRO)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SWAP.C, WIN31/CORE/KERNEL/SWAPPRO, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel-swappro/swap-c-423ea220\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel-swappro\",\"name\":\"WIN31/CORE/KERNEL/SWAPPRO\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel-swappro/swap-c-423ea220\",\"name\":\"SWAP.C\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/SWAPPRO/SWAP.C

C file WIN31/CORE/KERNEL/SWAPPRO/SWAP.C in module WIN31/CORE/KERNEL/SWAPPRO, 758 lines.

| Property | Value |
| --- | --- |
| Language | C |
| Lines | 758 |
| Bytes | 18588 |
| Module | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) |
| Dialect | n/a |
| Functions defined here | 6 |
| Link to source | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SWAPPRO/SWAP.C) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [main](/functions/win31-core-kernel-swappro/main-d05fe4a9) | 158 | function | externally visible by default |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | 298 | function | externally visible by default |
| [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) | 471 | function | externally visible by default |
| [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) | 496 | function | externally visible by default |
| [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) | 571 | function | externally visible by default |
| [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) | 736 | function | externally visible by default |

## Types declared here

| Name | Kind | Line | Members detected |
| --- | --- | --- | --- |
| [mapdef](/types/win31-core-kernel-swappro/mapdef-ffc16d53) | struct | 34 | 9 |
| [mapend](/types/win31-core-kernel-swappro/mapend-7c58d498) | struct | 53 | 3 |
| [segdef](/types/win31-core-kernel-swappro/segdef-b3cf1d0d) | struct | 60 | 12 |
| [symdef](/types/win31-core-kernel-swappro/symdef-69a6806d) | struct | 80 | 2 |
| [tagMODSEG](/types/win31-core-kernel-swappro/tagmodseg-e8d6d8b7) | struct | 91 | 2 |

## Globals declared here

| Name | Line | Declaration |
| --- | --- | --- |
| `curpath_buffer` | 113 | char curpath_buffer[65]; |
| `path_buffer` | 114 | char path_buffer[132]; |
| `num_paths` | 117 | int  num_paths = 0; |
| `nNumArgs` | 118 | int nNumArgs; |
| `bModule` | 122 | BOOL bModule = FALSE; |
| `bSymPath` | 123 | BOOL bSymPath = FALSE; |
| `num_mods` | 125 | int  num_mods = 0; |

## Declarations without a definition in this file

These are prototypes (or extern declarations). Where the definition lives in the same tree, the name links to its page; otherwise the entry is marked **external**.

| Name | Status | Line |
| --- | --- | --- |
| [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) | defined in tree | 29 |
| [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) | defined in tree | 30 |
| [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) | defined in tree | 31 |
| [htoa](/functions/win31-core-kernel/htoa-330be51d) | defined in tree | 32 |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | defined in tree | 33 |
| [main](/functions/win31-core-kernel/main-b760ebd1) | defined in tree | 133 |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | defined in tree | 298 |
| [FModuleMatch](/functions/win31-core-kernel-swappro/fmodulematch-755fdca3) | defined in tree | 463 |
| [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) | defined in tree | 496 |
| [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) | defined in tree | 571 |
| [htoa](/functions/win31-core-kernel/htoa-330be51d) | defined in tree | 736 |
