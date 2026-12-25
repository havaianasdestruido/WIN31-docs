---
title: "ERROR.C (KERNEL)"
description: "C file WIN31/CORE/KERNEL/ERROR.C in module WIN31/CORE/KERNEL, 405 lines. Signature, definition, callers and call sites for ERROR.C in the documented Windows…"
keywords:
  - "ERROR.C"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/error-c-1b6e33b9"
sidebar_label: "ERROR.C"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"C file WIN31/CORE/KERNEL/ERROR.C in module WIN31/CORE/KERNEL, 405 lines. Signature, definition, callers and call sites for ERROR.C in the documented Windows\\u2026\",\"headline\":\"ERROR.C (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ERROR.C, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/error-c-1b6e33b9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/error-c-1b6e33b9\",\"name\":\"ERROR.C\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/ERROR.C

C file WIN31/CORE/KERNEL/ERROR.C in module WIN31/CORE/KERNEL, 405 lines.

| Property | Value |
| --- | --- |
| Language | C |
| Lines | 405 |
| Bytes | 10725 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | n/a |
| Functions defined here | 8 |
| Link to source | [WIN31/CORE/KERNEL/ERROR.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ERROR.C) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) | 93 | function | externally visible by default |
| [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) | 125 | function | externally visible by default |
| [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) | 197 | function | externally visible by default |
| [IGetWinDebugInfo](/functions/win31-core-kernel/igetwindebuginfo-67a26547) | 295 | function | external (WINAPI/_pascal) |
| [ISetWinDebugInfo](/functions/win31-core-kernel/isetwindebuginfo-8a3317fa) | 317 | function | external (WINAPI/_pascal) |
| [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) | 350 | function | externally visible by default |
| [GetWinDebugInfo](/functions/win31-core-kernel/getwindebuginfo-f7fd128c) | 395 | function | external (WINAPI/_pascal) |
| [SetWinDebugInfo](/functions/win31-core-kernel/setwindebuginfo-5066e9bd) | 400 | function | external (WINAPI/_pascal) |

## Types declared here

| Name | Kind | Line | Members detected |
| --- | --- | --- | --- |
| [TYPEMAP](/types/win31-core-kernel/typemap-b91c697b) | struct | 29 | 3 |
| [DOPARAMS](/types/win31-core-kernel/doparams-af94e48b) | struct | 115 | 3 |

## Globals declared here

| Name | Line | Declaration |
| --- | --- | --- |
| `DebugOptions` | 27 | UINT DebugOptions = 0; |
| `DebugFilter` | 28 | UINT DebugFilter = 0; |
| `szParam` | 41 | static char CODESEG szParam[] = "         "; |
| `szD16` | 42 | static char CODESEG szD16[] = "                      "; |
| `szD32` | 43 | static char CODESEG szD32[] = "                       "; |
| `szX16` | 44 | static char CODESEG szX16[] = "                         "; |
| `szX32` | 45 | static char CODESEG szX32[] = "                          "; |
| `szLP` | 46 | static char CODESEG szLP[]  = "                               "; |
| `allocTask` | 287 | extern HTASK allocTask; |
| `allocCount` | 288 | extern DWORD allocCount; |
| `allocBreak` | 289 | extern DWORD allocBreak; |
| `allocModName` | 290 | extern char  allocModName[8]; |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `SELECTOROF` | (lp) | 20 |
| `OFFSETOF` | (lp) | 21 |
| `MAKELONG` | (a, b) | 22 |
| `MAKELP` | (sel, off) | 23 |
| `DEFMAP` | (err, type, fmt) | 48 |

## Declarations without a definition in this file

These are prototypes (or extern declarations). Where the definition lives in the same tree, the name links to its page; otherwise the entry is marked **external**.

| Name | Status | Line |
| --- | --- | --- |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | defined in tree | 10 |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | defined in tree | 11 |
| [DebugLogParamError](/functions/win31-core-kernel/debuglogparamerror-badc04a2) | defined in tree | 13 |
| [DebugLogError](/functions/win31-core-kernel/debuglogerror-f449216e) | defined in tree | 14 |
| [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) | defined in tree | 15 |
| [FarGetOwner](/functions/win31-core-kernel/fargetowner-4731950f) | defined in tree | 16 |
| [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) | defined in tree | 292 |
| [GetTaskModNamePtr](/functions/win31-core-kernel/gettaskmodnameptr-282c08a0) | defined in tree | 293 |
