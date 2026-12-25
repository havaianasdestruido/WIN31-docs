---
title: "PROTECT.INC (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/PROTECT.INC in module WIN31/CORE/KERNEL, 173 lines. Signature, definition, callers and call sites for PROTECT.INC in the…"
keywords:
  - "PROTECT.INC"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/protect-inc-7836a525"
sidebar_label: "PROTECT.INC"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/PROTECT.INC in module WIN31/CORE/KERNEL, 173 lines. Signature, definition, callers and call sites for PROTECT.INC in the\\u2026\",\"headline\":\"PROTECT.INC (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PROTECT.INC, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/protect-inc-7836a525\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/protect-inc-7836a525\",\"name\":\"PROTECT.INC\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/PROTECT.INC

x86 assembly file WIN31/CORE/KERNEL/PROTECT.INC in module WIN31/CORE/KERNEL, 173 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 173 |
| Bytes | 2888 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm |
| Functions defined here | 0 |
| Link to source | [WIN31/CORE/KERNEL/PROTECT.INC](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/PROTECT.INC) |

## Functions in this file

This file defines no function.

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `DPMICALL` | (func) | 1 |
| `GENTER32` | () | 60 |
| `GLEAVE32` | () | 70 |
| `Sel_To_Handle` | (xsel) | 93 |
| `Handle_To_Sel` | (xsel) | 100 |
| `StoH` | (sel) | 107 |
| `HtoS` | (h) | 114 |
| `Limit_To_Selectors` | (reg) | 122 |
| `Sel_To_Handle` | (xsel) | 135 |
| `Handle_To_Sel` | (xsel) | 145 |
| `StoH` | (sel) | 155 |
| `HtoS` | (h) | 162 |
| `IsFixed` | (xh) | 169 |
