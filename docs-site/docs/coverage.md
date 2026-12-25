---
title: "Coverage report"
description: "Every function the parsers found has a page. This report states the exact numbers the pipeline measured on this run. Signature, definition, callers and call…"
keywords:
  - "Windows 3.1 Source"
  - "coverage"
  - "statistics"
slug: "/coverage"
sidebar_label: "Coverage"
sidebar_position: 7
kind: "report"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Every function the parsers found has a page. This report states the exact numbers the pipeline measured on this run. Signature, definition, callers and call\\u2026\",\"headline\":\"Coverage report\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Windows 3.1 Source, coverage, statistics\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/coverage\"}]"}} />
</Head>

# Coverage report

Every function the parsers found has a page. This report states the exact numbers the pipeline measured on this run.

## Numbers

| Metric | Value |
| --- | --- |
| Functions and entry points indexed | 891 |
| Function pages generated | 950 |
| Coverage | 106.62% |
| Source files | 96 |
| Files with at least one function page | 78 |
| Types indexed | 43 |
| Globals indexed | 39 |
| Function-like macros indexed | 238 |
| Prototypes indexed | 252 |
| Confirmed references | 2716 |
| Possible references | 0 |
| Files parsed in degraded mode | 0 |

## Functions with no detected reference

319 functions have no reference in the scanned tree. That is a statement about this analysis, not about the code: they may be entry points called from outside the tree, or reached through pointers, vectors or the message table.

