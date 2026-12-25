---
title: "FatalExitC (KERNEL)"
description: "FatalExitC (function in WIN31/CORE/KERNEL/RIP.C, line 525) performs a specific step of the subsystem it belongs to. It calls GetDebugString(), DebugWrite()…"
keywords:
  - "FatalExitC"
  - "function"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "c"
slug: "/functions/win31-core-kernel/fatalexitc-fb65b93e"
sidebar_label: "FatalExitC"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FatalExitC (function in WIN31/CORE/KERNEL/RIP.C, line 525) performs a specific step of the subsystem it belongs to. It calls GetDebugString(), DebugWrite()\\u2026\",\"headline\":\"FatalExitC (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FatalExitC, function, WIN31, CORE, KERNEL, Windows 3.1 Source, c\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/fatalexitc-fb65b93e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/fatalexitc-fb65b93e\",\"name\":\"FatalExitC\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FatalExitC\",\"programmingLanguage\":\"C\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FatalExitC

FatalExitC (function in WIN31/CORE/KERNEL/RIP.C, line 525) performs a specific step of the subsystem it belongs to. It calls GetDebugString(), DebugWrite(), htoa() and StackWalk().

## Metadata

| Property | Value |
| --- | --- |
| Language | C |
| File | [WIN31/CORE/KERNEL/RIP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIP.C#L525) |
| Lines | 525-625 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | function |
| Linkage | externally visible by default |
| Build conditions | none recorded (always compiled) |
| Parser | heuristic |

## Signature

```c
int FAR FatalExitC(WORD errCode) {
```
## Full definition

```c
int FAR FatalExitC(WORD errCode) {	/* return 1 to break execution */
	char	c;
	char	buf[7];
	LPSTR pbuf;
	int rep=0;

    /* This calls the TOOLHELP RIP hook */
	if ( FatalExitProc )
    {
        _asm
        {
            push    errCode
	    push    bp
	    call    DWORD PTR FatalExitProc
	    or      ax,ax
	    jz      NoReturn
	}
	return 0;

	_asm NoReturn:;
	}

#if 0
	static BOOL fInsideFatalExit = FALSE;

	if (fInsideFatalExit)
	{
		DebugWrite(GetDebugString(DS_REENTERFATALEXIT), 0);
		return 0;
	}

	fInsideFatalExit = TRUE;
#endif

ReRip:
	/* Display "FatalExit Code =" */
	DebugWrite(GetDebugString(DS_FATALEXITCODE), 0);

	/* Did the stack overflow? */
	if (errCode == -1)
		DebugWrite(GetDebugString(DS_STACKOVERFLOW), 0);
	else
	{
		/* Display the error code in hex. */
		pbuf = (LPSTR)buf;
		*pbuf++ = '0';
		*pbuf++ = 'x';
		pbuf = htoa(pbuf, (WORD)errCode);
		*pbuf++ = 0;
		DebugWrite((LPSTR)buf, 0);
	}

	/* Display the Stack Trace. */
        if (rep /* || (DebugOptions & DBO_RIP_STACK) */) {
	    DebugWrite(GetDebugString(DS_STACKTRACE), 0);
	    StackWalk(0);
	}

	while (TRUE)
	{
		/* Display "Abort, Break, Ignore" */
		DebugWrite(GetDebugString(DS_ABORTBREAKIGNORE), 0);

		/* Get and process the user's response. */
		c = DebugRead();

		DebugWrite(GetDebugString(DS_CRLF), 0);

		if (c >= 'a' && c <= 'z')
			c += 'A' - 'a';

		switch (c)
		{
		case 'A':
			DoAbort();

		case 'B':
			/*	      fInsideFatalExit = FALSE;  */
			/* EnterBreak(2); */
			return 1;

		case 0 :
		case 'I':
			/*	      fInsideFatalExit = FALSE;  */
			return 0;

                case 'X':
                case 'E':
			FatalAppExit(0, "Terminating Application");
			break;

		case ' ':
		case 13:
			rep = 1;
			goto ReRip;
		default:
			;
		}
	}

}
```
## Description

- **Inferred from the code:** the definition spans lines 525-625 (101 lines) and contains 16 branch keywords and 1 loop constructs.
- Calls, with the line numbers where the call appears: GetDebugString (line 552), DebugWrite (line 552), GetDebugString (line 561), DebugWrite (line 561), GetDebugString (line 565), DebugWrite (line 565), htoa (line 572), DebugWrite (line 574).
- Contains inline assembly, which is listed with the definition.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `(unnamed)` | `unspecified` | No use of this parameter was detected in the body. |

### Returns

Return statements observed (**Inferred**): `0`, `1`.

### Side effects

- Performs 8 assignment expressions, some of which may write through pointers or into structures.

### Errors

**Inferred:** the definition returns the constants `0`, `1`, which are the failure or success values callers can test.

### Memory ownership

No allocation or release is performed, so no ownership is transferred.

### Thread and interrupt safety

**Inferred:** no shared state is written and no synchronisation primitive appears, so the body is re-entrant as far as this analysis can tell.

### Complexity

**Inferred:** 16 branch keywords and 1 loop constructs; the cost grows with the data the loops walk (at most O(n) per nesting level).

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 192 | call | confirmed |
| [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 282 | call | confirmed |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 214 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 74 | import | confirmed |
| [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 140 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 192
            return TRUE;

        return FatalExitC(flags);
    }
    return FALSE;
```

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 282
            return TRUE;

        return FatalExitC(err);
    }
    return FALSE;
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 214

	/* Print errCode and dump the stack. */
	return FatalExitC(errCode);
}
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 74
if KDEBUG

externFP FatalExitC
externFP KOutDebugStr
externNP DebugOutput2
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 140
	setkernelds
	push	[bp+6]
	cCall	FatalExitC
	or	ax, ax
        popa
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 552 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 552 | call | confirmed |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 561 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 561 | call | confirmed |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 565 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 565 | call | confirmed |
| [htoa](/functions/win31-core-kernel/htoa-330be51d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 572 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 574 | call | confirmed |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 579 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 579 | call | confirmed |
| [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 580 | call | confirmed |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 586 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 586 | call | confirmed |
| [DebugRead](/functions/win31-core-kernel/debugread-f9b4c84e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 589 | call | confirmed |
| [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 591 | call | confirmed |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 591 | call | confirmed |
| [DoAbort](/functions/win31-core-kernel/doabort-93767521) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 599 | call | confirmed |

## Related functions

- [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) — WIN31/CORE/KERNEL/RIP.C
- [GetModName](/functions/win31-core-kernel/getmodname-dee6adea) — WIN31/CORE/KERNEL/RIP.C
- [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) — WIN31/CORE/KERNEL/RIP.C
- [FindSymbol](/functions/win31-core-kernel/findsymbol-dbab150d) — WIN31/CORE/KERNEL/RIP.C
- [GetProcName](/functions/win31-core-kernel/getprocname-5be1d244) — WIN31/CORE/KERNEL/RIP.C
- [NextFrame](/functions/win31-core-kernel/nextframe-1f68ce11) — WIN31/CORE/KERNEL/RIP.C
- [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) — WIN31/CORE/KERNEL/RIP.C
- [htoa](/functions/win31-core-kernel/htoa-330be51d) — WIN31/CORE/KERNEL/RIP.C
- [htoa0](/functions/win31-core-kernel/htoa0-ced38613) — WIN31/CORE/KERNEL/RIP.C

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
