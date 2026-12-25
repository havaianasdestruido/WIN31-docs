---
title: "3GMEM.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/3GMEM.ASM in module WIN31/CORE/KERNEL, 1271 lines. Signature, definition, callers and call sites for 3GMEM.ASM in the…"
keywords:
  - "3GMEM.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/3gmem-asm-533ef818"
sidebar_label: "3GMEM.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/3GMEM.ASM in module WIN31/CORE/KERNEL, 1271 lines. Signature, definition, callers and call sites for 3GMEM.ASM in the\\u2026\",\"headline\":\"3GMEM.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"3GMEM.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3gmem-asm-533ef818\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/3gmem-asm-533ef818\",\"name\":\"3GMEM.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/3GMEM.ASM

x86 assembly file WIN31/CORE/KERNEL/3GMEM.ASM in module WIN31/CORE/KERNEL, 1271 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1271 |
| Bytes | 30873 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 11 |
| Link to source | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [galign](/functions/win31-core-kernel/galign-950da30e) | 107 | asm proc | external (PUBLIC) |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | 176 | asm proc | external (PUBLIC) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | 306 | asm proc | external (PUBLIC) |
| [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) | 753 | asm proc | external (PUBLIC) |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | 837 | asm proc | external (PUBLIC) |
| [gfree](/functions/win31-core-kernel/gfree-2846433f) | 946 | asm proc | external (PUBLIC) |
| [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) | 959 | asm label | external (global label) |
| [free_object](/functions/win31-core-kernel/free-object-bcc1b142) | 1000 | asm proc | external (PUBLIC) |
| [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) | 1122 | asm proc | external (PUBLIC) |
| [glock](/functions/win31-core-kernel/glock-66f3f12e) | 1209 | asm proc | external (PUBLIC) |
| [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) | 1250 | asm proc | external (PUBLIC) |
