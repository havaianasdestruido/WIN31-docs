---
title: "DOSINIT.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/DOSINIT.ASM in module WIN31/CORE/KERNEL, 1326 lines. Signature, definition, callers and call sites for DOSINIT.ASM in the…"
keywords:
  - "DOSINIT.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/dosinit-asm-a5f87ac1"
sidebar_label: "DOSINIT.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/DOSINIT.ASM in module WIN31/CORE/KERNEL, 1326 lines. Signature, definition, callers and call sites for DOSINIT.ASM in the\\u2026\",\"headline\":\"DOSINIT.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DOSINIT.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/dosinit-asm-a5f87ac1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/dosinit-asm-a5f87ac1\",\"name\":\"DOSINIT.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/DOSINIT.ASM

x86 assembly file WIN31/CORE/KERNEL/DOSINIT.ASM in module WIN31/CORE/KERNEL, 1326 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1326 |
| Bytes | 31726 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 9 |
| Link to source | [WIN31/CORE/KERNEL/DOSINIT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DOSINIT.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [InitFwdRef](/functions/win31-core-kernel/initfwdref-4dd6029d) | 226 | asm proc | external (PUBLIC) |
| [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) | 567 | asm proc | external (PUBLIC) |
| [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) | 825 | asm proc | external (PUBLIC) |
| [GetFileSize](/functions/win31-core-kernel/getfilesize-8016d069) | 893 | asm proc | external (PUBLIC) |
| [GetFileSize1](/functions/win31-core-kernel/getfilesize1-96e238a8) | 933 | asm proc | external (PUBLIC) |
| [AddParaToBase](/functions/win31-core-kernel/addparatobase-c8f92cd9) | 1095 | asm proc | internal |
| [GrowSFTToMax](/functions/win31-core-kernel/growsfttomax-cefc2c99) | 1135 | asm proc | external (PUBLIC) |
| [SetSelectorBaseLim64k](/functions/win31-core-kernel/setselectorbaselim64k-cf0af137) | 1265 | asm proc | internal |
| [GetSelectorSegment](/functions/win31-core-kernel/getselectorsegment-fd24290a) | 1302 | asm proc | internal |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `SaveVec` | (vec) | 144 |
