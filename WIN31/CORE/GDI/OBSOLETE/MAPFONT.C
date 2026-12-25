/***********************************************************************\
      WARNING WARNING WARNING

      This module has been replaced with mapfont.asm!!!!


\***********************************************************************/


/****************************Module*Header******************************\
* Module Name: mapfont.c
*
* Maps the triple to a physical font.
*
* Created: 1984
* Author: Ed Mills
*
* Copyright (c) 1984, 1985, 1986, 1987  Microsoft Corporation
*
* On entry lpFontEntry points to the first byte in the font table
* On exit, lpFontEntry points to the first byte in the row for the
* matched entry, and MapFont returns the index of that row starting at
* zero.
*
* The handle to the required font transform is returned through
* PFontTrans_Handle. The Accelerator field of the transform block
* is returned through ftAccelerator. MapFont allocates the font
* transform and returns an unlocked handle.
*
* Note that the PFT_Ptr may be invalid if the table is expanded.
*
* Upon failure we must clean up any storage we allocated and return
* BAD_PFT_INDEX.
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
#include  "vecttext.h"
#include  "mapper.inc"

DWORD FAR PASCAL GlobalHandle(WORD);

WORD  FAR PASCAL FontResourceIndex(HANDLE);
WORD  FAR PASCAL SynthFont(WORD, INTEGER, INTEGER, GLOBALHANDLE);
DWORD FAR PASCAL SetMapperFlags(HDC, DWORD);
DWORD FAR PASCAL SetAspectRatioFilter(DCTYPE *, DWORD);



/**************************Public*Routine*******************************\
* WORD NEAR   MapFont(hDC, lpLFont, lpPFont, pFTrans, lpFontEntry,
* hPID, DisplaySystemFont)
* LOCALHANDLE     hDC;
* MAPLOGFONTTYPE     FAR *lpLFont;
* PHYSFONTTYPE        FAR *lpPFont;
* FONTTRANSTYPE       *pFTrans;
* PFont_Tab_Type      FAR *(FAR *lpFontEntry);
* GLOBALHANDLE	hPID;
* BOOL            DisplaySystemFont;
*
* (Short description of the procedure)
*
* Effects: ?
*
* Warnings: ?
*
* History:
*     06-Feb-1985 12:00:00  -by-    McGregor
* Edited
*        1984 12:00:00  -by-    Scott Mcgregor
* Creation
\***********************************************************************/

