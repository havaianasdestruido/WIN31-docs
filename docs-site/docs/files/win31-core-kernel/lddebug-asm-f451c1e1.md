---
title: "LDDEBUG.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LDDEBUG.ASM in module WIN31/CORE/KERNEL, 1980 lines. Signature, definition, callers and call sites for LDDEBUG.ASM in the…"
keywords:
  - "LDDEBUG.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/lddebug-asm-f451c1e1"
sidebar_label: "LDDEBUG.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LDDEBUG.ASM in module WIN31/CORE/KERNEL, 1980 lines. Signature, definition, callers and call sites for LDDEBUG.ASM in the\\u2026\",\"headline\":\"LDDEBUG.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDDEBUG.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/lddebug-asm-f451c1e1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/lddebug-asm-f451c1e1\",\"name\":\"LDDEBUG.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LDDEBUG.ASM

x86 assembly file WIN31/CORE/KERNEL/LDDEBUG.ASM in module WIN31/CORE/KERNEL, 1980 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1980 |
| Bytes | 41713 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm |
| Functions defined here | 29 |
| Link to source | [WIN31/CORE/KERNEL/LDDEBUG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDDEBUG.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [DebugInit](/functions/win31-core-kernel/debuginit-213679f5) | 97 | asm proc | external (PUBLIC) |
| [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) | 132 | asm proc | external (PUBLIC) |
| [DebugSysReq](/functions/win31-core-kernel/debugsysreq-fb18754b) | 182 | asm proc | external (PUBLIC) |
| [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) | 229 | asm proc | external (PUBLIC) |
| [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) | 364 | asm proc | external (PUBLIC) |
| [Get_Register](/functions/win31-core-kernel/get-register-90848544) | 485 | asm proc | internal |
| [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) | 582 | asm proc | internal |
| [Show_Near_Label](/functions/win31-core-kernel/show-near-label-8c64d5f2) | 621 | asm proc | internal |
| [Show_String](/functions/win31-core-kernel/show-string-858f10c9) | 652 | asm proc | internal |
| [CVWBreak](/functions/win31-core-kernel/cvwbreak-57c827ff) | 716 | asm proc | external (PUBLIC) |
| [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) | 818 | asm proc | external (PUBLIC) |
| [DebugMovedSegment](/functions/win31-core-kernel/debugmovedsegment-b1a379e5) | 875 | asm proc | external (PUBLIC) |
| [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) | 910 | asm proc | external (PUBLIC) |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | 959 | asm proc | external (PUBLIC) |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | 1153 | asm proc | external (PUBLIC) |
| [DebugRead](/functions/win31-core-kernel/debugread-f9b4c84e) | 1188 | asm proc | external (PUBLIC) |
| [DebugSwitchOut](/functions/win31-core-kernel/debugswitchout-c49c7659) | 1363 | asm proc | external (PUBLIC) |
| [DebugSwitchIn](/functions/win31-core-kernel/debugswitchin-9301aaff) | 1404 | asm proc | external (PUBLIC) |
| [DebugExitCall](/functions/win31-core-kernel/debugexitcall-c5aa220c) | 1444 | asm proc | external (PUBLIC) |
| [FarDebugDelModule](/functions/win31-core-kernel/fardebugdelmodule-7a02ac51) | 1480 | asm proc | external (PUBLIC) |
| [DebugLogError](/functions/win31-core-kernel/debuglogerror-f449216e) | 1499 | asm proc | external (PUBLIC) |
| [DebugLogParamError](/functions/win31-core-kernel/debuglogparamerror-badc04a2) | 1527 | asm proc | external (PUBLIC) |
| [MyFarDebugCall](/functions/win31-core-kernel/myfardebugcall-a9d85aad) | 1556 | asm proc | external (PUBLIC) |
| [MyDebugCall](/functions/win31-core-kernel/mydebugcall-c13ae51a) | 1562 | asm proc | external (PUBLIC) |
| [hex](/functions/win31-core-kernel/hex-a0a352bc) | 1707 | asm proc | internal |
| [pdref_norip](/functions/win31-core-kernel/pdref-norip-3f978b19) | 1775 | asm proc | external (PUBLIC) |
| [xhandle_norip](/functions/win31-core-kernel/xhandle-norip-9b97361a) | 1894 | asm proc | external (PUBLIC) |
| [xhandle_norip](/functions/win31-core-kernel/xhandle-norip-7e73522e) | 1932 | asm proc | external (PUBLIC) |
| [ReplaceInst](/functions/win31-core-kernel/replaceinst-3d067a83) | 1968 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `DEBUGCALL` | () | 15 |
| `dout` | (var) | 1676 |
