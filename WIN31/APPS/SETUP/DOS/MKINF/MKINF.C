/*****************************************************************************

        MKINF.C - .INF file creation utility

        Creates a SETUP.INF and CONTROL.INF file for a specified image
        format from a common database.

        Usage:
        MKINF [-f:layout] [-db:filename] [-si:filename] [-ci:filename]
              [-so:filename] [-co:filename] [-cd:filedir] [-? | -help]

        where:
                -f:layout       -> layout is one of the following:
                                     1.2 -> 1.2Mb layouts
                                     720 -> 720Kb layouts
                                     360 -> 360Kb layouts
                                   default is 1.2Mb layout
                -db:filename    -> filename is the name of the disk layouts
                                   database.  The default is LAYOUTS.DAT
                -si:filename    -> filename is the SETUP.INF template file.
                                   The default input file is SETUP.TPL
                -ci:filename    -> filename is the CONTROL.INF template file.
                                   The default input file is CONTROL.TPL
                -so:filename    -> filename is the generated SETUP.INF file.
                                   The default filename is SETUP.INF.
                -co:filename    -> filename is the generated CONTROL.INF file.
                                   The default filename is CONTROL.INF.
                -cd:filedir     -> filedir is a dir where all COMPRESSED files
                                   in the DB are kept.
                -ed:filedir     -> filedir is a dir where all EXPANDED files
                                   referenced in the DB are kept.
                -bf:batchfile   -> output batchfile to create images.
                -u              -> update filesizes in DB for this format.
                -q              -> quiet mode (don't print little dots etc.)
                -?              -> brings up usage screen.

------------------------------------------------------------------------------

        history:
        3/20/91         timg    created

*****************************************************************************/

#include <stdlib.h>
#include "mkinf.h"

// Global Declarations
#define NUMARGS 10

char szArgument[NUMARGS][MAXPATHLEN];
char *szSwitch[NUMARGS]={"F", "DB", "SI", "CI", "SO", "CO", "CD", "ED", "BF", "Q"};
char *szDefault[NUMARGS] ={"12M",
                           "LAYOUTS.DAT",
                           "SETUP.TPF",
                           "CONTROL.TPF",
                           "SETUP.INF",
                           "CONTROL.INF",
                           "",
                           "",
                           "",
                           ""};

#define LAYOUT          0
#define DATABASE        1
#define SETUPTEMPLATE   2
#define CONTROLTEMPLATE 3
#define SETUPOUT        4
#define CONTROLOUT      5
#define COMPRESSDIR     6
#define EXPANDDIR       7
#define BATCHFILE       8
#define QUIET           9

#define NUMFORMATS 4                    // if this number is updated, you
                                        // need to update the following
                                        // things:
                                        //   array:  szFormats[][];
                                        //   array:  ClustersOnDisk[];
                                        //   array:  BytesPerCluster[];
                                        //   funct:  BuildRecord();
                                        //   funct:  ShowDatabase();


#define FORMATWIDTH 3
char *szFormats[NUMFORMATS][FORMATWIDTH]=
                        {"1.44","144",   "1.44MB",
                         "1.2", "12M",   "1.2MB",
                         "720", "720KB", "720K",
                         "360", "360KB", "360K"};

int ClustersOnDisk[NUMFORMATS]={2847, 2371, 713, 354};
int BytesPerCluster[NUMFORMATS]={512, 512, 1024, 1024};

#define SIZECOOKIE "#SIZECOOKIE#"

#define MAXENTRIES    500
struct dbRecord
       {
           char szFileName[13];         // file name
           char DiskNumber[NUMFORMATS]; // disk number for each format
           long DiskAlloc[NUMFORMATS];  // number of bytes actually allocated on a disk
           long CompressedSize;         // size of compressed file.
           long ExpandedSize;           // size of un-compressed file.
           BOOL bMentionedInTemplate;   // is this file mentioned in a template?
           BOOL bCompressed;            // is this file compressed?
       } DataBase[MAXENTRIES];


