/*******************************************************************/
/*                                                                 */
/*  cvthppcm.c     10/23/90 ericbi                                 */
/*                                                                 */
/*  convert HP PCM files to unidrv PFM files                       */
/*  ( new format)                                                  */
/*                                                                 */
/*******************************************************************/

#include <stdio.h>
#include <malloc.h>

#pragma pack(1)

#include <windows.h>
#include <minidriv.h>
#include "oldhppfm.h"    // orig pfm.h from pcl driver
#include "pfm.h"         // new pfm.h from unidrv

/*******************************************************************/
/*                                                                 */
/*  a few defines                                                  */
/*                                                                 */
/*******************************************************************/

#define FACENAME 0
#define FONTSIZE 1
#define FACETYPE 2


FILE         *InFile;           /* input file handle          */
FILE         *OutFile;          /* output file handle         */
char         szInFileName[80];  /* input file name            */
char         szOutFileName[80];
char         szFontFileName[80];

PCMHEADER     PcmHeader; 

OLDPFMHEADER     PfmHeader;        /* orig pfm stuff             */
OLDPFMEXTENSION  PfmExtension;
OLDEXTTEXTMETRIC PfmExtTextMetric;
OLDDRIVERINFO    DriverInfo;

PFMHEADER        NewPfmHeader;     /* new pfm stuff              */
PFMEXTENSION     NewPfmExtension;
DRIVERINFO       NewDriverInfo;

short         WidthTable[257];

char *        pBuffer;
char *        pCurrent;
unsigned short     sFileSize;
short         sNextPFM;

char          szFace[32];
char          szDevice[32];
char          szSelect[64];
short         sFirstChar;
short         sLastChar;
short         sWidthTableSize;
short         sFaceName;        /* size of face name */
short         sDeviceName;
short         sSelectStr;
short         i;

//------------------------------------------------------------------------
// ReadPfmFile
//
// Routine to open PCM file, find its size, alloc memory for the entire
// file (@ pBuffer), read data into PCMHEADER, and init pCurrent to ref
// the begining of the 1st PFM structure.
//------------------------------------------------------------------------
BOOL ReadPfmFile( szFile)
PSTR   szFile;
{
    long   ltemp;
    
    if ((InFile = fopen(szFile,"rb")) == NULL)
        {
        printf ("\nError opening file : %s\n\n",szFile);
        exit(1);
        }

    fseek(InFile, 0L, SEEK_END);
    
    ltemp = ftell(InFile);

    sFileSize = (unsigned short) ltemp;
    
    fseek(InFile, 0L, SEEK_SET);

    pBuffer = malloc((size_t)sFileSize);
    
    if (pBuffer == NULL)
        {
        printf ("malloc failed");
        exit(1);
        }

    fread(pBuffer, sFileSize, 1, InFile);
    fclose(InFile);

    memcpy(&PcmHeader, pBuffer, sizeof(PCMHEADER));
    sNextPFM = (short)PcmHeader.pcmPFMList;
    pCurrent = pBuffer + sNextPFM;
    return TRUE;
}


//------------------------------------------------------------------------
// BuildNewPfm
//
// Routine to read data from pCurrent (current PFM struct in pBuffer) to
// all the PFM structures needed for conversion.  Increemnts pCurrent
// to reference the next PFM structure when done.
//------------------------------------------------------------------------
BOOL BuildNewPfm()
{

    short         sCurPFM;

    sCurPFM = sNextPFM;

    memcpy(&PfmHeader, pCurrent, sizeof(OLDPFMHEADER));
    memcpy(&NewPfmHeader, pCurrent + 66, sizeof(PFMHEADER));

    sNextPFM = sCurPFM + PfmHeader.dfSize;

    if (PfmHeader.dfPitchAndFamily & 1)
	 {
        sWidthTableSize = (PfmHeader.dfLastChar -
                           PfmHeader.dfFirstChar +2) << 1;
        memcpy(&WidthTable[PfmHeader.dfFirstChar],
               pCurrent + sizeof(OLDPFMHEADER) - 2, sWidthTableSize);
        }
    else
        {
        sWidthTableSize = 0;
        }


    memcpy(&PfmExtension, pCurrent + sizeof(OLDPFMHEADER) - 2 + sWidthTableSize,
           sizeof(OLDPFMEXTENSION));

    if (PfmExtension.dfExtMetricsOffset != 0L)
        {
        memcpy(&PfmExtTextMetric, pCurrent + PfmExtension.dfExtMetricsOffset,
               sizeof(OLDEXTTEXTMETRIC));
        }

    memcpy(&DriverInfo, pCurrent + PfmExtension.dfDriverInfo, sizeof(OLDDRIVERINFO));

    strcpy(szDevice, pCurrent + PfmHeader.dfDevice);
    strcpy(szFace  , pCurrent + PfmHeader.dfFace);
    strcpy(szSelect, pCurrent + (short)DriverInfo.epEscape);

    pCurrent = pBuffer + sNextPFM;
    return TRUE;
}


