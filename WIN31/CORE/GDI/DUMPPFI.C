/****************************Module*Header******************************\
* Module Name: dumppfi.c
*
* internal debug routine
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* This is an internal debug routine for dumping the contents of the
* PFI to the file DumpPFI.dmp.
\***********************************************************************/

#include  "gdimisc.h"

#include  "gdimacro.inc"
#include  "gdixform.inc"
#include  "gditype.inc"
#include  "gdiinfo.inc"
#include  "gdiobj.inc"
#include  "gdilfont.inc"
#include  "gdipfont.inc"
#include  "gdipen.inc"
#include  "gdibrush.inc"
#include  "gdibitm.inc"
#include  "gdidc.inc"
#include  "gdi.h"

#include  "fontdefs.h"


NEAR StartRow();
NEAR AddNumber();

/**************************Public*Routine*******************************\
* INTEGER FAR PASCAL  DumpPFI(lpString, Arg, PFI_Ptr)
* LPSTR           lpString;
* INTEGER         Arg;
* PF_Inst_Type        *PFI_Ptr;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

INTEGER FAR PASCAL  DumpPFI(lpString, Arg, PFI_Ptr)
LPSTR           lpString;
INTEGER         Arg;
PF_Inst_Type        *PFI_Ptr;
{
    BYTE          Buffer[256];
    INTEGER       BufferCount;
    INTEGER       FileNumber;
    BYTE          FAR * Ptr;
    INTEGER       InstanceIndex;

/* Open up the file. */
    FileNumber = _lopen((BYTE FAR * )"DumpPFI.dmp", 2);
    if (FileNumber < 0) 
        FileNumber = _lcreat((BYTE FAR * )"DumpPFI.dmp", 0);
    _llseek(FileNumber, (long int)0, 2);

/* Write out the header. */
    Ptr = lpString;
    while (*(Ptr++)) 
        ;
    Ptr--;
    _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);
    _lwrite( FileNumber, (BYTE FAR * )lpString, (WORD)Ptr - (WORD)lpString );
    _lwrite( FileNumber, (BYTE FAR * )"        ", 8);
    StartRow(Arg, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
    _lwrite( FileNumber, (BYTE FAR * )Buffer, BufferCount );
    _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);


/* Scan through the instance table. */
    for (InstanceIndex = 0; (InstanceIndex < Num_PF_Instances); InstanceIndex++) 
    {

        StartRow(InstanceIndex, (BYTE FAR * )Buffer,   (INTEGER FAR * )(&BufferCount));
        AddNumber((WORD)PFI_Ptr->PDeviceObjCount,     (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFI_Ptr->WndExtX,               (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFI_Ptr->WndExtY,               (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFI_Ptr->VprtExtX,              (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFI_Ptr->VprtExtY,              (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber((WORD)PFI_Ptr->LogFontObjCount,     (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFI_Ptr->PFont_Handle,          (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFI_Ptr->FTrans_Handle,         (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(((int)(PFI_Ptr->PFont_Index)) & 0xFF, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        _lwrite( FileNumber, (BYTE FAR * )Buffer, BufferCount );
        _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

        PFI_Ptr++;
    }
    _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

    _lclose(FileNumber);

    return;
}


/**************************Public*Routine*******************************\
* NEAR StartRow(Index, Buffer, BufferCount)
* INTEGER       Index;
* BYTE          FAR *Buffer;
* INTEGER       FAR *BufferCount;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/

NEAR StartRow(Index, Buffer, BufferCount)
INTEGER       Index;
BYTE          FAR *Buffer;
INTEGER       FAR *BufferCount;
{
    INTEGER i;

    (*BufferCount) = 0;

    if (Index >= 0) 
    {
        AddNumber(Index, Buffer, BufferCount);
    }
    else 
    {
        for (i = 0; i < 6; i++) 
        {
            (*(Buffer + ((*BufferCount)++))) = ' ';
        }
    }
}


/**************************Public*Routine*******************************\
* 
* NEAR AddNumber(Number, Buffer, BufferCount)
* WORD    Number;
* BYTE    FAR *Buffer;
* INTEGER FAR *BufferCount;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
* Added this nifty comment block.
\***********************************************************************/


NEAR AddNumber(Number, Buffer, BufferCount)
WORD    Number;
BYTE    FAR *Buffer;
INTEGER FAR *BufferCount;
{
    WORD    Remainder, Shifted;
    INTEGER Count;
    BYTE    FAR * Ptr;

    Ptr = (Buffer + (*BufferCount));
    for (Count = 0; Count < 4; Count++) 
        (*(Ptr++)) = ' ';

    (*BufferCount) += 5;

    (*Ptr) = '0';
    Remainder = Number;
    while (Remainder) 
    {
        Shifted = Remainder / 10;
        (*(Ptr--)) = Remainder - (Shifted * 10) + '0';
        Remainder = Shifted;
    }

    (*(Buffer + ((*BufferCount)++))) = ' ';

    return;
}


