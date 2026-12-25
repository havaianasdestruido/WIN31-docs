/*******************************************************************/
/*                                                                 */
/*  fixcp437.c                                                     */
/*                                                                 */
/*     created: 02/17/91  ericbi                                   */
/*                                                                 */
/*  update char widths in PFM files to reflect ECS changes         */
/*                                                                 */
/*  useage:  FIXWIDTH  <filename>.PFM                              */
/*                                                                 */
/*                                                                 */
/*******************************************************************/

#include <stdio.h>

#pragma pack(1)

#include <windows.h>
#include <minidriv.h>
#include <pfm.h>

#define BUFSIZE 1000

char          Buffer[BUFSIZE];    /* file i/o buffer                */
FILE          *InFile;            /* input file handle              */
FILE          *OutFile;           /* output file handle             */
char          szFileName[80];     /* file name                      */

PFMHEADER     PfmHeader;          /* pfm header                     */
short         WidthTable[257];    /* array of char widths           */
short         sWidthTableSize;    /* # of width table entires       */
PFMEXTENSION  PfmExtension;       /* PFMEXTENSION struct            */
DRIVERINFO    DriverInfo;         /* DRIVERINFO used by UNIDRV.DLL  */
EXTTEXTMETRIC PfmExtTextMetric;   /* EXTTEXTMETRIC struct           */
char          szFace[64];         /* string for face name           */
char          szDevice[64];       /* string for device name         */
char          szSelect[64];       /* string to select font          */
short         sSelect;            /* len of szSelect                */
char          szUnSelect[64];     /* string to unselect font        */
short         sUnSelect;          /* len of szUnSelect              */

short         i;                  /* loop control                   */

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
    //-----------------------------------------------------
    // read it all in at once, assume PFM size < 1000 bytes
    //-----------------------------------------------------
    
    fread(Buffer, BUFSIZE, 1, InFile);
    fclose(InFile);

    //-----------------------------------------------------
    // get PFMHEADER
    //-----------------------------------------------------

    memcpy(&PfmHeader, Buffer, sizeof(PFMHEADER));

    //-----------------------------------------------------
    // get width table if appropriate
    //-----------------------------------------------------

    if (PfmHeader.dfPitchAndFamily & 1)
	 {
        sWidthTableSize = (PfmHeader.dfLastChar - PfmHeader.dfFirstChar +2) << 1;
        memcpy(&WidthTable[PfmHeader.dfFirstChar], Buffer + sizeof(PFMHEADER),
               sWidthTableSize);
        }
    else
        {
        sWidthTableSize = 0;
        }

    //-----------------------------------------------------
    // and all the rest...
    //-----------------------------------------------------

    strcpy(szFace , Buffer + PfmHeader.dfFace);

    strcpy(szDevice, Buffer + PfmHeader.dfDevice);

    memcpy(&PfmExtension, Buffer + sizeof(PFMHEADER) + sWidthTableSize,
           sizeof(PFMEXTENSION));

    if (PfmExtension.dfExtMetricsOffset != 0L)
        {
        memcpy(&PfmExtTextMetric, Buffer + PfmExtension.dfExtMetricsOffset,
               sizeof(EXTTEXTMETRIC));
        }

    memcpy(&DriverInfo, Buffer + PfmExtension.dfDriverInfo, sizeof(DRIVERINFO));

    //-----------------------------------------------------
    // Font select/Unselect commands if appropriate
    //-----------------------------------------------------
    if (DriverInfo.locdSelect != -1L)
        {
        memcpy(&sSelect, Buffer + (short) DriverInfo.locdSelect + 4, sizeof(WORD));
        memcpy(szSelect, Buffer + (short) DriverInfo.locdSelect + 6, sSelect);
        }

    if (DriverInfo.locdUnSelect != -1L)
        {
        memcpy(&sUnSelect, Buffer + (short) DriverInfo.locdUnSelect + 4, sizeof(WORD));
        memcpy(szUnSelect, Buffer + (short) DriverInfo.locdUnSelect + 6, sUnSelect);
        }

    return TRUE;
}


