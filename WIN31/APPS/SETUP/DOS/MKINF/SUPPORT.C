#include "support.h"

void FatalExit(nError, szString)
int nError;
char *szString;
{
    switch (nError)
    {
        case ID_INVALIDARG:
            fprintf(stderr, szINVALIDARGSTRING, szString);
            exit(1);
        case ID_UNKNOWNFORMAT:
            fprintf(stderr, szUNKNOWNFORMAT, szString);
            exit(1);
        case ID_CANTOPENFILE:
            fprintf(stderr, szCANTOPENFILE, szString);
            exit(1);
        case ID_ACCESSDENIED:
            fprintf(stderr, szACCESSDENIED, szString);
            exit(1);
        case ID_FILEEXISTS:
            fprintf(stderr, szFILEEXISTS, szString);
            exit(1);
        case ID_CANTREAD:
            fprintf(stderr, szCANTREAD, szString);
            exit(1);
        case ID_TABLEOVERFLOW:
            fprintf(stderr, szTABLEOVERFLOW);
            exit (1);
        case ID_DBEMPTY:
            fprintf(stderr, szDBEMPTY);
            exit (1);
        default:                        // can be caused by one of the following:
                                        //  -unable to close a file.
                                        //  -can't get the CWD.
                                        //  -can't delete the temporary DB
            fprintf(stderr, szUNKNOWNERROR);
            exit (1);
    }
}

//****************************************************************************

void WarningMessage(nError, szString)
int nError;
char *szString;
{
    switch(nError)
    {
        case ID_INVALIDRECORD:
            printf(szINVALIDRECORD, szString);
            break;
        case ID_LOOKUPFAILED:
            printf(szLOOKUPFAILED, szString);
            break;
        case ID_COMPRESSEDFILENOTFOUND:
            printf(szCOMPRESSEDFILENOTFOUND, szString);
            break;
        case ID_EXPANDEDFILENOTFOUND:
            printf(szEXPANDEDFILENOTFOUND, szString);
            break;
        case ID_DIRNOEXIST:
            fprintf(stderr, szDIRNOEXIST, szString);
            break;
        case ID_NOTINTEMPLATE:
            printf(szNOTINTEMPLATE, szString);
            break;
        case ID_DISKTOOBIG:
            printf(szDISKTOOBIG, szString);
            break;
        case ID_UPDATESWITCHERR:
            fprintf(stderr, szUPDATESWITCHERR);
            break;
        case ID_CANTDEL:
            fprintf(stderr, szCANTDEL);
            break;
        case ID_CANTRENAME:
            fprintf(stderr, szCANTRENAME);
            break;
        case ID_BATCHWITHNODIR:
            fprintf(stderr, szBATCHNODIR);
            break;
        case ID_BOTHDIRSNEEDED:
            fprintf(stderr, szBOTHDIRSNEEDED);
            break;
    }
}
        

//****************************************************************************

void DoHelp(void)
{
    printf(pszINSTRUCTIONS);
    exit(0);
}

//****************************************************************************

FILE *OpenOutputFile(szFileName)
char *szFileName;
{
    FILE *FileHandle;
    char szInput[10];

    // Attempt to open file as read-only to see if it already exists...
    FileHandle=fopen(szFileName, "r");
    if (FileHandle)
    {
        fprintf(stderr, "WARNING:  File %s already exists.  Overwrite? [y/n] ", szFileName);
        gets(szInput);
        if (*szInput=='y' || *szInput=='Y')
            fclose(FileHandle);
        else
            FatalExit(ID_FILEEXISTS, szFileName);
    }
    FileHandle=fopen(szFileName, "w");
    if (!FileHandle)
        FatalExit(ID_CANTOPENFILE, szFileName);

    rewind(FileHandle);
    return (FileHandle);
}

//****************************************************************************