FILE *fhDataBase;
FILE *fhSetupIn;
FILE *fhControlIn;
FILE *fhSetupOut;
FILE *fhControlOut;
FILE *fhBatchFile;
FILE *fhTempFileName;
int nFormat=1;                          // format value:  0=1.44Mb
                                        //                1=1.2 Mb default.
                                        //                2=720 Kb
                                        //                3=360 Kb
BOOL bUpdateSizes=FALSE;
BOOL bQuiet=FALSE;
int nRecords;                           // number of records in DB

//****************************************************************************

main(argc, argv)
int  argc;
char *argv[];
{
    char szTempDBName[TEMPFILENAMELEN+1];       // buffer for temp DataBase
    char szTempInfName[TEMPFILENAMELEN+1];      // buffer for temp setup.inf

    ParseArgs(argc, argv);
    VerifyArgs();
    if (!bQuiet)
        fprintf(stderr, "Reading DataBase:  %s\n", szArgument[DATABASE]);
    nRecords=ReadDatabase();
    if (!nRecords)
        FatalExit(ID_DBEMPTY, szArgument[DATABASE]);
    if (!bQuiet)
        printf("\n");
#ifdef DEBUG
    fprintf(stderr, "%i records read\n", nRecords);
#ifdef SPECIAL
    ShowDatabase(nRecords);
#endif
#endif

    SortDataBase(NAME);

    // If a directory was specified on the command line, we want to fill in
    // the file size field of the DB record, and we will also do checking to
    // see if any disk on the layout will be too big.

    if (*szArgument[COMPRESSDIR])
    {
        if (!bQuiet)
            fprintf(stderr, "Fetching file sizes from <==%s and >==%s\n", 
                    szArgument[COMPRESSDIR], szArgument[EXPANDDIR]);
        FillInFileSizes();
    }

    if (bUpdateSizes)
    {
        UpdateFileSizes();
        SortDataBase(NAME);
        WriteNewDB(szTempDBName);
    }

    // Open temporary output setup.inf file
    if (!bQuiet)
        fprintf(stderr, "Creating %s\n", szArgument[SETUPOUT]);
    fhTempFileName=OpenTemporaryFile(szTempInfName, "if");
    CreateInfFile(fhSetupIn, fhTempFileName, nFormat);
    StripDisksSection(szTempInfName);

    // Open output control.inf file
    if (!bQuiet)
        fprintf(stderr, "Creating %s\n", szArgument[CONTROLOUT]);
    fhControlOut=OpenOutputFile(szArgument[CONTROLOUT]);
    CreateInfFile(fhControlIn, fhControlOut, nFormat);

    SumFileSizesAndExamineDB();

    CloseFile(fhDataBase);

    if (bUpdateSizes)
    {
        if (remove(szArgument[DATABASE]))
        {
            WarningMessage(ID_CANTDEL, szArgument[DATABASE]);
            if (remove(szTempDBName))   // nuke the temp file.
                FatalExit(0, NULL);
        }
        else
            if (rename(szTempDBName, szArgument[DATABASE]))
                WarningMessage(ID_CANTRENAME, szTempDBName);
    }

    if (*szArgument[BATCHFILE])
        CreateBatchFile();

    CloseFile(fhSetupIn);
    CloseFile(fhControlIn);
    CloseFile(fhSetupOut);
    CloseFile(fhControlOut);
    if (*szArgument[BATCHFILE])
        CloseFile(fhBatchFile);

    exit (0);                           // success!
}

//****************************************************************************

