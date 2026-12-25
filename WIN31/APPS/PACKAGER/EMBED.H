/* embed.h - Headers for for pseudo-embedding routines.
 *
 * Copyright (c) Microsoft Corporation, 1991-
 *
 * Why is it called pseudo-embedding?  Because it is not embedding
 * the object in the OLE sense; rather, it just sucks the entire
 * file into memory.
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


/* Type definitions */
typedef struct _EMBED {     /* embed */
    ATOM        aFileName;
    ATOM        aTempName;
    DWORD       dwSize;
    HANDLE      hContents;
    HANDLE      hdata;
    HANDLE      hTask;
    HANDLE      hSvrInst;
    BOOL        bOleSvrFile;
    LPOLECLIENT lpclient;   /* At activation time we check whether the file */
    LPOLEOBJECT lpLinkObj;  /* is a OLE server file. If so, we will create  */
                            /* a link to it, and activate it in OLE fashion */
} EMBED, FAR *LPEMBED;

/* Function prototypes */
BOOL    FAR EmbActivate(LPEMBED lpembed, WORD wVerb);
LPEMBED FAR EmbCreate(LPSTR lpstrFile);
void    FAR EmbDelete(LPEMBED lpembed);
void    FAR EmbDraw(LPEMBED lpembed, HDC hdc, LPRECT lprc, BOOL fFocus);
LPEMBED FAR EmbPaste(void);
LPEMBED FAR EmbReadFromFile(int fh);
LPEMBED FAR EmbReadFromNative(LPSTR FAR *lplpstr);
void    FAR EmbWriteToFile(LPEMBED lpembed, int fh);
DWORD   FAR EmbWriteToNative(LPEMBED lpembed, LPSTR FAR *lplpstr);
BOOL        EmbDoVerb (LPEMBED lpembed, WORD wVerb);
BOOL        EmbActivateThroughOle (LPEMBED lpembed, LPSTR szAnsi, WORD wVerb);
void    FAR EmbDeleteLinkObject (LPEMBED lpembed);

BOOL    FAR PASCAL GetTaskWndProc (HWND hwnd, DWORD lParam);
int     FAR PASCAL EmbCallBack(LPOLECLIENT lpclient, OLE_NOTIFICATION flags,
            LPOLEOBJECT lpObject);
    
#ifdef TOOLHELPER
/* Constants */
#define WM_READEMBEDDED         (WM_USER+0x102)

void FAR EmbRead(LPEMBED lpembed);
#endif

#define WM_UNBLOCK              (WM_USER+0x104)