FILE *OpenTemporaryFile(szFileName, szPrefix)
char *szFileName;
char *szPrefix;
{
    strcpy(szFileName, szPrefix);
    while (strlen(szFileName)<8)
        strcat(szFileName, "X");        // create temp file name template

    mktemp(szFileName);

    return(OpenOutputFile(szFileName));
}

//****************************************************************************

FILE *OpenInputFile(szFileName)
char *szFileName;
{
    FILE *FileHandle;

    FileHandle=fopen(szFileName, "r");
    if (!FileHandle)
        FatalExit(ID_CANTOPENFILE, szFileName);

    rewind(FileHandle);
    return(FileHandle);
}

//****************************************************************************

void CloseFile(stream)
FILE *stream;
{
    if (fclose(stream)==EOF)
        FatalExit(0, NULL);
}

//****************************************************************************
//
// GetFileSize() assumes that it is passed a NULL terminated string containing
// some sort of a path and file name.  Ie:  .\filename would be the minimum
// allowed.  If a drive letter is associated, it will either be a fully
// qualified path from the root (f:\foo\bar\bletch\filename), or a relative
// path from the current directory on that drive (f:.\bar\bletch\filename).
//

long GetFileSize(szFileName, bCompressed)
char *szFileName;
BOOL *bCompressed;
{
    int hFileHandle;
    long lFileSize;
    char szTemp[MAXPATHLEN];
    int nIndex;
    char *pch, *pch2;

    strcpy(szTemp, szFileName);         // make a copy of the file name
    *bCompressed=FALSE;

    // attempt to open the file with name unmolested...
    if (_dos_open(szTemp, O_RDONLY, &hFileHandle))
    {
        nIndex=strlen(szTemp)-1;        // point to last character in string
        while (szTemp[nIndex]!='\\')    // look backwards for file delimeter
            --nIndex;
        pch=szTemp+nIndex+1;            // pointer to actual filename.

        MakeCompressedName(pch);

        if (_dos_open(szTemp, O_RDONLY, &hFileHandle))
            return(FILENOTFOUND);
        *bCompressed=TRUE;
    }

    // we have opened the file requested (possibly with name change for 
    // compression scheme.)

    lFileSize=filelength(hFileHandle);
    _dos_close(hFileHandle);
    return (lFileSize);
}

//****************************************************************************

void MakeCompressedName(szFileName)
char *szFileName;
{
    char *pch;

    pch=strstr(szFileName, (const char *)".");
    if (!pch)                           // no '.' in filename...append ._
        strcat(szFileName, "._");
    else
    {
        ++pch;                          // increment past '.'.
        if (strlen(pch)<3)
            strcat(szFileName, "_");    // append '_' to filename.
        else                            // relpace last character with '_'
            szFileName[strlen(szFileName)-1]='_'; 
    }
}

//****************************************************************************

void ValidateDir(szDirectory, szDefault)
char *szDirectory;
char *szDefault;
{
int i;
char szCWD[MAXPATHLEN];

    // make sure the directory specified does not end in a '\'
    i=strlen(szDirectory);
    if (szDirectory[i-1]=='\\')
        szDirectory[i-1]='\0';

    // if just a drive letter (x:) is specified as the directory, we
    // need to append a '.' for the current directory on that drive.
    if (szDirectory[1]==':' && szDirectory[2]=='\0')
        strcat(szDirectory, ".");

    // we should really try to change directory to this directory to make
    // sure it really exists.  If it doesn't, we'll just issue a warning
    // and set the directory to the default (NULL), so we don't have to 
    // FatalExit().

    if (getcwd(szCWD, MAXPATHLEN)=='\0')
        FatalExit(0, NULL);
    else                            // getcwd did not fail...
    {
        // try to change directories to the specified dir...
        if (chdir(szDirectory)==FILENOTFOUND)
            {
                // if failure, issue a warning message, and set the
                // directory to the default (as if it were never entered).
                WarningMessage(ID_DIRNOEXIST, szDirectory);
                strcpy (szDirectory, szDefault);
            }
        chdir(szCWD);               // restore current working directory
    }
}

