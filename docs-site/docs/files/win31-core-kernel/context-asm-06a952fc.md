---
title: "CONTEXT.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/CONTEXT.ASM in module WIN31/CORE/KERNEL, 1273 lines. Signature, definition, callers and call sites for CONTEXT.ASM in the…"
keywords:
  - "CONTEXT.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/context-asm-06a952fc"
sidebar_label: "CONTEXT.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/CONTEXT.ASM in module WIN31/CORE/KERNEL, 1273 lines. Signature, definition, callers and call sites for CONTEXT.ASM in the\\u2026\",\"headline\":\"CONTEXT.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CONTEXT.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/context-asm-06a952fc\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/context-asm-06a952fc\",\"name\":\"CONTEXT.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/CONTEXT.ASM

x86 assembly file WIN31/CORE/KERNEL/CONTEXT.ASM in module WIN31/CORE/KERNEL, 1273 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1273 |
| Bytes | 26594 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 25 |
| Link to source | [WIN31/CORE/KERNEL/CONTEXT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/CONTEXT.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [WaitEvent](/functions/win31-core-kernel/waitevent-9c337b0f) | 100 | asm proc | external (PUBLIC) |
| [DirectedYield](/functions/win31-core-kernel/directedyield-dd614177) | 189 | asm proc | external (PUBLIC) |
| [Yield](/functions/win31-core-kernel/yield-6b1b498a) | 292 | asm proc | external (PUBLIC) |
| [OldYield](/functions/win31-core-kernel/oldyield-7c695f92) | 338 | asm proc | external (PUBLIC) |
| [PostEvent](/functions/win31-core-kernel/postevent-85a809fa) | 396 | asm proc | external (PUBLIC) |
| [GetTaskQueue](/functions/win31-core-kernel/gettaskqueue-938fb396) | 411 | asm proc | external (PUBLIC) |
| [GetTaskQueueDS](/functions/win31-core-kernel/gettaskqueueds-a29e2b18) | 426 | asm proc | external (PUBLIC) |
| [GetTaskQueueES](/functions/win31-core-kernel/gettaskqueuees-17805bea) | 442 | asm proc | external (PUBLIC) |
| [SetTaskSignalProc](/functions/win31-core-kernel/settasksignalproc-915e7d9f) | 454 | asm proc | external (PUBLIC) |
| [SetTaskQueue](/functions/win31-core-kernel/settaskqueue-f556aa23) | 475 | asm proc | external (PUBLIC) |
| [SetPriority](/functions/win31-core-kernel/setpriority-ad34dab9) | 492 | asm proc | external (PUBLIC) |
| [IsWinoldapTask](/functions/win31-core-kernel/iswinoldaptask-d45196dd) | 544 | asm proc | external (PUBLIC) |
| [IsTask](/functions/win31-core-kernel/istask-e7816067) | 556 | asm proc | external (PUBLIC) |
| [CVW_Hack](/functions/win31-core-kernel/cvw-hack-121ad00a) | 607 | asm proc | external (PUBLIC) |
| [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) | 719 | asm proc | external (PUBLIC) |
| [InitTask1](/functions/win31-core-kernel/inittask1-40bdccd6) | 900 | asm proc | external (PUBLIC) |
| [ISetErrorMode](/functions/win31-core-kernel/iseterrormode-ed6676ea) | 947 | asm proc | external (PUBLIC) |
| [GetWinFlags](/functions/win31-core-kernel/getwinflags-95ffef86) | 979 | asm proc | external (PUBLIC) |
| [GetVersion](/functions/win31-core-kernel/getversion-dfa06e4e) | 1001 | asm proc | external (PUBLIC) |
| [GetInternalVersion](/functions/win31-core-kernel/getinternalversion-99f9ea3a) | 1017 | asm proc | external (PUBLIC) |
| [GetExeVersion](/functions/win31-core-kernel/getexeversion-94a5819d) | 1032 | asm proc | external (PUBLIC) |
| [WinOldApCall](/functions/win31-core-kernel/winoldapcall-3acebb77) | 1086 | asm proc | external (PUBLIC) |
| [RegisterPtrace](/functions/win31-core-kernel/registerptrace-73bcf5e7) | 1144 | asm proc | external (PUBLIC) |
| [ToolHelpHook](/functions/win31-core-kernel/toolhelphook-2cb7eeb7) | 1187 | asm proc | external (PUBLIC) |
| [FileCDR](/functions/win31-core-kernel/filecdr-1fe33aeb) | 1233 | asm proc | external (PUBLIC) |
