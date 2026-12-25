---
title: "OutputDebugString (KERNEL)"
description: "OutputDebugString is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 1153) that produces diagnostic output."
keywords:
  - "OutputDebugString"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/outputdebugstring-2787dd5e"
sidebar_label: "OutputDebugString"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"OutputDebugString is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 1153) that produces diagnostic output.\",\"headline\":\"OutputDebugString (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"OutputDebugString, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/outputdebugstring-2787dd5e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/outputdebugstring-2787dd5e\",\"name\":\"OutputDebugString\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"OutputDebugString\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# OutputDebugString

OutputDebugString is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 1153) that produces diagnostic output.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDDEBUG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDDEBUG.ASM#L1153) |
| Lines | 1153-1159 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	OutputDebugString,<PUBLIC,FAR,NODATA>,<es>
```
## Full definition

```nasm
cProc	OutputDebugString,<PUBLIC,FAR,NODATA>,<es>
	parmD   lpStr
cBegin
	pusha
	cCall	DebugWrite,<lpStr, 0>
	popa
cEnd
```
## Description

- **Inferred:** 7 lines of masm assembly. The body contains 1 call/jump instructions and references 1 registers.
- Calls: DebugWrite.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpStr` | `DWORD` | **Inferred:** declared with `parmD   lpStr`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR, NODATA |
| Registers referenced | ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 100 | import | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 328 | call | confirmed |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 436 | call | confirmed |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-06dac6e1) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 838 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 88 | import | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 349 | call | confirmed |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 457 | call | confirmed |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-20bedc78) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 895 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/DIAG.ASM](/files/win31-core-kernel/diag-asm-90680086) | 38 | import | confirmed |
| [DiagOutput](/functions/win31-core-kernel/diagoutput-8e2fac57) | [WIN31/CORE/KERNEL/DIAG.ASM](/files/win31-core-kernel/diag-asm-90680086) | 105 | call | confirmed |
| [DiagInit](/functions/win31-core-kernel/diaginit-30178edb) | [WIN31/CORE/KERNEL/DIAG.ASM](/files/win31-core-kernel/diag-asm-90680086) | 171 | call | confirmed |
| [DiagInit](/functions/win31-core-kernel/diaginit-30178edb) | [WIN31/CORE/KERNEL/DIAG.ASM](/files/win31-core-kernel/diag-asm-90680086) | 174 | call | confirmed |
| [DiagInit](/functions/win31-core-kernel/diaginit-30178edb) | [WIN31/CORE/KERNEL/DIAG.ASM](/files/win31-core-kernel/diag-asm-90680086) | 177 | call | confirmed |
| [LoadWsprintf](/functions/win31-core-kernel/loadwsprintf-45fba9f9) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 110 | call | confirmed |
| [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 181 | call | confirmed |
| [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 182 | call | confirmed |
| [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 272 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 32 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 30 | import | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 100

if KDEBUG
externFP OutputDebugString

ThisIsForTurboPascal:
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 328
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	INT3_WARN
endif
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 436
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	INT3_WARN
endif
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 838
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	INT3_WARN
endif
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 88

if  KDEBUG
externFP OutputDebugString

ThisIsForTurboPascal:
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 349
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	int	3
endif
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 457
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	int	3
endif
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 895
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	int	3
endif
```

```nasm
; File: WIN31/CORE/KERNEL/DIAG.ASM, line 38

externFP Int21Handler
externFP OutputDebugString

;** Note that this goes in the fixed code segment
```

```nasm
; File: WIN31/CORE/KERNEL/DIAG.ASM, line 105
        push    WORD PTR lpstr[2]
        push    WORD PTR lpstr[0]
        call    OutputDebugString
	pop     cx
ENDIF
```

```nasm
; File: WIN31/CORE/KERNEL/DIAG.ASM, line 171
        push    ds
	push    dataOFFSET szInitSpew
        call    OutputDebugString       ;Spit out the message
        push    ds
        push    dataOFFSET szPath       ;Spit out log filename
```

```nasm
; File: WIN31/CORE/KERNEL/DIAG.ASM, line 174
        push    ds
        push    dataOFFSET szPath       ;Spit out log filename
        call    OutputDebugString
        push    ds
        push    dataOFFSET szCRLF       ;Write a CR/LF
```

```nasm
; File: WIN31/CORE/KERNEL/DIAG.ASM, line 177
        push    ds
        push    dataOFFSET szCRLF       ;Write a CR/LF
        call    OutputDebugString
ENDIF
```

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 110
    {
        static char CODESEG rgch[] = "KERNEL: Can't call wsprintf: USER not initialized\r\n";
        OutputDebugString(rgch);
        return FALSE;
    }
```

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 181
	*prefix1++ = ' ';
	wvsprintf(prefix1, pparams->lpszFmt, (void FAR*)pparams->args);
	OutputDebugString(rgch);
	OutputDebugString(szCRLF);
    }
```

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 182
	wvsprintf(prefix1, pparams->lpszFmt, (void FAR*)pparams->args);
	OutputDebugString(rgch);
	OutputDebugString(szCRLF);
    }
```

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 272
	    wsprintf(prefix1, pszFmt, (LPSTR)rgchProcName, (LPSTR)pszType, (WORD)(DWORD)param);

	OutputDebugString(rgch);
    }
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 32
externFP set_discarded_sel_owner
if KDEBUG
externFP OutputDebugString
endif
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 30
externFP LongPtrAdd
if KDEBUG
externFP OutputDebugString
endif
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1157 | call | confirmed |

## Related functions

- [DebugInit](/functions/win31-core-kernel/debuginit-213679f5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSysReq](/functions/win31-core-kernel/debugsysreq-fb18754b) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Get_Register](/functions/win31-core-kernel/get-register-90848544) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_Near_Label](/functions/win31-core-kernel/show-near-label-8c64d5f2) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_String](/functions/win31-core-kernel/show-string-858f10c9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [CVWBreak](/functions/win31-core-kernel/cvwbreak-57c827ff) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugMovedSegment](/functions/win31-core-kernel/debugmovedsegment-b1a379e5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugRead](/functions/win31-core-kernel/debugread-f9b4c84e) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSwitchOut](/functions/win31-core-kernel/debugswitchout-c49c7659) — WIN31/CORE/KERNEL/LDDEBUG.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
