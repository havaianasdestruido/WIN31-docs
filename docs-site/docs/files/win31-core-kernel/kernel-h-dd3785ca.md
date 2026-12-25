---
title: "KERNEL.H (KERNEL)"
description: "C header file WIN31/CORE/KERNEL/KERNEL.H in module WIN31/CORE/KERNEL, 654 lines. Signature, definition, callers and call sites for KERNEL.H in the documented…"
keywords:
  - "KERNEL.H"
  - "WIN31/CORE/KERNEL"
  - "Windows 3.1 Source"
  - "source file"
slug: "/files/win31-core-kernel/kernel-h-dd3785ca"
sidebar_label: "KERNEL.H"
kind: "file"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"C header file WIN31/CORE/KERNEL/KERNEL.H in module WIN31/CORE/KERNEL, 654 lines. Signature, definition, callers and call sites for KERNEL.H in the documented\\u2026\",\"headline\":\"KERNEL.H (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"KERNEL.H, WIN31/CORE/KERNEL, Windows 3.1 Source, source file\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/kernel-h-dd3785ca\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/files\",\"name\":\"Files\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/files/win31-core-kernel/kernel-h-dd3785ca\",\"name\":\"KERNEL.H\",\"position\":4}]}]"}} />
</Head>

# WIN31/CORE/KERNEL/KERNEL.H

C header file WIN31/CORE/KERNEL/KERNEL.H in module WIN31/CORE/KERNEL, 654 lines.

| Property | Value |
| --- | --- |
| Language | C header |
| Lines | 654 |
| Bytes | 19000 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Dialect | n/a |
| Functions defined here | 0 |
| Link to source | [WIN31/CORE/KERNEL/KERNEL.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/KERNEL.H) |

## Functions in this file

This file defines no function.

## Types declared here

| Name | Kind | Line | Members detected |
| --- | --- | --- | --- |
| [FARADDR](/types/win31-core-kernel/faraddr-6cb407cd) | struct | 59 | 2 |
| [ATOMTABLE](/types/win31-core-kernel/atomtable-af6557b9) | struct | 313 | 2 |
| [OFSTRUCT](/types/win31-core-kernel/ofstruct-49d0792e) | struct | 351 | 5 |
| [LOCALINFO](/types/win31-core-kernel/localinfo-aca81287) | struct | 522 | 14 |
| [GLOBALINFO](/types/win31-core-kernel/globalinfo-c08a2ba4) | struct | 576 | 20 |
| [PROINFO](/types/win31-core-kernel/proinfo-fb2da3c8) | struct | 607 | 8 |

## Globals declared here

| Name | Line | Declaration |
| --- | --- | --- |
| `pLocalHeap` | 175 | extern WORD * PASCAL pLocalHeap; |
| `pAtomTable` | 319 | extern ATOMTABLE * PASCAL pAtomTable; |

## Function-like macros

| Macro | Parameters | Line |
| --- | --- | --- |
| `GlobalFreeze` | (dummy) | 100 |
| `GlobalMelt` | (dummy) | 101 |
| `LocalDiscard` | (h) | 173 |
| `LocalFreeze` | (dummy) | 178 |
| `LocalMelt` | (dummy) | 179 |
| `LocalHandleDelta` | (delta) | 180 |
| `calloc` | (n, size) | 182 |
| `malloc` | (size) | 183 |
| `free` | (p) | 184 |
| `realloc` | (p, size) | 185 |
| `HIWORD` | (l) | 207 |
| `LOWORD` | (l) | 208 |
| `LockData` | (dummy) | 222 |
| `UnlockData` | (dummy) | 223 |
| `GlobalDiscard` | (h) | 224 |
| `MAKEINTRESOURCE` | (i) | 268 |
| `MAKEINTATOM` | (i) | 303 |
| `FarKernelError` | (a, b, c) | 397 |
| `lpGlobalArena` | (w) | 615 |
| `lpHandleEntry` | (w) | 616 |
| `lpHandleTable` | (w) | 617 |

## Declarations without a definition in this file

