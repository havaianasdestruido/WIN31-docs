---
title: "CalInit function reference · WIN31-docs"
description: "Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 41–650. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 41 to 650 in the calendar module of WIN31-docs."
keywords: ["CalInit", "CalInit", "calendar", "C", "WIN31-docs", "API reference"]
slug: "/functions/calendar/calinit"
sidebar_label: "CalInit"
---

import Head from '@docusaurus/Head';

<Head>
<script type="application/ld+json">{`{"@context": "https://schema.org", "@graph": [{"@type": "TechArticle", "headline": "CalInit function reference \u00b7 WIN31-docs", "name": "CalInit", "description": "Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 41\u2013650. Defined in WIN31/APPS/CALENDAR/CALINIT.C lines 41 to 650 in the calendar module of WIN31-docs.", "url": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calinit", "inLanguage": "en", "isPartOf": {"@type": "WebSite", "name": "WIN31-docs", "url": "https://havaianasdestruido.github.io/WIN31-docs/"}}, {"@type": "BreadcrumbList", "itemListElement": [{"@type": "ListItem", "position": 1, "name": "WIN31-docs", "item": "https://havaianasdestruido.github.io/WIN31-docs/"}, {"@type": "ListItem", "position": 2, "name": "calendar", "item": "https://havaianasdestruido.github.io/WIN31-docs/modules/calendar"}, {"@type": "ListItem", "position": 3, "name": "CalInit", "item": "https://havaianasdestruido.github.io/WIN31-docs/functions/calendar/calinit"}]}, {"@type": "SoftwareSourceCode", "name": "CalInit", "codeRepository": "https://github.com/havaianasdestruido/WIN31-docs", "programmingLanguage": "C", "fileLocation": "https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L41-L650"}]}`}</script>
</Head>

# `CalInit`

> **Inferred summary** (no descriptive comment precedes this definition in the source): Function defined in WIN31/APPS/CALENDAR/CALINIT.C, lines 41–650.

## Metadata

