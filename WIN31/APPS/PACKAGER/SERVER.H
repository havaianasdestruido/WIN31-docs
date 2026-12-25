/* server.h - Header file for OLE server worker functions.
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
#define CBLINKMAX       128
#define CITEMSMAX   100

/* Type declarations */
typedef  struct _SAMPSRVR {     /* srvr */
    OLESERVER   olesrvr;        /* Server */
    HANDLE      hsrvr;          /* Handle to server memory block */
    LHSERVER    lhsrvr;         /* Registration handle */
} PBSRVR, FAR *LPSAMPSRVR;

typedef  struct _SAMPDOC {      /* doc */
    OLESERVERDOC oledoc;        /* Document */
    HANDLE      hdoc;           /* Handle to document memory block */
    LHSERVERDOC lhdoc;          /* Registration handle */
    ATOM        aName;          /* Document name atom */
} PBDOC, FAR *LPSAMPDOC;

typedef struct _SAMPITEM {      /* item */
    OLEOBJECT   oleobject;      /* Object */
    HANDLE      hitem;          /* Handle to item memory block */
    LPOLECLIENT lpoleclient;
    int         ref;        /* # of references to document */
    ATOM        aName;          /* Item name atom */
} ITEM, FAR *LPSAMPITEM;

/* Exported variables */
extern  BOOL        vfServer;
extern  char        szClientName[];
extern  LPSAMPSRVR  vlpsrvr;    /* Pointer to OLE server memory */
extern  LPSAMPDOC   vlpdoc;     /* Pointer to current OLE document */

/* Function prototypes */
void FAR ChangeDocName(LPSAMPDOC FAR *lplpdoc, LPSTR lpname);
BOOL FAR CopyObjects(void);
void FAR DeleteDoc(LPSAMPDOC lpdoc);
void FAR EndEmbedding(void);
void FAR EndServer(void);
BOOL FAR InitServer(HANDLE hInst);
BOOL FAR SendDocChangeMsg(LPSAMPDOC lpdoc, WORD options);
LPSAMPDOC CreateDocFromFile(LPSAMPSRVR lpsrvr, LHSERVERDOC lhdoc, LPSTR lpstr);
LPSAMPDOC CreateNewDoc(LPSAMPSRVR lpsrvr, LHSERVERDOC lhdoc, LPSTR lpstr);
LPSAMPDOC InitDoc(LPSAMPSRVR lpsrvr, LHSERVERDOC lhdoc, LPSTR lptitle);

/* Functions used by virtable.c */
LPSAMPITEM  AddItem(LPSAMPITEM lpitem);
LPSAMPITEM  CreateNewItem(LPSAMPDOC lpdoc);
BOOL        DeleteItem(LPSAMPITEM lpitem);
void        DeleteServer(LPSAMPSRVR lpsrvr);
void        DestroyServer(void);
HANDLE      GetLink(void);
HANDLE      GetMF(void);
HANDLE      GetNative(BOOL fClip);
void        InitEmbedded(BOOL fCreate);
BOOL FAR    PutNative(HANDLE hdata);
void        ScanRect(LPSTR lpstrItem, LPRECT lprc);
