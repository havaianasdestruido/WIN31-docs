/* picture.h - Headers for OLE object handling routines.
 *
 * Created by Microsoft Corporation.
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
#define CDIGITSMAX      5
#define COBJECTSMAX     1

/* Types */
typedef struct _PICT {          /* pict */
    HANDLE      hdata;
    RECT        rc;             /* HACK:  Same location as in CML */
    LPOLEOBJECT lpObject;
    BOOL        fNotReady;      /* TRUE if object creation is not complete */
} PICT, FAR *LPPICT;

/* Variables */
extern  OLECLIPFORMAT   vcfLink;
extern  OLECLIPFORMAT   vcfNative;
extern  OLECLIPFORMAT   vcfOwnerLink;
extern  WORD            vcfFileName;
extern  char            szProtocol[];
extern  char            szSProtocol[];
extern  char            szTemp[];

BOOL FAR InitClient(HANDLE hInstance);
void FAR EndClient(void);
void FAR PicDelete(LPPICT lppict);
BOOL FAR PicDraw(LPPICT lppict, HDC hDC, LPRECT lprc, int xHSB, int yVSB, BOOL fPicture, BOOL fFocus);
LPPICT FAR PicPaste(BOOL fPaste, LPSTR lpstrName);
BOOL FAR Error(OLESTATUS olestat);
int FAR PASCAL CallBack(LPOLECLIENT lpclient, OLE_NOTIFICATION flags,
                        LPOLEOBJECT lpObject);
void WaitForObject(LPOLEOBJECT lpObject);
BOOL FAR PicSetUpdateOptions(LPPICT lppict, WORD wParam);
LPPICT FAR PicReadFromNative(LPSTR FAR *lplpstr, LPSTR lpstrName);
DWORD FAR PicWriteToNative(LPPICT lppict, LPOLEOBJECT lpobj, LPSTR FAR *lplpstr);
void FAR Hourglass(BOOL fOn);
void FAR PicActivate(LPPICT lppict, WORD wParam);
void FAR PicUpdate(LPPICT lppict);
void FAR PicFreeze(LPPICT lppict);
void FAR PicChangeLink(LPPICT lppict);
void FAR PicSaveUndo(LPPICT lppict);
void FAR PicUndo(int iPane);
BOOL FAR PicCopy(LPPICT lppict);
