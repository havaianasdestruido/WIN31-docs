/* (C) Copyright Microsoft Corporation 1991.  All Rights Reserved */
#include <ole.h>

// server related stuff.
typedef struct  _SRVR  *PSRVR;
typedef struct  _SRVR  FAR *LPSRVR;

typedef  struct _SRVR {
    OLESERVER     olesrvr;
    LHSERVER      lhsrvr;         // registration handle
    HWND          hwnd;           // corresponding server window
}SRVR;


BOOL FAR PASCAL InitServer (HWND, HANDLE);
int FAR PASCAL SrvrOpen (LPOLESERVER, LHSERVERDOC, LPSTR, LPOLESERVERDOC FAR *);
int FAR PASCAL SrvrCreate (LPOLESERVER, LHSERVERDOC, LPSTR, LPSTR, LPOLESERVERDOC FAR *);
int FAR PASCAL SrvrCreateFromTemplate (LPOLESERVER, LHSERVERDOC, LPSTR, LPSTR, LPSTR, LPOLESERVERDOC FAR *);
int FAR PASCAL SrvrEdit (LPOLESERVER, LHSERVERDOC, LPSTR, LPSTR, LPOLESERVERDOC FAR *);
int FAR PASCAL SrvrExit (LPOLESERVER);
int FAR PASCAL SrvrRelease (LPOLESERVER);
int FAR PASCAL	SrvrExecute (LPOLESERVERDOC, HANDLE);

// server related stuff.
typedef struct  _DOC  *PDOC;

typedef  struct _DOC {
    OLESERVERDOC      oledoc;
    LHSERVERDOC       lhdoc;         // registration handle
    HWND             hwnd;          // corresponding server window
    ATOM             aName;         // docmnet name.
}DOC ;

int FAR PASCAL  DocSave (LPOLESERVERDOC);
int FAR PASCAL  DocClose (LPOLESERVERDOC);
int FAR PASCAL  DocRelease (LPOLESERVERDOC);
int FAR PASCAL  DocGetObject (LPOLESERVERDOC, LPSTR, LPOLEOBJECT FAR *, LPOLECLIENT);
int FAR PASCAL  DocSetDocDimensions (LPOLESERVERDOC, LPRECT);
int FAR PASCAL  DocSetHostNames (LPOLESERVERDOC, LPSTR, LPSTR);
int FAR PASCAL	DocExecute (LPOLESERVERDOC, HANDLE);
int FAR PASCAL	DocSetColorScheme (LPOLESERVERDOC, LPLOGPALETTE);

int    ChangeDocName (PDOC, LPSTR);
PDOC   InitDoc (HWND, LHSERVERDOC);


typedef struct _ITEM     *PITEM;
typedef struct _ITEM FAR *LPITEM;


typedef struct _ITEM  {   /*OLEOBJECT*/
    OLEOBJECT   oleobject;
    LPOLECLIENT lpoleclient;
    HWND        hwnd;
}ITEM;

int FAR PASCAL  ItemOpen (LPOLEOBJECT, BOOL);
int FAR PASCAL	ItemDoVerb (LPOLEOBJECT, WORD, BOOL, BOOL);
int FAR PASCAL  ItemRelease (LPOLEOBJECT);
int FAR PASCAL  ItemGetData (LPOLEOBJECT, WORD, LPHANDLE);
int FAR PASCAL  ItemSetData (LPOLEOBJECT, WORD, HANDLE);
int FAR PASCAL  ItemSetTargetDevice (LPOLEOBJECT, HANDLE);
OLECLIPFORMAT   FAR PASCAL ItemEnumFormats (LPOLEOBJECT, OLECLIPFORMAT);
int FAR PASCAL	ItemSetColorScheme (LPOLEOBJECT, LPLOGPALETTE);
int FAR PASCAL	ItemSetBounds (LPOLEOBJECT, LPRECT);

extern SRVR gSrvr;

extern DOC gDoc;

extern ITEM gItem;

int  FAR PASCAL SendChangeMsg (WORD options);

void FAR PASCAL FreeVTbls (void);
void FAR PASCAL InitVTbls (void);
BOOL FAR PASCAL ProcessCmdLine (HWND, LPSTR);
void FAR PASCAL TerminateServer(void);

BOOL FAR PASCAL RegisterDocument(LHSERVERDOC lhdoc, LPOLESERVERDOC FAR *lplpoledoc);
void FAR PASCAL RevokeDocument(void);

extern WORD        cfLink;
extern WORD        cfOwnerLink;
extern WORD        cfNative;

#define CTC_RENDER_EVERYTHING       0   // render all data
#define CTC_RENDER_ONDEMAND         1   // render cfNative and CF_WAVE as NULL
#define CTC_RENDER_LINK             2   // render all data, except cfNative (ie a link)
void FAR PASCAL CopyToClipboard(HWND hwnd, WORD wClipOptions);

void FAR PASCAL Copy1ToClipboard(HWND hwnd, OLECLIPFORMAT cfFormat);

void FAR PASCAL SetEmbeddedObjectFlag(BOOL flag);

extern BOOL gfIgnoreReleases;
extern BOOL gfQuitAfterPlaying;
extern BOOL gfHideAfterPlaying;
extern BOOL gfShowWhilePlaying;
