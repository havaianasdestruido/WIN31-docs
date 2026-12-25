/* packager.h - Constants, types, and exports from the main module.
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


/* Constants */
#define CXDEFAULT           200     /* Default object size:  200 x 200 */
#define CYDEFAULT           200
#define HIMETRIC_PER_INCH   2540    /* Number of HIMETRIC units per inch */
#define DEF_LOGPIXELSX      96      /* Default values for pixels per */
#define DEF_LOGPIXELSY      96      /* logical inch */

/* Public variables */
extern BOOL             fEmbedded;
extern BOOL             fEmbedding;
extern BOOL             fInvisible;
extern BOOL             fOleClosed;
extern BOOL             fServer;
extern HANDLE           hAccTable;
extern HANDLE           hbrBackground;
extern HANDLE           hInst;
extern HCURSOR          hcurWait;
extern HWND             hwndError;
extern HWND             hwndFrame;
extern char             szAppName[];
extern char             szItemClass[];
extern char             szNull[];
extern char             szUntitled[];
extern int              iShow;
extern unsigned int     cOleWait;
extern int              giXppli;    /* pixels per logical inch along width */
extern int              giYppli;    /* pixels per logical inch along height*/


#ifdef CLIENTDOC        /* Only include this if using client document APIs */
extern LHCLIENTDOC      lhcdoc;
#endif

#ifdef  STREAM          /* If dealing with the stream API, use it */
#include "stream.h"
extern  LPAPPSTREAM     lpStream;
extern  LPOLECLIENT     lpclient;
#endif


/* Function prototypes */
LPSTR FAR Contains(LPSTR lpString, LPSTR lpPattern);
void FAR Dirty(void);
void ErrorMessage(WORD id);
void FAR InitFile(BOOL fOpen);
BOOL FAR ProcessMessage(HWND hwndFrame, HANDLE hAccTable);
void FAR SetTitle(BOOL fRegistering);
int  FAR MessageBoxAfterBlock (HWND hwndParent, LPSTR lpText, LPSTR lpCaption, WORD wType);
int  FAR DialogBoxAfterBlock (HANDLE hInst, LPCSTR lpTemplate, HWND hwndParent, FARPROC lpDialogFunc);


#ifndef OLE_PLAY
#define OLE_PLAY    0
#endif


#ifndef OLE_EDIT
#define OLE_EDIT    1
#endif
