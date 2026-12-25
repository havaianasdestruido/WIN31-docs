---
title: "StatBoxProc function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 95–206. Defined in WIN31/APPS/CALC/SCISTAT.C lines 95 to 206 in the calc module of WIN31-docs."
keywords: ["StatBoxProc", "StatBoxProc", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/statboxproc"
sidebar_label: "StatBoxProc"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "StatBoxProc function reference \u00b7 WIN31-docs", "name": "StatBoxProc", "description": "Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 95\u2013206. Defined in WIN31/APPS/CALC/SCISTAT.C lines 95 to 206 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/statboxproc", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "StatBoxProc", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/statboxproc"}]}, {"@type": "SoftwareSourceCode", "name": "StatBoxProc", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L95-L206"}]}`}</script>
</Head>

# `StatBoxProc`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCISTAT.C, lines 95–206.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L95-L206) |
| Line range | 95–206 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `39610ca91953d248…` |
| Symbol ID | `StatBoxProc-f349b370` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L227), lines 227–227

## Signature

```c
BOOL FAR PASCAL StatBoxProc (hStatBox, iMessage, wParam, lParam) HWND hStatBox; unsigned iMessage; WORD wParam; LONG lParam;
```

## Full definition

```c
BOOL FAR PASCAL StatBoxProc (hStatBox, iMessage, wParam, lParam)
    HWND           hStatBox;
    unsigned       iMessage;
    WORD           wParam;
    LONG           lParam;
    {
    static long    lData=-1;  /* Data index in listbox.                   */
    LONG           lIndex;    /* Temp index for counting.                 */
    DWORD          dwSize;    /* Holding place for GlobalSize.            */

    switch (iMessage)
        {
        case WM_CLOSE:
            SetStat(FALSE);

        case WM_DESTROY:
            lStatNum=0L; /* Reset data count.                     */
            return(TRUE);

	case WM_INITDIALOG:
            /* Get a handle to this here things listbox display.          */
	    hListBox=GetDlgItem(hStatBox, STATLIST);
	    return(nInitShowWindow != SW_SHOWMINNOACTIVE);

        case WM_COMMAND:
            /* Check for LOAD or double-click and recall number if so.    */
	    if (HIWORD(lParam)==LBN_DBLCLK || wParam==LOAD)
                {
                /* Lock data, get pointer to it, and get index of item.   */
                lpfpStatNum=(double FAR *)GlobalLock(hgMem);
                lData=SendMessage(hListBox,LB_GETCURSEL,0,0L);

                if (lStatNum>0 && lData !=LB_ERR)
                    fpNum=*(lpfpStatNum+lData);  /* Get the data.         */
		else
                    MessageBeep(0); /* Cannodo if no data nor selection.  */

                /*SendMessage(hgWnd, WM_COMMAND, DISPFP, 0L);*/
                DisplayNum ();
                nTempCom = 32;
                GlobalUnlock(hgMem); /* Let the memory move!              */
		break;
		}

	    switch (wParam)
		{
		case FOCUS:
                    /* Change focus back to main window.  Primarily for   */
                    /* use with the keyboard.                             */
		    SetFocus(hgWnd);
                    return (TRUE);

		case CD:
                    /* Clear the selected item from the listbox.          */
                    /* Get the index and a pointer to the data.           */
                    lData=SendMessage(hListBox,LB_GETCURSEL,0,0L);

                    /* Check for possible error conditions.               */
                    if (lData==LB_ERR || lData > lStatNum-1 || lStatNum==0)
			{
                        MessageBeep (0);
			break;
			}

                    /* Fix listbox strings.                               */
                    lIndex=SendMessage(hListBox, LB_DELETESTRING, (WORD)lData, 0L);

                    if ((--lStatNum)==0)
                        goto ClearItAll;

                    /* Place the highlight over the next one.             */
                    if (lData<lIndex || lIndex==0)
                        lIndex=lData+1;

                    SendMessage(hListBox, LB_SETCURSEL, (WORD)lIndex-1, 0L);

                    lpfpStatNum=(double FAR *)GlobalLock(hgMem);

                    /* Fix numbers in memory.                             */
                    for (lIndex=lData; lIndex < lStatNum ; lIndex++)
                        {
                        lTemp=lpfpStatNum+lIndex;
                        *lTemp=*(lTemp+1L);
                        }

                    GlobalUnlock(hgMem);  /* Movin' again.                */

                    /* Update the number by the "n=".                     */
                    SetNumDisplay (lStatNum);

                    dwSize=GlobalSize(hgMem); /* Get size of memory block.*/

                    /* Unallocate memory if not needed after data removal.*/
                    /* hMem is used so we don't possibly trach hgMem.     */
                    if ((lStatNum % lReAllocCount)==0)
                        if ((hMem=GlobalReAlloc(hgMem, dwSize-GMEMCHUNK, 0L)));
                            hgMem=hMem;
		    return(TRUE);

		case CAD:
ClearItAll:
                    /* Nuke it all!                                       */
		    lStatNum = 0;
                    SendMessage(hListBox, LB_RESETCONTENT, (WORD)lStatNum, 0L);
                    SetNumDisplay(lStatNum);
                    GlobalFree(hgMem); /* Drop the memory.                */
                    hgMem=GlobalAlloc(GHND, 0L); /* Get a CLEAN slate.    */
		    return(TRUE);
                }
	}
    return (FALSE);
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hStatBox` | Declared in the signature as `hStatBox`. No further role is stated in the source comments. |
| `iMessage` | Declared in the signature as `iMessage`. No further role is stated in the source comments. |
| `wParam` | Declared in the signature as `wParam`. No further role is stated in the source comments. |
| `lParam` | Declared in the signature as `lParam`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `BOOL FAR PASCAL`.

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
- Global(s) declared for this file referenced by name in the body: `fpNum`, `hgWnd`, `nTempCom`, `nInitShowWindow`, `hgMem`, `lStatNum`, `lpfpStatNum`, `FAR`, `FAR`, `FAR`, `lTemp`, `hStatBox`, `iMessage`, `wParam`, `lParam`.
- Calls detected in the body (see Calls section): `setstat`, `displaynum`, `setnumdisplay`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L227) | 227 | call | confirmed |
| SetStat | [WIN31/APPS/CALC/SCISTAT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCISTAT.C#L65) | 65 | address | possible |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 227
long   FAR PASCAL CalcWndProc (HWND, unsigned, WORD, LONG);
BOOL   FAR PASCAL Config (HWND, unsigned, WORD, LONG); /* Config option */
BOOL   FAR PASCAL StatBoxProc (HWND, unsigned, WORD, LONG);

/* Functions called from several modules.  Must be FAR.                   */
```

```c
// File: WIN31/APPS/CALC/SCISTAT.C, line 65

        /* Start the box.                                                 */
        lpfnList=MakeProcInstance(StatBoxProc, hInst);
        hStatBox=CreateDialog(hInst, "SB", NULL, lpfnList);

```

## Calls

- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()`
- [SetNumDisplay](/functions/calc/setnumdisplay) — `void NEAR SetNumDisplay (LONG lNum)`
- [SetStat](/functions/calc/setstat) — `void FAR PASCAL SetStat (BOOL bOnOff)`

## Related

- [SetStat](/functions/calc/setstat) (`WIN31/APPS/CALC/SCISTAT.C:55`)
- [StatFunctions](/functions/calc/statfunctions) (`WIN31/APPS/CALC/SCISTAT.C:212`)
- [SetNumDisplay](/functions/calc/setnumdisplay) (`WIN31/APPS/CALC/SCISTAT.C:361`)
- [StatAlloc](/functions/calc/statalloc) (`WIN31/APPS/CALC/SCISTAT.C:372`)
- [StatError](/functions/calc/staterror) (`WIN31/APPS/CALC/SCISTAT.C:390`)
