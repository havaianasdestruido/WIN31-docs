---
title: "TASK.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/TASK.ASM in module WIN31/CORE/KERNEL, 1745 lines. Signature, definition, callers and call sites for TASK.ASM in the…"
keywords:
  - "TASK.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/task-asm-f0c3c3fe"
sidebar_label: "TASK.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/TASK.ASM in module WIN31/CORE/KERNEL, 1745 lines. Signature, definition, callers and call sites for TASK.ASM in the\\u2026\",\"headline\":\"TASK.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"TASK.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/task-asm-f0c3c3fe\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/task-asm-f0c3c3fe\",\"name\":\"TASK.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/TASK.ASM

x86 assembly file WIN31/CORE/KERNEL/TASK.ASM in module WIN31/CORE/KERNEL, 1745 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 1745 |
| Bytes | 37123 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 18 |
| Link to source | [WIN31/CORE/KERNEL/TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/TASK.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [GetCurrentTask](/functions/win31-core-kernel/getcurrenttask-6aa705ed) | 145 | asm proc | external (PUBLIC) |
| [InsertTask](/functions/win31-core-kernel/inserttask-ee9f7adb) | 189 | asm proc | external (PUBLIC) |
| [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) | 252 | asm proc | external (PUBLIC) |
| [FarCreateTask](/functions/win31-core-kernel/farcreatetask-91d417ee) | 262 | asm proc | external (PUBLIC) |
| [CheckLAllocBreak](/functions/win31-core-kernel/checklallocbreak-fb3d6cd4) | 287 | asm proc | external (PUBLIC) |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | 385 | asm proc | external (PUBLIC) |
| [pass_environment](/functions/win31-core-kernel/pass-environment-6eaf7db4) | 674 | asm proc | external (PUBLIC) |
| [StartLibrary](/functions/win31-core-kernel/startlibrary-0e69c122) | 869 | asm proc | external (PUBLIC) |
| [StartTask](/functions/win31-core-kernel/starttask-c94b0c6e) | 1007 | asm proc | external (PUBLIC) |
| [do_libinit](/functions/win31-core-kernel/do-libinit-f620b947) | 1224 | asm proc | external (PUBLIC) |
| [InitTask](/functions/win31-core-kernel/inittask-06360e7d) | 1268 | asm proc | external (PUBLIC) |
| [InitLib](/functions/win31-core-kernel/initlib-00dd1efe) | 1440 | asm proc | external (PUBLIC) |
| [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-3093cab8) | 1478 | asm proc | external (PUBLIC) |
| [LookupEnvString](/functions/win31-core-kernel/lookupenvstring-d22a3b56) | 1536 | asm proc | external (PUBLIC) |
| [ParseHex](/functions/win31-core-kernel/parsehex-278fbcb7) | 1578 | asm proc | external (PUBLIC) |
| [GetTaskModNamePtr](/functions/win31-core-kernel/gettaskmodnameptr-282c08a0) | 1646 | asm proc | external (PUBLIC) |
| [GetDOSEnvironment](/functions/win31-core-kernel/getdosenvironment-540907a5) | 1686 | asm proc | external (PUBLIC) |
| [GetNumTasks](/functions/win31-core-kernel/getnumtasks-ff26086f) | 1731 | asm proc | external (PUBLIC) |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `outd` | (msg, n) | 11 |