void ParseArgs(nArguments, pszArgList)
int nArguments;
char *pszArgList[];
{
int i;
char *szCurrentArg;

    for(i=1; i<=(nArguments-1); i++)
    {
        szCurrentArg=pszArgList[i];
        strupr(szCurrentArg);
        if (!((*szCurrentArg=='-') || (*szCurrentArg=='\/')))
            FatalExit(ID_INVALIDARG, szCurrentArg);
        else
        {
            ++szCurrentArg;             // parse off '/' or '-'
            if ((!strcmp(szCurrentArg, "HELP")) || (!strcmp(szCurrentArg, "?")))
                DoHelp();
            if (!stricmp(szCurrentArg, "U"))
            {
                bUpdateSizes=TRUE;
                goto SkipArg;
            }
            if (!stricmp(szCurrentArg, "Q"))
            {
                bQuiet=TRUE;
                goto SkipArg;
            }

            // parse argument and fill in szArgument array....
            {
                char *pch;
                pch=strstr(szCurrentArg, (const char*)":");
                if (!pch)
                    FatalExit(ID_INVALIDARG, --szCurrentArg);
                else
                {
                    int j=0;
                    BOOL done=FALSE;

                    *pch='\0'; ++pch;   // pch now points to value of switch
                    while (j < NUMARGS && !done)
                    {
                        if (!strcmp(szCurrentArg, szSwitch[j]))
                            if (!*szArgument[j])
                            {
                                strcpy(szArgument[j], pch);
                                done=TRUE;
                            }
                            else        // already had that switch...
                            {
INVALID:
                                pch--;  // backup pch to where ':' should be
                                *pch=':';
                                FatalExit(ID_INVALIDARG, szCurrentArg);
                            }
                        ++j;
                    }
                    if (!done) goto INVALID;
                }
            }
        }
SkipArg:;
    }
    // we've parsed all the command line arguments, now we need to fill
    // in the default values if any are left undefined.
    for (i=0; i < NUMARGS; i++)
        if (!*szArgument[i])
            strcpy(szArgument[i], szDefault[i]);

}

//****************************************************************************

void VerifyArgs()
{
    int i,j;
    char szInput[10];

    // verify layout (-f: switch) is valid...
    for(i=0; i<NUMFORMATS; i++)
        for(j=0; j<FORMATWIDTH; j++)
            if (!strcmp(szArgument[LAYOUT], szFormats[i][j]))
                goto FORMATOK;
    FatalExit(ID_UNKNOWNFORMAT, szArgument[LAYOUT]);
FORMATOK:
    nFormat=i;                          // set the format we'll look up in 
                                        // the DataBase.

    // Attempt to open the DB file for ReadOnly access
    fhDataBase=OpenInputFile(szArgument[DATABASE]);

    // Attempt to open the Setup template for ReadOnly access
    fhSetupIn=OpenInputFile(szArgument[SETUPTEMPLATE]);

    // Attempt to open the Control template for ReadOnly access
    fhControlIn=OpenInputFile(szArgument[CONTROLTEMPLATE]);

    // Verify that filedir is a valid directory we can work with...
    if (*szArgument[COMPRESSDIR])
        ValidateDir(szArgument[COMPRESSDIR], szDefault[COMPRESSDIR]);
    if (*szArgument[EXPANDDIR])
        ValidateDir(szArgument[EXPANDDIR], szDefault[EXPANDDIR]);

    // If COMPRESSDIR is specified, the EXPANDDIR must be specified also
    // and Vice-versa...
    if (*szArgument[COMPRESSDIR])
        if (!*szArgument[EXPANDDIR])
        {
            WarningMessage(ID_BOTHDIRSNEEDED, NULL);
            *szArgument[COMPRESSDIR]='\0';
        }
    if (*szArgument[EXPANDDIR])
        if (!*szArgument[COMPRESSDIR])
        {
            WarningMessage(ID_BOTHDIRSNEEDED, NULL);
            *szArgument[EXPANDDIR]='\0';
        }

    // COMPRESSDIR and EXPANDDIR must be specified for BATCHFILE to work 
    // correctly.  Also, If a batchfile was specified, open it for writing...
    if (*szArgument[BATCHFILE])
    {
        if (!*szArgument[COMPRESSDIR] || !*szArgument[EXPANDDIR])
        {
            WarningMessage(ID_BATCHWITHNODIR, NULL);
            *szArgument[BATCHFILE]='\0';
        }
        else
            fhBatchFile=OpenOutputFile(szArgument[BATCHFILE]);
    }

    if (bUpdateSizes)
        if (!*szArgument[COMPRESSDIR] || !*szArgument[EXPANDDIR])
            WarningMessage(ID_UPDATESWITCHERR, NULL);
}

//****************************************************************************

