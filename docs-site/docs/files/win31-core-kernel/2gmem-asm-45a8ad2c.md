---
title: "2GMEM.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/2GMEM.ASM in module WIN31/CORE/KERNEL, 1254 lines. Signature, definition, callers and call sites for 2GMEM.ASM in the…"
keywords:
  - "2GMEM.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/2gmem-asm-45a8ad2c"
sidebar_label: "2GMEM.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/2GMEM.ASM in module WIN31/CORE/KERNEL, 1254 lines. Signature, definition, callers and call sites for 2GMEM.ASM in the\\u2026\",\"headline\":\"2GMEM.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"2GMEM.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2gmem-asm-45a8ad2c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/2gmem-asm-45a8ad2c\",\"name\":\"2GMEM.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/2GMEM.ASM

x86 assembly file WIN31/CORE/KERNEL/2GMEM.ASM in module WIN31/CORE/KERNEL, 1254 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1254 |
| Bytes | 29796 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 10 |
| Link to source | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [galign](/functions/win31-core-kernel/galign-811a11f1) | 98 | asm proc | external (PUBLIC) |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | 159 | asm proc | external (PUBLIC) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | 296 | asm proc | external (PUBLIC) |
| [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) | 754 | asm proc | external (PUBLIC) |
| [ragrow](/functions/win31-core-kernel/ragrow-d004a345) | 867 | asm proc | external (PUBLIC) |
| [gfree](/functions/win31-core-kernel/gfree-831df788) | 954 | asm proc | external (PUBLIC) |
| [free_object](/functions/win31-core-kernel/free-object-41200a70) | 1004 | asm proc | external (PUBLIC) |
| [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) | 1095 | asm proc | external (PUBLIC) |
| [glock](/functions/win31-core-kernel/glock-64c935d4) | 1192 | asm proc | external (PUBLIC) |
| [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) | 1233 | asm proc | external (PUBLIC) |
