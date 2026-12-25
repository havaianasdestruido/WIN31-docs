---
title: "SetStat function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 55–89. Defined in WIN31/APPS/CALC/SCISTAT.C lines 55 to 89 in the calc module of WIN31-docs."
keywords: ["SetStat", "SetStat", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/setstat"
sidebar_label: "SetStat"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "SetStat function reference \u00b7 WIN31-docs", "name": "SetStat", "description": "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 55\u201389. Defined in WIN31/APPS/CALC/SCISTAT.C lines 55 to 89 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setstat", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "SetStat", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/setstat"}]}, {"@type": "SoftwareSourceCode", "name": "SetStat", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L55-L89"}]}`}</script>
</Head>

# `SetStat`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 55–89.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L55-L89) |
| Line range | 55–89 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `9970eb346dd6f5c6…` |
| Symbol ID | `SetStat-0af6915f` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L235), lines 235–235

## Signature

```c
void FAR PASCAL SetStat (BOOL bOnOff)
```

## Full definition

```c
void FAR PASCAL SetStat (BOOL bOnOff)
    {
    static FARPROC lpfnList; /* Pointer to the procedure.                 */

    if (bOnOff)
        {
        /* Create.                                                        */
        lReAllocCount=GMEMCHUNK/sizeof(fpNum); /* Set up lReAllocCount.   */

        /* Start the box.                                                 */
        lpfnList=MakeProcInstance(StatBoxProc, hInst);
        hStatBox=CreateDialog(hInst, "SB", NULL, lpfnList);

        /* Get a handle on some memory (16 bytes initially.               */
        if (!(hgMem=GlobalAlloc(GHND, 0L)))
            {
            StatError();
            SendMessage(hStatBox, WM_COMMAND, ENDBOX, 0L);
            return;
            }
        ShowWindow(hStatBox, SW_SHOWNORMAL);

        /* Set the indicator.                                             */
	SetDlgItemText(hgWnd, STATTEXT, rgpsz[IDS_STATFLAG]);
	}
    else
        {
        DestroyWindow(hStatBox);
        GlobalFree(hgMem);  /* Free up the memory.                        */
        hStatBox=0;         /* Nullify handle.                            */
        FreeProcInstance(lpfnList);
        SetDlgItemText(hgWnd, STATTEXT, szBlank); /* Nuke the indicator.  */
	}
    return;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `bOnOff` | Declared in the signature as `BOOL bOnOff`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `void FAR PASCAL`.

### Side effects

Not stated in the source comments; see the calls and globals referenced in the body (above).

### Memory ownership

Not stated in the source comments.

### Thread safety

Not stated in the source comments.

### Interrupt safety

Not stated in the source comments.

### Complexity

Not stated in the source comments.

- Summary marked **Inferred** from the file header/signature only — no descriptive comment precedes this definition.
- Global(s) declared for this file referenced by name in the body: `fpNum`, `hgWnd`, `hInst`, `hgMem`, `FAR`, `FAR`, `FAR`, `hStatBox`.
- Calls detected in the body (see Calls section): `statboxproc`, `staterror`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L235) | 235 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L381) | 381 | call | confirmed |
| MenuFunctions | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L248) | 248 | call | confirmed |
| StatBoxProc | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L108) | 108 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 235
void   FAR PASCAL MenuFunctions(WORD);
void   FAR PASCAL SciCalcFunctions (WORD);
void   FAR PASCAL SetStat (BOOL);
void   FAR PASCAL StatFunctions (WORD);

```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 381
                SetFocus(hStatBox);
            else
                SetStat (TRUE);
            break;

```

```c
// File: WIN31/APPS/CALC/SCIMENU.C, line 248

                if (hStatBox && !nCalc)
                    SetStat(FALSE);

                bFirstPaint=TRUE;
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 108
        {
        case WM_CLOSE:
            SetStat(FALSE);

        case WM_DESTROY:
```

## Calls

- [StatBoxProc](/functions/calc/statboxproc) — `BOOL FAR PASCAL StatBoxProc (hStatBox, iMessage, wParam, lParam) HWND hStatBox; unsigned iMessage; WORD wParam; LONG lParam;`
- [StatError](/functions/calc/staterror) — `void NEAR StatError (void)`

## Related

- [StatBoxProc](/functions/calc/statboxproc) (`WIN31/APPS/CALC/SCISTAT.C:95`)
- [StatFunctions](/functions/calc/statfunctions) (`WIN31/APPS/CALC/SCISTAT.C:212`)
- [SetNumDisplay](/functions/calc/setnumdisplay) (`WIN31/APPS/CALC/SCISTAT.C:361`)
- [StatAlloc](/functions/calc/statalloc) (`WIN31/APPS/CALC/SCISTAT.C:372`)
- [StatError](/functions/calc/staterror) (`WIN31/APPS/CALC/SCISTAT.C:390`)
