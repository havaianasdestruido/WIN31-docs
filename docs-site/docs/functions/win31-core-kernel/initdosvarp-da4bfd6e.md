---
title: "InitDosVarP (KERNEL)"
description: "InitDosVarP is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 567) that initialises state. Signature, definition, callers and call sites for…"
keywords:
  - "InitDosVarP"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/initdosvarp-da4bfd6e"
sidebar_label: "InitDosVarP"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"InitDosVarP is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 567) that initialises state. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"InitDosVarP (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"InitDosVarP, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/initdosvarp-da4bfd6e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/initdosvarp-da4bfd6e\",\"name\":\"InitDosVarP\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"InitDosVarP\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# InitDosVarP

InitDosVarP is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 567) that initialises state.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/DOSINIT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DOSINIT.ASM#L567) |
| Lines | 567-803 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	InitDosVarP,<PUBLIC,NEAR>,<bx,cx,dx,si,di,es>
```
## Full definition

```nasm
cProc	InitDosVarP,<PUBLIC,NEAR>,<bx,cx,dx,si,di,es>
cBegin

	ReSetKernelDS

; Save our PDB pointer in the code segment

	mov	ax,es
	mov	topPDB,ax
	mov	headPDB,ax
	mov	es:[PDB_Chain],0	; the buck stops here

; record current PDB

	mov	cur_dos_PDB,ax
	mov	Win_PDB,ax

; record current DTA

	mov	curDTA.sel,ax
	mov	curDTA.off,80h

; disable ^C checking as fast as possible

	mov	ax,3300h		; remember ^C state
	int	21h
	mov	fBreak,dl

	mov	ax,3301h		; disable ^C checking
	mov	dl,0
	int	21h

; record in_dos pointer

	mov	ah,34h
	int	21h
	mov	InDOS.sel,es
	mov	InDOS.off,bx

	mov	ah, 19h
	int	21h
	mov	CurDOSDrive, al		; Initialize current drive tracking
	mov	dl, al
	mov	ah, 0Eh
	int	21h
	mov	DOSDrives, al		; For returning from Select Disk calls

; To avoid beaucoup thought, let's init prevInt21Proc right now!
;
;  This was done as a last minute hack to 2.10.  I forget the
;  motivation for it, other than it fixed a couple of bugs
;  having to do with error recovery.  It did introduce one
;  bug with one error path having to do with Iris, but I don't
;  remember that either.  Interested parties can grep for
;  prevInt21Proc and think hard and long.
;
; Since we now call through prevInt21Proc in many places rather
; than use int 21h (saves ring transitions), this had better stay here!
; See the DOSCALL macro.
;

	mov	ax, 3521h
	int	21h
if ROM
	mov	prevInt21Proc.off,bx
	mov	prevInt21Proc.sel,es
else
	mov	ax,codeOffset prevInt21Proc
	SetKernelCSDword ax,es,bx
endif

		; moved here 8 feb 1990 from InitFwdRef, no good reason for
		;  leaving 0 behind, except that's the way we did it in 2.x.

; Save current Int 02h, 04h, 06h, 07h, 3Eh, and 75h.

	SaveVec 02
	SaveVec 04
	SaveVec 06
	SaveVec 07
	SaveVec 3E
	SaveVec 75

; get the 2F
				; this slime is an old novell hack
	SaveVec 2F		;  and can probably be removed!

; See if we are under NOVELL

	mov	ah, 0DCh
	int	21h
	mov	fNovell, al

; Get MSDOS version number

	mov	ah,30h
	int	21h
	cmp	al,10			; is it the DOS 5 compatibility box?
	jae	got_ver
	cmp	al,4			; > 4.xx?
	jae	got_ver
	cmp	al,3			; < 3.0 ?
	jb	dos_version_bad
	cmp	ah,10
	jae	got_ver 		; < 3.1 ?
dos_version_bad:
	jmps	fail

got_ver:

	mov	DOS_version,al
	mov	DOS_revision,ah

; Remember where the end of the SFT table is, so if we decide to
; add file handles we can remove them on exit
;
; DOS 3.10 =< version =< DOS 3.21  => FileEntrySize = 53
; DOS 3.21  < version  < DOS 4.00  => unknown
; DOS 4.00 =< version =< DOS 4.10  => FileEntrySize = 58
; DOS 4.10  < version              => unknown
;             version =  DOS 10    => FileEntrySize = 00

; OS|2
	xor	bx,bx
	cmp	al,10			; OS|2 can't dick with SFTs
	jae	have_file_size

; DOS 3
	cmp	al,3
	ja	DOS_4

	mov	bx,56
	cmp	ah,0
	jz	have_file_size
	mov	bx,53
	cmp	ah,31
	jbe	have_file_size
	jmps	unknown_DOS

