/*  wsoem.h - Include file for wsoem.c (Code for selecting an OEM driver.)
 *
 *  History:
 *	11/20/90 mikecole   Created  (New for winsetup 3.1)
 */

// OEM choice structure definition.

typedef struct {
   char    szStaticText[MAXSTR];
   char    szOemPath[MAXFILESPECLEN];
   char    szDesc[MAXSTR];
   char    szDriverSect[MAX_SECT_NAME_LEN];
   int     iDrvDescField;
} OEMDATATYPE;

typedef OEMDATATYPE far *POEMDATATYPE;

// Dialog procedures that live in wsoem.c

BOOL EXPORT wsGetOemPathDlg(HWND hDlg, unsigned uiMessage, WORD wParam, LONG lParam );
BOOL EXPORT wsChooseOEMDrvDlg(HWND hDlg, unsigned uiMessage, WORD wParam, LONG lParam );