| Field | Value |
| --- | --- |
| Language | C |
| File | [WIN31/APPS/CALENDAR/CALINIT.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALINIT.C#L41-L650) |
| Line range | 41–650 |
| Module | [calendar](/modules/calendar) |
| Linkage | external linkage |
| Kind | function |
| Build conditions | None detected |
| Source hash (SHA-256) | `315547524b3c3415…` |
| Symbol ID | `CalInit-b2a00109` |

Declarations in headers (same signature family):

- [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L403), lines 403–403

## Signature

```c
BOOL PASCAL far CalInit (hInstance, hPrevInstance, lpszCmdLine, cmdShow) HANDLE hInstance; HANDLE hPrevInstance; LPSTR lpszCmdLine; int cmdShow;
```

## Full definition

```c
BOOL PASCAL far CalInit (hInstance, hPrevInstance, lpszCmdLine, cmdShow)
     HANDLE hInstance;
     HANDLE hPrevInstance;
     LPSTR  lpszCmdLine;
     int    cmdShow;
     {
     BITMAP	    bmBell;
     WNDCLASS	WndClass;
     HDC	    hDC;
     TEXTMETRIC Metrics;
     int i;
     int cyUseable;
     char   *pch;
     int    cchRemaining, cch, cxWnd2C, cyWnd2C, cyT;
     HANDLE hStrings;
     int    tm, TimeSetting;
     int    BlankWidth;   /* width (in pixels) of a blank char */
     char * pszFilterSpec = vszFilterSpec;  /* temp. var. for creating filter text */

#ifdef DBCS
     char   sz[16];		/* We need 6 more bytes for DBCS time suffix. */
     extern int cchTimeMaxDBCS; /* We need special variable for adjusting     */
     int    iSuffixWid; 	/* position of blank for erase, or vxcoQdFirst*/
#else
     char   sz[10];
#endif
     char   *psz=sz;

#ifdef JAPAN
     DWORD  dwWnd2CStyle;	// Style flag for Wnd2C
     RECT   rcWnd0Client;
#endif

     /* Remember our instance handle. */
     vhInstance = hInstance;

     /* Assume this string is longer for initialization. */
     vfHour24    = FALSE;
     TimeSetting = GTS_12HOUR;

#ifdef JAPAN
     tm = 1;
#else
     tm = 0;
#endif

     /* determine time setting from "International" section of win.ini */
     if (GetProfileInt((LPSTR)"intl", "iTime", tm))
        if (tm = 1)
            {
	    TimeSetting = GTS_24HOUR;
	    vfHour24 = TRUE;
            }

     InitTimeDate(vhInstance, TimeSetting);
     InitLongTimeDate(TimeSetting);

     /* Load strings from resource file. */
     hStrings=LocalAlloc(LPTR, cchRemaining=CCHSTRINGSMAX);

     pch=(char *)(hStrings);
     if (!pch)
	  return (FALSE);


     for (i=0; i <= CSTRINGS; i++)
	  {
          cch=1+LoadString(hInstance, i, (LPSTR)pch, cchRemaining);

	  /* If LoadString failed, not enough memory. */
          if (cch < 2)
              {
              MessageBeep(0);
              return FALSE;
              }
	  vrgsz [i] = pch;
	  pch += cch;

	  /* If we run out of space it means that CCHSTRINGSMAX is too small.
	     This should only happen when someone changes the strings in the
	     .RC file, and returning FALSE should prevent them from shipping
	     the new version without increasing CCHSTRINGSMAX (and possibly
	     the initial heap size in the .DEF file).
	     Note - we fail on the boundary condition that cchRemaining == 0
	     because last loadstring will trim the size of the string loaded
	     to be <= cchRemaining.
	  */
	  if ((cchRemaining -= cch) <= 0)
	       return (FALSE);
          }


     LocalReAlloc(hStrings, CCHSTRINGSMAX-cchRemaining, LPTR);
     wMerge=*(unsigned *)vrgsz[IDS_MERGE1];


     /* Get default Page Setup stuff. */
     for (i=IDS_HEADER; i<=IDS_BOTTOM; i++)
         LoadString(hInstance, i, (LPSTR)chPageText[i-IDS_HEADER], PT_LEN);

     /* Allocate the DRs. */
     if (!AllocDr ())
	return FALSE;

     /* Create the brushes. */
     if (!CreateBrushes ())
        /* Destroy any brushes that were created on failure. */
        return CalTerminate(0);

     /* construct default filter string in the required format for
      * the new FileOpen and FileSaveAs dialogs
      */
     lstrcpy((LPSTR)vszFilterSpec, (LPSTR)vszFilterText);
     pszFilterSpec += lstrlen ((LPSTR)vszFilterSpec) + 1;
     lstrcpy((LPSTR)pszFilterSpec++, (LPSTR)"*");
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)vszFileExtension);
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)vszAllFiles);
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
     lstrcpy((LPSTR)pszFilterSpec, (LPSTR)"*.*");
     pszFilterSpec += lstrlen((LPSTR)pszFilterSpec) + 1;
     *pszFilterSpec = '\0';
     *vszCustFilterSpec = '\0';

     /* Get cursors. */
     if (!(vhcsrArrow = LoadCursor (NULL, IDC_ARROW)))
        return CalTerminate(0);

     if (!(vhcsrIbeam = LoadCursor (NULL, IDC_IBEAM)))
        return CalTerminate(0);

     if (!(vhcsrWait = LoadCursor (NULL, IDC_WAIT)))
	return CalTerminate(0);



     if (hPrevInstance == (HANDLE)NULL)
	  {
	  /* There is no previous instance, so we must register our
           * window classes.
           */

          FillBuf ((BYTE *)&WndClass, sizeof (WNDCLASS), 0);

	  if (!(WndClass.hIcon = LoadIcon (hInstance, MAKEINTRESOURCE(1))))
            return CalTerminate(0);

          WndClass.lpszMenuName  = MAKEINTRESOURCE(1);
	  WndClass.lpszClassName = (LPSTR)"CalWndMain",
          WndClass.hInstance     = hInstance;
          WndClass.style         = CS_VREDRAW | CS_HREDRAW |
                                   CS_DBLCLKS | CS_BYTEALIGNCLIENT;
          WndClass.lpfnWndProc   = CalWndProc;

	  /* Register CalWndMain. */
	  if (!RegisterClass ((LPWNDCLASS)&WndClass))
	       return CalTerminate(0);

          WndClass.lpszMenuName  = (LPSTR)NULL;
	  WndClass.lpszClassName = (LPSTR)"CalWndSub";

	  /* Register CalWndSub. */
	  if (!RegisterClass ((LPWNDCLASS)&WndClass))
	       return CalTerminate(0);
	  }

     /* Bind the data segment of this instance to the dialog functions. */
     for (i=0; i < CIDD; i++)
	  {
	  if (vrglpfnDialog[i] )
	      {
	      vrglpfnDialog[i]=MakeProcInstance(vrglpfnDialog [i], hInstance);
	      if (!vrglpfnDialog[i])
		  return CalTerminate(0);
	      }
	  }

     /* Load in the accelerators. */
     vhAccel=LoadAccelerators(hInstance, MAKEINTRESOURCE(1));
     if (!vhAccel)
	return CalTerminate(0);

     /*   Get bitmaps.
      *   If LoadBitmaps returns false, must delete those that were loaded.
      */
     if (!LoadBitmaps(hInstance))
	return CalTerminate(1);


     /* Get a screen DC. */
     hDC=GetDC(NULL);

     /* Fetch the text metrics of the system font. */
     GetTextMetrics (hDC, (LPTEXTMETRIC)(&Metrics));

     /* Create a memory DC for BitBlts. */
     vhDCMemory=CreateCompatibleDC(hDC);
     if (!vhDCMemory)
	return CalTerminate(1);

     /* Release the the DC.  */
     ReleaseDC (NULL, hDC);

     /* Remember the text metrics we care about. */
     vcyFont    = Metrics.tmHeight;
     vcxFont    = Metrics.tmAveCharWidth;
     vcxFontMax = Metrics.tmMaxCharWidth;
     vcyDescent = Metrics.tmDescent;
     vcyExtLead = Metrics.tmExternalLeading;

     if (vcyExtLead == 0)
          vcyExtLead=max(1, vcyFont/8);

     vcyLineToLine=vcyExtLead+vcyFont;

     /* Fetch some system metrics. */
     vcxBorder     = GSM(SM_CXBORDER);
     vcyBorder     = GSM(SM_CYBORDER);
     vcxVScrollBar = GSM(SM_CXVSCROLL);
     vcxHScrollBar = GSM(SM_CXHSCROLL);
     vcyHScrollBar = GSM(SM_CYHSCROLL);

     /* Find out how big the the bell bitmap is. */
     GetObject(vhbmBell, sizeof(BITMAP), (LPSTR)(char *)&bmBell);
     vcxBell = bmBell.bmWidth;
     vcyBell = bmBell.bmHeight;

     /* Calculate the window heights.  All heights are client rectangle
	heights, except for vcyWnd1, which includes the top and bottom
	borders.
     */
     vcyWnd2A=max(vcyExtLead + vcyLineToLine,
                   vcyHScrollBar + 2 * vcyBorder);

     vcyWnd2BTop=vcyBorder+vcyExtLead+2*vcyLineToLine;

     /* Note - the assumption is that numeric digits will not have
	descenders.  Therefore, we subtract out the descent when
	calculating the space below the date digits in the monthly
	calendar display.
     */
     /* changed from 6 to 9   */
     vcyWnd2BBot = 9*(6*vcyBorder+max(vcyBorder-vcyDescent, 0)
                   +vcyFont)+vcyBorder;

#ifdef DISABLE
     cyT = 11*vcyLineToLine+vcyBorder+vcyBorder;
     if (vcyWnd2BBot < cyT)
	vcyWnd2BBot = cyT;
#endif

     /* The idea is to make the boxes not look very different in size
	on the last week of the month for the 4, 5, and 6 week cases.
     */
     vcyWnd2BBot++;
     vcyWnd2B = vcyWnd2BTop + vcyWnd2BBot + vcyHScrollBar; /* last item added lsr */

     cyWnd2C = CLNNOTES * vcyLineToLine;
     vcyWnd1 = vcyBorder + (vycoNotesBox = vcyWnd2A + vcyWnd2B)
               + vcyBorder + vcyExtLead + cyWnd2C + vcyBorder;

     /* Calculate the window widths.  All widths are client rectangle
	widths, except for vcxWnd1, which includes the left and right
	borders.
	The width is determined by:
	Needed for Wnd2A in day mode:
	"<border> <time> <left arrow><border><right arrow>
	    Wednesday, September 25, 1985 <border>"
	Needed for Wnd2B in day mode:
	"<border> <Bell> <time> <40 chars appointment description> \
	    <scroll bar>"
	Note that the right border of the scroll bar aligns with the right
	border of Wnd1, so it shouldn't be added in twice.
     */
     vcxWnd1 = max(
                    /* width of header */
                    (cchLongDateMax + cchTimeMax + 4) * vcxFont
                                    + 2 * vcxHScrollBar + 3 * vcxBorder,
                    /* width of line of display */

                    vcxBorder + vcxBell + (40 + 4 + cchTimeMax)
                                    * vcxFont +vcxVScrollBar);


     vcxWnd2A = vcxWnd1 - 2 * vcxBorder ;


     /* Note that by adding in vcxBorder here we force the right
	border of the scroll bar to align with the border of the
	enclosing window Wnd1.
     */

     vcxWnd2B = vcxWnd2A - vcxVScrollBar + vcxBorder;

     /* Note - we know there are at least 40+4+1+cchTimeMax characters (from the width of
	wnd1) and we assume that the rest of the stuff (like the scroll
	bar and alarm bell bitmap totals at least one extra character
	(a very safe assumption).
	Leave room to the right of the last character for showing the
	caret when the edit control is full (the caret is vcxBorder
	pixels wide).
     */
     cxWnd2C = (40 + 4 + 1 + cchTimeMax) * vcxFont + vcxBorder;

     /* Calculate some x coordinates within Wnd2A.  */
#ifdef BUG_8560
     vxcoLeftArrowMax  = (vxcoLeftArrowFirst  = (7 + cchTimeMax) * vcxFont)  + vcxHScrollBar;
     vxcoRightArrowMax = (vxcoRightArrowFirst = vxcoLeftArrowMax + vcxBorder)+ vcxHScrollBar;
#else
     vxcoLeftArrowMax  = (vxcoLeftArrowFirst  = (7 + cchTimeMax) * vcxFont)  + vcxHScrollBar + vcxBorder;
     vxcoRightArrowMax = (vxcoRightArrowFirst = vxcoLeftArrowMax)+ vcxHScrollBar + vcxBorder;
#endif

     vxcoDate = vxcoRightArrowMax + vcxFont;

     /* Calculate some coordinates within wnd2B for day mode. */
     hDC=GetDC(NULL);
     GetTimeSz ( SAMPLETIME, psz);
     BlankWidth = LOWORD(GetTextExtent (hDC, vszBlank, 1));

     vxcoBell     = LOWORD(GetTextExtent( hDC, psz, 1));
     vxcoApptTime = vxcoBell + vcxBell + LOWORD(GetTextExtent( hDC, psz, 1));
     vxcoAmPm     = vxcoApptTime + LOWORD(GetTextExtent(hDC, psz, 6)) -1;
     cchTimeMax   = 2*vcxFontMax / BlankWidth;
#ifdef DBCS
     iSuffixWid   = LOWORD(GetTextExtent(hDC, (psz+6), lstrlen((LPSTR)(psz+6))));
     cchTimeMaxDBCS = iSuffixWid / BlankWidth;
#endif

     /* Release the the DC.  */
     ReleaseDC (NULL, hDC);

     /* Calculate the x boundaries of the appointment descriptions.
	Leave room to the right of the last character for showing the
	caret when the edit control is full (the caret is vcxBorder
	pixels wide).
     */
    /*
     vxcoQdMax = (vxcoQdFirst = vxcoAmPm + 3 * vcxFont)
      + CCHQDMAX * vcxFont + vcxBorder;
    */

#ifdef DBCS
     vxcoQdFirst = vxcoAmPm + iSuffixWid + vcxFontMax;
#else
     vxcoQdFirst = vxcoAmPm + 3 * vcxFontMax;
#endif

     /* This formula limits the Moving edit control to what is visible
        and not to a number of characters.  The -2 at the end is simply
        so the caret is not flush with the scrollbar.  c-kraigb */

     vxcoQdMax=vcxWnd1 - vcxBorder - GSM(SM_CXVSCROLL)-2;

     /*vxcoQdMax = ( vxcoQdFirst = vxcoAmPm + 3 * vcxFontMax)
      + CCHQDMAX* vcxFont + vcxBorder;*/

     /* Calculate the number of ln and the y boundaries of the appointment
	descriptions.  Subtract out the top and bottom borders, and subtract
	out the external leading before the first ln to see how much useable
	space there is.  Then divide to see how many ln will fit, and
	split the extra pixels between the top and the bottom.
     */
     cyUseable = vcyWnd2B - 2 * vcyBorder - vcyExtLead;
     vlnLast = (vcln = cyUseable / vcyLineToLine) - 1;
     vycoQdMax = (vycoQdFirst = 2 + (cyUseable % vcyLineToLine) / 2)
                  + vcln * vcyLineToLine;

     /* Create window CalWnd0. */
     if(!(vhwnd0 = CreateWindow((LPSTR)"CalWndMain",
                               (LPSTR)NULL,
                               WS_TILEDWINDOW,CW_USEDEFAULT,0,
                               min(vcxWnd1+GSM(SM_CXFRAME)*2+vcxFont*3,
                                                        GSM(SM_CXSCREEN)),
                               min(vcyWnd1+GSM(SM_CYCAPTION)+ GSM(SM_CYFRAME)*2+
                                           GSM(SM_CYMENU)+(vcyFont*2),
                                                              GSM(SM_CYSCREEN)),
                               NULL, NULL,
                               hInstance, NULL)))

	return CalTerminate(2);



     /* Create window CalWnd1. */
     if (!(vhwnd1 = CreateWindow ((LPSTR) "CalWndSub",
                                  (LPSTR) NULL,
                                  WS_VISIBLE | WS_CHILD | WS_BORDER,
                                  XcoWnd1 (), YcoWnd1 (), vcxWnd1, vcyWnd1,
                                  vhwnd0, NULL, hInstance, NULL)))
	{
	DestroyWindow(vhwnd0);
	return FALSE;
	}


     /* Create window CalWnd2A. */
     if (!(vhwnd2A = CreateWindow ((LPSTR) "CalWndSub",
                                   (LPSTR) NULL,
                                   WS_VISIBLE | WS_CHILD,
                                   0, 0, vcxWnd2A, vcyWnd2A,
                                   vhwnd1, NULL, hInstance, NULL)))
	{
	DestroyWindow(vhwnd0);
	return FALSE;
	}

#ifndef BUG_8560
     /* Create the scrollbar control as a child of hwnd2A */
     if (!(vhScrollWnd = CreateWindow ((LPSTR) "scrollbar",
                                   (LPSTR) NULL,
                                   WS_VISIBLE | WS_CHILD | SBS_HORZ,
                                   vxcoLeftArrowFirst, 0, (vcxHScrollBar + vcxBorder)<<1, vcyWnd2A,
                                   vhwnd2A, IDHORZSCROLL, hInstance, NULL)))
	{
	DestroyWindow(vhwnd0);
	return FALSE;
	}
#endif



     /* Create window CalWnd2B.  Note - use width of vcxWnd1 - vcxBorder
	in order to overlay the right border of the scroll bar with the
	right border of Wnd1.
     */
     if (!(vhwnd2B = CreateWindow ((LPSTR) "CalWndSub",
                                   (LPSTR)NULL,
                                   WS_VISIBLE | WS_CHILD | WS_VSCROLL| WS_HSCROLL,
                                   0, vcyWnd2A, vcxWnd1 - vcxBorder, vcyWnd2B,
                                   vhwnd1, NULL, hInstance, NULL)))
	{
	DestroyWindow(vhwnd0);
	return FALSE;
	}

     hmScrollMax = 0;
     vmScrollPos = 0;
     vmScrollMax = 0;
     hmScrollPos = 0;

#ifdef JAPAN
     /*
      * On 640x400 System, we need a v_scrbar in the notewindow.
      */
     GetClientRect(vhwnd0,&rcWnd0Client);
     if( rcWnd0Client.bottom - (vcyBorder*3+vycoNotesBox+vcyExtLead)<cyWnd2C )
	{
	  cyWnd2C=rcWnd0Client.bottom - (vcyBorder*3+vycoNotesBox+vcyExtLead);
	  dwWnd2CStyle = WS_VISIBLE | WS_CHILD | ES_MULTILINE | WS_VSCROLL |
			 ES_AUTOVSCROLL;
	} else
	  dwWnd2CStyle = WS_VISIBLE | WS_CHILD | ES_MULTILINE;
#endif

     /* Create window CalWnd2C. */
     if (!(vhwnd2C = CreateWindow ((LPSTR) "Edit",
                                   (LPSTR)NULL,
#ifdef JAPAN
				   dwWnd2CStyle,
                                   vxcoWnd2C = (vcxWnd2A - cxWnd2C) / 2,
				   vycoWnd2C = vcyBorder*3 + vycoNotesBox
					     + vcyExtLead,
                                   cxWnd2C, cyWnd2C,
                                   vhwnd1, IDECNOTES, hInstance, NULL)))

#else
                                   WS_VISIBLE | WS_CHILD | ES_MULTILINE,
                                   vxcoWnd2C = (vcxWnd2A - cxWnd2C) / 2,
                                   vycoWnd2C = vcyWnd1 - 2 * vcyBorder - cyWnd2C,
                                   cxWnd2C, cyWnd2C,
                                   vhwnd1, IDECNOTES, hInstance, NULL)))
#endif
	{
	DestroyWindow(vhwnd0);
	return FALSE;
	}



     /* limit text in notes area to number of chars that fit.
      * this is done to get around a bug in edit controls when
      * you paste in text which has tabs.
      * 05-Oct-1987. davidhab.
      */
#if VARIABLENOTELENGTH
     SendMessage(vhwnd2C, EM_LIMITTEXT, (cyWnd2C / vcyFont) * (cxWnd2C / vcxFont)*2, 0L);
#else
     SendMessage(vhwnd2C, EM_LIMITTEXT, CBNOTESMAX, 0L);
#endif


     /* Create window CalWnd3. c-kraigb : ES_AUTOHSCROLL added to allow
        more text in the appointment area without having to alter the
        size of the entire layout.*/

     if (!(vhwnd3 = CreateWindow ((LPSTR) "Edit",
                                  (LPSTR)NULL,
                                  WS_CHILD | ES_AUTOHSCROLL,
                                  0, 0, 0, 0,
                                  vhwnd2B, IDECQD, hInstance, NULL)))

	{
	DestroyWindow(vhwnd0);
	return FALSE;
	}



     /* Limit the Appoinment Edit to it's maximum.  80 chars should be
        sufficient for all intensive purposes , c-kraigb
      */
     SendMessage(vhwnd3, EM_LIMITTEXT, CCHQDMAX, 0L);

     /* Make all the files look closed. */
     for (i=0; i < CFILE; i++)
         hFile[i]=-1;

     /* Get a handle for the tdd.  Note - the tdd will get initialized
	when we call CleanSlate or LoadCal below.
      */
     vhlmTdd = LocalAlloc (LMEM_MOVEABLE, 0);

     /* Fetch the current date and time. */
     ReadClock(&vd3Cur, &vftCur.tm);
     vftCur.dt = DtFromPd3 (&vd3Cur);

     /* Set up the timer event for updating the time and date. */

#ifdef DOTIMER
     if (!SetTimer (vhwnd0, 1, 1000, (FARPROC)NULL))
        {
        AlertBox (vrgsz[IDS_NOTIMER], (char *)NULL,
                  MB_SYSTEMMODAL | MB_OK | MB_ICONHAND);
        DestroyWindow(vhwnd0);
        return FALSE;
        }
#endif /* #ifdef DOTIMER */

     /* init. some fields of the OPENFILENAME struct used by fileopen and
      * filesaveas
      */
/* changed to sizeof instead of constant.  18 Jan 1991  clarkc */
     vOFN.lStructSize	    = sizeof(OPENFILENAME);
     vOFN.hwndOwner	    = vhwnd0;
     vOFN.lpstrFileTitle    = 0;
     vOFN.nMaxCustFilter    = CCHFILTERMAX;
     vOFN.nFilterIndex	    = vFilterIndex;
     vOFN.nMaxFile	    = CCHFILESPECMAX;
     vOFN.lpfnHook	    = NULL;

     /* init fields of the PRINTDLG structure */
/* changed to sizeof instead of constant.  18 Jan 1991  clarkc */
     vPD.lStructSize	    = sizeof(PRINTDLG);
     vPD.hwndOwner	    = vhwnd0;
     vPD.hDevMode	    = NULL;
     vPD.hDevNames	    = NULL;
     vPD.nCopies	    = 1;

     /* determine the message number to be used for communication with
      * Find dialog
      */
     if (!(vHlpMsg = RegisterWindowMessage ((LPSTR)HELPMSGSTRING)))
	  return FALSE;

     /* Prevent grabbing of focus if we are coming up iconic. */
     vfNoGrabFocus = (cmdShow == SW_SHOWMINNOACTIVE);

     /* Initialize according to values from win.ini */
     CalWinIniChange();

	if (ProcessShellOptions(lpszCmdLine,vhwnd0))
	{
		PostMessage(vhwnd0, WM_CLOSE, 0, 0L);
    	return (TRUE);
	}		
	else if (*lpszCmdLine == '\0')	/* Not invoked with a file. */
		CleanSlate (TRUE);
    else
	{
		/* Try to load the file. */
		AddDefExt(lpszCmdLine);
		hFile [IDFILEORIGINAL] = OpenFile (lpszCmdLine,
			(OFSTRUCT FAR *)&OFStruct [IDFILEORIGINAL], OF_READ);
		LoadCal ();
    }

    /* If we didn't grab the focus we need to set up vhwndFocus so
		we correctly set the focus when we get activated later on.
		Initially we are in day mode with the focus on the appointment
		edit control.
    */
    if (vfNoGrabFocus)
	{
		vhwndFocus = vhwnd3;
		vfNoGrabFocus = FALSE;
	}

    /* All processing of drag/drop files is done the under WM_DROPFILES*/
    /* message.   31 July 1991      Clark Cyr                          */
    DragAcceptFiles(vhwnd0, TRUE); /* Proccess dragged and dropped files. */


    /* Resize the window for international menus is necessary */
    vhwnd0 = ResizeWindow ( vhwnd0 );

    /* Make the windows visible. */
    ShowWindow (vhwnd0, cmdShow);
    return (TRUE);
    }
```

## Description

No descriptive comment precedes this function in the source. The description below is limited to facts read from its signature and body; anything not stated there is marked as such.

### Parameters

| Parameter | Notes |
| --- | --- |
| `hInstance` | Declared in the signature as `hInstance`. No further role is stated in the source comments. |
| `hPrevInstance` | Declared in the signature as `hPrevInstance`. No further role is stated in the source comments. |
| `lpszCmdLine` | Declared in the signature as `lpszCmdLine`. No further role is stated in the source comments. |
| `cmdShow` | Declared in the signature as `cmdShow`. No further role is stated in the source comments. |

### Returns

Returns a value of the declared type `BOOL PASCAL far`.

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
- Global(s) declared for this file referenced by name in the body: `PASCAL`, `cchLongDateMax`, `cchTimeMax`, `PASCAL`, `hInstance`, `hPrevInstance`, `lpszCmdLine`, `cmdShow`, `hInstance`.
- Calls detected in the body (see Calls section): `allocdr`, `createbrushes`, `calterminate`, `lstrcpy`, `lstrlen`, `fillbuf`, `calwndproc`, `loadbitmaps`, `gettimesz`, `xcownd1`, `ycownd1`, `readclock`, `dtfrompd3`, `alertbox`, `calwininichange`, `processshelloptions`, `cleanslate`, `adddefext`, `loadcal`, `resizewindow`.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| WinMain | [WIN31/APPS/CALENDAR/CALMAIN.C](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/CALMAIN.C#L36) | 36 | call | confirmed |
| (file scope) | [WIN31/APPS/CALENDAR/DECLARE.H](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/APPS/CALENDAR/DECLARE.H#L403) | 403 | call | confirmed |

## Usage examples

```c
// File: WIN31/APPS/CALENDAR/CALMAIN.C, line 36
	(*lpfnRegisterPenApp)(1, TRUE);

    if (!CalInit (hInstance, hPrevInstance, lpszCmdLine, cmdShow))
      {
        msg.wParam = FALSE;
```

```c
// File: WIN31/APPS/CALENDAR/DECLARE.H, line 403

/* From calinit.c : */
BOOL PASCAL far CalInit (HANDLE, HANDLE, LPSTR, int);
BOOL PASCAL     AllocDr ();
BOOL PASCAL     CalTerminate(int);
```

## Calls

- [AddDefExt](/functions/calendar/adddefext) — `VOID PASCAL AddDefExt (sz) LPSTR sz;`
- [AlertBox](/functions/calendar/alertbox) — `int PASCAL AlertBox (szText1, szText2, wStyle) char *szText1; char *szText2; WORD wStyle;`
- [AllocDr](/functions/calendar/allocdr) — `BOOL PASCAL AllocDr ()`
- [CalTerminate](/functions/calendar/calterminate) — `BOOL PASCAL CalTerminate(iLevel) int iLevel;`
- [CalWinIniChange](/functions/calendar/calwininichange) — `VOID PASCAL CalWinIniChange()`
- [CalWndProc](/functions/calendar/calwndproc) — `long FAR PASCAL CalWndProc (hwnd, message, wParam, lParam) HWND hwnd; unsigned message; WORD wParam; LONG lParam;`
- [CleanSlate](/functions/calendar/cleanslate) — `VOID PASCAL CleanSlate (fShowDate) BOOL fShowDate;`
- [CreateBrushes](/functions/calendar/createbrushes) — `BOOL PASCAL CreateBrushes ()`
- [DtFromPd3](/functions/calendar/dtfrompd3) — `DT PASCAL far DtFromPd3 (pd3) D3 *pd3;`
- [FillBuf](/functions/calendar/fillbuf) — `BYTE * PASCAL FillBuf (pb, cb, b) BYTE *pb; int cb; BYTE b;`
- [GetTimeSz](/functions/calendar/gettimesz) — `int PASCAL GetTimeSz (tm, sz) TM tm; /* The time to convert. */ char *sz; /* pointer to the buffer to receive the string - the caller should allocate CCHTIMESZ chars. */`
- [LoadBitmaps](/functions/calendar/loadbitmaps) — `BOOL PASCAL LoadBitmaps(hInstance) HANDLE hInstance;`
- [LoadCal](/functions/calendar/loadcal) — `VOID PASCAL LoadCal ()`
- [lstrcpy](/functions/calc/lstrcpy) — `PASCAL lstrcpy (LPSTR, LPSTR)`
- [lstrlen](/functions/calc/lstrlen) — `PASCAL lstrlen (LPSTR)`
- [ProcessShellOptions](/functions/calendar/processshelloptions) — `BOOL PASCAL ProcessShellOptions( LPSTR lpszCmdLine,HWND hwnd)`
- [ReadClock](/functions/calendar/readclock) — `ReadClock cProc \<PUBLIC, FAR\> \<si, di\>`
- [ResizeWindow](/functions/calendar/resizewindow) — `FAR ResizeWindow ( HWND )`
- [XcoWnd1](/functions/calendar/xcownd1) — `int PASCAL XcoWnd1 ()`
- [YcoWnd1](/functions/calendar/ycownd1) — `int PASCAL YcoWnd1 ()`

## Related

- [DeletePrintHandles](/functions/calendar/deleteprinthandles) (`WIN31/APPS/CALENDAR/CALINIT.C:31`)
- [ProcessShellOptions](/functions/calendar/processshelloptions) (`WIN31/APPS/CALENDAR/CALINIT.C:653`)
- [AllocDr](/functions/calendar/allocdr) (`WIN31/APPS/CALENDAR/CALINIT.C:718`)
- [LoadBitmaps](/functions/calendar/loadbitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:736`)
- [DeleteBitmaps](/functions/calendar/deletebitmaps) (`WIN31/APPS/CALENDAR/CALINIT.C:749`)
- [CalTerminate](/functions/calendar/calterminate) (`WIN31/APPS/CALENDAR/CALINIT.C:764`)
