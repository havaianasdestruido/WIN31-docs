/* icon.h - Header for Icon + Caption handling routines.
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


typedef struct _IC {               /* ic */
    HANDLE      hdata;
    HICON       hDlgIcon;
    char        szIconPath[CBPATHMAX];
    char        szIconText[CBPATHMAX];
    int         iDlgIcon;
} IC, FAR *LPIC;

/* Global variables */
extern  BOOL    fWrapIconTitle;
extern  HFONT   hfontTitle;
extern  int     cxIcon;
extern  int     cyIcon;

/* Function prototypes */
void FAR ChangeLabel(LPIC lpic);
void FAR GetCurrentIcon(LPIC lpic);
LPIC FAR IconClone(LPIC lpic);
LPIC FAR IconCreateFromFile(LPSTR lpstrFile);
LPIC FAR IconCreateFromObject(LPOLEOBJECT lpObject);
void FAR IconDelete(LPIC lpic);
BOOL FAR IconDialog(LPIC lpic);
void FAR IconDraw(LPIC lpic, HDC hdc, LPRECT lprc, BOOL fFocus, int cxImage, int cyImage);
LPIC FAR IconReadFromNative(LPSTR FAR *lplpstr);
DWORD FAR IconWriteToNative(LPIC lpic, LPSTR FAR *lplpstr);
