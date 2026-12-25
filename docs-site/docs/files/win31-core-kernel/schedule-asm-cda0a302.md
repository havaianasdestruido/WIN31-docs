---
title: "SCHEDULE.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/SCHEDULE.ASM in module WIN31/CORE/KERNEL, 674 lines. Signature, definition, callers and call sites for SCHEDULE.ASM in the…"
keywords:
  - "SCHEDULE.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/schedule-asm-cda0a302"
sidebar_label: "SCHEDULE.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/SCHEDULE.ASM in module WIN31/CORE/KERNEL, 674 lines. Signature, definition, callers and call sites for SCHEDULE.ASM in the\\u2026\",\"headline\":\"SCHEDULE.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SCHEDULE.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/schedule-asm-cda0a302\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/schedule-asm-cda0a302\",\"name\":\"SCHEDULE.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/SCHEDULE.ASM

x86 assembly file WIN31/CORE/KERNEL/SCHEDULE.ASM in module WIN31/CORE/KERNEL, 674 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 674 |
| Bytes | 14520 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 9 |
| Link to source | [WIN31/CORE/KERNEL/SCHEDULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SCHEDULE.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [Reschedule](/functions/win31-core-kernel/reschedule-abd9c79a) | 125 | asm proc | external (PUBLIC) |
| [BootSchedule](/functions/win31-core-kernel/bootschedule-49766c6d) | 143 | asm label | external (global label) |
| [ExitSchedule](/functions/win31-core-kernel/exitschedule-59405298) | 147 | asm label | external (global label) |
| [dispatch](/functions/win31-core-kernel/dispatch-9c28b7d2) | 383 | asm label | external (global label) |
| [LockCurrentTask](/functions/win31-core-kernel/lockcurrenttask-9ae44aba) | 423 | asm proc | external (PUBLIC) |
| [IsTaskLocked](/functions/win31-core-kernel/istasklocked-45849fb6) | 470 | asm proc | external (PUBLIC) |
| [SaveState](/functions/win31-core-kernel/savestate-11572fb1) | 520 | asm proc | external (PUBLIC) |
| [TaskSwitchProfileUpdate](/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca) | 552 | asm proc | external (PUBLIC) |
| [PokeAtSegments](/functions/win31-core-kernel/pokeatsegments-7f8dddd1) | 581 | asm proc | external (PUBLIC) |
