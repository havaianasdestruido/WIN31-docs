---
title: "CalcWndProc function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALC/SCIPROC.C, lines 36–150. Defined in WIN31/APPS/CALC/SCIPROC.C lines 36 to 150 in the calc module of WIN31-docs."
keywords: ["CalcWndProc", "CalcWndProc", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/calcwndproc"
sidebar_label: "CalcWndProc"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalcWndProc function reference \u00b7 WIN31-docs", "name": "CalcWndProc", "description": "Function defined in WIN31/APPS/CALC/SCIPROC.C, lines 36\u2013150. Defined in WIN31/APPS/CALC/SCIPROC.C lines 36 to 150 in the calc module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/calcwndproc", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "CalcWndProc", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/calcwndproc"}]}, {"@type": "SoftwareSourceCode", "name": "CalcWndProc", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L36-L150"}]}`}</script>
</Head>

# `CalcWndProc`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALC/SCIPROC.C, lines 36–150.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCIPROC.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIPROC.C#L36-L150) |
| Line range | 36–150 |
| Module | [calc](/modules/calc) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `65dd75282e98dfb7…` |
| Symbol ID | `CalcWndProc-81decf39` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L217-L225), lines 217–225
- [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L225), lines 225–225

## Signature

```c
long FAR PASCAL CalcWndProc (hWnd, iMessage, wParam, lParam) HWND hWnd; unsigned iMessage; WORD wParam; LONG lParam;
```

## Full definition

```c
long FAR PASCAL CalcWndProc (hWnd, iMessage, wParam, lParam)
    HWND           hWnd;
    unsigned       iMessage;
    WORD           wParam;
    LONG           lParam;
    {
    short          nID, nTemp;       /* Return value from GetKey & temp.  */
	 double			 fpLocal ;			 /* to save fpNum in paint */

    switch (iMessage)
        {
        case WM_PAINT:
            /* Draw the keys and indicator boxes.                         */
            DrawTheStupidThing();

				/* if an error is pending, then redisplay the error message */
				if  (bError)
				{
					 DisplayError (nPendingError) ;
					 break ;
				}

				/* if the last key hit was an operator then display fpLastNum */
            if  (nTempCom >=AND && nTempCom <=PWR)
				{
                fpLocal = fpNum;
				    fpNum = fpLastNum ;
				    DisplayNum () ;
				    fpNum = fpLocal ;
				}
				else
					 DisplayNum () ;
            break;

        case WM_INITMENUPOPUP:
            /* Gray out the PASTE option if CF_TEXT is not available.     */
            /* nTemp is used here so we only call EnableMenuItem once.    */
	    if (!IsClipboardFormatAvailable(CF_TEXT))
		nTemp=MF_GRAYED | MF_DISABLED;
	    else
		nTemp=MF_ENABLED;

	    EnableMenuItem(GetMenu(hWnd),IDM_PASTE, nTemp);
	    break;

        case WM_LBUTTONDOWN:
            /* Pass the coordinates of the mouse click to GetKey.         */
            nID=GetKey(LOWORD(lParam), HIWORD(lParam));

            /* If nID!=0, a key was hit, so flicker it and do the command */
            if (nID)
                {
                FlipThePuppy(nID);
                ProcessCommands (nID);
                }
            break;


        case WM_COMMAND: /* Interpret all buttons on calculator.          */
            nTemp=0;
            if (HIWORD(lParam)==1 && wParam<=120)
		{
		if (wParam==MOD && nCalc==1)
		    wParam=PERCENT;

                for (;nTemp <NUMKEYS; nTemp++)
                    if (keys[nTemp].id==wParam && keys[nTemp].type!=nCalc)
                        {
                        FlipThePuppy(wParam);
                        break;
			}
		}

            if (nTemp <NUMKEYS)
                ProcessCommands(wParam);
            break;

        case WM_CLOSE:
            DestroyWindow(hgWnd);
            break;

        case WM_DESTROY:
            WinHelp(hgWnd, rgpsz[IDS_HELPFILE], HELP_QUIT, 0L);
            PostQuitMessage(0);
            break;

        case WM_WININICHANGE:
            if (lParam!=0)
                {
                if (lstrcmp((LPSTR)lParam, "colors") &&
                        lstrcmp((LPSTR)lParam, "intl"))
                    break;
                }

            /* Always call if lParam==0 */
            InitSciCalc (FALSE);
            break;

        case WM_SIZE:
            nTemp=SW_SHOW;
            if (wParam==SIZEICONIC)
                nTemp=SW_HIDE;

            if (hStatBox!=0 && (wParam=SIZEICONIC || wParam==SIZENORMAL))
                ShowWindow(hStatBox, nTemp);

            /* Fall through.                                              */


        default:
            return(DefWindowProc(hWnd, iMessage, wParam, lParam));
            //return DefDlgProc(hWnd, iMessage, wParam, lParam);
        }
    return 0L;
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hWnd` | Declared in the signature as `hWnd`. No further role is stated in the source comments. |
| `iMessage` | Declared in the signature as `iMessage`. No further role is stated in the source comments. |
| `wParam` | Declared in the signature as `wParam`. No further role is stated in the source comments. |
| `lParam` | Declared in the signature as `lParam`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `long FAR`.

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
- Global(s) declared for this file referenced by name in the body: `hStatBox`, `nCalc`, `keys`, `fpNum`, `nTempCom`, `nPendingError`, `hWnd`, `iMessage`, `wParam`, `lParam`.
- Calls detected in the body (see Calls section): `drawthestupidthing`, `displayerror`, `displaynum`, `getkey`, `flipthepuppy`, `processcommands`, `lstrcmp`, `initscicalc`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L225) | 225 | call | confirmed |
| WinMain | [WIN31/APPS/CALC/SCIMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMAIN.C#L248) | 248 | address | possible |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 225

/* Exports.                                                               */
long   FAR PASCAL CalcWndProc (HWND, unsigned, WORD, LONG);
BOOL   FAR PASCAL Config (HWND, unsigned, WORD, LONG); /* Config option */
BOOL   FAR PASCAL StatBoxProc (HWND, unsigned, WORD, LONG);
```

```c
// File: WIN31/APPS/CALC/SCIMAIN.C, line 248
        {
        wndclass.style          = NULL;
        wndclass.lpfnWndProc    = CalcWndProc;
        wndclass.cbClsExtra     = 0;
        wndclass.cbWndExtra     = DLGWINDOWEXTRA;
```

## Calls

- [DisplayError](/functions/calc/displayerror) — `void FAR PASCAL DisplayError (short nError)`
- [DisplayNum](/functions/calc/displaynum) — `void DisplayNum ()`
- [DrawTheStupidThing](/functions/calc/drawthestupidthing) — `void NEAR DrawTheStupidThing(void)`
- [FlipThePuppy](/functions/calc/flipthepuppy) — `void NEAR FlipThePuppy(WORD nID)`
- [GetKey](/functions/calc/getkey) — `short NEAR GetKey(WORD x, WORD y)`
- [InitSciCalc](/functions/calc/initscicalc) — `void FAR PASCAL InitSciCalc (BOOL bViewChange)`
- [lstrcmp](/functions/calc/lstrcmp) — `PASCAL lstrcmp (LPSTR, LPSTR)`
- [ProcessCommands](/functions/calc/processcommands) — `void NEAR ProcessCommands(wParam) WORD wParam;`

## Related

No other documented functions are defined in the same file.
