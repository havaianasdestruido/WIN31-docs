---
title: "CallSaveAsDialog function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 28–77. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 28 to 77 in the calendar module of WIN31-docs."
keywords: ["CallSaveAsDialog", "CallSaveAsDialog", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/callsaveasdialog"
sidebar_label: "CallSaveAsDialog"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CallSaveAsDialog function reference \u00b7 WIN31-docs", "name": "CallSaveAsDialog", "description": "Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 28\u201377. Defined in WIN31/APPS/CALENDAR/CALCMD2.C lines 28 to 77 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/callsaveasdialog", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CallSaveAsDialog", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/callsaveasdialog"}]}, {"@type": "SoftwareSourceCode", "name": "CallSaveAsDialog", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L28-L77"}]}`}</script>
</Head>

# `CallSaveAsDialog`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALCMD2.C, lines 28–77.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L28-L77) |
| Line range | 28–77 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `1cb2a47dcb63ba67…` |
| Symbol ID | `CallSaveAsDialog-f9ef43b0` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L318), lines 318–318

## Signature

```c
BOOL PASCAL CallSaveAsDialog ()
```

## Full definition

```c
BOOL PASCAL CallSaveAsDialog ()
{
     char szSaveFileSpec [CCHFILESPECMAX] = "";
     char szAnsiFileSpec [CCHFILESPECMAX];
     extern char szLastDir[];
     BOOL bSuccess;

     /* default selection in edit window */
#if 0
     lstrcpy ((LPSTR)szSaveFileSpec, OFStruct[IDFILEORIGINAL].szPathName);
#else
     OemToAnsi (OFStruct[IDFILEORIGINAL].szPathName, (LPSTR)szSaveFileSpec);
#endif

     /* set up the variable fields of the OPENFILENAME struct. (the constant
      * fields have been sel in CalInit()
      */
     vOFN.lpstrFile	    = szSaveFileSpec;
     vOFN.lpstrInitialDir   = szLastDir;
     vOFN.lpstrTitle	    = vszSaveasCaption;
     vOFN.Flags 	    = OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;	   /* always 0 for SaveAs */

     /* All long pointers should be defined immediately before the call.
      * L.Raman - 2/12/91
      */
     vOFN.lpstrFilter	    = (LPSTR)vszFilterSpec;
     vOFN.lpstrCustomFilter = (LPSTR)vszCustFilterSpec;
     vOFN.lpstrDefExt	    = vszFileExtension + 1;   /* point to "CAL" */

     LockData(0);
     bSuccess = GetSaveFileName(&vOFN);
     UnlockData(0);
     if ( bSuccess ){

/* GetSaveFileName already gives it to you in ANSI characters.
 *                               20 June 1991   Clark Cyr
 */
#if 0
	 OemToAnsi(vOFN.lpstrFile, (LPSTR)szAnsiFileSpec);   /*FSaveFile expects ANSI chrs  fgd 12/12/89*/
#else
	 lstrcpy((LPSTR)szAnsiFileSpec, vOFN.lpstrFile);
#endif
	 return FSaveFile (szAnsiFileSpec, FALSE);
     }

     if(CommDlgExtendedError())
     	 AlertBox (vszOutOfMemory, (char *) NULL, MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);

     return FALSE;
}
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

This function declares no parameters.

### Returns

Returns a value of the declared type `BOOL`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`.
- Calls detected in the body (see Calls section): `lstrcpy`, `fsavefile`, `alertbox`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| CalCommand | [WIN31/APPS/CALENDAR/CALCMD.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD.C#L100) | 100 | call | confirmed |
| FCheckSave | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L854) | 854 | call | confirmed |
| FCheckSave | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L866) | 866 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L318) | 318 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALCMD.C, line 100

	  case IDCM_SAVEAS:
	       CallSaveAsDialog();
               break;

```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 854
               * different name, thus not losing changes. */

	      CallSaveAsDialog();
	      return (TRUE);
              }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 866
			 return (FSaveFile (vszFileSpec, TRUE));
		    else
			 return CallSaveAsDialog();

	       case IDCANCEL:
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 318
VOID PASCAL     DateTimeAlert(BOOL, int);
BOOL PASCAL     far MergeStrings();
BOOL PASCAL	CallSaveAsDialog ();


```

## Calls

- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [FSaveFile](/functions/calendar/fsavefile) — `BOOL PASCAL FSaveFile (szFileSpec, fOverwrite) char *szFileSpec; /* Name of the file to save to. ANSI STRING. */ BOOL fOverwrite; /* TRUE means the old copy of the file with same name in the same directory as the new file should be overwritten by the new one if the Save is successful. */`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`

## Related

- [FnPageSetup](/functions/calendar/fnpagesetup) (`WIN31/APPS/CALENDAR/CALCMD2.C:91`)
- [CheckMarginNums](/functions/calendar/checkmarginnums) (`WIN31/APPS/CALENDAR/CALCMD2.C:162`)
- [FnDate](/functions/calendar/fndate) (`WIN31/APPS/CALENDAR/CALCMD2.C:225`)
- [FnControls](/functions/calendar/fncontrols) (`WIN31/APPS/CALENDAR/CALCMD2.C:280`)
- [FnSpecialTime](/functions/calendar/fnspecialtime) (`WIN31/APPS/CALENDAR/CALCMD2.C:356`)
- [FnDaySettings](/functions/calendar/fndaysettings) (`WIN31/APPS/CALENDAR/CALCMD2.C:517`)
- [FnMarkDay](/functions/calendar/fnmarkday) (`WIN31/APPS/CALENDAR/CALCMD2.C:641`)
- [AlertBox](/functions/calendar/alertbox) (`WIN31/APPS/CALENDAR/CALCMD2.C:715`)
- [MergeStrings](/functions/calendar/mergestrings) (`WIN31/APPS/CALENDAR/CALCMD2.C:743`)
- [AddDefExt](/functions/calendar/adddefext) (`WIN31/APPS/CALENDAR/CALCMD2.C:795`)
- [CheckButtonEnable](/functions/calendar/checkbuttonenable) (`WIN31/APPS/CALENDAR/CALCMD2.C:815`)
- [FCheckSave](/functions/calendar/fchecksave) (`WIN31/APPS/CALENDAR/CALCMD2.C:833`)
- [RecordEdits](/functions/calendar/recordedits) (`WIN31/APPS/CALENDAR/CALCMD2.C:885`)
- [DateTimeAlert](/functions/calendar/datetimealert) (`WIN31/APPS/CALENDAR/CALCMD2.C:898`)
