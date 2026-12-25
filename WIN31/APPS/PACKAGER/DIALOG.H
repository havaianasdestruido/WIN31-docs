/* dialog.h - Routines exported by dialog.c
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
#define	CBFILTERMAX	50 	/* Max # chars in a filter specification */
#define CBPATHMAX       64	/* Most characters in a fully qual. filename */

/* Standard file dialog variables */
extern char     szFileName[];

/* Function prototypes */
BOOL FAR   FullyQualify(LPSTR lpstrFile, LPSTR lpstrQualified);
void FAR   Normalize(LPSTR lpstrFile);
BOOL       OfnGetName(HWND hwnd, WORD msg);
HANDLE FAR OfnGetNewLinkName(HWND hwnd, HANDLE hData);
void       OfnInit(HANDLE hInst);
