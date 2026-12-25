---
title: "lstrlen function reference · WIN31-docs"
description: "Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 259–259. Defined in WIN31/APPS/CALC/SCICALC.H lines 259 to 259 in"
keywords: ["lstrlen", "lstrlen", "calc", "C", "WIN31-docs", "API reference"]
slug: "/functions/calc/lstrlen"
sidebar_label: "lstrlen"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "lstrlen function reference \u00b7 WIN31-docs", "name": "lstrlen", "description": "Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 259\u2013259. Defined in WIN31/APPS/CALC/SCICALC.H lines 259 to 259 in", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/lstrlen", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calc", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calc"}, {"@type": "ListItem", "position": 3, "name": "lstrlen", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calc/lstrlen"}]}, {"@type": "SoftwareSourceCode", "name": "lstrlen", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L259"}]}`}</script>
</Head>

# `lstrlen`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function prototype (no definition in this file) defined in WIN31/APPS/CALC/SCICALC.H, lines 259–259.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L259) |
| Line range | 259–259 |
| Module | [calc](/modules/calc) |
| Linkage | external (prototype, no definition in this file) |
| Kind | prototype |
| Build conditions | #if 0 |
| Source hash (SHA-256) | `912eae7b9ac1e33b…` |
| Symbol ID | `lstrlen-fe8118e4` |

## Signature

```c
PASCAL lstrlen (LPSTR)
```

## Declaration

_External prototype: no definition was found in the documented scope._

```c
PASCAL lstrlen (LPSTR) ;
```

## Description

No descriptive comment precedes this function prototype (no definition in this file) in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `LPSTR` | Unnamed parameter declared as `LPSTR`. |

### Returns

Prototype only: the return type comes from the declaration; see the linked definition page if one exists in this documentation set.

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

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| (file scope) | [WIN31/APPS/CALC/SCICALC.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICALC.H#L259) | 259 | call | confirmed |
| ProcessCommands | [WIN31/APPS/CALC/SCICOMM.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCICOMM.C#L658) | 658 | call | confirmed |
| DisplayNum | [WIN31/APPS/CALC/SCIDISP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDISP.C#L93) | 93 | call | confirmed |
| DisplayNum | [WIN31/APPS/CALC/SCIDISP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDISP.C#L144) | 144 | call | confirmed |
| DisplayNum | [WIN31/APPS/CALC/SCIDISP.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDISP.C#L250) | 250 | call | confirmed |
| DrawTheStupidThing | [WIN31/APPS/CALC/SCIDRAW.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIDRAW.C#L209) | 209 | call | confirmed |
| SetFinText | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L168) | 168 | call | confirmed |
| SetFinText | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L195) | 195 | call | confirmed |
| SetFinText | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L196) | 196 | call | confirmed |
| SetFinComment | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L262) | 262 | call | confirmed |
| SetFinComment | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L265) | 265 | call | confirmed |
| SetFinComment | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L266) | 266 | call | confirmed |
| SetFinComment | [WIN31/APPS/CALC/SCIFIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIFIN.C#L268) | 268 | call | confirmed |
| MenuFunctions | [WIN31/APPS/CALC/SCIMENU.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALC/SCIMENU.C#L104) | 104 | call | confirmed |
| CalWinIniChange | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L794) | 794 | call | confirmed |
| CalWinIniChange | [WIN31/APPS/CALENDAR/CAL.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL.C#L848) | 848 | call | confirmed |
| DispTime | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L146) | 146 | call | confirmed |
| DispDate | [WIN31/APPS/CALENDAR/CAL2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CAL2.C#L255) | 255 | call | confirmed |
| AddDefExt | [WIN31/APPS/CALENDAR/CALCMD2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALCMD2.C#L801) | 801 | call | confirmed |
| ScrollUpDay | [WIN31/APPS/CALENDAR/CALDAY.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALDAY.C#L615) | 615 | call | confirmed |
| PFileInPath | [WIN31/APPS/CALENDAR/CALFILE2.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALFILE2.C#L1224) | 1224 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L154) | 154 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L157) | 157 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L159) | 159 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L161) | 161 | call | confirmed |
| CalInit | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L366) | 366 | call | confirmed |
| PrintDate | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L432) | 432 | call | confirmed |
| PrintLine | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L625) | 625 | call | confirmed |
| TranslateString | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L756) | 756 | call | confirmed |
| TranslateString | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L778) | 778 | call | confirmed |
| TranslateString | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L875) | 875 | call | confirmed |
| BeginPrint | [WIN31/APPS/CALENDAR/CALPRINT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALPRINT.C#L930) | 930 | call | confirmed |
| cDlgfnOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L246) | 246 | call | confirmed |
| cDlgfnOpen | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L247) | 247 | call | confirmed |
| cDlgAddCorrectExtension | [WIN31/APPS/CALENDAR/CDLGOPEN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CDLGOPEN.C#L335) | 335 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALC/SCICALC.H, line 259
/* Some undocumented Windows stuff.  Safe to use since most of Windows    */
/* uses these calls.                                                      */
int   FAR PASCAL lstrlen (LPSTR) ;
LPSTR FAR PASCAL lstrcpy (LPSTR, LPSTR) ;
LPSTR FAR PASCAL lstrcat (LPSTR, LPSTR) ;
```

```c
// File: WIN31/APPS/CALC/SCICOMM.C, line 658
                DisplayNum ();

            nx=lstrlen(szfpNum);

            /* Test for exponent and exit if already active.              */
```

```c
// File: WIN31/APPS/CALC/SCIDISP.C, line 93

        gcvt(y, DIGITS, szJunk);    /* Convert it.                        */
        nTemp=lstrlen(szJunk);

        if (y<1.0 && y>=.1 && bFE==TRUE)
```

```c
// File: WIN31/APPS/CALC/SCIDISP.C, line 144
				
            lstrcat(szJunk, szTemp);
            nTemp=lstrlen(szJunk);
        }

