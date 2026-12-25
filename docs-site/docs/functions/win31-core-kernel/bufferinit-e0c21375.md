---
title: "BufferInit (KERNEL)"
description: "Parameters: pProInfo Pointer to structure describing an INI file OpenFlags READ_WRITE if we are writing to the file Returns: Pointer to start of buffer on…"
keywords:
  - "BufferInit"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/bufferinit-e0c21375"
sidebar_label: "BufferInit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Parameters: pProInfo Pointer to structure describing an INI file OpenFlags READ_WRITE if we are writing to the file Returns: Pointer to start of buffer on\\u2026\",\"headline\":\"BufferInit (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"BufferInit, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bufferinit-e0c21375\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bufferinit-e0c21375\",\"name\":\"BufferInit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"BufferInit\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# BufferInit

Parameters: pProInfo Pointer to structure describing an INI file OpenFlags READ_WRITE if we are writing to the file Returns: Pointer to start of buffer on success (LPSTR)0 Failure Open or create the INI file as necessary Get a buffer in memory for the file…

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/UP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/UP.C#L1372) |
| Lines | 1372-1481 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | tree-sitter+heuristic |

## Signature

```c
LPSTR _fastcall BufferInit(pProInfo, OpenFlags)
```
## Full definition

```c
LPSTR _fastcall
BufferInit(pProInfo, OpenFlags)
PROINFO *pProInfo;
int	OpenFlags;
{
	LPSTR	BufAddr;
	long	llen;
	unsigned short	len;
	int	fh;
	int	hNew;
        BYTE byLastDrive;               /* Cache last drive read from */

		/* Ensure we have a handle for the buffer */
	if ( pProInfo->hBuffer == 0 )
		return(0L);
		/* If the buffer is already filled, return */
	if ( (BufAddr = LockBuffer(pProInfo)) != (LPSTR)NULL )
		return(BufAddr);

	pProInfo->ProFlags = 0;

        /* Remember the last drive read from to see if we have to reread
	 * the cluster size.
	 */
	byLastDrive = *pProInfo->ProBuf.szPathName;

	if ( pProInfo == &PrivateProInfo ) {
		/* Open a PRIVATE profile */
		fh = OpenFile(pProInfo->lpProFile, &pProInfo->ProBuf, READ_WRITE+OF_SHARE_DENY_WRITE);
		if ( fh == -1 ) {
			/* Attempt to open for read. */
			if ( !OpenFlags ){
				pProInfo->ProFlags |= PROREADONLY;
				fh = OpenFile(pProInfo->lpProFile, &pProInfo->ProBuf, READ+OF_SHARE_DENY_WRITE);
				/* If this fails, try compatibility mode. */
				if ( (fh == -1) && (pProInfo->ProBuf.nErrCode == SHARINGVIOLATION) ){
					fh = OpenFile(pProInfo->lpProFile, &pProInfo->ProBuf, READ);
				}
			}else{
			/* If the open failed and we are writing, silently create the file.
			 * If the open failed because of sharing violation, try compatibility mode instead.
			 */
				if ( pProInfo->ProBuf.nErrCode != SHARINGVIOLATION ){
					OpenFlags |= OF_CREATE;
				}
				fh = OpenFile(pProInfo->lpProFile, &pProInfo->ProBuf, OpenFlags);
			}
		}
	} else {
		/* Open WIN.INI */
		if ( OpenFlags )
			OpenFlags |= OF_CREATE;
		if ( pProInfo->ProBuf.cBytes ) {
				/* If previously found, reopen, don't create */
			OpenFlags |= OF_REOPEN+OF_PROMPT|OF_CANCEL|OF_SHARE_DENY_WRITE;
			OpenFlags &= ~OF_CREATE;
		}
		fh = OpenFile(pProInfo->lpProFile, &pProInfo->ProBuf, OpenFlags|READ_WRITE);
		if ( (fh == -1) && !(OpenFlags & (READ_WRITE|OF_CREATE)) ) {
			pProInfo->ProFlags |= PROREADONLY;
			fh = OpenFile(pProInfo->lpProFile, &pProInfo->ProBuf, OpenFlags+OF_SHARE_DENY_WRITE);
		}
		/* Sharing violation.  Let's try compatibility mode. */
		if ( (fh == -1) && ( pProInfo->ProBuf.nErrCode == SHARINGVIOLATION ) ){
			OpenFlags &= ~OF_SHARE_DENY_WRITE;
			fh = OpenFile(pProInfo->lpProFile, &pProInfo->ProBuf, OpenFlags);
		}
	}
	pProInfo->FileHandle = fh;

	/* If we are using a different drive than the last call or this is
	 *      the first time, clear cluster size so we reread it on next
	 *      call to WriteString.
	 */
	if (byLastDrive != *pProInfo->ProBuf.szPathName)
		pProInfo->wClusterSize = 0;

	if ( fh == -1 )
		goto ReturnNull;

		/* Seek to end of file, allow for CR, LF and NULL */
	llen = _llseek(fh, 0L, 2);
	if (!llen)
		pProInfo->ProFlags |= PRO_CREATED;
	llen += 3;
	if ( llen > MAXBUFLEN )
		llen = MAXBUFLEN;	/* Limit to plenty less than 64k */

			/* Now get a buffer */
	hNew = IGlobalReAlloc(pProInfo->hBuffer, llen, GMEM_ZEROINIT);
	if ( !hNew ) {
	ReturnNull:
		return( pProInfo->lpBuffer = (LPSTR)0 );
	}

		/* And now read in the file */
	pProInfo->hBuffer = hNew;
	LockBuffer(pProInfo);
	_llseek(fh, 0L, 0);			/* Seek to beginning of file */
	*(int _far *)pProInfo->lpBuffer = 0x2020;	/* Bogus spaces */

	len = _lread(fh, pProInfo->lpBuffer, (short)llen-3);
	if ( len == -1 ) {
		UnlockBuffer(pProInfo);
		return( FreeBuffer(pProInfo) );
	}
	if ( len < 2 )
		len = 2;		/* Prevent faults in PackBuffer */
	return( PackBuffer(pProInfo, len, OpenFlags & READ_WRITE) );
}
```
## Description

