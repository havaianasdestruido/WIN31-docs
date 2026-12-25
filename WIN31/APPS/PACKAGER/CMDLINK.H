/* cmdlink.h - Declarations for command line/pseudo-link routines.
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


#define CBCMDLINKMAX    500

/* Type definitions */
typedef struct _CML {               /* cml */
    HANDLE      hdata;
    RECT        rc;                 /* HACK:  Same location as in PICT */
    BOOL        fCmdIsLink;
    char        szCommand[CBCMDLINKMAX];
} CML, FAR *LPCML;

/* Function prototypes */
BOOL  FAR ChangeCmdLine(LPCML lpcml);
void  FAR CmlActivate(LPCML lpcml);
LPCML FAR CmlClone(LPCML lpcml);
LPCML FAR CmlCreate(LPSTR lpstrFile, BOOL fCmdIsLink);
void  FAR CmlDelete(LPCML lpcml);
void  FAR CmlDraw(LPCML lpcml, HDC hdc, LPRECT lprc, int xHSB, BOOL fFocus);
void  FAR CmlFixBounds(LPCML lpcml);
LPCML FAR CmlReadFromNative(LPSTR FAR *lplpstr);
DWORD FAR CmlWriteToNative(LPCML lpcml, LPSTR FAR *lplpstr);