int ReadDatabase(void)
{
    char szScratch[BUFFLEN];
    char *pch, *pch2;
    int i;
    int nRecord=0;
    struct dbRecord dbrTemp;

    rewind(fhDataBase);
    while(TRUE)
    {
        // read a line from the DataBase...
        if (!fgets(szScratch, BUFFLEN, fhDataBase))
            if (feof(fhDataBase))
                break;
            else
                FatalExit(ID_CANTREAD, szArgument[DATABASE]);

        // parse the line into a dbRecord structure
        pch=szScratch;
        if (*szScratch==';' || (isspace(*szScratch) && (*szScratch!='_')))
            goto SKIPCOMMENT;           // skip lines that start with ; or whitespace
        while (*pch!=',')               // search for field delimeter
            ++pch;
        *pch='\0'; ++pch;
        strcpy(dbrTemp.szFileName, szScratch);
        strupr(dbrTemp.szFileName);

        // pch now points to the first character after the , after filename
        // we will now find the next , (or \0), put that disk number an
        // file size into the structure, NUMFORMAT times.
        pch2=pch;
        for (i=0; i<NUMFORMATS; i++)
        {
            // First, get the disk number...
            pch=pch2;
            while (*pch2!=',' && *pch2)
                ++pch2;
            if (!*pch2 && i<NUMFORMATS-1)
            {
                WarningMessage(ID_INVALIDRECORD, dbrTemp.szFileName);
                goto SKIPCOMMENT;
            }
            *pch2='\0'; ++pch2;

            // strip off leading whitespace...
            while (isspace(*pch))
                ++pch;
            if(!*pch)
            {
                WarningMessage(ID_INVALIDRECORD, dbrTemp.szFileName);
                goto SKIPCOMMENT;
            }
            dbrTemp.DiskNumber[i]=*pch;

            // got disk number, now get size... (duplicate code...sigh...)
            pch=pch2;
            while (*pch2!=',' && *pch2)
                ++pch2;
            if (!*pch2 && i<NUMFORMATS-1)
            {
                WarningMessage(ID_INVALIDRECORD, dbrTemp.szFileName);
                goto SKIPCOMMENT;
            }
            if (*pch2)
            {
                *pch2='\0';
                ++pch2;
            }

            // strip off leading whitespace...
            while (isspace(*pch))
                ++pch;
            if(!*pch)
            {
                WarningMessage(ID_INVALIDRECORD, dbrTemp.szFileName);
                goto SKIPCOMMENT;
            }
            dbrTemp.DiskAlloc[i]=atol(pch); // got disk space allocation.
        }


        // OK, we have the file name, and the disk number/space allocated
        // per disk.  now, we need to grab the actual, expanded file size...
        if (!*pch2)
        {
            WarningMessage(ID_INVALIDRECORD, dbrTemp.szFileName);
            goto SKIPCOMMENT;
        }

        pch=pch2;
        while (*pch2!=',' && *pch2)
            ++pch2;

        if (*pch2)
        {
            *pch2='\0';
            ++pch2;
        }
        while (isspace(*pch))
            ++pch;
        if(!pch)
        {
            WarningMessage(ID_INVALIDRECORD, dbrTemp.szFileName);
            goto SKIPCOMMENT;
        }
        dbrTemp.ExpandedSize=atol(pch); // expanded file size.

        if (nRecord >= MAXENTRIES)      // check if the DataBase is full...
            FatalExit(ID_TABLEOVERFLOW, NULL);

        dbrTemp.CompressedSize=0;             // zero out uninitialized fields...
        dbrTemp.bMentionedInTemplate=FALSE;
        dbrTemp.bCompressed=FALSE;

        DataBase[nRecord++]=dbrTemp;    // copy temp record into DB.

        if (!bQuiet)
            fprintf(stderr, ".");           // make it look like we're doing something

SKIPCOMMENT:
        ;
    }

    // return the number of records in DB
    return (nRecord);
}