| Function | File |
| --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | WIN31/CORE/KERNEL/2GALLOC.ASM |
| [gfindfree](/functions/win31-core-kernel/gfindfree-a1521ce8) | WIN31/CORE/KERNEL/2GALLOC.ASM |
| [ValidateFreeSpaces](/functions/win31-core-kernel/validatefreespaces-aef59ab9) | WIN31/CORE/KERNEL/2GALLOC.ASM |
| [ValidateFreeSpaces](/functions/win31-core-kernel/validatefreespaces-2e426b03) | WIN31/CORE/KERNEL/2GALLOC.ASM |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3e799e71) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGlobalFlags](/functions/win31-core-kernel/iglobalflags-25775fad) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-06dac6e1) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-5528c6a6) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-cceba647) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGlobalNotify](/functions/win31-core-kernel/iglobalnotify-5b557d08) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [GetTaskDS](/functions/win31-core-kernel/gettaskds-63844f60) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGlobalLRUOldest](/functions/win31-core-kernel/igloballruoldest-c0089fa0) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGlobalLRUNewest](/functions/win31-core-kernel/igloballrunewest-f4af5f82) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [SwitchStackBack](/functions/win31-core-kernel/switchstackback-034e816f) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [GetFreeMemInfo](/functions/win31-core-kernel/getfreememinfo-3ac7623a) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [IGetFreeSpace](/functions/win31-core-kernel/igetfreespace-4b45c43f) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [GlobalDOSAlloc](/functions/win31-core-kernel/globaldosalloc-1a9fc72e) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [GlobalAllocHuge](/functions/win31-core-kernel/globalallochuge-1836e8aa) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [GlobalReAllocHuge](/functions/win31-core-kernel/globalreallochuge-3cc8d1ea) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [GlobalFreeHuge](/functions/win31-core-kernel/globalfreehuge-d0995df5) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [GlobalHuge](/functions/win31-core-kernel/globalhuge-b5856bec) | WIN31/CORE/KERNEL/2GINTERF.ASM |
| [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) | WIN31/CORE/KERNEL/2GLRU.ASM |
| [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) | WIN31/CORE/KERNEL/2GLRU.ASM |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | WIN31/CORE/KERNEL/2GMEM.ASM |
| [glock](/functions/win31-core-kernel/glock-64c935d4) | WIN31/CORE/KERNEL/2GMEM.ASM |
| [gi_set_size](/functions/win31-core-kernel/gi-set-size-86381685) | WIN31/CORE/KERNEL/2GMEMINI.ASM |
| [gavail](/functions/win31-core-kernel/gavail-6d559557) | WIN31/CORE/KERNEL/2GMOREME.ASM |
| [MemoryFreed](/functions/win31-core-kernel/memoryfreed-d10487cf) | WIN31/CORE/KERNEL/2GMOREME.ASM |
| [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-b3d16ef7) | WIN31/CORE/KERNEL/2GMOREME.ASM |
| [SetReserve](/functions/win31-core-kernel/setreserve-6f90d37b) | WIN31/CORE/KERNEL/2GMOREME.ASM |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-d6aef30d) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-879c0dc3) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [far_get_temp_sel](/functions/win31-core-kernel/far-get-temp-sel-30ecf69f) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-3311907a) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [pmnum](/functions/win31-core-kernel/pmnum-d5dddaff) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [LongPtrAdd](/functions/win31-core-kernel/longptradd-cb5bff61) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [SetSelectorBase](/functions/win31-core-kernel/setselectorbase-450529cd) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [SelectorAccessRights](/functions/win31-core-kernel/selectoraccessrights-22a2de15) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [IGlobalPageLock](/functions/win31-core-kernel/iglobalpagelock-99fdc668) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [IGlobalPageUnlock](/functions/win31-core-kernel/iglobalpageunlock-0bfdf601) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-78f8970e) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [CloneROMSelector](/functions/win31-core-kernel/cloneromselector-8ee5c07e) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [SetKernelCSDwordProc](/functions/win31-core-kernel/setkernelcsdwordproc-eaeaaf23) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [SetKernelESProc](/functions/win31-core-kernel/setkernelesproc-a5576726) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [CheckKernelDSProc](/functions/win31-core-kernel/checkkerneldsproc-9784977d) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [FarGetOwner](/functions/win31-core-kernel/fargetowner-4731950f) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [FarSetOwner](/functions/win31-core-kernel/farsetowner-e9836fa8) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [FarSetROMOwner](/functions/win31-core-kernel/farsetromowner-3e561548) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [FarValidatePointer](/functions/win31-core-kernel/farvalidatepointer-e7ed76fc) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [SelToSeg](/functions/win31-core-kernel/seltoseg-3c97a9ee) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [SegToSelector](/functions/win31-core-kernel/segtoselector-b59bf11f) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [SetResourceOwner](/functions/win31-core-kernel/setresourceowner-c140676b) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [DPMIProc](/functions/win31-core-kernel/dpmiproc-c9c1521f) | WIN31/CORE/KERNEL/2PROTECT.ASM |
| [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) | WIN31/CORE/KERNEL/3GCOMPAC.ASM |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-2fcb9ae5) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3031f4a8) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-70b2a3f7) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-e32d7d27) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-daa6fd39) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-57a27bf7) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalNotify](/functions/win31-core-kernel/iglobalnotify-89a1e3f8) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [GlobalMasterHandle](/functions/win31-core-kernel/globalmasterhandle-baef94e8) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [GetTaskDS](/functions/win31-core-kernel/gettaskds-0d42cee6) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalLRUOldest](/functions/win31-core-kernel/igloballruoldest-ff01ca4a) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalLRUNewest](/functions/win31-core-kernel/igloballrunewest-fa291ee5) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [SwitchStackBack](/functions/win31-core-kernel/switchstackback-424f8619) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [GetFreeMemInfo](/functions/win31-core-kernel/getfreememinfo-fe31c196) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGetFreeSpace](/functions/win31-core-kernel/igetfreespace-06a638b2) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [GlobalDOSFree](/functions/win31-core-kernel/globaldosfree-0a27cf75) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalPageLock](/functions/win31-core-kernel/iglobalpagelock-150d688b) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [IGlobalPageUnlock](/functions/win31-core-kernel/iglobalpageunlock-f9b741cf) | WIN31/CORE/KERNEL/3GINTERF.ASM |
| [glrubot](/functions/win31-core-kernel/glrubot-07528d95) | WIN31/CORE/KERNEL/3GLRU.ASM |
| [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) | WIN31/CORE/KERNEL/3GLRU.ASM |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | WIN31/CORE/KERNEL/3GMEM.ASM |
| [gfree](/functions/win31-core-kernel/gfree-2846433f) | WIN31/CORE/KERNEL/3GMEM.ASM |
| [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) | WIN31/CORE/KERNEL/3GMEM.ASM |
| [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) | WIN31/CORE/KERNEL/3GMEM.ASM |
| [GlobalInit](/functions/win31-core-kernel/globalinit-2608d13e) | WIN31/CORE/KERNEL/3GMEMINI.ASM |
| [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) | WIN31/CORE/KERNEL/3GMOREME.ASM |
| [gnotify](/functions/win31-core-kernel/gnotify-66132465) | WIN31/CORE/KERNEL/3GMOREME.ASM |
| [MemoryFreed](/functions/win31-core-kernel/memoryfreed-fd80bf71) | WIN31/CORE/KERNEL/3GMOREME.ASM |
| [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-19349741) | WIN31/CORE/KERNEL/3GMOREME.ASM |
| [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-a8d9f8a0) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [IFreeSelector](/functions/win31-core-kernel/ifreeselector-3274c704) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [aka](/functions/win31-core-kernel/aka-f39e099a) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [GetSelectorBase](/functions/win31-core-kernel/getselectorbase-7cf6c737) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [get_selector_length16](/functions/win31-core-kernel/get-selector-length16-29c59ab1) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [mark_sel_NP](/functions/win31-core-kernel/mark-sel-np-cd3fe0f7) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-2af54a37) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [pdref](/functions/win31-core-kernel/pdref-9704d28a) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-025d5973) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [far_free_temp_sel](/functions/win31-core-kernel/far-free-temp-sel-c5eb3aa8) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [get_blotto](/functions/win31-core-kernel/get-blotto-99aa9ff6) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [GetSelectorLimit](/functions/win31-core-kernel/getselectorlimit-f1a2ac88) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [SetSelectorLimit](/functions/win31-core-kernel/setselectorlimit-f7f2793e) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [SelectorAccessRights](/functions/win31-core-kernel/selectoraccessrights-389fc266) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [SetKernelCSDwordProc](/functions/win31-core-kernel/setkernelcsdwordproc-16a101ea) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [GetKernelDataSeg](/functions/win31-core-kernel/getkerneldataseg-0d3a0081) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [SetKernelESProc](/functions/win31-core-kernel/setkernelesproc-7e432103) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-67dc9934) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-be0318eb) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [FarIsROMObject](/functions/win31-core-kernel/farisromobject-f6ea4874) | WIN31/CORE/KERNEL/3PROTECT.ASM |
| [LookupAtom](/functions/win31-core-kernel/lookupatom-144d85ac) | WIN31/CORE/KERNEL/ATOM.ASM |
| [IDeleteAtom](/functions/win31-core-kernel/ideleteatom-ea6f7109) | WIN31/CORE/KERNEL/ATOM.ASM |
| [IGetAtomHandle](/functions/win31-core-kernel/igetatomhandle-87c6b5ba) | WIN31/CORE/KERNEL/ATOM.ASM |
| [IGetAtomName](/functions/win31-core-kernel/igetatomname-583c80c9) | WIN31/CORE/KERNEL/ATOM.ASM |
| [WaitEvent](/functions/win31-core-kernel/waitevent-9c337b0f) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [DirectedYield](/functions/win31-core-kernel/directedyield-dd614177) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [PostEvent](/functions/win31-core-kernel/postevent-85a809fa) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [GetTaskQueue](/functions/win31-core-kernel/gettaskqueue-938fb396) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [GetTaskQueueDS](/functions/win31-core-kernel/gettaskqueueds-a29e2b18) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [GetTaskQueueES](/functions/win31-core-kernel/gettaskqueuees-17805bea) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [SetTaskSignalProc](/functions/win31-core-kernel/settasksignalproc-915e7d9f) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [SetTaskQueue](/functions/win31-core-kernel/settaskqueue-f556aa23) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [SetPriority](/functions/win31-core-kernel/setpriority-ad34dab9) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [IsWinoldapTask](/functions/win31-core-kernel/iswinoldaptask-d45196dd) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [IsTask](/functions/win31-core-kernel/istask-e7816067) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [InitTask1](/functions/win31-core-kernel/inittask1-40bdccd6) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [GetWinFlags](/functions/win31-core-kernel/getwinflags-95ffef86) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [GetVersion](/functions/win31-core-kernel/getversion-dfa06e4e) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [GetInternalVersion](/functions/win31-core-kernel/getinternalversion-99f9ea3a) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [GetExeVersion](/functions/win31-core-kernel/getexeversion-94a5819d) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [WinOldApCall](/functions/win31-core-kernel/winoldapcall-3acebb77) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [RegisterPtrace](/functions/win31-core-kernel/registerptrace-73bcf5e7) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [ToolHelpHook](/functions/win31-core-kernel/toolhelphook-2cb7eeb7) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [FileCDR](/functions/win31-core-kernel/filecdr-1fe33aeb) | WIN31/CORE/KERNEL/CONTEXT.ASM |
| [DiagQuery](/functions/win31-core-kernel/diagquery-fd019fe6) | WIN31/CORE/KERNEL/DIAG.ASM |
| [GetWord](/functions/win31-core-kernel/getword-7a0c1a1d) | WIN31/CORE/KERNEL/DISASM.C |
| [GetDWord](/functions/win31-core-kernel/getdword-607e79d1) | WIN31/CORE/KERNEL/DISASM.C |
| [F](/functions/win31-core-kernel/f-5df065b4) | WIN31/CORE/KERNEL/DISASM.C |
| [I_lopen](/functions/win31-core-kernel/i-lopen-aef97a7b) | WIN31/CORE/KERNEL/DISKIO.ASM |

The first 150 of 319 are listed.