WORD NEAR   MapFont(hDC, lpLFont, lpPFont, pFTrans, lpFontEntry,
hPID, DisplaySystemFont)
LOCALHANDLE     hDC;
MAPLOGFONTTYPE     FAR *lpLFont;
PHYSFONTTYPE        FAR *lpPFont;
FONTTRANSTYPE       *pFTrans;
PFont_Tab_Type      FAR *(FAR *lpFontEntry);
GLOBALHANDLE	hPID;
BOOL            DisplaySystemFont;
{
    DCTYPE       * pDC;
    WORD	Map_Index;
    WORD        ResIndex;
    WORD        Cur_Index, FCMap_Index;
    PFont_Tab_Type  FAR * lpFE;
    PFont_Tab_Type  FAR * lpFCFE;
    Res_Tab_Type     * pRT;
    LONG        Best, ThisValue;
    WORD        FontDevIndex;
    WORD        DeviceNameIndex;
    INTEGER     DeviceIsNotRaster;

    extern WORD	SystemFontIndex;	/* defined in loadpfon.c */

    extern WORD BigWeightTable[];

#ifndef VECTORSIMULATIONS
    INTEGER     DeviceIsNotVector;
#endif

    INTEGER     pfFontType;
    REGISTER
        PDEVICEBLOCK     * pPDeviceBlock;
    WORD        dpText;
    INTEGER     dpAspectX;
    INTEGER     dpAspectY;
    FONTVALUES      FontValues;

#ifdef  VECTORSIMULATIONS
    INTEGER     BestHeight;
    INTEGER     BestWidth;
#endif

    DWORD	MagicalWeights[NUM_WEIGHTS];
    WORD FAR *	lpAppWeights;

    Map_Index = BAD_PFT_INDEX;

    pDC = (DCTYPE * )LMHtoP(hDC);


    if (!(lpAppWeights = (WORD FAR *)pDC->FontWeights))
    {
    	/* use the default weights */

    	for (ResIndex = 0; ResIndex < NUM_WEIGHTS-2; ResIndex++)
	    MagicalWeights[ResIndex] = (DWORD)(BigWeightTable[ResIndex]) << NSynthFlags;
        MagicalWeights[ResIndex] = (DWORD) BigWeightTable[ResIndex];
	ResIndex++;
        MagicalWeights[ResIndex] = (DWORD) BigWeightTable[ResIndex];
    }
    else
    {
    	/* use the app-provided weight table */

	lpAppWeights =(WORD FAR *) ((DWORD)(LWORD((DWORD)lpAppWeights)) | 
	  (GlobalHandle(HWORD((DWORD)lpAppWeights)) & 0xFFFF0000));

    	for (ResIndex = 0; ResIndex < NUM_WEIGHTS-2; ResIndex++)
	    MagicalWeights[ResIndex] = (DWORD)(lpAppWeights[ResIndex]) << NSynthFlags;
        MagicalWeights[ResIndex] = (DWORD)lpAppWeights[ResIndex];
	ResIndex++;
        MagicalWeights[ResIndex] = (DWORD)lpAppWeights[ResIndex];
    }


/*
    Get atom for device name and find out device capabilities
    */
    pPDeviceBlock = (PDEVICEBLOCK * )pDC->pPDeviceBlock;

    if (!(DeviceNameIndex = (pPDeviceBlock->PDevAtom)))
        DeviceNameIndex = (pDC->pLDevice->LDevAtom);

    dpText = pPDeviceBlock->PhysGDIINFO.dpText;

    DeviceIsNotRaster = (!((dpText & TC_RA_ABLE) || (pDC->DCFlags & DCisMem)));

#ifndef VECTORSIMULATIONS
    DeviceIsNotVector = (!(dpText & TC_VA_ABLE));
#endif

    dpAspectX = pPDeviceBlock->PhysGDIINFO.dpAspectX;
    dpAspectY = pPDeviceBlock->PhysGDIINFO.dpAspectY;

/*
    Select a font height if the application passes in default (0).
    */

    if (!(lpLFont->mlfHeight))
    {
        if (lpPFont)
        {
/*
        Get the height from the device if there is one.
        */
            lpLFont->mlfHeight = pFTrans->ftHeight;
        }
        else 
        {
/*
        Calculate a 12 printer point font. (Approx.)
        */
            lpLFont->mlfHeight = MulDiv(14,
                pPDeviceBlock->PhysGDIINFO.dpVertRes, 72);
/*
        Make sure it's at least 8 units.
        */
            if (lpLFont->mlfHeight < 8)
                lpLFont->mlfHeight = 8;
            if (!lpLFont->mlfLogicalHeight)
                lpLFont->mlfLogicalHeight = YTrans(hDC, lpLFont->mlfHeight);

        }
    }


/*
    Scan the physical font table looking for the best match
    */
    Best = UNUSABLE;
    lpFE = *lpFontEntry;
    lpFCFE = NULL;
    for (Cur_Index = 0; Cur_Index < Num_Phys_Fonts; Cur_Index++)
    {

/*
        Check if this font is from a resource which has
        an add reference count greater than zero.
    */

        if ((ResIndex = FontResourceIndex((lpFE->ResHandle) ? 
            (lpFE->ResHandle) : 
    /* This assumes that MapFont will never
                         synthesize from a synthesized font. */
        ((lpFE + (INTEGER)(lpFE->ResIndex - Cur_Index))->ResHandle))) == 
            ((WORD)(-1)))
        {
/*
        This should NEVER happen. We're hosed at this point.
        */
            FatalExit(FONTFATALEXITCODE);
        }

        LLock(Res_Table);
        pRT = (Res_Tab_Type * )LMHtoP(Res_Table) + ResIndex;

        if ((pRT->Add_Count) <= 0)
        {
            LUnlock(Res_Table);
            goto ExamineNext;
        }

        LUnlock(Res_Table);

/* Check if this font is even available on this device. */
/* Check device name, raster/vector. */

/*
        There is a device name, check if it matches.
    */
        if (FontDevIndex = lpFE->DN_Index)
        {
            if (FontDevIndex != DeviceNameIndex)
                goto ExamineNext;
            else
                goto AcceptFont;
        }

/* added 10/28/87 */
/* check to see if the font is available in the current task's PID
** if the font's PID_Handle is NULL, it is available to everyone and
** should not be thrown out.  if the PID is -1, it can is a base font
** from which we can copy.
*/
	if ((lpFE->PID_Handle) && (lpFE->PID_Handle != -1) && (lpFE->PID_Handle != hPID))
	    goto ExamineNext;

/* Check if this font type will fail on this device. */
        pfFontType = lpFE->Type & 3;
        if (((pfFontType == PF_RASTER_TYPE) && DeviceIsNotRaster) || 

#ifndef VECTORSIMULATIONS
            ((pfFontType == PF_VECTOR_TYPE) && DeviceIsNotVector) || 
#endif

            (pfFontType == PF_OTHER1_TYPE) || 
            (pfFontType == PF_OTHER2_TYPE)) 
            goto ExamineNext;

        if (pfFontType == PF_RASTER_TYPE && pDC->FontAspectX && pDC->FontAspectY)
        {
            INTEGER aspectX;
            INTEGER aspectY;

            if (lpFE->ResHandle == NULL)
            {
                aspectX =  lpFE[lpFE->ResIndex - Cur_Index].HorizRes;
                aspectY =  lpFE[lpFE->ResIndex - Cur_Index].VertRes;
            }
            else
            {
                aspectX =  lpFE->HorizRes;
                aspectY =  lpFE->VertRes;
            }
	    /* be sure NOT to filter out system font (8/18/87) */
            if ((aspectX != pDC->FontAspectX || aspectY != pDC->FontAspectY)
			&& (SystemFontIndex != Cur_Index))
                goto  ExamineNext;
        }

AcceptFont:

        FontValues.Height      = lpFE->PixHeight;
        FontValues.InternalLeading = lpFE->InternalLeading;
        FontValues.Width       = lpFE->AvgWidth;
        FontValues.Weight      = lpFE->Weight;
        FontValues.Italic      = lpFE->Italic;
        FontValues.Underline       = lpFE->Underline;
        FontValues.StrikeOut       = lpFE->StrikeOut;

        ThisValue = FontFit(
            	lpLFont,
            	(BYTE FAR * )lpFE,
            	(FONTVALUES FAR * ) & FontValues,
            	FALSE,
            	((!FontDevIndex) && 
            	((lpFE->Type & 3) == PF_RASTER_TYPE) && 
            	(lpLFont->mlfQuality != PROOF_QUALITY)),
            	dpText,
            	dpAspectX,
            	dpAspectY,
            	Cur_Index,
		(DWORD FAR *)MagicalWeights
#ifdef NEC
	    	,pDC->dcMapperFlags
#endif
	    	);

	/* Penalize non-device specific fonts, unless it's the system font. */
        if ((!FontDevIndex) && (ThisValue <= (UNUSABLE - MagicalWeights[DeviceFavor])))
            ThisValue += MagicalWeights[DeviceFavor];

	/* if this font is an above-line copy of the current best template,
	** we want to choose it over the template */
	if (lpFE->AboveLineCopy)
	{
	    if ((lpFE->ResIndex == FCMap_Index) && (lpFE->PID_Handle == hPID))
	    {
        	ThisValue = Best;	/* maintain best status */
		goto ReplaceChoice;
	    }
	}	

	/* If we find one which is better than the one we have, 
				we make it the current one.    */
        if (((ThisValue >  Best) && (!DisplaySystemFont)) || 
        	((ThisValue >= Best) && (DisplaySystemFont)))
            	goto ExamineNext;

ReplaceChoice:
/* First choice = new choice. */
        Best = ThisValue;
        FCMap_Index = Cur_Index;
        lpFCFE = lpFE;

#ifdef  VECTORSIMULATIONS
	BestHeight = FontValues.Height;
        BestWidth  = FontValues.Width;
#endif

ExamineNext:
/* Move the pointer to the next row. */
        lpFE++;
    }


/*
    Here we check the device realized font, if there is one,
    against our best disk font.
*/

    if (lpPFont)
    {

        FontValues.Height      = pFTrans->ftHeight;
        FontValues.InternalLeading = MulDiv(lpPFont->dfInternalLeading,
            FontValues.Height,
            lpPFont->dfPixHeight);
        FontValues.Width       = pFTrans->ftWidth;
        FontValues.Weight      = pFTrans->ftWeight;
        FontValues.Italic      = pFTrans->ftItalic;
        FontValues.Underline       = pFTrans->ftUnderline;
        FontValues.StrikeOut       = pFTrans->ftStrikeOut;

	lpLFont->mlfLogicalHeight =
	lpLFont->mlfLogicalWidth = 0;

        ThisValue = FontFit(lpLFont,
            (BYTE FAR * )lpPFont,
            (FONTVALUES FAR * ) & FontValues,
            TRUE,
            FALSE,
            dpText,
            dpAspectX,
            dpAspectY,
	    0,
	    (DWORD FAR *)MagicalWeights
#ifdef NEC
	    ,pDC->dcMapperFlags
#endif
	    );

        if (ThisValue <= Best)
        {

/* Add in any overhang that we're responsible for.  */
/* Don't add the overhang if the device did it.     */

            if ((ThisValue & SynthBold) && (!(dpText & TC_EA_DOUBLE)))
            {
                pFTrans->ftAccelerator |= TC_EA_DOUBLE;
                pFTrans->ftWeight += (FW_BOLD - FW_NORMAL);
                pFTrans->ftOverhang += 1;
            }

            if (ThisValue & SynthItalic)
                pFTrans->ftOverhang += ((pFTrans->ftHeight - 1) / 2);

            Map_Index = DEVICE_FONT;
            goto EXIT;
        }
    }

    if (!lpFCFE) 
        goto EXIT;

    if (Best & SizeSynthMask)
    {
    	if (lpFCFE->AboveLineCopy)
	{
	    FCMap_Index = lpFCFE->ResIndex;
	}
        GDIGLOBALUNLOCK(PFont_Table);
        if ((Map_Index = SynthFont(FCMap_Index,
            (Best & VertSynthMask) / MaxHorzSynth + 1,
            (Best & HorzSynthMask) + 1, hPID)) == BAD_PFT_INDEX)
        {
            GDIGLOBALLOCK(PFont_Table);
            goto EXIT;
        }
        lpFE = (PFont_Tab_Type FAR * )GDIGLOBALLOCK(PFont_Table);
        *lpFontEntry = lpFE + Map_Index;
    }

    /* we have a template font.  we need to make a copy */
    else if (lpFCFE->PID_Handle == -1)
    {
        GDIGLOBALUNLOCK(PFont_Table);
        if ((Map_Index = SynthFont(FCMap_Index, 0, 0, hPID)) == BAD_PFT_INDEX)
        {
            GDIGLOBALLOCK(PFont_Table);
            goto EXIT;
        }
        lpFE = (PFont_Tab_Type FAR * )GDIGLOBALLOCK(PFont_Table);
        *lpFontEntry = lpFE + Map_Index;
    }

    /* we have a real font.  use it. */
    else
    {
        Map_Index = FCMap_Index;
        *lpFontEntry = lpFCFE;
    }


/* Fill in the font transform. */

#ifdef  VECTORSIMULATIONS
    if ((((*lpFontEntry)->Type & 3) == PF_VECTOR_TYPE) && 
        (!(*lpFontEntry)->DN_Index))
    {
        pFTrans->ftHeight    = BestHeight;
        pFTrans->ftWidth     = BestWidth;
    }
    else 
    {
#endif

        pFTrans->ftHeight    = (*lpFontEntry)->PixHeight;
        pFTrans->ftWidth     = (*lpFontEntry)->AvgWidth;

#ifdef  VECTORSIMULATIONS
    }
#endif

    pFTrans->ftEscapement    = lpLFont->mlfEscapement;
    pFTrans->ftOrientation   = lpLFont->mlfOrientation;
    pFTrans->ftWeight        = (*lpFontEntry)->Weight;
    pFTrans->ftItalic        = ((lpLFont->mlfItalic && 
        ((dpText & TC_IA_ABLE) || (dpText & TC_CP_STROKE)

         || (((((*lpFontEntry)->Type & 3) == PF_RASTER_TYPE)
#ifdef  VECTORSIMULATIONS
         || (((*lpFontEntry)->Type & 3) == PF_VECTOR_TYPE)
#endif
        ) && (!(*lpFontEntry)->DN_Index))
        )) || ((*lpFontEntry)->Italic)) & 1;
    pFTrans->ftUnderline     = lpLFont->mlfUnderline;
    pFTrans->ftStrikeOut     = lpLFont->mlfStrikeOut;
    pFTrans->ftOutPrecision  = lpLFont->mlfOutPrecision;
    pFTrans->ftClipPrecision = lpLFont->mlfClipPrecision;

    pFTrans->ftAccelerator = 0;

    if (pFTrans->ftOutPrecision == OUT_CHARACTER_PRECIS)
        pFTrans->ftOutPrecision |= TC_OP_CHARACTER;
    else if (pFTrans->ftOutPrecision == OUT_STROKE_PRECIS)
        pFTrans->ftOutPrecision |= (TC_OP_STROKE | TC_OP_CHARACTER);

    if (pFTrans->ftClipPrecision == CLIP_STROKE_PRECIS)
        pFTrans->ftClipPrecision |= TC_CP_STROKE;

    pFTrans->ftOverhang = 0;
    if (Best & SynthBold)
    {
        pFTrans->ftAccelerator |= TC_EA_DOUBLE;
        pFTrans->ftWeight += (FW_BOLD - FW_NORMAL);
        if (!(dpText & TC_EA_DOUBLE))
            pFTrans->ftOverhang += 1;
    }

    if (pFTrans->ftItalic && !((*lpFontEntry)->Italic))
    {
        pFTrans->ftAccelerator |= TC_IA_ABLE;
        pFTrans->ftOverhang += ((pFTrans->ftHeight - 

#ifdef  VECTORSIMULATIONS
            (((((*lpFontEntry)->Type & 3) == PF_VECTOR_TYPE) && 
            (!(*lpFontEntry)->DN_Index)) ? 0 : 1)
#else
            1
#endif

            ) / 2);
    }

    if (Best & SynthUnderline)
        pFTrans->ftAccelerator |= TC_UA_ABLE;

    if (Best & SynthStrikeOut)
        pFTrans->ftAccelerator |= TC_SO_ABLE;

EXIT:

    return(Map_Index);
}