//****************************************************************************
#ifdef DEBUG
#ifdef SPECIAL
void ShowDatabase(nrec)
int nrec;
{
    int i;

    for (i=0;i<nrec;i++)
        printf("%s\t%c,%li\t%c,%li\t%c,%li\t%c,%li\t%li\n", 
               DataBase[i].szFileName,
               DataBase[i].DiskNumber[0],
               DataBase[i].DiskAlloc[0],
               DataBase[i].DiskNumber[1],
               DataBase[i].DiskAlloc[1],
               DataBase[i].DiskNumber[2],
               DataBase[i].DiskAlloc[2],
               DataBase[i].DiskNumber[3],
               DataBase[i].DiskAllock[3],
               DataBase[i].ExpandedSize);
}
#endif
#endif
//****************************************************************************

void CreateInfFile(fhInput, fhOutput, nFormat)
FILE *fhInput, *fhOutput;
int nFormat;
{
    char szScratch[BUFFLEN];
    char szTemp[BUFFLEN];
    char szSize[20];
    char *pch, *pchfile, *pchtemp;
    char chRemember;
    int retval;
    unsigned long ulSectionTotal=0;

    rewind(fhInput);
    while (TRUE)
    {
        // read line from template file...
        if (!fgets(szScratch, BUFFLEN, fhInput))
            if(feof(fhInput))
                break;
            else
                FatalExit(ID_CANTREAD, "template file");

        // search line for '?:' pair.  If found, get filename which follows
        // pair, look it up in the DB, and replace pair with the appropriate
        // disk number from the DB.

        while (TRUE)
        {
            pch=strstr(szScratch, (const char*)"?:");
            if (!pch) break;            // no '?:' pairs found in line
            pchfile=pchtemp=pch+2;
            while (!isspace(*pchtemp) && *pchtemp!=',' && *pchtemp)
                ++pchtemp;              // skip to a character which delimts
                                        // the file name in a .INF file
                                        // (whitespace, comma, NULL).
            chRemember=*pchtemp;        // remember character temp points to
            *pchtemp='\0';              // null terminate filename string
            retval=LookUp(pchfile);     // look for filename in DB
            if (retval==LOOKUPFAILED)
            {
                WarningMessage(ID_LOOKUPFAILED, pchfile);
                *pch='!';
            }
            else
            {
                *pch=DataBase[retval].DiskNumber[nFormat];
                DataBase[retval].bMentionedInTemplate=TRUE;
            }
            *pchtemp=chRemember;        // restore character temp pointed to

            // NOW, we need to look for the SIZECOOKIE flag.  If we find it,
            // we will need to look up the real (expanded) size of the file in
            // the DB and replace it.  We can assume (!) that there will be
            // NO MORE ?: PAIRS AFTER A #SIZECOOKIE#.  If we don't find the
            // #SIZECOOKIE#, we just go on looking for more ?: pairs.

            pch=strstr(szScratch, (const char*)SIZECOOKIE);
            if (pch)
            {
                unsigned long ulThisFileSize=0;

                chRemember=*pch;        // remember what pch is pointing to
                *pch='\0';              // NULL terminate the string
                strcpy(szTemp, szScratch);
                *pch=chRemember;        // restore what pch was pointing to

                if (!(retval==LOOKUPFAILED))
                    ulThisFileSize=DataBase[retval].ExpandedSize;
                sprintf(szSize, "%7li", ulThisFileSize);

                ulSectionTotal+=ulThisFileSize;
                strcat(szTemp, szSize);
                pch+=strlen(SIZECOOKIE);
                strcat(szTemp, pch);
                strcpy(szScratch, szTemp);
                break;                  // break out of while loop
            }
        }

        pch=strstr(szScratch, (const char*)"diskspace=");
        if (pch)
        {
            sprintf(szScratch, "   diskspace=%li\n", ulSectionTotal);
            ulSectionTotal=0;
        }

        // Write newly parsed line out to output database...
        fputs(szScratch, fhOutput);
    }
}

//****************************************************************************

int SearchDB(szKey, bottom, top)        // classic recursive binary search
char *szKey;
int bottom, top;
{
    int mid, nCompVal;

    if (bottom > top)
        return (LOOKUPFAILED);
    else
    {
        mid = (bottom + top)/2;
        nCompVal=stricmp(szKey, DataBase[mid].szFileName);
        if (!nCompVal)
            return (mid);
        else
            if (nCompVal < 1)
                return(SearchDB(szKey, bottom, mid-1));
            else
                return(SearchDB(szKey, mid+1, top));
    }
}

