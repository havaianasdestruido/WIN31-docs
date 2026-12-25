---
title: "USERPRO.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/USERPRO.ASM in module WIN31/CORE/KERNEL, 1816 lines. Signature, definition, callers and call sites for USERPRO.ASM in the…"
keywords:
  - "USERPRO.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/userpro-asm-cac75c41"
sidebar_label: "USERPRO.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/USERPRO.ASM in module WIN31/CORE/KERNEL, 1816 lines. Signature, definition, callers and call sites for USERPRO.ASM in the\\u2026\",\"headline\":\"USERPRO.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"USERPRO.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/userpro-asm-cac75c41\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/userpro-asm-cac75c41\",\"name\":\"USERPRO.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/USERPRO.ASM

x86 assembly file WIN31/CORE/KERNEL/USERPRO.ASM in module WIN31/CORE/KERNEL, 1816 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1816 |
| Bytes | 35078 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 21 |
| Link to source | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) | 127 | asm proc | external (PUBLIC) |
| [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) | 175 | asm proc | external (PUBLIC) |
| [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) | 248 | asm proc | external (PUBLIC) |
| [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) | 287 | asm proc | external (PUBLIC) |
| [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) | 366 | asm proc | external (PUBLIC) |
| [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) | 468 | asm proc | external (PUBLIC) |
| [FindSection](/functions/win31-core-kernel/findsection-55749aee) | 587 | asm proc | external (PUBLIC) |
| [FindKey](/functions/win31-core-kernel/findkey-4b032370) | 616 | asm proc | external (PUBLIC) |
| [GetString](/functions/win31-core-kernel/getstring-e0ced38d) | 647 | asm proc | external (PUBLIC) |
| [BufferInit](/functions/win31-core-kernel/bufferinit-63aa0855) | 691 | asm label | external (global label) |
| [strlen](/functions/win31-core-kernel/strlen-a4115b89) | 941 | asm proc | external (PUBLIC) |
| [strcmpi](/functions/win31-core-kernel/strcmpi-79a493b9) | 970 | asm proc | external (PUBLIC) |
| [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) | 1069 | asm proc | external (PUBLIC) |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | 1350 | asm label | external (global label) |
| [GetPrivateProfileInt](/functions/win31-core-kernel/getprivateprofileint-a431afde) | 1396 | asm proc | external (PUBLIC) |
| [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) | 1447 | asm proc | external (PUBLIC) |
| [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) | 1498 | asm proc | external (PUBLIC) |
| [ForcePrivatePro](/functions/win31-core-kernel/forceprivatepro-a3197f4a) | 1534 | asm proc | external (PUBLIC) |
| [IGetWindowsDirectory](/functions/win31-core-kernel/igetwindowsdirectory-041e59b2) | 1635 | asm proc | external (PUBLIC) |
| [IGetSystemDirectory](/functions/win31-core-kernel/igetsystemdirectory-49afd0f5) | 1698 | asm proc | external (PUBLIC) |
| [SetUserPro](/functions/win31-core-kernel/setuserpro-d72af397) | 1776 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `ScanTo` | (StopAt) | 85 |
| `ScanBack` | (StopAt) | 91 |
