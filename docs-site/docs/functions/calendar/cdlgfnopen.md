---
title: "cDlgfnOpen function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CDLGOPEN.C, lines 116–310. Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 116 to 310 in the calendar module of"
keywords: ["cDlgfnOpen", "cDlgfnOpen", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/cdlgfnopen"
sidebar_label: "cDlgfnOpen"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "cDlgfnOpen function reference \u00b7 WIN31-docs", "name": "cDlgfnOpen", "description": "Function defined in WIN31/APPS/CALENDAR/CDLGOPEN.C, lines 116\u2013310. Defined in WIN31/APPS/CALENDAR/CDLGOPEN.C lines 116 to 310 in the calendar module of", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgfnopen", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "cDlgfnOpen", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/cdlgfnopen"}]}, {"@type": "SoftwareSourceCode", "name": "cDlgfnOpen", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L116-L310"}]}`}</script>
</Head>

# `cDlgfnOpen`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CDLGOPEN.C, lines 116–310.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L116-L310) |
| Line range | 116–310 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `29c03ea8e9fe2b8d…` |
| Symbol ID | `cDlgfnOpen-abadf6d1` |

## Signature

```c
int far PASCAL cDlgfnOpen(hwnd, msg, wParam, lParam) HWND hwnd; unsigned msg; WORD wParam; LONG lParam;
```

## Full definition

```c
int far PASCAL cDlgfnOpen(hwnd, msg, wParam, lParam)
HWND hwnd;
unsigned msg;
WORD wParam;
LONG lParam;
{
    int item;
    char rgch[256];
    int cchFile, cchDir;
    char *pchFile;
    BOOL    fWild;
    static BOOL bRO=FALSE;
    int     result = 2;    /* Assume illegal filename */
    int len, nx;

    switch (msg) {
    case WM_INITDIALOG:
        /* Save the global read-only status. */
        bRO=vfOpenFileReadOnly;

	/* Set edit field with default search spec */
        SetDlgItemText(hwnd, idEditSave, (LPSTR)(szExtSave+1));
        SendDlgItemMessage(hwnd, idEditSave, EM_SETSEL, 0, MAKELONG(6,0));

	/* Don't let user type more than cbRootNameMax bytes in edit ctl. */
        SendDlgItemMessage(hwnd, idEditSave, EM_LIMITTEXT, cbRootNameMax-1, 0L);

	/* fill list box with filenames that match spec, and fill static
	   field with path name */
	if (!DlgDirList(hwnd, (LPSTR)(szExtSave+1), IDCN_LISTBOXDIR, idPathSave, ATTRDIRLIST))
	    EndDialog(hwnd, 0);
	if (!DlgDirList(hwnd, (LPSTR)(szExtSave+1), IDCN_LISTBOX, idPathSave, ATTRFILELIST))
	    EndDialog(hwnd, 0);
	break;

    case WM_COMMAND:
#ifdef NEVER
/*  The following lines are commented out because they introduce this bug:
    When the edit field becomes empty, OK button is not greyed
    SANKAR 06-21-89.
*/
	if (wParam == idEditSave)
	    wParam = ID_EDIT;
#endif
	switch (wParam) {
        case IDOK:
LoadIt:
            vfOpenFileReadOnly=IsDlgButtonChecked(hwnd, IDCN_READONLY);

            if (IsWindowEnabled(GetDlgItem(hwnd, IDOK)))
                {
		/* Get contents of edit field */
		/* Add search spec if it does not contain one. */
		len = 7 + GetWindowTextLength (GetDlgItem(hwnd, IDCN_EDIT));
		GetDlgItemText(hwnd, idEditSave, (LPSTR)szFileNameSave, len);
		lstrcpy((LPSTR)rgch, (LPSTR)szFileNameSave);

		/* Append appropriate extension to user's entry */
		cDlgAddCorrectExtension(rgch, TRUE);

		/* Try to open directory.  If successful, fill listbox with
		   contents of new directory.  Otherwise, open datafile. */
                if (cFSearchSpec(rgch))
                    {
                    if (DlgDirList(hwnd, (LPSTR)rgch, IDCN_LISTBOXDIR, idPathSave, ATTRDIRLIST))
                        {
                        lstrcpy((LPSTR)szFileNameSave, (LPSTR)rgch);
                        DlgDirList(hwnd, (LPSTR)rgch, IDCN_LISTBOX, idPathSave, ATTRFILELIST);
			SetDlgItemText(hwnd, idEditSave, (LPSTR)szFileNameSave);
			break;
                        }
                    }


		cDlgAddCorrectExtension(szFileNameSave, FALSE);
		/* If no directory list and filename contained search spec,
		   honk and don't try to open. */
		if (cFSearchSpec(szFileNameSave)) {
		    MessageBeep(0);
		    break;
		}

		/* Make filename upper case and if it's a legal dos
		   name, try to open the file. */
		AnsiUpper((LPSTR)szFileNameSave);
		if (cDlgCheckFileName(szFileNameSave)) {
		    result = 1;
		    *pfpSave = OpenFile((LPSTR)szFileNameSave, (LPOFSTRUCT)rgbOpenSave, OF_PROMPT+OF_CANCEL);
		    if ((*pfpSave == -1) &&
			(((POFSTRUCT)rgbOpenSave)->nErrCode == 0))
                            result = 2;
            else    {        /* successful file open */
                strcpy(szLastDir, ((POFSTRUCT)rgbOpenSave)->szPathName);
                szLastDir[strlen(szLastDir)-strlen(szFileNameSave)] = 0;
            }
        }
		EndDialog(hwnd, result);
	    }
	    break;

	case IDCANCEL:
            /* User pressed cancel.  Just take down dialog box. */
            vfOpenFileReadOnly=bRO; /* And restore this. */
	    EndDialog(hwnd, 0);
	    break;

	/* User single clicked or doubled clicked in listbox -
	   Single click means fill edit box with selection.
	   Double click means go ahead and open the selection. */
	case IDCN_LISTBOX:
	case IDCN_LISTBOXDIR:
	    switch (HIWORD(lParam)) {

	    /* Single click case */
	    case 1:
                GetDlgItemText(hwnd, idEditSave, (LPSTR)rgch, cbRootNameMax+1);

		/* Get selection, which may be either a prefix to a new search
		   path or a filename. DlgDirSelect parses selection, and
                   appends a backslash if selection is a prefix */

                if (wParam==IDCN_LISTBOXDIR)
                    SendDlgItemMessage(hwnd, IDCN_LISTBOX, LB_SETCURSEL, -1, 0L);
                else
                    SendDlgItemMessage(hwnd, IDCN_LISTBOXDIR, LB_SETCURSEL, -1, 0L);

                nx=DlgDirSelect(hwnd, szFileNameSave, wParam);

                if (nx)
                    {
		    cchDir = lstrlen((LPSTR)szFileNameSave);
		    cchFile = lstrlen((LPSTR)rgch);
		    pchFile = rgch+cchFile;

                    /* Now see if there are any wild characters (* or ?) in
		       edit field.  If so, append to prefix. If edit field
		       contains no wild cards append default search spec
		       which is  "*.TXT" for notepad. */
		    fWild = (*pchFile == '*' || *pchFile == ':');
		    while (pchFile > rgch) {
			pchFile = (char *)LOWORD((LONG)AnsiPrev((LPSTR)(rgch), (LPSTR)pchFile));
			if (*pchFile == '*' || *pchFile == '?')
			    fWild = TRUE;
			if (*pchFile == '\\' || *pchFile == ':') {
			    pchFile = (char *)LOWORD((LONG)AnsiNext((LPSTR)pchFile));
			    break;
			}
		    }
		    if (fWild)
			lstrcpy((LPSTR)szFileNameSave + cchDir, (LPSTR)pchFile);
		    else
			lstrcpy((LPSTR)szFileNameSave + cchDir, (LPSTR)(szExtSave+1));
		}

		/* Set edit field to entire file/path name. */
		SetDlgItemText(hwnd, idEditSave, (LPSTR)szFileNameSave);

		break;

	    /* Double click case - first click has already been processed
	       as single click */
	    case 2:
		/* Basically the same as ok.  If new selection is directory,
                   open it and list it.  Otherwise, open file. */
#if NEVER
/* None of this code is necessary.  A double click is more than basically the
   same as pressing OK, it is EXACTLY the same as pressing OK.  No point in
   duplicating all this code, especially since it will bring up 2 consecutive
   System-Modal Dialogs if the path investigated references drive A with the
   door open.   Clark Cyr, 14 August 1989                                     */

                DlgDirList(hwnd, szFileNameSave, IDCN_LISTBOX, idPathSave,ATTRFILELIST);

                if (DlgDirList (hwnd, szFileNameSave, IDCN_LISTBOXDIR,IDCN_PATH, ATTRDIRLIST))
                    {
		    SetDlgItemText(hwnd, idEditSave, (LPSTR)szFileNameSave);
		    break;
                    }
#endif
		goto LoadIt;	/* go load it up */
	    }
	    break;

	case IDCN_EDIT:
	    cDlgCheckOkEnable(hwnd, idEditSave, HIWORD(lParam));
	    break;

	default:
	    return(FALSE);
	}
    default:
	return FALSE;
    }
    return(TRUE);
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hwnd` | Declared in the signature as `hwnd`. No further role is stated in the source comments. |
| `msg` | Declared in the signature as `msg`. No further role is stated in the source comments. |
| `wParam` | Declared in the signature as `wParam`. No further role is stated in the source comments. |
| `lParam` | Declared in the signature as `lParam`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `int far PASCAL`.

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
- Build conditions enclosing this definition: #if 0.
- Global(s) declared for this file referenced by name in the body: `szLastDir`, `idEditSave`, `idPathSave`, `szExtSave`, `szFileNameSave`, `pfpSave`, `rgbOpenSave`, `cbRootNameMax`, `far`, `hwnd`, `msg`, `wParam`, `lParam`, `hwnd`, `s`, `TRUE`, `FALSE`, `FALSE`.
- Calls detected in the body (see Calls section): `lstrcpy`, `cdlgaddcorrectextension`, `cfsearchspec`, `cdlgcheckfilename`, `lstrlen`, `cdlgcheckokenable`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| cDlgOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L108) | 108 | address | possible |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 108
    rgbOpenSave = rgbOpenIn;
    pfpSave = pfp;
    lpProc = MakeProcInstance(cDlgfnOpen, hInstance);
    fResult = DialogBox(hInstance, MAKEINTRESOURCE(idDlgIn), hwndParent, lpProc );
    FreeProcInstance(lpProc);
```

## Calls

- [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) — `void cDlgAddCorrectExtension(char *szEdit, WORD fSearching)`
- [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) — `BOOL PASCAL cDlgCheckFilename(pch) register char *pch;`
- [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) — `void PASCAL cDlgCheckOkEnable(hwnd, idEdit, message) HWND hwnd; int idEdit; unsigned message;`
- [cFSearchSpec](/functions/calendar/cfsearchspec) — `BOOL PASCAL cFSearchSpec(sz) register char *sz;`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`

## Related

- [cDlgOpen](/functions/calendar/cdlgopen) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:84`)
- [cDlgCheckOkEnable](/functions/calendar/cdlgcheckokenable) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:315`)
- [cDlgAddCorrectExtension](/functions/calendar/cdlgaddcorrectextension) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:327`)
- [cDlgCheckFilename](/functions/calendar/cdlgcheckfilename) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:373`)
- [cIsChLegal](/functions/calendar/cischlegal) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:509`)
- [cFSearchSpec](/functions/calendar/cfsearchspec) (`WIN31/APPS/CALENDAR/CDLGOPEN.C:536`)