//------------------------------------------------------------------------
// ParseSelectString
//
// This parses the select string to determine the output PFM name.
// Boy, this is ugly but it works...
//------------------------------------------------------------------------
short ParseSelectString(sType)
short sType;
{
    char *pCur;
   
    if (sType == FACENAME)
        {
        //--------------------------------------------
        // return whatever # precedes the 't' in the select string
        //--------------------------------------------
        pCur = szSelect;
        while ((*pCur != 't') && (*pCur != 'T'))
            pCur += 1;
        pCur -= 1;
        while (!isalpha(*pCur))
            pCur-=1;
        return atoi(pCur+1);
        }

    if (sType == FONTSIZE)
        {
        pCur = szSelect;
        if ((NULL == strstr(szSelect, "0p")) && (NULL == strstr(szSelect, "0P")))
            //-------------------------------
            // ps font, return point size
            //-------------------------------
            {
            while ((*pCur != 'v') && (*pCur != 'V'))
                pCur += 1;
            pCur -= 1;
            while (!isalpha(*pCur))
                pCur-=1;
            return atoi(pCur+1);
            }
        else
            //-------------------------------
            // fw font, return pitch size
            //-------------------------------
            {
            while ((*pCur != 'h') && (*pCur != 'H'))
                pCur += 1;
            pCur -= 1;
            while (!isalpha(*pCur))
                pCur-=1;
            return atoi(pCur+1);
            }
        }

    if (sType == FACETYPE)
        {
        //--------------------------------------------
        // return 0 is normal face, 1 for bold, 2 for italic
        //--------------------------------------------
        if ((NULL != strstr(szSelect, "0s")) && (NULL != strstr(szSelect, "0b")))
            return (0);
        if ((NULL != strstr(szSelect, "0s")) && (NULL == strstr(szSelect, "0b")))
            return (1);
        if ((NULL != strstr(szSelect, "1s")) && (NULL != strstr(szSelect, "0b")))
            return (2);
        }

}

//------------------------------------------------------------------------
// BuildFileName
//------------------------------------------------------------------------
VOID BuildFileName( szFile)
PSTR   szFile;
{
    short sFace;
    char  szTemp[3];

    //------------------------------
    // 1st 2 letters are face name
    //------------------------------
    sFace = ParseSelectString(FACENAME);
    switch (sFace)
        {
        case 0:
           // LinePrinter
           strcpy(szFile,"LP");
           break;
        case 3:
           // Courier
           strcpy(szFile,"CO");
           break;
        case 4:
           // Helv of CG Trim
           if (szFace[0] == 'C')
               strcpy(szFile,"CT");
           else
               strcpy(szFile,"HV");
           break;
        case 5:
           // Times Roman or CG Times
           if (szFace[0] == 'C')
               strcpy(szFile,"CG");
           else
               strcpy(szFile,"TR");
           break;
        case 6:
           // Letter Gothic
           strcpy(szFile,"LG");
           break;
        case 8:
           // Prestige (Elite)
           strcpy(szFile,"PE");
           break;
        case 10:
           // Orator
           strcpy(szFile,"OR");
           break;
        case 11:
           // Presentations
           strcpy(szFile,"PR");
           break;
        case 12:
           // Helv Cond
           strcpy(szFile,"HC");
           break;
        case 13:
           // Serifa
           strcpy(szFile,"SE");
           break;
        case 23:
           // cent sch
           strcpy(szFile,"CS");
           break;
        case 25:
           // Helv Outline
           strcpy(szFile,"HO");
           break;
        case 52:
           // Univers
           strcpy(szFile,"UN");
           break;
        case 104:
           // ocra
           strcpy(szFile,"OA");
           break;
        case 110:
           // ocrb
           strcpy(szFile,"OB");
           break;
        default:
           // Unknown
           strcpy(szFile,"XX");
           break;
        }
    //------------------------------
    // Next 3 are size, pitch if fw, point if ps
    //------------------------------
    sFace = ParseSelectString(FONTSIZE);
    if (sFace < 10)
        strcat(szFile,"0");
    itoa(sFace, szTemp, 10);
    strcat(szFile, szTemp);

    //------------------------------
    // Now, bold/italic etc
    //------------------------------
    sFace = ParseSelectString(FACETYPE);
    switch (sFace)
        {
        case 0:
           strcat(szFile, "R");
           break;
        case 1:
           strcat(szFile, "B");
           break;
        case 2:
           strcat(szFile, "I");
           break;
        }

    //------------------------------
    // Now, extention = symbol set
    //------------------------------
    strcat(szFile, ".");

    if ((!isalnum(szSelect[4])) && (!isspace(szSelect[2])))
        {
        strncat(szFile, szSelect + 2, 2);
        }
    else
        if (isspace(szSelect[2]))
            {
            strncat(szFile, szSelect + 3, 2);
            }
        else
            {
            strncat(szFile, szSelect + 2, 3);
            }

    strcat(szFile, "\x00");

}

