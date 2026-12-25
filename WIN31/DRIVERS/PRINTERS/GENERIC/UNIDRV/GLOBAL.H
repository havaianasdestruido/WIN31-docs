//-----------------------------------------------------------------------------
// Global variables
//-----------------------------------------------------------------------------

extern GDIINFO	gBaseInfo;
extern FARPROC	gDispatch[];
extern char	rgchModuleName[];
extern char	rgchUnihelpFileName[];
extern char	rgchColorLib[];
extern char	rgchMonoLib[];
extern char	rgchDisplay[];
extern char	rgchGDI[];
extern char rgchEngEnum[];
extern char rgchEngDel[];
extern char rgchEngRealize[];
extern char rgchEngGetChar[];
extern char rgchEngSetFont[];
extern char rgchEngGetGphyh[];
extern char szForceTextBand[];
extern char szMinMemory[];
extern char szResetPrinter[];

extern DLGDATA	gConstMap[MAXHE];

// map DM fields into profile entry names.
extern DWORD	gDMFields[MAX_DM_ENTRIES];
extern char	gProfileEntries[MAX_DM_ENTRIES + 3][25];

extern HANDLE	gInstUnidrv;  // instance handle to the Unidrv which owns
			      // resources used to display the dialog box.
extern HANDLE	gInstMiniDrv; // instance handle to the mini driver which
			      // owns the last/current dialog box.
extern HANDLE	ghResTabs;    // handle to the current mini driver's tables
extern EXTDEVMODE gDevMode;   // current device mode
extern LPDH	glpdh;	      // LockResource(ghResTabs)
extern LPSTR glpProfile;

#ifdef PRINTER_MODELS
extern char  szPrinter[];
extern LPSTR glpDevName;
#endif


extern BYTE bit_mask[];
extern BYTE bit_index[];
extern BITMAP gbmPattern;

extern BOOL gDlgBusy;

extern char grgHexDigits[];

// TrueType functions
extern LPENGINEENUMERATEFONT   lpEngEnumerateFont;
extern LPENGINEDELETEFONT      lpEngDeleteFont;
extern LPENGINEREALIZEFONT     lpEngRealizeFont;
extern LPENGINEGETCHARWIDTH    lpEngGetCharWidth;
extern LPENGINESETFONTCONTEXT  lpEngSetFontContext;
extern LPENGINEGETGLYPHBMP     lpEngGetGlyphBmp;
extern LPENGINEEXTTEXTOUT      lpEngExtTextOut;

extern int gDevModeHelpIndexMap[16];
extern int gMoreHelpIndexMap[18];

extern EXTDEVMODE gDevMode;
extern LPDH   glpdh;
extern HANDLE gInstUnidrv;
extern HANDLE gInstMiniDrv;
extern LPSTR  glpDevName;
extern BOOL   gDlgBusy;

#ifdef DBCS
    #define INCPTR(p)		(p = AnsiNext(p))
    #define DECPTR(pbase, p)	(p = AnsiPrev(pbase, p))
    #define LASTPTR(pbase, p)	(p = AnsiPrev(pbase, pbase + lstrlen(pbase)))
#else
    #define INCPTR(p)		(p++)
    #define DECPTR(pbase, p)	(p--)
    #define LASTPTR(pbase, p)	(p = pbase + lstrlen(pbase - 1))
#endif
