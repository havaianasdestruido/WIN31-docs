/* virtable.h - Contains headers for the OLE server virtual table functions.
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
#define CCLIENTNAMEMAX      50      /* Maximum length of client app name */

/* Global Variables */
extern  char    szLink[];

/* Server functions */
OLESTATUS FAR PASCAL SrvrCreate(LPOLESERVER lpolesrvr, LHSERVERDOC lhdoc, 
          LPSTR lpclassname, LPSTR lpdocname, LPOLESERVERDOC FAR *lplpoledoc);
OLESTATUS FAR PASCAL SrvrCreateFromTemplate(LPOLESERVER lpolesrvr,
          LHSERVERDOC lhdoc, LPSTR lpclassname, LPSTR lpdocname,
          LPSTR lptemplatename, LPOLESERVERDOC FAR *lplpoledoc);
OLESTATUS FAR PASCAL SrvrEdit(LPOLESERVER lpolesrvr, LHSERVERDOC lhdoc,
          LPSTR lpclassname, LPSTR lpdocname, LPOLESERVERDOC FAR *lplpoledoc);
OLESTATUS FAR PASCAL SrvrExit(LPOLESERVER lpolesrvr);
OLESTATUS FAR PASCAL SrvrOpen(LPOLESERVER lpolesrvr, LHSERVERDOC lhdoc,
          LPSTR lpdocname, LPOLESERVERDOC FAR *lplpoledoc);
OLESTATUS FAR PASCAL SrvrRelease(LPOLESERVER lpolesrvr);
OLESTATUS FAR PASCAL SrvrExecute(LPOLESERVER lpolesrvr, HANDLE hCmds);

/* Document functions */
OLESTATUS FAR PASCAL DocClose(LPOLESERVERDOC lpoledoc);
OLESTATUS FAR PASCAL DocGetObject(LPOLESERVERDOC lpoledoc, LPSTR pitemname,
          LPOLEOBJECT FAR *lplpoleobject, LPOLECLIENT lpoleclient);
OLESTATUS FAR PASCAL DocRelease(LPOLESERVERDOC lpoledoc);
OLESTATUS FAR PASCAL DocSave(LPOLESERVERDOC lpoledoc);
OLESTATUS FAR PASCAL DocSetColorScheme(LPOLESERVERDOC lpoledoc,
          LPLOGPALETTE lppal);
OLESTATUS FAR PASCAL DocSetDocDimensions(LPOLESERVERDOC lpoledoc, LPRECT lprc);
OLESTATUS FAR PASCAL DocSetHostNames(LPOLESERVERDOC lpoledoc,
          LPSTR lpclientName, LPSTR lpdocName);
OLESTATUS FAR PASCAL DocExecute(LPOLESERVERDOC lpoledoc, HANDLE hCmds);   

/* Item functions */
OLESTATUS FAR PASCAL ItemDelete(LPOLEOBJECT lpoleobject);
OLESTATUS FAR PASCAL ItemDoVerb(LPOLEOBJECT lpoleobject,
          WORD wVerb, BOOL fShow, BOOL fActivate);
OLECLIPFORMAT FAR PASCAL ItemEnumFormats(LPOLEOBJECT lpobject,
          OLECLIPFORMAT cfFormat);
OLESTATUS FAR PASCAL ItemGetData(LPOLEOBJECT lpoleobject,
          OLECLIPFORMAT cfFormat, LPHANDLE lphandle);
LPVOID FAR PASCAL ItemQueryProtocol(LPOLEOBJECT lpoleobject, LPSTR lpprotocol);
OLESTATUS FAR PASCAL ItemSetBounds(LPOLEOBJECT lpoleobject, LPRECT lprc);
OLESTATUS FAR PASCAL ItemSetColorScheme(LPOLEOBJECT lpoleobject,
          LPLOGPALETTE lppal);
OLESTATUS FAR PASCAL ItemSetData(LPOLEOBJECT lpoleobject,
          OLECLIPFORMAT cfFormat, HANDLE hdata);
OLESTATUS FAR PASCAL ItemSetTargetDevice(LPOLEOBJECT lpoleobject, HANDLE h);
OLESTATUS FAR PASCAL ItemShow(LPOLEOBJECT lpoleobject, BOOL fActivate);
