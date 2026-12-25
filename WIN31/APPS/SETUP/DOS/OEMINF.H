/*
** oeminf.h - Public interface for oeminf.c.
*/

// Constants
/////////////

#define MAX_INF_COMP_LEN      0xffff            // Must not overrun a segment.
#define MAX_INF_READ_SIZE     INT_MAX           // Must not overrun an int.

#define INF_PREFIX            "oem"
#define INF_EXTENSION         "inf"

#define MAX_5_DEC_DIGITS      99999

// Buffer size for Get...Directory() calls.
#define MAX_NET_PATH          144

// .inf file specification and length.
#define OEM_STAR_DOT_INF      "\\oem*.inf"
#define OEM_STAR_DOT_INF_LEN  9


// Macros
//////////

#define IS_PATH_SEPARATOR(c)  ((c) == '\\' || (c) == '/' || (c) == ':')
#define IS_SLASH(c)           ((c) == '\\' || (c) == '/')



#ifdef USE_OEMINF_DEFS

   #define FILEMAX            14          // 8.3 + null terminator

   // file attributes

   #define ATTR_READONLY      0x0001
   #define ATTR_HIDDEN        0x0002
   #define ATTR_SYSTEM        0x0004
   #define ATTR_VOLUME        0x0008
   #define ATTR_DIR           0x0010
   #define ATTR_ARCHIVE       0x0020
   #define ATTR_FILES         (ATTR_READONLY + ATTR_SYSTEM)
   #define ATTR_ALL_FILES     (ATTR_READONLY + ATTR_SYSTEM + ATTR_HIDDEN)
   #define ATTR_ALL_FD        (ATTR_READONLY + ATTR_SYSTEM + ATTR_HIDDEN + ATTR_DIR)


   // Macros
   //////////

   #define FOPEN(sz)          _lopen(sz, READ)
   #define FCLOSE(fh)         _lclose(fh)
   #define FCREATE(sz)        _lcreat(sz, 0)


   // Types
   /////////

   typedef struct
   {
      char Reserved[21];
      BYTE Attr;
      WORD Time;
      WORD Date;
      DWORD Length;
      char szName[13];
   } FCB;

   typedef FCB *PFCB;
   typedef FCB FAR *LPFCB;

#endif


// Prototypes
//////////////

#if ! defined(DOSONLY)

   // Windows prototypes

   BOOL   FAR PASCAL RunningFromNet(void);
   HANDLE FAR PASCAL ReadFileIntoBuffer(int doshSource);
   int    FAR PASCAL FilesMatch(HANDLE h1, HANDLE h2, unsigned uLength);
   LPSTR  FAR PASCAL TruncateFileName(LPSTR lpszPathSpec);
   int    FAR PASCAL OpenFileAndGetLength(LPSTR pszSourceFile, LPLONG plFileLength);
   int    FAR PASCAL IsNewFile(LPSTR lpszSourceFile, PSTR lpszSearchSpec);
   LPSTR  FAR PASCAL MakeUniqueFilename(LPSTR pszDirName, LPSTR pszPrefix, LPSTR pszExtension);
   BOOL   FAR PASCAL CopyNewOEMInfFile(LPSTR pszOEMInfPath);

#else

   // DOS prototypes

   BYTE far *ReadFileIntoBuffer(int doshSource);
   int FilesMatch(LPSTR lpsz1, LPSTR lpsz2, unsigned uLength);
   LPSTR TruncateFileName(LPSTR lpszPathSpec);
   int OpenFileAndGetLength(LPSTR lpszSourceFile, LONG *plFileLength);
   int IsNewFile(LPSTR lpszSourceFile, PSTR lpszSearchSpec);
   PSTR MakeUniqueFilename(PSTR pszDirName, PSTR pszPrefix, PSTR pszExtension);
   BOOL CopyNewOEMInfFile(PSTR pszOEMInfPath, PSTR pszOEMInfFileNameBuf);

#endif

// Duplicate function name hack:
#if defined(WINSETUP) || defined(DOSONLY)
   #define OEMInfDosFindFirst          DosFindFirst
   #define OEMInfDosFindNext           DosFindNext
   #define OEMInfDosGetCurrentDrive    DosGetCurrentDrive
   #define OEMInfDosSetCurrentDrive    DosSetCurrentDrive
   #define OEMInfDosCwd                DosCwd
   #define OEMInfDosChDir              DosChDir
#endif

int FAR PASCAL OEMInfDosFindFirst(LPFCB lpfcb, LPSTR szFileSpec, WORD attr);
int FAR PASCAL OEMInfDosFindNext(LPFCB lpfcb);
int FAR PASCAL OEMInfDosGetCurrentDrive(void);
int FAR PASCAL OEMInfDosSetCurrentDrive(int iDrive);
int FAR PASCAL OEMInfDosCwd(LPSTR szDir);
int FAR PASCAL OEMInfDosChDir(LPSTR szDir);