//****************************************************************************
//
// LookUp():  looks up a string in the DataBase (case insensitive), and
//            returns the index into the DB.  Returns LOOKUPFAILED if the
//            string is not found.
//
int LookUp(szIndexString)
char *szIndexString;
{
#if 0
    // linear search method...
    int i;
    for (i=0; i<nRecords; i++)
        if (!stricmp(szIndexString, DataBase[i].szFileName))
            return (i);
    return (LOOKUPFAILED);
#else
    // binary search method...
    return (SearchDB(szIndexString, 0, nRecords-1));
#endif
}

//****************************************************************************

void FillInFileSizes(void)
{
    int i;
    long nFileSize;
    char szFile[MAXPATHLEN];
    BOOL bCompressed;

    for (i=0; i<nRecords; i++)
    {
        if (!bQuiet)
            fprintf(stderr, "<");
        strcpy(szFile, szArgument[COMPRESSDIR]);
        strcat(szFile, "\\");           // add file delimeter to end of path
        strcat(szFile, DataBase[i].szFileName);
        nFileSize=GetFileSize(szFile, &bCompressed);
        if (nFileSize==FILENOTFOUND)
            WarningMessage(ID_COMPRESSEDFILENOTFOUND, DataBase[i].szFileName);
        DataBase[i].CompressedSize=nFileSize;
        DataBase[i].bCompressed=bCompressed;

        if (!bQuiet)
            fprintf(stderr, ">");
        strcpy(szFile, szArgument[EXPANDDIR]);
        strcat(szFile, "\\");
        strcat(szFile, DataBase[i].szFileName);
        nFileSize=GetFileSize(szFile, &bCompressed);
        if (nFileSize==FILENOTFOUND)
            WarningMessage(ID_EXPANDEDFILENOTFOUND, DataBase[i].szFileName);
        DataBase[i].ExpandedSize=nFileSize;
    }
    if (!bQuiet)
        printf("\n");
}

//****************************************************************************

void SumFileSizesAndExamineDB(void)
{
    int i=0;
    char cCurrent;                      // current disk being processed...
    int nClusters;                      // disk size allocated in clusters

    // sort the DB by the layout we're processing...
    SortDataBase(DISK);

    // Now, we need to go through the DB, one record at a time.  The first
    // thing well check is to see if the DB record is mentioned in the .INF
    // file.  If it isn't, well issue a warning.  We will then add the file
    // size to the sum of file sizes (rounded to the nearest cluster
    // boundry...

    while (i < nRecords)
    {
        cCurrent=DataBase[i].DiskNumber[nFormat];
        ShowHeader(cCurrent);           // display header at start of new disk
        nClusters=0;                    // zero out before starting new disk
        while ((DataBase[i].DiskNumber[nFormat]==cCurrent) && (i < nRecords))
        {
            // check to see if file is mentioned in .INF file...
            if (!DataBase[i].bMentionedInTemplate)
                WarningMessage(ID_NOTINTEMPLATE, DataBase[i].szFileName);

            // add file size to running total...
            nClusters += BytesToClusters(DataBase[i].DiskAlloc[nFormat]);
            ++i;                        // look at next record...
        }
        // check to see if current disk is too big.  If it is, issue a
        // warning message
        if (nClusters>ClustersOnDisk[nFormat]-1) // -1 because of DISKn file
        {
            char szTemp[20];

            sprintf(szTemp, "%i", nClusters-ClustersOnDisk[nFormat]+1); // DISKn file
            WarningMessage(ID_DISKTOOBIG, szTemp);
        }
    }
}

//****************************************************************************

int BytesToClusters(FileSize)
long FileSize;
{
    if (!(FileSize%BytesPerCluster[nFormat]))
        return (FileSize/BytesPerCluster[nFormat]);
    else
        return (FileSize/BytesPerCluster[nFormat]) + 1;
}

//****************************************************************************

