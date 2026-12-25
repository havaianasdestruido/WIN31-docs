/*******************************************************************/
/*                                                                 */
/*  cvtpfm.c     04/24/90  ericbi                                  */
/*                                                                 */
/*  convert PFM files from "generic" project minidrivers           */
/*  to new format                                                  */
/*                                                                 */
/*******************************************************************/

#include <stdio.h>

#pragma pack(1)

#include <windows.h>
#include <minidriv.h>
#include <pfm.h>

#define BUFSIZE 1000

FILE         *InFile;           /* input file handle          */
FILE         *OutFile;          /* output file handle         */
char         szInFileName[80];    /* input file name            */
char         szOutFileName[80];

PFMHEADER     PfmHeader;        /* pfm header                 */
short         WidthTable[257];
PFMEXTENSION  PfmExtension;
DRIVERINFO    NewDriverInfo;
char          szFace[32];
char          szDevice[32];
char          szSelect[64];
char          szUnSelect[64];
short         sFirstChar;
short         sLastChar;
short         sWidthTableSize;
short         sFaceName;        /* size of names */
short         sDeviceName;
short         sSelectStr;
short         sUnSelectStr;
char          Buffer[BUFSIZE];
short         i;

//------------------------------------------------------------------------
// ReadPfmFile
//------------------------------------------------------------------------
BOOL ReadPfmFile( szFile)
PSTR   szFile;
{
    if ((InFile = fopen(szFile,"rb")) == NULL)
        {
        printf ("\nError opening file : %s\n\n",szFile);
        exit(1);
        }

    fread(Buffer, BUFSIZE, 1, InFile);
    fclose(InFile);

    memcpy(&PfmHeader, Buffer + 66, sizeof(PFMHEADER));

    if (PfmHeader.dfPitchAndFamily & 1)
	 {
        sWidthTableSize = (PfmHeader.dfLastChar - PfmHeader.dfFirstChar +2) << 1;
        memcpy(&WidthTable[PfmHeader.dfFirstChar],
                Buffer + 64 + sizeof(PFMHEADER), sWidthTableSize);
        }
    else
        {
        sWidthTableSize = 0;
        }

    strcpy(szFace , Buffer + PfmHeader.dfFace);

    return TRUE;
}


//------------------------------------------------------------------------
// WritePfmFile
//------------------------------------------------------------------------
BOOL WritePfmFile( szFile)
PSTR   szFile;
{
    char c;
    char cNull=0;

    if ((OutFile = fopen(szFile,"wb")) == NULL)
        {
        printf ("\nError opening file : %s\n\n", szFile);
        exit(1);
        }

    if (PfmHeader.dfPitchAndFamily & 1)
	 sWidthTableSize = (PfmHeader.dfLastChar - PfmHeader.dfFirstChar +2) << 1;
    else
        sWidthTableSize = 0;

    PfmHeader.dfDevice = sizeof(PFMHEADER) + sWidthTableSize + sizeof(PFMEXTENSION);

    PfmHeader.dfFace = PfmHeader.dfDevice + 1;

    PfmExtension.dfSizeFields = sizeof(PFMEXTENSION);

    PfmExtension.dfDriverInfo = PfmHeader.dfFace + strlen(szFace);

    NewDriverInfo.locdSelect = -1L;

    NewDriverInfo.locdUnSelect = -1L;

    fwrite(&PfmHeader, sizeof(PFMHEADER) - 1, 1, OutFile);

    if (sWidthTableSize != 0) 
        {
        WidthTable[PfmHeader.dfLastChar + 1] = 0;
        fwrite(&WidthTable[PfmHeader.dfFirstChar], sWidthTableSize,1, OutFile);
        }

    fwrite(&cNull, 1, 1, OutFile);
    fwrite(&PfmExtension, sizeof(PFMEXTENSION), 1, OutFile);
    fwrite(&cNull, 1, 1, OutFile);
    fwrite(szFace, (strlen(szFace)), 1, OutFile);
    fwrite(&NewDriverInfo, sizeof(DRIVERINFO), 1, OutFile);
    fclose(OutFile);
}

//------------------------------------------------------------------------
// **** MAIN ****
//------------------------------------------------------------------------

main (int argc,char *argv[])
{
    if( argc != 2)
        {
        printf("\nError: Usage is \"CVTPFM <filename>\"\n\n");
        exit(1);
        }
    strcpy(szInFileName, argv[1]);

    ReadPfmFile(szInFileName);

    strcpy(szOutFileName, szInFileName);
    //--------------------------------------------------------
    // Here is where any changes should be made
    //--------------------------------------------------------
    NewDriverInfo.sSize      = sizeof(DRIVERINFO);
    NewDriverInfo.sVersion   = 0x0100;
    NewDriverInfo.fCaps      = 0 ;
    NewDriverInfo.sFontID    = 0;
    NewDriverInfo.sYAdjust   = 0;
    NewDriverInfo.sYMoved    = 0;
    NewDriverInfo.sTransTab  = 0;
    NewDriverInfo.sUnderLinePos  = 0;
    NewDriverInfo.sDoubleUnderlinePos  = 0;
    NewDriverInfo.sStrikeThruPos  = 0;
    NewDriverInfo.dwDownLoad  = -1L;

    WritePfmFile(szOutFileName);
}
