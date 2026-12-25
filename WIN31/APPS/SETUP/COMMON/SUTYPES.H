typedef LPSTR    PINF;

typedef WORD FAR *LPWORD;

typedef BOOL (FAR PASCAL    *FPFNCOPY) (int,int,LPSTR);
#ifndef DOSONLY
typedef int (*FPFNERR) (VOID);
#endif

typedef char (*FILELIST)[MAX_FILE_SPEC];  // Pointer to array of 15 chars.

// Version information structure.

typedef struct {
   DWORD    lNewPrimaryVer;
   DWORD    lExistingPrimaryVer;
   DWORD    lNewSecondaryVer;
   DWORD    lExistingSecondaryVer;
   char     szNewPrimaryVer[8];
   char     szExistingPrimaryVer[8];
   char     szNewSecondaryVer[8];
   char     szExistingSecondaryVer[8];
   char     szFileName[13];
} VERINF, FAR *PVERINF;

/* Version information for pair of files for  callback function */

typedef struct {
   LPSTR      lpVersionNew;
	LPSTR      lpVersionOld;
   DWORD      dwLangCPOld, dwLangCPNew;
	char       szFileName[13], szNewFileName[13];
	char       szPathExisting[128];
	DWORD      dwErrorFlags;
} DOUBLE_VERINF, FAR *PDOUBLE_VERINF;


typedef struct {
    char        Reserved[21];
    BYTE        Attr;
    WORD        Time;
    WORD        Date;
    DWORD       Length;
    char        szName[13];
}   FCB;

typedef FCB     * PFCB;
typedef FCB FAR * LPFCB;
