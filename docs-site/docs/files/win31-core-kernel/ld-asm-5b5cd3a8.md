---
title: "LD.ASM (KERNEL)"
description: "x86 assembly file WIN31/CORE/KERNEL/LD.ASM in module WIN31/CORE/KERNEL, 3224 lines. Signature, definition, callers and call sites for LD.ASM in the documented…"
keywords:
  - "LD.ASM"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/ld-asm-5b5cd3a8"
sidebar_label: "LD.ASM"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"x86 assembly file WIN31/CORE/KERNEL/LD.ASM in module WIN31/CORE/KERNEL, 3224 lines. Signature, definition, callers and call sites for LD.ASM in the documented\\u2026\",\"headline\":\"LD.ASM (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LD.ASM, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ld-asm-5b5cd3a8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/ld-asm-5b5cd3a8\",\"name\":\"LD.ASM\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/LD.ASM

x86 assembly file WIN31/CORE/KERNEL/LD.ASM in module WIN31/CORE/KERNEL, 3224 lines.

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| Lines | 3224 |
| Bytes | 66908 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | masm-win |
| Functions defined here | 33 |
| Link to source | [WIN31/CORE/KERNEL/LD.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LD.ASM) |

## Functions in this file

| Function | Line | Kind | Linkage |
| --- | --- | --- | --- |
| [OpenApplEnv](/functions/win31-core-kernel/openapplenv-368140ae) | 180 | asm proc | external (PUBLIC) |
| [CloseApplEnv](/functions/win31-core-kernel/closeapplenv-b5ad86eb) | 249 | asm proc | external (PUBLIC) |
| [StartModule](/functions/win31-core-kernel/startmodule-19d4ae3a) | 380 | asm proc | external (PUBLIC) |
| [GetProcAddressRes](/functions/win31-core-kernel/getprocaddressres-902c1e84) | 446 | asm proc | external (PUBLIC) |
| [CallWEP](/functions/win31-core-kernel/callwep-cb0e0326) | 513 | asm proc | external (PUBLIC) |
| [ILoadLibrary](/functions/win31-core-kernel/iloadlibrary-ba5c7cf3) | 698 | asm proc | external (PUBLIC) |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | 753 | asm proc | external (PUBLIC) |
| [LMAlreadyLoaded](/functions/win31-core-kernel/lmalreadyloaded-8bc84375) | 958 | asm label | external (global label) |
| [LMLoadExeFile](/functions/win31-core-kernel/lmloadexefile-61804ac1) | 1120 | asm label | external (global label) |
| [LMCheckHeader](/functions/win31-core-kernel/lmcheckheader-bdbec462) | 1228 | asm label | external (global label) |
| [LMRamNMods](/functions/win31-core-kernel/lmramnmods-79203354) | 1403 | asm label | external (global label) |
| [LMImports](/functions/win31-core-kernel/lmimports-71181a3a) | 1521 | asm label | external (global label) |
| [LMSegs](/functions/win31-core-kernel/lmsegs-8bd48990) | 1629 | asm label | external (global label) |
| [LMLetsGo](/functions/win31-core-kernel/lmletsgo-954125cb) | 1752 | asm label | external (global label) |
| [LMPrevInstance](/functions/win31-core-kernel/lmprevinstance-626279d7) | 1914 | asm label | external (global label) |
| [LMCleanUp](/functions/win31-core-kernel/lmcleanup-f3fd564e) | 2039 | asm label | external (global label) |
| [My_lclose](/functions/win31-core-kernel/my-lclose-6d753f5b) | 2209 | asm proc | external (PUBLIC) |
| [FindROMExe](/functions/win31-core-kernel/findromexe-732b938d) | 2241 | asm proc | external (PUBLIC) |
| [FindROMFile](/functions/win31-core-kernel/findromfile-3ff0f96e) | 2331 | asm proc | external (PUBLIC) |
| [WarnRealMode](/functions/win31-core-kernel/warnrealmode-719c574a) | 2428 | asm proc | external (PUBLIC) |
| [NResGetPureName](/functions/win31-core-kernel/nresgetpurename-ff97ff6b) | 2544 | asm proc | external (PUBLIC) |
| [search_mod_dep_list](/functions/win31-core-kernel/search-mod-dep-list-3a3e6a24) | 2624 | asm proc | external (PUBLIC) |
| [LMCheckHeap](/functions/win31-core-kernel/lmcheckheap-0ac83a60) | 2687 | asm proc | external (PUBLIC) |
| [check_gdi_user_heap_space](/functions/win31-core-kernel/check-gdi-user-heap-space-0a63b3f7) | 2707 | asm proc | external (PUBLIC) |
| [checkit_bvakasha](/functions/win31-core-kernel/checkit-bvakasha-9ba0b894) | 2735 | asm label | external (global label) |
| [GetHeapSpaces](/functions/win31-core-kernel/getheapspaces-89d1fd62) | 2775 | asm proc | external (PUBLIC) |
| [FindROMModule](/functions/win31-core-kernel/findrommodule-70bf8e5d) | 2821 | asm proc | external (PUBLIC) |
| [enter_patch](/functions/win31-core-kernel/enter-patch-f31a372e) | 2886 | asm proc | external (PUBLIC) |
| [ReplacePatchTable](/functions/win31-core-kernel/replacepatchtable-b7e1e3ff) | 2905 | asm proc | external (PUBLIC) |
| [IsROMModule](/functions/win31-core-kernel/isrommodule-12b39710) | 3055 | asm proc | external (PUBLIC) |
| [IsROMModule](/functions/win31-core-kernel/isrommodule-6ca2b435) | 3120 | asm proc | external (PUBLIC) |
| [IsROMFile](/functions/win31-core-kernel/isromfile-bba2e995) | 3147 | asm proc | external (PUBLIC) |
| [IsROMFile](/functions/win31-core-kernel/isromfile-7b73a564) | 3214 | asm proc | external (PUBLIC) |
