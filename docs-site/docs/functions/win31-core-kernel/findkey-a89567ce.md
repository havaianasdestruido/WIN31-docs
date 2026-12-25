---
title: "FindKey (KERNEL)"
description: "FindKey - Find a KeyName given a pointer to the start of a section Parameters: lp Pointer to start of a section lpKeyName Pointer the the KeyName we want…"
keywords:
  - "FindKey"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/findkey-a89567ce"
sidebar_label: "FindKey"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FindKey - Find a KeyName given a pointer to the start of a section Parameters: lp Pointer to start of a section lpKeyName Pointer the the KeyName we want\\u2026\",\"headline\":\"FindKey (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FindKey, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findkey-a89567ce\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findkey-a89567ce\",\"name\":\"FindKey\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FindKey\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FindKey

FindKey - Find a KeyName given a pointer to the start of a section Parameters: lp Pointer to start of a section lpKeyName Pointer the the KeyName we want Returns: LPSTR Pointer to the string following the KeyName NULL if KeyName not found

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/UP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/UP.C#L1094) |
| Lines | 1094-1210 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
LPSTR FindKey(lp, lpKeyName)
```
## Full definition

```c
LPSTR
FindKey(lp, lpKeyName)
LPSTR	lp;
LPSTR	lpKeyName;
{
        WORD wCount;
        WORD wTrailCount;
        WORD fLead;
        LPSTR lpstr;
        WORD wSegLen;

        /* Remove leading whitespace from key names and compute
         *      a length count that doesn't include trailing whitespace.
         *      We use this below to force a TRUE compare even though
         *      the stupid program put garbage on the end.
         */
        for (lpstr = lpKeyName, fLead = 1, wCount = wTrailCount = 0 ;
                *lpstr ; ++lpstr)
        {
                /* If we haven't passed leading space yet... */
                if (fLead)
                {
                        if (*lpstr == SPACE || *lpstr == TAB)
                                ++lpKeyName;
                        else
                        {
                                fLead = 0;
                                ++wCount;
                                ++wTrailCount;
                        }
                }

                /* Otherwise this might be trailing space... */
                else
                {
                        /* wCount always has correct count, wTrailCount
                         *      never counts whitespace until another
                         *      character is encountered.  This allows
                         *      a count of characters excluding trailing
                         *      whitespace.
                         */
                        ++wCount;
                        if (*lpstr != SPACE && *lpstr != TAB)
                                wTrailCount = wCount;
                }
        }
        wCount = wTrailCount;

	_asm	{
		push	ds
		mov	ax, word ptr lpKeyName
		or	ax, word ptr lpKeyName[2]
		jz	NoMatch		; Return zero if lpKeyName is 0
                lsl     cx,WORD PTR lp[2] ; Get max possible search len
                mov     wSegLen,cx      ; Save for quick access later
		les	di, lp

                ;** See if we're at the end of the section
	FindKeyNext:
		mov	al,es:[di]	; Get next character
		or	al,al
		jz	NoMatch		; End of the file
		cmp	al,SECT_LEFT
		je	NoMatch		; End of the section
                cmp     al,CR           ; Blank line?
                je      NotThisKey      ; Yes, skip this one

                ;** Check the length of the string
                push    di              ; Save because we're going to trash
                mov     cx,wSegLen      ; Get segment length
                sub     cx,di           ; Subtract off the distance into seg
                mov     dx,cx           ; Save in DX
                mov     al,'='          ; Stop when we encouter this
                repne   scasb           ; Compare until we find it
                sub     dx,cx           ; Get true string len
                dec     dx
                pop     di
                cmp     dx,wCount       ; Same length?
                jne     NotThisKey

                ;** Now compare the strings.  Note that strcmpi returns a
                ;**     pointer just past the failed char.
                mov     bl,'='          ; Compare until we hit this
		lds	si,lpKeyName
		call	strcmpi
                mov     bx,di           ; Save DI value for below
                mov     di,ax
                je      FoundKey

                ;** Even if we failed, it might match less trailing whitespace
                sub     ax,bx           ; Get length at first mismatch
                cmp     ax,wCount       ; Make sure we mismatched at end
                jne     NotThisKey      ; Lengths at mismatch must match
                add     bx,ax           ; Bump pointers to end
                add     si,ax
                mov     al,es:[bx - 1]  ; Get last char that should match
                cmp     al,ds:[si - 1]  ; Does it match?
                je      FoundKey        ; Yes

        NotThisKey:
		mov	al, LINEFEED
		mov	cx, -1
		repne	scasb		; Scan to the end of the line
		jmp	FindKeyNext

	NoMatch:
		xor	ax, ax
		xor	dx, dx
		jmp	AndReturn
	FoundKey:
		inc	di		; Skip the '='
		mov	ax, di		; Return the pointer
		mov	dx, es
	AndReturn:
		pop	ds
		}
}
```
## Description

- Source comment: FindKey - Find a KeyName given a pointer to the start of a section Parameters: lp			Pointer to start of a section lpKeyName		Pointer the the KeyName we want Returns: LPSTR			Pointer to the string following the KeyName NULL if KeyName not found
- **Inferred from the code:** the definition spans lines 1094-1210 (117 lines) and contains 9 branch keywords and 3 loop constructs.
- Contains inline assembly, which is listed with the definition.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lp` | `LPSTR` | **Inferred:** used 3 times in the body. |
| `lpKeyName` | `LPSTR` | **Inferred:** used 7 times in the body. |

### Returns

No `return` statement carrying a value was found in the definition (**Inferred:** the function falls through, or the exit paths use assembly that this pass does not evaluate).

### Side effects

- Performs 7 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 9 branch keywords and 3 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [buffer](/functions/win31-core-kernel/buffer-e59f4b0b) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 938 | call | confirmed |
| [FindString](/functions/win31-core-kernel/findstring-f12ada68) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 938 | call | confirmed |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1803 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/UP.C, line 938
	if ( lp = BufferInit(pProInfo, READ) )
		if ( lp = FindSection(lp, lpSection) )
			lp = FindKey(lp, lpKeyName);
	return(lp);
}
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 938
	if ( lp = BufferInit(pProInfo, READ) )
		if ( lp = FindSection(lp, lpSection) )
			lp = FindKey(lp, lpKeyName);
	return(lp);
}
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1803
		} else {
				/* Look for the keyname in the section */
			if ( !(ptrTmp = FindKey(bp, lpKeyName)) ) {
					/* No KeyName, stop if deleting it */
				if ( !lpString )
```

## Calls

No call to another indexed function was detected in the body.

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
- [MyStrlen](/functions/win31-core-kernel/mystrlen-a64d733e) — WIN31/CORE/KERNEL/UP.C
- [Cstrlen](/functions/win31-core-kernel/cstrlen-33e4d5aa) — WIN31/CORE/KERNEL/UP.C

There are 19 more functions in [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
