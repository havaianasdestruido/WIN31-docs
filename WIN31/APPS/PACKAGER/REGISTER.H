/* register.h - Contains the header for registration database related calls.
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
#define KEYNAMESIZE     300             /* Maximum registration key length */
#define	CLASSES	((LPSTR)".classes")	/* Classes root key */

/* Exported variables */
extern char szAppClassName[];

/* Function prototypes */
BOOL FAR RegCopyClassName(HWND hwndList, LPSTR lpstrClassName);
void FAR RegGetClassId(LPSTR lpstrName, LPSTR lpstrClass);
BOOL FAR RegGetClassNames(HWND hwndList);
void FAR RegGetExeName(LPSTR lpstrExe, LPSTR lpstrClass, DWORD dwBytes);
void FAR RegInit(HANDLE hInst);
int  FAR RegMakeFilterSpec(LPSTR lpstrClass, LPSTR lpstrExt, LPSTR lpstrFilterSpec);
void FAR RegTerm(void);