- Source comment: Parameters: pProInfo		Pointer to structure describing an INI file OpenFlags		READ_WRITE if we are writing to the file Returns: Pointer to start of buffer on success (LPSTR)0		Failure Open or create the INI file as necessary Get a buffer in memory for the file Read the INI file into the buffer Strip unwanted spaces comments and ^Zs from the buffer
- **Inferred from the code:** the definition spans lines 1372-1481 (110 lines) and contains 18 branch keywords and 0 loop constructs.
- Calls, with the line numbers where the call appears: LockBuffer (line 1388), IGlobalReAlloc (line 1461), LockBuffer (line 1469), UnlockBuffer (line 1475), FreeBuffer (line 1476), PackBuffer (line 1480).
- Reads global state: PrivateProInfo.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pProInfo` | `PROINFO *` | **Inferred:** used 39 times in the body; forwarded to LockBuffer(). |
| `OpenFlags` | `int` | **Inferred:** used 14 times in the body; tested for null or zero; forwarded to PackBuffer(). |

### Returns

Return statements observed (**Inferred**): `(0L)`, `(BufAddr)`, `( pProInfo-&gt;lpBuffer = (LPSTR)0 )`, `( FreeBuffer(pProInfo) )`, `( PackBuffer(pProInfo, len, OpenFlags &amp; READ_WRITE) )`.

### Side effects

- Performs 29 assignment expressions, some of which may write through pointers or into structures.

### Errors

No explicit error constant is returned. **Inferred:** failures are reported through the return value only, like the rest of this subsystem.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 18 branch keywords and no loops, so the cost is constant with respect to input size (O(1)).

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetSection](/functions/win31-core-kernel/getsection-0a3e4aa3) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 782 | call | confirmed |
| [buffer](/functions/win31-core-kernel/buffer-e59f4b0b) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 936 | call | confirmed |
| [FindString](/functions/win31-core-kernel/findstring-f12ada68) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 936 | call | confirmed |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1769 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/UP.C, line 782
	LPSTR	lp;

	lp = BufferInit(pProInfo, READ);
	if ( !lp )
		return(-1);	/* No buffer, (no file, no memory etc.) */
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 936
	LPSTR	lp;

	if ( lp = BufferInit(pProInfo, READ) )
		if ( lp = FindSection(lp, lpSection) )
			lp = FindKey(lp, lpKeyName);
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 936
	LPSTR	lp;

	if ( lp = BufferInit(pProInfo, READ) )
		if ( lp = FindSection(lp, lpSection) )
			lp = FindKey(lp, lpKeyName);
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1769

		/* Read the file into a buffer, preserving comments */
	ptrTmp = BufferInit(pProInfo, READ_WRITE);
	if ( !ptrTmp )
		return(0);
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LockBuffer](/functions/win31-core-kernel/lockbuffer-1bd238a7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1388 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1461 | call | confirmed |
| [LockBuffer](/functions/win31-core-kernel/lockbuffer-1bd238a7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1469 | call | confirmed |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1475 | call | confirmed |
| [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1476 | call | confirmed |
| [PackBuffer](/functions/win31-core-kernel/packbuffer-126150e8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1480 | call | confirmed |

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
