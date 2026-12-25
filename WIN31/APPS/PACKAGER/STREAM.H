/* stream.h - OLE stream I/O headers.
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
#define MAXREAD   ((LONG)  (60L * 1024L))

/* Type declarations */

typedef enum { SOP_FILE, SOP_MEMORY } STREAMOP;
typedef struct _APPSTREAM {
    LPOLESTREAMVTBL lpstbl;
    int         fh;
} APPSTREAM, FAR *LPAPPSTREAM;

/* Exported variables */
extern DWORD    vcbObject;

/* Function prototypes */
void  SetFile(STREAMOP sop, int fh, LPSTR FAR *lplpstr);
DWORD FAR PASCAL PosStream(LPAPPSTREAM, LONG, int);
DWORD FAR PASCAL ReadStream(LPAPPSTREAM, LPSTR, DWORD);
DWORD FAR PASCAL WriteStream(LPAPPSTREAM, LPSTR, DWORD);
DWORD FAR MemRead(LPSTR FAR *lplpStream, LPSTR lpItem, DWORD dwSize);
DWORD FAR MemWrite(LPSTR FAR *lplpStream, LPSTR lpItem, DWORD dwSize);
DWORD FAR PASCAL lread (int hFile, void FAR *pBuffer, DWORD dwBytes);
DWORD FAR PASCAL lwrite(int hFile, void FAR *pBuffer, DWORD dwBytes);