DOS_4:					; REMOVED FOLLOWING! DOS 3.4 will be
					; called 4.0 so we don't know the size!
;;;	mov	bx,58
;;;	cmp	ah,1			; DOS 4
;;;	jbe	have_file_size

unknown_DOS:
	push	ax
	call	GetFileSize
	mov	bx,ax
	pop	ax
	cmp	bx,-1
	jz	fail

have_file_size:
	mov	FileEntrySize,bx

	mov	al,10			; don't want to dick with SFT's!

ifdef DBCS
; During boot, use DOS DBCS Vector table for file handling. Under DOS 3.2,
; use Hard Coded Vector table because they don't have Vector table.
	cmp	DOS_version,3		; DOS 3.xx?
	jnz	dbDOS_1
	cmp	DOS_revision,20 	; DOS 3.20?
	jc	dbDOS_HC		; use hard coded if below DOS 3.20
	jmps	dbDOS_VC

fail:
	jmps	fail_1

dbDOS_1:
	cmp	DOS_version,6		; DOS 4.xx or 5.xx?
	jnc	dbDOS_HC		; jump if not - Hard coded
dbDOS_VC:
	push	ds
	mov	ax, 6300h
	int	21h			; get DOS DBCS Vector
	jnc	dbDOS_2			; jump if OK
	pop	ds
	jmps	dbDOS_HC		; use Hard coded if failed
dbDOS_2:
	push	ds
	pop	es			; ES:SI -> points vector table
	pop	ds
dbDOS_3:
	mov	ax,es:[si]
	test	ax,ax			; end of table?
	jz	dbDOS_x			; jump if so
	call	SetDBCSVector
	add	si,2
	jmp	dbDOS_3
dbDOS_HC:
	mov	ax,3800h		; get DOS country code
	sub	sp, 40			; enough space for country data
	mov	dx, sp
	push	ds
	push	ss
	pop	ds
	int	21h
	pop	ds
	add	sp, 40
	cmp	bx,81			; JAPAN?
	jnz	dbDOS_NoJapan
	mov	ax,9f81h		; set DBCS Range 0x81-0x9f
	call	SetDBCSVector
	mov	ax,0fce0h		; set DBCS Range 0xe0-0xfc
	call	SetDBCSVector
	jmps	dbDOS_x
dbDOS_NoJapan:
	cmp	bx,82			; KOREA?
	jnz	dbDOS_NoKorea
	mov	ax,0fd81h		; set DBCS Range 0x81-0xfd
	call	SetDBCSVector
	jmps	dbDOS_x
dbDOS_NoKorea:
	cmp	bx,88			; TAIWAN?
	jnz	dbDOS_x			; jump if unknown country code
;TCA code range
;;	  mov	  ax,0fd81h		  ; set DBCS Range 0x81-0xfd
;Big-5 code range
	mov	ax,0fe81h
	call	SetDBCSVector
dbDOS_x:
	mov	ax, -1
	jmps	initdone
fail_1:
else
	mov	ax,-1
	jmps	initdone
fail:
endif
	mov	dx,dataOffset szDosVer	;msg0
	mov	ah,09
	int	21h
	xor	ax,ax
initdone:
cEnd
```
## Description

- **Inferred:** 237 lines of masm-win assembly. The body contains 6 call/jump instructions and references 13 registers.
- Calls: GetFileSize, SetDBCSVector.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 27 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 27 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CX, DI, DL, DS, DX, ES, SI, SP, SS |
| Push / pop | 5 / 6 |
| Stack adjustment | 40, 40 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 306 | import | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 471 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 306

externNP TextMode
externNP InitDosVarP
externNP GrowSFTToMax
externNP SetUserPro
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 471
;  must be done as soon as possible.

	call	InitDosVarP
	or	ax,ax
	jnz	inited_ok
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetFileSize](/functions/win31-core-kernel/getfilesize-8016d069) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 714 | call | confirmed |
| [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 755 | call | confirmed |
| [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 771 | call | confirmed |
| [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 773 | call | confirmed |
| [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 779 | call | confirmed |
| [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 788 | call | confirmed |

## Related functions

- [InitFwdRef](/functions/win31-core-kernel/initfwdref-4dd6029d) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetFileSize](/functions/win31-core-kernel/getfilesize-8016d069) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetFileSize1](/functions/win31-core-kernel/getfilesize1-96e238a8) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [AddParaToBase](/functions/win31-core-kernel/addparatobase-c8f92cd9) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GrowSFTToMax](/functions/win31-core-kernel/growsfttomax-cefc2c99) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [SetSelectorBaseLim64k](/functions/win31-core-kernel/setselectorbaselim64k-cf0af137) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetSelectorSegment](/functions/win31-core-kernel/getselectorsegment-fd24290a) — WIN31/CORE/KERNEL/DOSINIT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