//------------------------------------------------------------------------
// WritePfmFile
//------------------------------------------------------------------------
BOOL WritePfmFile( szFile )
PSTR   szFile;
{
    CD    CmdDes;  // CD = Command Descriptor from minidriv.h

    if ((OutFile = fopen(szFile,"wb")) == NULL)
        {
        printf ("\nCan't open file for write: %s\n\n", szFile);
        exit(1);
        }

    PfmHeader.dfDevice = sizeof(PFMHEADER) + sWidthTableSize + sizeof(PFMEXTENSION);

    PfmHeader.dfFace = PfmHeader.dfDevice + strlen(szDevice) + 1;

    PfmExtension.dfSizeFields = sizeof(PFMEXTENSION);

    //------------------------------------------------------------
    // Now write it all out...
    //------------------------------------------------------------

    fwrite(&PfmHeader, sizeof(PFMHEADER), 1, OutFile);

    if (sWidthTableSize) 
        {
        WidthTable[PfmHeader.dfLastChar + 1] = 0;
        fwrite(&WidthTable[PfmHeader.dfFirstChar], sWidthTableSize,1, OutFile);
        }

    if (PfmExtension.dfExtMetricsOffset)
        {
        PfmExtension.dfExtMetricsOffset = PfmHeader.dfFace + strlen(szFace)+1;

        PfmExtension.dfDriverInfo = PfmExtension.dfExtMetricsOffset +
                                    sizeof(EXTTEXTMETRIC);
        }
    else
        {
        PfmExtension.dfExtMetricsOffset = 0;
        PfmExtension.dfDriverInfo = PfmHeader.dfFace + strlen(szFace) + 1;
        }

    fwrite(&PfmExtension, sizeof(PFMEXTENSION), 1, OutFile);

    fwrite(szDevice, (strlen(szDevice)+1), 1, OutFile);

    fwrite(szFace,   (strlen(szFace)+1), 1, OutFile);

    if (PfmExtension.dfExtMetricsOffset)
        {
        fwrite(&PfmExtTextMetric, sizeof(EXTTEXTMETRIC), 1, OutFile);
        }

    DriverInfo.locdSelect = PfmExtension.dfDriverInfo + sizeof(DRIVERINFO);

    if (DriverInfo.locdUnSelect != -1L)
        {
        DriverInfo.locdUnSelect = DriverInfo.locdSelect + 6 + sSelect;
        }

    DriverInfo.sSize        = sizeof(DRIVERINFO);
    DriverInfo.sVersion     = DRIVERINFO_VERSION;

    memset(&CmdDes, 0, sizeof(CD));
    
//  CmdDes.wLength = strlen(szSelect);
    CmdDes.wLength = sSelect;

    fwrite(&DriverInfo, sizeof(DRIVERINFO), 1, OutFile);

    fwrite(&CmdDes, sizeof(CD)-2, 1, OutFile);

    fwrite(szSelect, CmdDes.wLength, 1, OutFile);

    if (DriverInfo.locdUnSelect != -1L)
        {
//      CmdDes.wLength = strlen(szUnSelect);
        CmdDes.wLength = sUnSelect;

        fwrite(&CmdDes, sizeof(CD)-2, 1, OutFile);

        fwrite(szUnSelect, CmdDes.wLength, 1, OutFile);
        }

    fclose(OutFile);
}

//------------------------------------------------------------------------
// UpdateCodePage437
//------------------------------------------------------------------------

VOID UpdateCodePage437(VOID)
{
    WidthTable[169] = WidthTable[99];  // c
    WidthTable[174] = WidthTable[114]; // r
    WidthTable[179] = WidthTable[51];  // 3
    WidthTable[184] = WidthTable[44];  // ,
    WidthTable[185] = WidthTable[49];  // A
    WidthTable[192] = WidthTable[65];  // A
    WidthTable[193] = WidthTable[65];  // A
    WidthTable[194] = WidthTable[65];  // A
    WidthTable[195] = WidthTable[65];  // A
    WidthTable[200] = WidthTable[69];  // E
    WidthTable[202] = WidthTable[69];  // E
    WidthTable[203] = WidthTable[69];  // E
    WidthTable[204] = WidthTable[73];  // I
    WidthTable[205] = WidthTable[73];  // I
    WidthTable[206] = WidthTable[73];
    WidthTable[207] = WidthTable[73];
    WidthTable[208] = WidthTable[68];
    WidthTable[210] = WidthTable[79];
    WidthTable[211] = WidthTable[79];
    WidthTable[212] = WidthTable[79];
    WidthTable[213] = WidthTable[79];
    WidthTable[216] = WidthTable[79];
    WidthTable[217] = WidthTable[85];
    WidthTable[218] = WidthTable[85];
    WidthTable[219] = WidthTable[85];
    WidthTable[221] = WidthTable[89];
    WidthTable[240] = WidthTable[100];
    WidthTable[253] = WidthTable[121];
    return;
}

//------------------------------------------------------------------------
// **** MAIN ****
//------------------------------------------------------------------------

main (int argc,char *argv[])
{
    if( argc != 2 )
        {
        printf("\nError: Usage is \"FIXCP437 <filename>\"\n\n");
        exit(1);
        }

    strcpy(szFileName, argv[1]);

    ReadPfmFile(szFileName);

    //-----------------------------------------------------
    // Check for prop. spaced font, exit if this isn't
    //-----------------------------------------------------
    if (!(PfmHeader.dfPitchAndFamily & 1))
	 {
        printf("Fixed width font, no changes made\n");
        exit(1);
        }

//    UpdateCodePage437();

    WritePfmFile(szFileName);
}
