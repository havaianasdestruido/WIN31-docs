---
title: "LDCACHE.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDCACHE.ASM in module WIN31/CORE/KERNEL, 381 lines. Signature, definition, callers and call sites for LDCACHE.ASM in the…"
keywords:
  - "LDCACHE.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ldcache-asm-499f8747"
sidebar_label: "LDCACHE.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDCACHE.ASM in module WIN31/CORE/KERNEL, 381 lines. Signature, definition, callers and call sites for LDCACHE.ASM in the\\u2026\",\"headline\":\"LDCACHE.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDCACHE.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldcache-asm-499f8747\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ldcache-asm-499f8747\",\"name\":\"LDCACHE.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDCACHE.ASM

x86 assembly file WIN31/CORE/KERNEL/LDCACHE.ASM in module WIN31/CORE/KERNEL, 381 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 381 |
| Bytes | 8363 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 5 |
| Link to source | [WIN31/CORE/KERNEL/LDCACHE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDCACHE.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [FarGetCachedFileHandle](/functions/win31-core-kernel/fargetcachedfilehandle-b019c229) | 69 | asm proc | external (PUBLIC) |
| [GetCachedFileHandle](/functions/win31-core-kernel/getcachedfilehandle-ace6e53c) | 78 | asm proc | external (PUBLIC) |
| [CloseCachedFileHandle](/functions/win31-core-kernel/closecachedfilehandle-d089e38b) | 225 | asm proc | external (PUBLIC) |
| [FlushCachedFileHandle](/functions/win31-core-kernel/flushcachedfilehandle-29b20da6) | 267 | asm proc | external (PUBLIC) |
| [CloseCachedFiles](/functions/win31-core-kernel/closecachedfiles-4a043da1) | 348 | asm proc | external (PUBLIC) |