void ShowHeader(Disk)
char Disk;
{
    printf("-------------------------------------------------------------------------------\n");
    printf("Statistics for disk %c:\n", Disk);
    printf("-------------------------------------------------------------------------------\n");
}

//****************************************************************************

void UpdateFileSizes(void)
{
    int i;
    int nFormat;

    for (i=0; i < nRecords; i++)
        for (nFormat=0; nFormat < NUMFORMATS; nFormat++)
        {
            if (!(DataBase[i].CompressedSize%BytesPerCluster[nFormat]))
                DataBase[i].DiskAlloc[nFormat]=DataBase[i].CompressedSize;
            else
                DataBase[i].DiskAlloc[nFormat]=
                ((DataBase[i].CompressedSize/BytesPerCluster[nFormat]) + 1) * BytesPerCluster[nFormat];
        }
}

//****************************************************************************
//
// WriteNewDB() will rewrite the database with the new information.  We have
// to re-read the old DB so we can preserve comments, and order.  This
// function assumes the DB is sorted by FileName.
//

void WriteNewDB(szTempDBName)
char *szTempDBName;
{
    char szScratch[BUFFLEN];
    char szMiscInfo[BUFFLEN];
    char *pch;
    char cRemember;
    int  nLookup, i;

#ifdef DEBUG
#ifdef SPECIAL
    ShowDatabase(nRecords);
#endif
#endif

    fhTempFileName=OpenTemporaryFile(szTempDBName, "db");

    rewind(fhDataBase);
    while(TRUE)
    {
        // read a line from the DataBase...
        if (!fgets(szScratch, BUFFLEN, fhDataBase))
            if (feof(fhDataBase))
                break;
            else
                FatalExit(ID_CANTREAD, szArgument[DATABASE]);

        // parse the line into a dbRecord structure
        pch=szScratch;
        if (*szScratch==';' || (isspace(*szScratch) && (*szScratch!='_')))
            goto SKIPCOMMENT;           // skip lines that start with ; or whitespace
        while (*pch!=',')               // search for field delimeter
            ++pch;
        cRemember=*pch;
        *pch='\0';                      // save current character
        ++pch;

        for (i=0; i < NUMFORMATS; i++)
        {
            while (*pch && *pch!=',')   // skip disk number...
                ++pch;
            ++pch;                      // skip comma...
            while (*pch && *pch!=',')   // skip space allocated...
                ++pch;
            if (*pch) ++pch;            // skip comma (if there is one...)
        }

        while (*pch && *pch!=',')       // skip expanded size...
            ++pch;
        if (*pch) ++ pch;               // skip comma (if there is one...)

        strcpy(szMiscInfo, pch);

        nLookup=LookUp(szScratch);      // look up filename in DB
        
        *pch=cRemember;                 // restore current character

        BuildRecord(szScratch, nLookup, szMiscInfo);

SKIPCOMMENT:
        fputs(szScratch, fhTempFileName);
    }

    CloseFile(fhTempFileName);
}

//****************************************************************************

void BuildRecord(szRetBuff, nRecord, szExtraInfo)
char *szRetBuff;
int nRecord;
char *szExtraInfo;
{
    sprintf(szRetBuff, "%s,%c,%li,%c,%li,%c,%li,%c,%li,%li,%s",
                       DataBase[nRecord].szFileName,
                       DataBase[nRecord].DiskNumber[0],
                       DataBase[nRecord].DiskAlloc[0],
                       DataBase[nRecord].DiskNumber[1],
                       DataBase[nRecord].DiskAlloc[1],
                       DataBase[nRecord].DiskNumber[2],
                       DataBase[nRecord].DiskAlloc[2],
                       DataBase[nRecord].DiskNumber[3],
                       DataBase[nRecord].DiskAlloc[3],
                       DataBase[nRecord].ExpandedSize,
                       szExtraInfo);
}

//****************************************************************************