//------------------------------------------------------------------------
// UpdateOutFile
//------------------------------------------------------------------------
VOID UpdateOutFile( szFile)
PSTR   szFile;
{

    if ((OutFile = fopen(szOutFileName,"a")) == NULL)
        {
        printf ("\nError opening File : %s\n\n", szFile);
        exit(1);
        }
    strcat(szFile, "\x0A");
    fwrite(szFile, strlen(szFile), 1, OutFile);
    fclose(OutFile);

}

//------------------------------------------------------------------------
// WritePfmFile
//
// Recalc offsets as needed, and write it out
//------------------------------------------------------------------------
BOOL WritePfmFile( szFile)
PSTR   szFile;
{
    char c;
    char cNull=0;

    if ((OutFile = fopen(szFile,"wb")) == NULL)
        {
        printf ("\nError opening File : %s\n\n", szFile);
        exit(1);
        }

    //---------------------------------------------------------------------
    // First, calc new offsets for pfmheader & driverinfo
    //---------------------------------------------------------------------
    NewPfmHeader.dfReservedByte = 0;

    NewPfmHeader.dfDevice = sizeof(PFMHEADER) + sWidthTableSize + sizeof(PFMEXTENSION);

    NewPfmHeader.dfFace = NewPfmHeader.dfDevice + 1;

    PfmExtension.dfSizeFields = sizeof(PFMEXTENSION);

    if (PfmExtension.dfExtMetricsOffset)
        {
        PfmExtension.dfExtMetricsOffset = NewPfmHeader.dfFace + strlen(szFace) + 1;

        PfmExtension.dfDriverInfo = PfmExtension.dfExtMetricsOffset +
                                    sizeof(EXTTEXTMETRIC);
        }
    else
        {
        PfmExtension.dfExtMetricsOffset = 0;
        PfmExtension.dfDriverInfo = NewPfmHeader.dfFace + strlen(szFace) + 1;
        }

    NewDriverInfo.locdSelect = PfmExtension.dfDriverInfo + sizeof(DRIVERINFO);

    NewDriverInfo.locdUnSelect = -1L;
    NewDriverInfo.sSize        = sizeof(DRIVERINFO);
    NewDriverInfo.sVersion     = 0x0100;
    NewDriverInfo.sTransTab    = DriverInfo.xtbl.symbolSet + 1;

    //---------------------------------------------------------------------
    // now write the File
    //---------------------------------------------------------------------
    fwrite(&NewPfmHeader, sizeof(PFMHEADER), 1, OutFile);

    if (sWidthTableSize != 0) 
        {
        WidthTable[PfmHeader.dfLastChar + 1] = 0;
        fwrite(&WidthTable[PfmHeader.dfFirstChar], sWidthTableSize,1, OutFile);
        }

    fwrite(&PfmExtension, sizeof(PFMEXTENSION), 1, OutFile);
    // null for device str
    fwrite(&cNull, 1, 1, OutFile);
    fwrite(szFace, (strlen(szFace)+1), 1, OutFile);
    if (PfmExtension.dfExtMetricsOffset)
        {
        fwrite(&PfmExtTextMetric, sizeof(EXTTEXTMETRIC), 1, OutFile);
        }
    fwrite(&NewDriverInfo, sizeof(DRIVERINFO), 1, OutFile);
    fwrite(&cNull, 1, 1, OutFile);
    fwrite(&cNull, 1, 1, OutFile);
    fwrite(&cNull, 1, 1, OutFile);
    fwrite(&cNull, 1, 1, OutFile);
    c = (char) sSelectStr = strlen(szSelect);
    fwrite(&c, 1, 1, OutFile);
    fwrite(&cNull, 1, 1, OutFile);
    fwrite(szSelect, sSelectStr, 1, OutFile);
    fclose(OutFile);
}

//------------------------------------------------------------------------
// **** MAIN ****
//------------------------------------------------------------------------

main (int argc,char *argv[])
{
    if( argc != 2)
        {
        printf("\nError: Usage is \"CVTHPPCM <Filename>\"\n\n");
        exit(1);
        }
    strcpy (szInFileName, argv[1]);
    strncpy(szOutFileName, argv[1], strlen(argv[1])-3);
    strcat (szOutFileName, "TXT");
 
    ReadPfmFile(szInFileName);

    while ((pCurrent - pBuffer) < sFileSize)
        {
        BuildNewPfm();
        BuildFileName(szFontFileName);
        WritePfmFile(szFontFileName);
        UpdateOutFile(szFontFileName);
        }
    printf("\nFinished %s\n",szInFileName);
    free (pBuffer);

}