```

```c
// File: WIN31/APPS/CALC/SCIDISP.C, line 250
	    set the ERROR flag on & beep else display the string */

	 nTemp = lstrlen (szJunk) ;
    if  ((!nCalc && (nTemp > XCHARS)) || ( nCalc && (nTemp > XCHARSTD)))
	 {
```

```c
// File: WIN31/APPS/CALC/SCIDRAW.C, line 209

        /* Get length of text to write inside key.                        */
	nTemp=lstrlen(rgpsz[nx]);

        /* Get the pixel width of the key text so we can center it.       */
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 168
      ShowWindow (hTemp,SW_SHOW);
   }
   lpTemp += lstrlen (lpTemp) + 1;

   /* Set the variable titles and values */
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 195
                                        i * 2 * sizeof (int))));
      }
      lpTemp += lstrlen (lpTemp) + 1;
      lpTemp += lstrlen (lpTemp) + 1;
   }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 196
      }
      lpTemp += lstrlen (lpTemp) + 1;
      lpTemp += lstrlen (lpTemp) + 1;
   }
   nFinDisp = nTemp;
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 262
   lpTemp = (LPSTR) (fs[nFinMode]->bExtra + fs[nFinMode]->nNumEntry *
                     2 * sizeof (int));
   lpTemp += lstrlen (lpTemp) + 1;

   for (i = 0; i < nComment; i++) {
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 265

   for (i = 0; i < nComment; i++) {
      lpTemp += lstrlen (lpTemp) + 1;
      lpTemp += lstrlen (lpTemp) + 1;
   }
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 266
   for (i = 0; i < nComment; i++) {
      lpTemp += lstrlen (lpTemp) + 1;
      lpTemp += lstrlen (lpTemp) + 1;
   }
   lpTemp += lstrlen (lpTemp) + 1;
```

```c
// File: WIN31/APPS/CALC/SCIFIN.C, line 268
      lpTemp += lstrlen (lpTemp) + 1;
   }
   lpTemp += lstrlen (lpTemp) + 1;

   ShowWindow (hTemp,SW_HIDE);