void CreateBatchFile()
{
    int i;
    char szTemp[13];
    char cCurrentDisk;

    SortDataBase(DISK);

    cCurrentDisk='\0';
    for (i=0; i<nRecords; i++)
    {
        strcpy(szTemp, DataBase[i].szFileName);
        if (DataBase[i].bCompressed)
            MakeCompressedName(szTemp);
        if (cCurrentDisk!=DataBase[i].DiskNumber[nFormat])
        {
            fprintf(fhBatchFile, "md disk%c\n", DataBase[i].DiskNumber[nFormat]);
            fprintf(fhBatchFile, "echo disk%c > disk%c\\disk%c\n",
                        DataBase[i].DiskNumber[nFormat],
                        DataBase[i].DiskNumber[nFormat],
                        DataBase[i].DiskNumber[nFormat]);
        }
        cCurrentDisk=DataBase[i].DiskNumber[nFormat];
        if (!stricmp(szTemp, "setup.inf"))
            fprintf(fhBatchFile, "copy %s disk%c\n",
                    szArgument[SETUPOUT], cCurrentDisk);
        else
            if (!stricmp(szTemp, "control.inf"))
                fprintf(fhBatchFile, "copy %s disk%c\n",
                        szArgument[CONTROLOUT], cCurrentDisk);
            else
                fprintf(fhBatchFile, "copy %s\\%s disk%c\n",
                        szArgument[COMPRESSDIR], szTemp, cCurrentDisk);
    }
}

//****************************************************************************

void StripDisksSection(szTempFileName)
char *szTempFileName;
{
    FILE *fhFile;
    char chLastDisk;
    char szScratch[BUFFLEN];
    char *pch;
    BOOL fFound=FALSE;

    SortDataBase(DISK);
    chLastDisk=DataBase[nRecords-1].DiskNumber[nFormat];

    CloseFile(fhTempFileName);
    fhFile=OpenInputFile(szTempFileName);
    rewind(fhFile);

    fhSetupOut=OpenOutputFile(szArgument[SETUPOUT]);

    while (TRUE)
    {
        // read line from temporary file...
        if (!fgets(szScratch, BUFFLEN, fhFile))
            if(feof(fhFile))
                break;
            else
                FatalExit(ID_CANTREAD, "temporary file");

        while (TRUE)
        {
            pch=strstr(szScratch, (const char*)"[disks]");
            if (!pch) break;
            // we've found the [disks] section.  Now we need to skip all of
            // the disks which are less than chLastDisk.  We will assume that
            // the disks are listed in order in the template.

            fputs(szScratch, fhSetupOut);       // write out [disks] line

            while (TRUE)
            {
                // read another line from the file...
                if (!fgets(szScratch, BUFFLEN, fhFile))
                    if (feof(fhFile))
                        break;
                    else
                        FatalExit(ID_CANTREAD, "temporary file");
                if (*szScratch=='[')            // break out if section char
                    break;
                pch=szScratch;
                while (isspace(*pch) && *pch) ++pch;
                if (!*pch)                      // line was blank, write it out.
                    fputs(szScratch, fhSetupOut);
                else
                    if (!fFound)
                        fputs(szScratch, fhSetupOut);
                fFound=(fFound || *pch==chLastDisk);
            }
        }
        fputs(szScratch, fhSetupOut);
    }

    CloseFile(fhFile);
    remove(szTempFileName);
    SortDataBase(NAME);
}

//****************************************************************************

void SortDataBase(nMode)
int nMode;
{
    int (*Method)();
    switch(nMode)
    {
        case NAME:
            Method=fnSortDBbyName;
            break;

        case DISK:
        default:
            Method=fnSortDBbyDiskNumber;
    }
    qsort((void *)DataBase, (size_t)nRecords, (size_t)sizeof(struct dbRecord),
          Method);
}

//****************************************************************************

int fnSortDBbyDiskNumber(record1, record2)
struct dbRecord *record1, *record2;
{
    if (record1->DiskNumber[nFormat]==record2->DiskNumber[nFormat])
        return 0;
    else
        if (record1->DiskNumber[nFormat]<record2->DiskNumber[nFormat])
            return -1;
        else
            return 1;
}

//****************************************************************************

int fnSortDBbyName(record1, record2)
struct dbRecord *record1, *record2;
{
    return (stricmp(record1->szFileName, record2->szFileName));
}


