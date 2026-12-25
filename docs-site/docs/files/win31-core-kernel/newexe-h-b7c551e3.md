---
title: "NEWEXE.H (KERNEL)"
description: "C header file WIN31/CORE/KERNEL/NEWEXE.H in module WIN31/CORE/KERNEL, 380 lines. Signature, definition, callers and call sites for NEWEXE.H in the documented…"
keywords:
  - "NEWEXE.H"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/newexe-h-b7c551e3"
sidebar_label: "NEWEXE.H"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"C header file WIN31/CORE/KERNEL/NEWEXE.H in module WIN31/CORE/KERNEL, 380 lines. Signature, definition, callers and call sites for NEWEXE.H in the documented\\u2026\",\"headline\":\"NEWEXE.H (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"NEWEXE.H, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/newexe-h-b7c551e3\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/newexe-h-b7c551e3\",\"name\":\"NEWEXE.H\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/NEWEXE.H

C header file WIN31/CORE/KERNEL/NEWEXE.H in module WIN31/CORE/KERNEL, 380 lines.

| Property | Value |
| --- | --- |
| Language | C header |
| Lines | 380 |
| Bytes | 16019 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | n/a |
| Functions defined here | 0 |
| Link to source | [WIN31/CORE/KERNEL/NEWEXE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/NEWEXE.H) |

## Functions in this file

This file defines no function.

## Types declared here

| Name | Kind | Line | Members detected |
| --- | --- | --- | --- |
| [exe_hdr](/types/win31-core-kernel/exe-hdr-c970887e) | struct | 1 | 16 |
| [new_exe](/types/win31-core-kernel/new-exe-19440d36) | struct | 56 | 31 |
| [new_seg](/types/win31-core-kernel/new-seg-b162d5e5) | struct | 115 | 4 |
| [new_seg1](/types/win31-core-kernel/new-seg1-2178577d) | struct | 179 | 5 |
| [new_segdata](/types/win31-core-kernel/new-segdata-57eee969) | struct | 188 | 4 |
| [ns_union](/types/win31-core-kernel/ns-union-af302be4) | union | 227 | 4 |
| [ns_iter](/types/win31-core-kernel/ns-iter-923934e9) | struct | 229 | 3 |
| [ns_noniter](/types/win31-core-kernel/ns-noniter-2e360e4f) | struct | 235 | 1 |
| [new_rlcinfo](/types/win31-core-kernel/new-rlcinfo-089a4a70) | struct | 241 | 1 |
| [new_rlc](/types/win31-core-kernel/new-rlc-27bcbb8b) | struct | 246 | 8 |
| [nr_union](/types/win31-core-kernel/nr-union-4d05881e) | union | 252 | 5 |
| [nr_intref](/types/win31-core-kernel/nr-intref-133ff49d) | struct | 254 | 3 |
| [nr_import](/types/win31-core-kernel/nr-import-d5d6f577) | struct | 260 | 2 |
| [rsrc_string](/types/win31-core-kernel/rsrc-string-13d11a74) | struct | 267 | 2 |
| [rsrc_typeinfo](/types/win31-core-kernel/rsrc-typeinfo-4583faef) | struct | 309 | 3 |
| [rsrc_nameinfo](/types/win31-core-kernel/rsrc-nameinfo-1da21332) | struct | 320 | 6 |
| [new_rsrc](/types/win31-core-kernel/new-rsrc-b5fef6b9) | struct | 341 | 2 |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `E_MAGIC` | (x) | 57 |
| `E_CBLP` | (x) | 58 |
| `E_CP` | (x) | 59 |
| `E_CRLC` | (x) | 60 |
| `E_CPARHDR` | (x) | 61 |
| `E_MINALLOC` | (x) | 62 |
| `E_MAXALLOC` | (x) | 63 |
| `E_SS` | (x) | 64 |
| `E_SP` | (x) | 65 |
| `E_CSUM` | (x) | 66 |
| `E_IP` | (x) | 67 |
| `E_CS` | (x) | 68 |
| `E_LFARLC` | (x) | 69 |
| `E_OVNO` | (x) | 70 |
| `E_RES` | (x) | 71 |
| `E_LFANEW` | (x) | 72 |
| `NE_MAGIC` | (x) | 116 |
| `NE_VER` | (x) | 117 |
| `NE_REV` | (x) | 118 |
| `NE_ENTTAB` | (x) | 119 |
| `NE_CBENTTAB` | (x) | 120 |
| `NE_CRC` | (x) | 121 |
| `NE_FLAGS` | (x) | 122 |
| `NE_AUTODATA` | (x) | 123 |
| `NE_HEAP` | (x) | 124 |
| `NE_STACK` | (x) | 125 |
| `NE_CSIP` | (x) | 126 |
| `NE_SSSP` | (x) | 127 |
| `NE_CSEG` | (x) | 128 |
| `NE_CMOD` | (x) | 129 |
| `NE_CBNRESTAB` | (x) | 130 |
| `NE_SEGTAB` | (x) | 131 |
| `NE_RSRCTAB` | (x) | 132 |
| `NE_RESTAB` | (x) | 133 |
| `NE_MODTAB` | (x) | 134 |
| `NE_IMPTAB` | (x) | 135 |
| `NE_NRESTAB` | (x) | 136 |
| `NE_CMOVENT` | (x) | 137 |
| `NE_ALIGN` | (x) | 138 |
| `NE_RES` | (x) | 139 |
| `NE_EXETYPE` | (x) | 140 |
| `NE_USAGE` | (x) | 142 |
| `NE_PNEXTEXE` | (x) | 143 |
| `NE_PAUTODATA` | (x) | 144 |
| `NE_PFILEINFO` | (x) | 145 |
| `NE_MTE` | (x) | 148 |
| `NS_SECTOR` | (x) | 189 |
| `NS_CBSEG` | (x) | 190 |
| `NS_FLAGS` | (x) | 191 |
| `NS_MINALLOC` | (x) | 192 |
| `NR_STYPE` | (x) | 268 |
| `NR_FLAGS` | (x) | 269 |
| `NR_SOFF` | (x) | 270 |
| `NR_SEGNO` | (x) | 271 |
| `NR_RES` | (x) | 272 |
| `NR_ENTRY` | (x) | 273 |
| `NR_MOD` | (x) | 274 |
| `NR_PROC` | (x) | 275 |
| `RS_LEN` | (x) | 310 |
| `RS_STRING` | (x) | 311 |
| `RT_ID` | (x) | 321 |
| `RT_NRES` | (x) | 322 |
| `RT_PROC` | (x) | 323 |
| `RN_OFFSET` | (x) | 342 |
| `RN_LENGTH` | (x) | 343 |
| `RN_FLAGS` | (x) | 344 |
| `RN_ID` | (x) | 345 |
| `RN_HANDLE` | (x) | 346 |
| `RN_USAGE` | (x) | 347 |
| `RS_ALIGN` | (x) | 371 |
