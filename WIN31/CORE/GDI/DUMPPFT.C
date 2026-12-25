/****************************Module*Header******************************\
* Module Name: dumppft.c
*
* internal debug routine.
*
* Created:
* Author:
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* This is an internal debug routine for dumping the contents of the
* PFT to the file DumpPFT.dmp.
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
* INTEGER FAR PASCAL  DumpPFT(lpString)
* BYTE            FAR *lpString;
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

INTEGER FAR PASCAL  DumpPFT(lpString)
BYTE            FAR *lpString;
{
    BYTE        Buffer[256];
    INTEGER     BufferCount;
    INTEGER     FileNumber;
    BYTE        FAR * Ptr;
    PFont_Tab_Type  FAR * PFT_Ptr;
    INTEGER     FontIndex, ResIndex;
    Res_Tab_Type     * RT_Ptr;

/* Open up the file. */
    FileNumber = _lopen((BYTE FAR * )"DumpPFT.dmp", 2);
    if (FileNumber < 0) 
        FileNumber = _lcreat((BYTE FAR * )"DumpPFT.dmp", 0);
    _llseek(FileNumber, (long int)0, 2);

/* Write out the header. */
    Ptr = lpString;
    while (*(Ptr++)) 
        ;
    Ptr--;
    _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);
    _lwrite( FileNumber, (BYTE FAR * )lpString, (WORD)Ptr - (WORD)lpString );
    _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

/* Wait for the PFT to be free, and lock it out when it is. */
    WAIT_FOR_PFT_READ();
    WAIT_FOR_RT_READ();
    PFT_Ptr = (PFont_Tab_Type FAR * )GDIGLOBALLOCK(PFont_Table);
    RT_Ptr = (Res_Tab_Type * )LocalLock(Res_Table);

/* Scan through the resource table. */
    for (ResIndex = 0; (ResIndex < Num_Resources); ResIndex++) 
    {

        StartRow(ResIndex, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(RT_Ptr->ResHandle, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(RT_Ptr->Use_Count, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(RT_Ptr->Add_Count, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(RT_Ptr->First,     (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(RT_Ptr->Last,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        _lwrite( FileNumber, (BYTE FAR * )Buffer, BufferCount );
        _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

        RT_Ptr++;
    }
    _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

/* Scan through the font table. */
    for (FontIndex = 0; (FontIndex < Num_Phys_Fonts); FontIndex++) 
    {

        StartRow(FontIndex, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->ResHandle,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->ResIndex,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->PF_Handle,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->FN_Index,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->DN_Index,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->Use_Count,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->Type,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->Points,     (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        _lwrite( FileNumber, (BYTE FAR * )Buffer, BufferCount );
        _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

        StartRow(-1, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->VertRes,        (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->HorizRes,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->Ascent,     (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->InternalLeading, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->ExternalLeading, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->Italic,     (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->Underline,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->StrikeOut,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->Weight,     (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->CharSet,        (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        _lwrite( FileNumber, (BYTE FAR * )Buffer, BufferCount );
        _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

        StartRow(-1, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->PixWidth,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->PixHeight,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->PitchAndFamily, (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->AvgWidth,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->MaxWidth,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->FirstChar,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->LastChar,       (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->DefaultChar,    (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        AddNumber(PFT_Ptr->BreakChar,      (BYTE FAR * )Buffer, (INTEGER FAR * )(&BufferCount));
        _lwrite( FileNumber, (BYTE FAR * )Buffer, BufferCount );
        _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

        PFT_Ptr++;
    }
    _lwrite( FileNumber, (BYTE FAR * )"\r\n", 2);

/* Release the font table. */
    GDIGLOBALUNLOCK(PFont_Table);
    LocalUnlock(Res_Table);
    RELEASE_RT_READ();
    RELEASE_PFT_READ();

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
    INTEGER     i;

    (*BufferCount) = 0;

    if (Index >= 0) 
    {
        AddNumber(Index, Buffer, BufferCount);
    }
    else
    {
        for (i = 0; i < 6; i++)
            (*(Buffer + ((*BufferCount)++))) = ' ';
    }
}


/**************************Public*Routine*******************************\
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


