---
title: "WriteOutProfiles (KERNEL)"
description: "WriteOutProfiles Called on a task switch or at exit time If we have a dirty profile buffer, write it. Signature, definition, callers and call sites for…"
keywords:
  - "WriteOutProfiles"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/writeoutprofiles-188e3445"
sidebar_label: "WriteOutProfiles"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"WriteOutProfiles Called on a task switch or at exit time If we have a dirty profile buffer, write it. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"WriteOutProfiles (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"WriteOutProfiles, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/writeoutprofiles-188e3445\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/writeoutprofiles-188e3445\",\"name\":\"WriteOutProfiles\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"WriteOutProfiles\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# WriteOutProfiles

WriteOutProfiles Called on a task switch or at exit time If we have a dirty profile buffer, write it.

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/UP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/UP.C#L2024) |
| Lines | 2024-2067 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
void API WriteOutProfiles(void)
```
## Full definition

```c
void API
WriteOutProfiles(void)
{
	LPSTR	ptrTmp;
	int	fh;
	PROINFO	*pProInfo;
     	int	nwritten;

        /* Make sure that we don't get called through a DOS call.  This
         *      flag is tested in I21ENTRY.ASM in the Int 21h hook to see
         *      if the profiles should be flushed.
         */
        ++fWriteOutProfilesReenter;

	for ( pProInfo = &WinIniInfo; ; pProInfo = &PrivateProInfo ) {
		if ( !(pProInfo->ProFlags & PROUNCLEAN) )
			goto NoWrite;
		if (
/* Try read/write with sharing flags, then try compabitility mode, then try to create the sucker. */
			( (fh = OpenFile(NULL, &pProInfo->ProBuf, OF_REOPEN | READ_WRITE | OF_SHARE_DENY_WRITE)) == -1)
			&& ( (fh = OpenFile(NULL, &pProInfo->ProBuf, OF_REOPEN | READ_WRITE)) == -1)
			&& ( (fh = OpenFile(NULL, &pProInfo->ProBuf, OF_REOPEN | OF_CREATE)) == -1) ){
				goto NoWrite;
			}
		pProInfo->FileHandle = fh;

			/* Finally write the file */
		ptrTmp = pProInfo->lpBuffer;
		nwritten = _lwrite(fh, ptrTmp, pProInfo->BufferLen-3);
		if ( nwritten == pProInfo->BufferLen-3 ) {
			_lwrite(fh, ptrTmp, 0);		/* Mark end of file */
			pProInfo->ProFlags &= ~(PROUNCLEAN | PRO_CREATED);
			UnlockBuffer(pProInfo);
		} else {
			_lclose(fh);
		}
	NoWrite:
		if ( pProInfo == &PrivateProInfo )
			break;
	}
	fProfileDirty = 0;

	--fWriteOutProfilesReenter;
}
```
## Description

- Source comment: WriteOutProfiles Called on a task switch or at exit time If we have a dirty profile buffer, write it.
- **Inferred from the code:** the definition spans lines 2024-2067 (44 lines) and contains 5 branch keywords and 1 loop constructs.
- Calls, with the line numbers where the call appears: UnlockBuffer (line 2056).
- Writes global state: fProfileDirty.
- Reads global state: PrivateProInfo, WinIniInfo, fWriteOutProfilesReenter.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

The declaration returns `void`; no value is returned.

### Side effects

- Modifies global variables: fProfileDirty.
- Performs 10 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** not re-entrant, because it writes shared globals and no critical-section or semaphore call appears in the body.

### Complexity

**Inferred:** 5 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 12 | import | confirmed |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 542 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 42 | import | confirmed |
| [Int21Entry](/functions/win31-core-kernel/int21entry-b6eaa509) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 289 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/SCHEDULE.ASM](/files/win31-core-kernel/schedule-asm-cda0a302) | 14 | import | confirmed |
| [TaskSwitchProfileUpdate](/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca) | [WIN31/CORE/KERNEL/SCHEDULE.ASM](/files/win31-core-kernel/schedule-asm-cda0a302) | 561 | call | confirmed |
| [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1562 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 12

externFP KillLibraries
externFP WriteOutProfiles

DataBegin
```

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 542
trm2:	pop	si

	call	WriteOutProfiles
        mov     fProfileMaybeStale,1             ; Make sure we check the
                                                ;  INI file next time around
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 42
DataEnd

externFP WriteOutProfiles

sBegin	CODE
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 289
	push	gs
endif
	cCall	WriteOutProfiles
if PMODE32
	pop	gs
```

```nasm
; File: WIN31/CORE/KERNEL/SCHEDULE.ASM, line 14
endif

externFP WriteOutProfiles
externFP GlobalCompact
externFP GetFreeSpace
```

```nasm
; File: WIN31/CORE/KERNEL/SCHEDULE.ASM, line 561
      	je	short PU_NoFlushProfiles
        push    es
	call	WriteOutProfiles
        pop     es
PU_NoFlushProfiles:
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1562
{
	if ( pProInfo->ProFlags & PROUNCLEAN )
		WriteOutProfiles();
		/* Make the buffer discardable */
	IGlobalReAlloc(pProInfo->hBuffer, 0L, GMEM_DISCARDABLE+GMEM_MODIFY);
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2056 | call | confirmed |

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