These are prototypes (or extern declarations). Where the definition lives in the same tree, the name links to its page; otherwise the entry is marked **external**.

| Name | Status | Line |
| --- | --- | --- |
| [StartProcAddress](/functions/win31-core-kernel/startprocaddress-5622b443) | defined in tree | 70 |
| [StartTask](/functions/win31-core-kernel/starttask-c94b0c6e) | defined in tree | 71 |
| [StartLibrary](/functions/win31-core-kernel/startlibrary-0e69c122) | defined in tree | 72 |
| [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) | defined in tree | 73 |
| [GetStringPtr](/functions/win31-core-kernel/getstringptr-f5029b7b) | defined in tree | 74 |
| [AddModule](/functions/win31-core-kernel/addmodule-5499de97) | defined in tree | 75 |
| [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) | defined in tree | 76 |
| [IncExeUsage](/functions/win31-core-kernel/incexeusage-d1810efa) | defined in tree | 77 |
| [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) | defined in tree | 78 |
| [PreloadResources](/functions/win31-core-kernel/preloadresources-49b32d66) | defined in tree | 79 |
| [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) | defined in tree | 80 |
| [GetStackPtr](/functions/win31-core-kernel/getstackptr-f107c7d8) | defined in tree | 81 |
| [GetInstance](/functions/win31-core-kernel/getinstance-684d02c7) | defined in tree | 82 |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | defined in tree | 83 |
| `TrimExeHeader` | external | 84 |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | defined in tree | 85 |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | defined in tree | 86 |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | defined in tree | 87 |
| [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) | defined in tree | 88 |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | defined in tree | 89 |
| [MyResAlloc](/functions/win31-core-kernel/myresalloc-d4060a7b) | defined in tree | 89 |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | defined in tree | 98 |
| `GlobalInfoPtr` | external | 99 |
| `PatchStack` | external | 104 |
| `SearchStack` | external | 105 |
| [SetPriority](/functions/win31-core-kernel/setpriority-ad34dab9) | defined in tree | 107 |
| [LockCurrentTask](/functions/win31-core-kernel/lockcurrenttask-9ae44aba) | defined in tree | 108 |
| [GetTaskQueue](/functions/win31-core-kernel/gettaskqueue-938fb396) | defined in tree | 109 |
| [SetTaskQueue](/functions/win31-core-kernel/settaskqueue-f556aa23) | defined in tree | 110 |
| [GetCurrentPDB](/functions/win31-core-kernel/getcurrentpdb-26c9b363) | defined in tree | 111 |
| [BuildPDB](/functions/win31-core-kernel/buildpdb-b22bf650) | defined in tree | 112 |
| `EnableDOS` | external | 113 |
| `DisableDOS` | external | 114 |
| `IsScreenGrab` | external | 115 |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | defined in tree | 117 |
| `GetDSModule` | external | 118 |
| `GetDSInstance` | external | 119 |
| [CallProcInstance](/functions/win31-core-kernel/callprocinstance-da458f5e) | defined in tree | 120 |
| [SetTaskSignalProc](/functions/win31-core-kernel/settasksignalproc-915e7d9f) | defined in tree | 121 |
| `SetTaskSwitchProc` | external | 122 |
| `SetTaskInterchange` | external | 123 |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | defined in tree | 124 |
| [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) | defined in tree | 124 |
| [ValidateCodeSegments](/functions/win31-core-kernel/validatecodesegments-efd9546e) | defined in tree | 136 |
| `Catch` | external | 142 |
| [LocalInit](/functions/win31-core-kernel/localinit-161bc26b) | defined in tree | 143 |
| `Throw` | external | 143 |
| `LocalAlloc` | external | 163 |
| `LocalReAlloc` | external | 164 |
| `LocalFree` | external | 165 |
| `LocalLock` | external | 166 |
| `LocalUnlock` | external | 167 |
| `LocalSize` | external | 168 |
| [LocalHandle](/functions/win31-core-kernel/localhandle-61023b2b) | defined in tree | 169 |
| [LocalCompact](/functions/win31-core-kernel/localcompact-737ec5bd) | defined in tree | 170 |
| `LocalNotify` | external | 171 |
| [LocalNotifyDefault](/functions/win31-core-kernel/localnotifydefault-f70671ce) | defined in tree | 172 |
| `GlobalAlloc` | external | 175 |
| `GlobalReAlloc` | external | 211 |
| `GlobalFree` | external | 212 |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) | defined in tree | 213 |
| `GlobalLock` | external | 214 |
| `GlobalUnlock` | external | 215 |
| `GlobalSize` | external | 216 |
| `GlobalHandle` | external | 217 |
| `GlobalHandleNoRIP` | external | 218 |
| `LockSegment` | external | 219 |
| `UnlockSegment` | external | 220 |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-cceba647) | defined in tree | 221 |
| [Yield](/functions/win31-core-kernel/yield-6b1b498a) | defined in tree | 221 |
| [WaitEvent](/functions/win31-core-kernel/waitevent-9c337b0f) | defined in tree | 232 |
| [PostEvent](/functions/win31-core-kernel/postevent-85a809fa) | defined in tree | 233 |
| [GetCurrentTask](/functions/win31-core-kernel/getcurrenttask-6aa705ed) | defined in tree | 234 |
| `KillTask` | external | 235 |
| `LoadModule` | external | 235 |
| `FreeModule` | external | 243 |
| `GetModuleHandle` | external | 244 |
| `GetProcAddress` | external | 245 |
| `MakeProcInstance` | external | 246 |
| `FreeProcInstance` | external | 247 |
| `GetInstanceData` | external | 248 |
| `GetModuleUsage` | external | 249 |
| `FindResource` | external | 250 |
| `GetModuleFileName` | external | 250 |
| `LoadResource` | external | 258 |
| `FreeResource` | external | 259 |
| `LockResource` | external | 261 |
| `SetResourceHandler` | external | 263 |
| `AllocResource` | external | 264 |
| `SizeofResource` | external | 265 |
| `AccessResource` | external | 266 |
| [InitAtomTable](/functions/win31-core-kernel/initatomtable-db557740) | defined in tree | 296 |
| `FindAtom` | external | 297 |
| `AddAtom` | external | 298 |
| `DeleteAtom` | external | 299 |
| `GetAtomName` | external | 300 |
| `GetAtomHandle` | external | 301 |
| `lstrcmp` | external | 319 |
| `lstrcpy` | external | 327 |
| `lstrcat` | external | 328 |
| `lstrlen` | external | 329 |
| `lstrbscan` | external | 330 |
| `lstrbskip` | external | 331 |
| [OpenPathname](/functions/win31-core-kernel/openpathname-533f774b) | defined in tree | 337 |
| [DeletePathname](/functions/win31-core-kernel/deletepathname-7f9c6224) | defined in tree | 338 |
| `_lopen` | external | 339 |
| `_lclose` | external | 340 |
| `_lcreat` | external | 341 |
| `_llseek` | external | 342 |
| `_lread` | external | 343 |
| `_lwrite` | external | 344 |
| `AnsiToOem` | external | 345 |
| `OemToAnsi` | external | 346 |
| [AnsiUpper](/functions/win31-core-kernel/ansiupper-c7b15f3d) | defined in tree | 347 |
| [AnsiLower](/functions/win31-core-kernel/ansilower-47b8c354) | defined in tree | 348 |
| [AnsiNext](/functions/win31-core-kernel/ansinext-6dc598b9) | defined in tree | 349 |
| [AnsiPrev](/functions/win31-core-kernel/ansiprev-febd8e24) | defined in tree | 350 |
| `GetTempFileName` | external | 364 |
| `OpenFile` | external | 365 |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | defined in tree | 366 |
| [MyOpenFile](/functions/win31-core-kernel/myopenfile-e73cdcea) | defined in tree | 366 |
| [FarKernelError](/functions/win31-core-kernel/farkernelerror-9f4e9e24) | defined in tree | 395 |