```

```c
// File: WIN31/APPS/CALC/SCIMENU.C, line 104
				if  (!bDecp)
				{
					 nx = lstrlen (szJunk) ;
					 if  (szJunk [nx-1] == szDec [0])
					     szJunk [nx-1] = 0 ;
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 794
        {

        for (nx=0; nx < lstrlen((LPSTR)chPageText[id]); nx++)
            if (chPageText[id][nx]==ch)
                chPageText[id][nx]=szDec[0];
```

```c
// File: WIN31/APPS/CALENDAR/CAL.C, line 848
      {
	GetTimeSz ( SAMPLETIME, sz);
	iSuffixWid = LOWORD(GetTextExtent(hDispDC,&sz[6],lstrlen((LPSTR)&sz[6])));
	cchTimeMaxDBCS =iSuffixWid / LOWORD(GetTextExtent(hDispDC,vszBlank,1));
	ReleaseDC (NULL, hDispDC);
```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 146

     /* Output the time. */
     TextOut (hDC, vcxFont, vcyExtLead, (LPSTR)sz,  lstrlen((LPSTR)sz));
     }

```

```c
// File: WIN31/APPS/CALENDAR/CAL2.C, line 255
      * color.
      */
     TextOut (hDC, vxcoDate+2, vcyExtLead, (LPSTR)sz, lstrlen ((LPSTR)sz));
     SetBkMode(hDC,OPAQUE);
     }
```

```c
// File: WIN31/APPS/CALENDAR/CALCMD2.C, line 801
    register int ch;

    pch1 = sz + lstrlen(sz);

    while ((ch = *pch1) != '.' && ch != '\\' && ch != ':' && pch1 > sz)
```

```c
// File: WIN31/APPS/CALENDAR/CALDAY.C, line 615
#if FIXEDFONTWIDTH
               sz=(vtld[0].tm < TMNOON ? sz1159 : sz2359);
               TextOut(hDC, vxcoAmPm, vycoQdFirst, sz , lstrlen(sz));
#else
	       cch = GetTimeSz (vtld[0].tm, sz);
```

<details>
<summary>Additional use sites</summary>

```c
// File: WIN31/APPS/CALENDAR/CALFILE2.C, line 1224

    /* Strip path/drive specification from name if there is one */
    pch = (char *)AnsiPrev((LPSTR)sz, (LPSTR)(sz + lstrlen((LPSTR)sz)));
    while (pch > sz)
        {
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 154
      */
     lstrcpy((LPSTR)vszFilterSpec, (LPSTR)vszFilterText);
     pszFilterSpec += lstrlen ((LPSTR)vszFilterSpec) + 1;
     lstrcpy((LPSTR)pszFilterSpec++, (LPSTR)"*");
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)vszFileExtension);
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 157
     lstrcpy((LPSTR)pszFilterSpec++, (LPSTR)"*");
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)vszFileExtension);
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)vszAllFiles);
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 159
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)vszAllFiles);
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)"*.*");
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 161
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)"*.*");
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
     *pszFilterSpec = '\0';
     *vszCustFilterSpec = '\0';
```

```c
// File: WIN31/APPS/CALENDAR/CALINIT.C, line 366
     cchTimeMax   = 2*vcxFontMax / BlankWidth;
#ifdef DBCS
     iSuffixWid   = LOWORD(GetTextExtent(hDC, (psz+6), lstrlen((LPSTR)(psz+6))));
     cchTimeMaxDBCS = iSuffixWid / BlankWidth;
#endif
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 432

CheckMarg:
               if (lstrlen(vpchPrintBuf) > (hChars-viRightMarginLen))
                   {
                   lstrcpy(szTemp, vpchPrintBuf+hChars-viRightMarginLen);
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 625

	  TextOut (vhDCPrint, 0, vclnPrinted * vcyPrintLineToLine,
	   (LPSTR)vpchPrintBuf,  lstrlen ((LPSTR)vpchPrintBuf));
	  vclnPrinted++;
	  }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 756

                    /* Update insertion position. */
                    nIndex[nAlign] += lstrlen((LPSTR)ptr);
                }
            else
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 778
                    itoa(viCurrentPage+page, buf, 10);
                    lstrcpy((LPSTR)(chBuff[nAlign]+nIndex[nAlign]), (LPSTR)buf);
                    nIndex[nAlign] += lstrlen((LPSTR)buf);
                    src--;
                }
```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 875


        return lstrlen(szHeadFoot);
    }

```

```c
// File: WIN31/APPS/CALENDAR/CALPRINT.C, line 930
     EnableWindow (vhwnd0, FALSE);

     if ((iErr = Escape(vhDCPrint, STARTDOC, lstrlen((LPSTR)rgchWindowText),
			(LPSTR)rgchWindowText, (LPSTR)0)) < 0) {
     	     EnableWindow (vhwnd0, TRUE);
```

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 246
                if (nx)
                    {
		    cchDir = lstrlen((LPSTR)szFileNameSave);
		    cchFile = lstrlen((LPSTR)rgch);
		    pchFile = rgch+cchFile;
```

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 247
                    {
		    cchDir = lstrlen((LPSTR)szFileNameSave);
		    cchFile = lstrlen((LPSTR)rgch);
		    pchFile = rgch+cchFile;

```

```c
// File: WIN31/APPS/CALENDAR/CDLGOPEN.C, line 335
    int     cchEdit;

    pchT = pchLast = (char *)LOWORD((LONG)AnsiPrev((LPSTR)szEdit, (LPSTR)(szEdit + (cchEdit = lstrlen((LPSTR)szEdit)))));

    if ((*pchLast == '.' && *(AnsiPrev((LPSTR)szEdit, (LPSTR)pchLast)) == '.') && cchEdit == 2)
```

</details>

## Calls

No calls to documented-scope functions were detected in this body.

## Related

No other documented functions are defined in the same file.
