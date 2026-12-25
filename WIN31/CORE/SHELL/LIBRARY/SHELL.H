/*
 *  shell.h
 *
 *  Header file for shell association database management functions
 */

#include <shellapi.h>   // make sure we don't conflict

// THIS INFORMATION IS INTERNAL

#ifndef PUBLIC

typedef struct _key {           // key nodes
    WORD iNext;                 // next sibling key
    WORD iChild;                // first child key
    WORD iKey;                  // string defining key
    WORD iValue;                // string defining value of key-tuple
    } KEY;

typedef struct _string {
    WORD iNext;                 // next string in chain
    WORD cRef;                  // reference count
    WORD cb;                    // length of string
    WORD irgb;                  // offset in string segment
    } STRING;

typedef struct _free {
    WORD iNext;                 // next free node
    } FREE;

typedef union _node {           // a node may be...
    KEY key;                    //      a key
    STRING str;                 //      a string
    FREE fre;                   //      or a free node!
    } NODE, FAR * LPNODE;

typedef struct _header {
    DWORD dwMagic;              // magic number
    DWORD dwVersion;            // version number
    DWORD dwHdrSize;            // size of header
    DWORD dwNodeTable;          // offset of node table
    DWORD dwNTSize;             // size of node table
    DWORD dwStringValue;        // offset of string values
    DWORD dwSVSize;             // size of string values
    WORD nHash;                 // number of initial string table entries
    WORD iFirstFree;            // first free node
    } HEADER;

#define MAGIC_NUMBER 0x43434853L        // 'SHCC'
#define VERSION_NUMBER 0x30312E33L      // '3.10'

#define NHASH 37                        // default nhash size

#define NT_DELTA        16              // number to increase DB by

/* The node table always contains at least NHASH+1 entries.
 * entry 0 is the root of the node heirarchy, and 1 - NHASH compose the
 * hash table of string nodes.
 *
 * The string values are a list of strings with back pointers to the
 * nodes for which they are data.  That is, a string consists of a the
 * nodeindex*2+1 followed by data.  The data may not contain zero bytes.
 * The table is compacted by eliminating zero bytes.
 */

HANDLE hNodeTable;              // handle of key table in memory
HANDLE hStringValues;           // handle of string value table in memory

LPNODE lpTable;                 // pointer to node table
LPSTR lpStrings;                // pointer to string value segment

char szDB[129];                 // path to database file (ANSI)

WORD cOpens;                    // number of opens
WORD fDBDirty;                  // dirty flag

HEADER header;                  // header information

HANDLE hInstance;               // hinstance of DLL

/* resource file defines
 */
/* These are aligned on a ID which is a multiple of 16 (this will save
   a bit of memmory)
 */

#define IDS_DBNAME            208
#define IDS_REALMODE          209
#define IDS_REALMODELARGE     210
#define IDS_REALMODESMALL     211
#define IDS_286PMODE          212
#define IDS_386PMODE          213
#define IDS_FREEMEMORY        214
#define IDS_FREESYSRESOURCES  215
#define IDS_VERSIONMSG        216
#define IDS_DEBUG             217
#define IDS_LDK               218
#define IDS_LDKEMS            219
#define IDS_PERCENTFREE       220
#define IDS_PROGTYPE          221
#define IDS_STILLNOTFOUND     223

#define IDS_PROGFOUND         224
#define IDS_PROGNOTFOUND      225
#define IDS_NOCOMMDLG         226
#define IDS_TOOMANYCLOSES     227

/* These defines are used by setup to modify the user and company name which
   the about box will display.  The location of the user and company name 
   are determined by looking for a search tag in the string resource table
   just before the user and company name.  This is why it is very important
   that the following 3 IDS's always be consecutive and within the same
   resource segment.  The same resource segment can be guaranteed by ensuring
   that the IDS's all be within a 16-aligned page (i.e. (n*16) to (n*16 + 15).
 */

#define IDS_SEARCH_TAG        320
#define IDS_USER_NAME         321
#define IDS_ORG_NAME          322


/* actions for RegistrationOpen()
 */
#define RO_OPEN     0L          // open the registration key
#define RO_CREATE   1L          // create the registration key
#define RO_DELETE   2L          // delete the registration key

typedef LONG LHANDLE;
typedef LONG FAR * LPLHANDLE;

LONG NEAR PASCAL RegistrationOpen(LHANDLE,LPSTR,LPLHANDLE,LONG);
LONG NEAR PASCAL RegistrationClose(LHANDLE);
LONG NEAR PASCAL RegistrationQuery(LHANDLE,LPSTR,LPSTR,LONG);
LONG NEAR PASCAL RegistrationEnter(LHANDLE,LPSTR,LPSTR);
LONG NEAR PASCAL RegistrationEnum(LHANDLE,LONG,LPSTR,LONG);

LPSTR FAR PASCAL GAlloc(WORD,LPCATCHBUF);
LPSTR FAR PASCAL GFree(LPSTR);
LPSTR FAR PASCAL GRealloc(LPSTR,WORD,LPCATCHBUF);
BOOL  FAR PASCAL IsStringInList(LPSTR,LPSTR);
int   FAR PASCAL OpenSharedFile(LPSTR szName, LPOFSTRUCT pof, WORD wFlags);

WORD FAR PASCAL GetDirectory(WORD,LPSTR);
WORD FAR PASCAL SetDirectory(LPSTR);

#define SE_ERR_FNF                      2       // ShellExec() error returns
#define SE_ERR_PNF                      3
#define SE_ERR_OOM                      8

#include "..\lstrfns.h"

#ifndef DBCS
#define AnsiNext(x) ((x)+1)
#define AnsiPrev(y,x) ((x)-1)
#define IsDBCSLeadByte(x) (FALSE)
#endif

#endif


#define CP_WINDOWS              1004        // windows code page

#define CBPATHMAX   256
#define CBFILENAME  256
#define CBCOMMAND   256


