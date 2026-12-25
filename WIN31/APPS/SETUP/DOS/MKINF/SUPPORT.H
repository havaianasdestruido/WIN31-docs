#include <stdio.h>
#include <io.h>
#include <errno.h>
#include <dos.h>
#include <fcntl.h>
#include <share.h>

// Boolean type declarations...
#define BOOL int
#define FALSE 0
#define TRUE 1

#define FILENOTFOUND -1l
#define MAXPATHLEN   128
#define TEMPFILENAMELEN 8

// Error defines...
#define ID_INVALIDARG           100
#define ID_UNKNOWNFORMAT        101
#define ID_CANTOPENFILE         102
#define ID_ACCESSDENIED         103
#define ID_FILEEXISTS           104
#define ID_CANTREAD             105
#define ID_INVALIDRECORD        106
#define ID_LOOKUPFAILED         107
#define ID_TABLEOVERFLOW        108
#define ID_COMPRESSEDFILENOTFOUND    109
#define ID_DIRNOEXIST           110
#define ID_NOTINTEMPLATE        111
#define ID_DBEMPTY              112
#define ID_DISKTOOBIG           113
#define ID_UPDATESWITCHERR      114
#define ID_CANTDEL              115
#define ID_CANTRENAME           116
#define ID_BATCHWITHNODIR       117
#define ID_EXPANDEDFILENOTFOUND 118
#define ID_BOTHDIRSNEEDED       119

// support function prototypes
void FatalExit(int, char*);
void WarningMessage(int, char*);
void DoHelp(void);
void CloseFile();
long GetFileSize(char*, BOOL*);
void ValidateDir(char*, char*);
void MakeCompressedName(char*);
FILE *OpenInputFile(char*);
FILE *OpenOutputFile(char*);
FILE *OpenTemporaryFile(char*, char*);

// ErrorStrings...
#define szUNKNOWNERROR "ERROR:  An unknown error has occurred.\n"
#define szINVALIDARGSTRING "ERROR:  Invalid argument:  %s.\n"
#define szUNKNOWNFORMAT "ERROR:  Unknown disk format:  %s.\n"
#define szCANTOPENFILE "ERROR:  Unable to open file:  %s.\n"
#define szACCESSDENIED "ERROR:  Unable to open file:  %s.  Access Denied\n"
#define szFILEEXISTS "ERROR:  File %s already exists.  Access Denied\n"
#define szCANTREAD "ERROR:  Cannot read file:  %s\n"
#define szTABLEOVERFLOW "ERROR:  An internal table overflow has occurred.\n"
#define szDBEMPTY "ERROR:  Database %s is empty.\n"

// WarningStrings...
#define szINVALIDRECORD "\nWARNING:  Invalid record:  %s.\n"
#define szLOOKUPFAILED "WARNING:  File %s not found in database\n"
#define szCOMPRESSEDFILENOTFOUND "\nWARNING:  File %s not found in compressed directory\n"
#define szEXPANDEDFILENOTFOUND "\nWARNING:  File %s not found in expanded directory\n"
#define szDIRNOEXIST "WARNING:  Directory %s does not exist.  Option ignored.\n"
#define szNOTINTEMPLATE "WARNING:  File %s not referenced in any template.\n"
#define szDISKTOOBIG "WARNING:  Disk layout too big by %s clusters.\n"
#define szUPDATESWITCHERR "WARNING:  -cd: and -ed: switches must be specified with -u.  Option ignored.\n"
#define szCANTDEL "WARNING:  File %s is ReadOnly.  DataBase not updated.\n"
#define szCANTRENAME "WARNING:  Unable to rename temporary Database (%s)\n"
#define szBATCHNODIR "WARNING:  Switch -bf: must also have switches -cd: and -ed:\n"
#define szBOTHDIRSNEEDED "WARNING:  Switches -cd: and -ed: must be supplied together.\n"

// Instructions...
#define pszINSTRUCTIONS \
"Creates a SETUP.INF and CONTROL.INF file for a specified image\n"         \
"format from a common database.\n\n"                                       \
"Usage:\n"                                                                 \
"MKINF [-f:layout] [-db:filename] [-si:filename] [-ci:filename]\n"         \
"      [-so:filename] [-co:filename] [-cd:filedir] [-? | -help]\n"         \
"where:\n"                                                                 \
"        -f:layout       -> layout is one of the following:\n"             \
"                             144 -> 1.44Mb layouts\n"                     \
"                             1.2 -> 1.2 Mb layouts    [default]\n"        \
"                             720 -> 720 Kb layouts\n"                     \
"                             360 -> 360 Kb layouts\n"                     \
"        -db:filename    -> filename is the name of the disk layouts\n"    \
"                           database.  The default is LAYOUTS.DAT\n"       \
"        -si:filename    -> filename is the SETUP.INF template file.\n"    \
"                           The default input file is SETUP.TPF\n"         \
"        -ci:filename    -> filename is the CONTROL.INF template file.\n"  \
"                           The default input file is CONTROL.TPF\n"       \
"        -so:filename    -> filename is the generated SETUP.INF file.\n"   \
"                           The default filename is SETUP.INF.\n"          \
"        -co:filename    -> filename is the generated CONTROL.INF file.\n" \
"                           The default filename is CONTROL.INF.\n"        \
"        -cd:filedir     -> filedir is a directory where all COMPRESSED\n" \
"                           files referenced in the DB are kept.\n"        \
"        -ed:filedir     -> fildir is the directory where all EXPANDED\n"  \
"                           files referenced in the DB are kept.\n"        \
"        -u              -> update filesizes for layout. (must specify\n"  \
"                           -cd: and -ed: switches too.)\n"                \
"        -q              -> Quiet mode (no little dots...etc...)\n"        \
"        -?              -> displays this help screen\n"


