/* pane.h - This file contains the multi-pane routine headers.
 *
 * Copyright (c) 1991-, Microsoft Corporation.
 * All rights reserved.
 */
 /* 
     WARNING!!
     The Mail Group is currently writing code that depends on the
     structures and constants used by the Packager. Please refrain
     from making unecessary changes to the structure of Package Objects,
     and coordinate any changes with the Mail Group. A future release
     of the Packager will incorporate the OLE "object handler" code being
     written by the Mail Group.
  */


#define FUDGE           2           /* Fudge factor around caption buttons */

#define	APPEARANCE	0
#define	CONTENT		1
#define CCHILDREN       2           /* Number of panes which precede */

#define WM_FIXSCROLL    (WM_USER+0x101)

/* Type declarations */
typedef struct _PARMBLOCK {
    WORD wEnvSeg;
    LPSTR lpCmdLine;
    LPVOID lpCmdShow;
    DWORD  dwReserved;
} PARMBLOCK;

typedef enum { NOTHING, CMDLINK, ICON, PEMBED, PICTURE } PANETYPE;

extern HFONT           hfontChild;
extern HWND            hwndBar[];
extern HWND            hwndDesc;
extern HWND            hwndInsertIcon;
extern HWND            hwndPane[];
extern HWND            hwndPict;
extern LPVOID          lpobj[];
extern LPVOID          lpobjUndo[];
extern PANETYPE        pty[];
extern PANETYPE        ptyUndo[];
extern char            szCaption[CCHILDREN][CBMESSAGEMAX];
extern char            szMnemonics[];
extern int             cxArrange;
extern int             cyArrange;

void FAR DeletePane(int iPane, BOOL fDeleteUndo);
BOOL InitPaneClasses(HANDLE hInst);
BOOL InitPanes(HANDLE hInst);
void EndPanes(void);
BOOL FAR SplitterFrame(HWND hWnd, unsigned msg, WORD wParam, LONG lParam);
