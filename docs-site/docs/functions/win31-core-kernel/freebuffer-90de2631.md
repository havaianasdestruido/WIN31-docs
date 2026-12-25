---
title: "FreeBuffer (KERNEL)"
description: "FreeBuffer - discards the CONTENTS of a buffer containing an INI file Parameter: pProInfo Pointer to info describing INI file Returns: (LPSTR)0"
keywords:
  - "FreeBuffer"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/freebuffer-90de2631"
sidebar_label: "FreeBuffer"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FreeBuffer - discards the CONTENTS of a buffer containing an INI file Parameter: pProInfo Pointer to info describing INI file Returns: (LPSTR)0\",\"headline\":\"FreeBuffer (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FreeBuffer, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/freebuffer-90de2631\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/freebuffer-90de2631\",\"name\":\"FreeBuffer\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FreeBuffer\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FreeBuffer

FreeBuffer - discards the CONTENTS of a buffer containing an INI file Parameter: pProInfo Pointer to info describing INI file Returns: (LPSTR)0

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/UP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/UP.C#L1557) |
| Lines | 1557-1571 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
LPSTR _fastcall FreeBuffer(pProInfo)
```
## Full definition

```c
LPSTR _fastcall
FreeBuffer(pProInfo)
PROINFO *pProInfo;
{
	if ( pProInfo->ProFlags & PROUNCLEAN )
		WriteOutProfiles();
		/* Make the buffer discardable */
	IGlobalReAlloc(pProInfo->hBuffer, 0L, GMEM_DISCARDABLE+GMEM_MODIFY);

		/* Make it zero length, shared, moveable and below the line */
	IGlobalReAlloc(pProInfo->hBuffer, 0L, GMEM_MOVEABLE);

	pProInfo->ProFlags = 0;
	return( pProInfo->lpBuffer = (LPSTR)0 );
}
```
## Description

- Source comment: FreeBuffer - discards the CONTENTS of a buffer containing an INI file Parameter: pProInfo		Pointer to info describing INI file Returns: (LPSTR)0
- **Inferred from the code:** the definition spans lines 1557-1571 (15 lines) and contains 1 branch keywords and 0 loop constructs.
- Calls, with the line numbers where the call appears: WriteOutProfiles (line 1562), IGlobalReAlloc (line 1564), IGlobalReAlloc (line 1567).

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pProInfo` | `PROINFO *` | **Inferred:** used 6 times in the body; forwarded to IGlobalReAlloc(). |

### Returns

Return statements observed (**Inferred**): `( pProInfo-&gt;lpBuffer = (LPSTR)0 )`.

### Side effects

- Performs 2 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 1 branch keywords and no loops, so the cost is constant with respect to input size (O(1)).

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FlushDirtyFile](/functions/win31-core-kernel/flushdirtyfile-3aafabc2) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 407 | call | confirmed |
| [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 577 | call | confirmed |
| [BufferInit](/functions/win31-core-kernel/bufferinit-e0c21375) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1476 | call | confirmed |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1760 | call | confirmed |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1766 | call | confirmed |
| [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 143 | call | confirmed |
| [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 215 | call | confirmed |
| [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1087 | call | confirmed |
| [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1344 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/UP.C, line 407
        /* Force a file reread */
RDF_FlushIt:
        FreeBuffer(pProInfo);
RDF_NoFlush:
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 577
	 * so we discard the saved file.
	 */
	FreeBuffer(&PrivateProInfo);

WeHaveItCached:
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1476
	if ( len == -1 ) {
		UnlockBuffer(pProInfo);
		return( FreeBuffer(pProInfo) );
	}
	if ( len < 2 )
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1760
	if ( (SEGMENT)lpSection == NULL && (SEGMENT)lpKeyName == NULL
	     && (SEGMENT)lpString == NULL ) {
		FreeBuffer(pProInfo);	/* FEATURE! */
		return(0);
	}
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1766
		/* If buffer does not already contain comments, free it */
	if ( !(pProInfo->ProFlags & PROCOMMENTS) )
		FreeBuffer(pProInfo);

		/* Read the file into a buffer, preserving comments */
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 143
else
	mov	si,[hBuffer]
	call	FreeBuffer		; free up any buffer we may have
endif
SDF_Done:
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 215
SPP_SetIt:
	mov	si,[hBuffer]
	call	FreeBuffer		; free up any buffer we may have
SPP_KeepBuffer:
	mov	fUserPro, PROPRIVATE
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1087

	mov	si,[hBuffer]
	call	FreeBuffer		; free up any buffer we may have
	cmp	ax,SEG_section
	jne	WPS0
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1344

	call	UnlockBuffer
	call	FreeBuffer
	mov	ax,1
WriteDone:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [WriteOutProfiles](/functions/win31-core-kernel/writeoutprofiles-188e3445) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1562 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1564 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1567 | call | confirmed |

## Related functions

- [IGetProfileInt](/functions/win31-core-kernel/igetprofileint-22cccf54) — WIN31/CORE/KERNEL/UP.C
- [IGetPrivateProfileInt](/functions/win31-core-kernel/igetprivateprofileint-fc274bfd) — WIN31/CORE/KERNEL/UP.C
- [IGetProfileString](/functions/win31-core-kernel/igetprofilestring-d6986562) — WIN31/CORE/KERNEL/UP.C
- [IGetPrivateProfileString](/functions/win31-core-kernel/igetprivateprofilestring-23b5357b) — WIN31/CORE/KERNEL/UP.C
- [IWriteProfileString](/functions/win31-core-kernel/iwriteprofilestring-aeff3a59) — WIN31/CORE/KERNEL/UP.C
- [IWritePrivateProfileString](/functions/win31-core-kernel/iwriteprivateprofilestring-d93c1175) — WIN31/CORE/KERNEL/UP.C
- [FlushDirtyFile](/functions/win31-core-kernel/flushdirtyfile-3aafabc2) — WIN31/CORE/KERNEL/UP.C
- [SetPrivateProInfo](/functions/win31-core-kernel/setprivateproinfo-5c39e97c) — WIN31/CORE/KERNEL/UP.C
- [GetInt](/functions/win31-core-kernel/getint-8d74b287) — WIN31/CORE/KERNEL/UP.C
- [GetString](/functions/win31-core-kernel/getstring-3886809a) — WIN31/CORE/KERNEL/UP.C
- [GetSection](/functions/win31-core-kernel/getsection-0a3e4aa3) — WIN31/CORE/KERNEL/UP.C
- [buffer](/functions/win31-core-kernel/buffer-e59f4b0b) — WIN31/CORE/KERNEL/UP.C
- [FindString](/functions/win31-core-kernel/findstring-f12ada68) — WIN31/CORE/KERNEL/UP.C
- [FindSection](/functions/win31-core-kernel/findsection-e8a0bd87) — WIN31/CORE/KERNEL/UP.C
- [FindKey](/functions/win31-core-kernel/findkey-a89567ce) — WIN31/CORE/KERNEL/UP.C
- [MyStrlen](/functions/win31-core-kernel/mystrlen-a64d733e) — WIN31/CORE/KERNEL/UP.C

There are 19 more functions in [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
