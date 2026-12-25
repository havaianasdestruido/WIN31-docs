/****************************Module*Header******************************\
* Module Name: fontfit.c
*
*
*
* Created: 1984
* Author: Scott McGregor
*
* Copyright (c) 1985, 1986, 1987  Microsoft Corporation
*
* A general description of how the module is used goes here.
*
* Additional information such as restrictions, limitations, or special
* algorithms used if they are externally visible or effect proper use
* of the module.
\***********************************************************************/

#include  "gdimisc.h"

#include  "gdimacro.inc"
#include  "gditype.inc"
#include  "gdiinfo.inc"
#include  "gdiobj.inc"
#include  "gdilfont.inc"
#include  "gdipfont.inc"
#include  "gdipen.inc"
#include  "gdibrush.inc"
#include  "gdibitm.inc"
#include  "gdidc.inc"
#include  "gdipal.inc"
#include  "gdi.h"

#include  "fontdefs.h"
#include  "vecttext.h"
#include  "mapper.inc"

extern WORD Tms_Rmn_atom;
extern WORD Helv_atom;

/**************************Public*Routine*******************************\
* long int    NEAR    FontFit(Requested, CandidateF, lpFontValues,
* IsPhysFont, Scalable, dpText, dpAspectX, dpAspectY, Cur_Index, MagicalWeights)
* MAPLOGFONTTYPE     FAR *Requested;
* BYTE            FAR *CandidateF;
* FONTVALUES      FAR *lpFontValues;
* BYTE            IsPhysFont;
* INTEGER         Scalable;
* WORD            dpText;
* INTEGER         dpAspectX;
* INTEGER         dpAspectY;
* WORD            Cur_Index;
* DWORD 	  FAR *MagicalWeights;
*
* FontFit is passed the target logical font, a candidate font for matching,
* and a boolean flag indicating whether the gdi synthetic
* attributes can be performed on this font.  The returned value has a penalty
* value in the upper bits and a set of synthesis flags in the low order
* bits.  The fields are arranged so that penalty values can be directly
* compared, with the lowest value being best.  The flag IsPhysFont is a
* crock so that either a FAR * PHYSFONTTYPE or a FAR * PFont_Tab_Type can be
* passed in.  This should get cleaned up after alpha release.
*
* Effects: ?
*
* Warnings: ?
*
* History:
*     06-Feb-1985 12:00:00  -by-    McGreagor
* Edited
*        1984 12:00:00  -by-    Scott McGregor
* Creation
\***********************************************************************/

#ifdef JAPAN // for NEC
long int    NEAR    FontFit(Requested, CandidateF, lpFontValues,
		    IsPhysFont, Scalable, dpText, dpAspectX, dpAspectY, Cur_Index,
		    MagicalWeights, lBestMap, mapperFlags)
#else
long int    NEAR    FontFit(Requested, CandidateF, lpFontValues,
		    IsPhysFont, Scalable, dpText, dpAspectX, dpAspectY, Cur_Index,
		    MagicalWeights, lBestMap)
#endif
MAPLOGFONTTYPE	_based (_segname ("_STACK")) *Requested;
BYTE            FAR *CandidateF;
FONTVALUES	_based (_segname ("_STACK")) *lpFontValues;
BYTE            IsPhysFont;
INTEGER         Scalable;
WORD            dpText;
INTEGER         dpAspectX;
INTEGER         dpAspectY;
WORD            Cur_Index;
DWORD		_based (_segname ("_STACK")) *MagicalWeights;
LONG		lBestMap;		// min error term encountered so far
#ifdef JAPAN // for NEC
DWORD		mapperFlags;
#endif
{
    LONG	FitValue=0L;
    INTEGER     ask;
    INTEGER     cand;
    INTEGER	askFamily;
    INTEGER	candFamily;
    PHYSFONTTYPE    FAR *Candidate;
    SCALABLEFONTTYPE	FAR *lpCandidate;
    INTEGER	WidthMult, HeightMult;
    INTEGER     DevAspect, FontAspect;
    INTEGER     BaseFont;
    PFont_Tab_Type  FAR * lpBase;
    ATOM	aFaceNameAtom, aLogFaceAtom;
    ATOM	aTempAtom = 0;
    INTEGER     DevSpecific;
#ifdef DBCS_VERT
    INTEGER	bPhysVert;  // KenjiK : '90-08-29
#endif

    BaseFont = (IsPhysFont || (((PFont_Tab_Type FAR * )CandidateF)->ResHandle));

/* Set up for scaled fonts. */
    if (!BaseFont)
    {
/* Don't allow scaled fonts with PROOF_QUALITY. */
	if (Requested->mlfQuality == PROOF_QUALITY)
        {
            return(UNUSABLE);
        }
    }

    if (IsPhysFont) {
	Candidate = (PHYSFONTTYPE FAR * )CandidateF;
	lpCandidate=(SCALABLEFONTTYPE FAR*)CandidateF;
    }
    else
        Candidate = (PHYSFONTTYPE FAR * )(&((PFont_Tab_Type FAR * )CandidateF)->Type);

    DevSpecific = IsPhysFont || ((PFont_Tab_Type FAR * )CandidateF)->DN_Index;

/* Test if face name matches Log font's name or subst name  */
    if (Requested->mlfFaceAtom) {
	if ((IsPhysFont) && ((Candidate->dfType & PF_TYPE_MASK)==0x03)) { // Is TT
#ifdef DBCS_VERT
	    if (Requested->mlfVerticalFlag)
		FitValue += MagicalWeights[PFVertical];
#endif
	    if(!((Requested->mlfFaceAtom==lpCandidate->dfFamilyAtom) ||
		 (Requested->mlfFaceAtom==lpCandidate->dfFaceAtom)))
	    {
		if(!((Requested->mlfSubstAtom==lpCandidate->dfFamilyAtom) ||
		     (Requested->mlfSubstAtom==lpCandidate->dfFaceAtom)))
		{
		    FitValue += MagicalWeights[PFaceName];
		}
		else
		{
		    if(! ((Requested->mlfFaceAtom == Tms_Rmn_atom)
		       ||(Requested->mlfFaceAtom == Helv_atom)))
		    FitValue += MagicalWeights[PFaceNameSubst];
		}
		if(FitValue>lBestMap) return(FitValue);
	    }
	}
	else {				// Is device or regular font
	    if(IsPhysFont) {

#ifdef DBCS_VERT    // Feb.5,1991 AkiraK
		bPhysVert = (*((FARP)Candidate+Candidate->dfFace) == VERT_SYMBOL);
		if ((Requested->mlfVerticalFlag && !bPhysVert)
		|| (!Requested->mlfVerticalFlag && bPhysVert))
		    FitValue += MagicalWeights[PFVertical];
#endif
		aFaceNameAtom=GetAtom((FARP)Candidate + Candidate->dfFace);
		if(!aFaceNameAtom) {
		    aTempAtom=GDIAddAtom((FARP)Candidate + Candidate->dfFace);
		    aFaceNameAtom=aTempAtom;
		}
	    }
	    else
#ifdef DBCS_VERT    // Feb.5,1991 AkiraK
		if ((!Requested->mlfVerticalFlag
		    && ((PFont_Tab_Type FAR * )CandidateF)->Vertical)
		|| (( ((PFont_Tab_Type FAR * )CandidateF)->CharSet != 128 )
		    && (Requested->mlfVerticalFlag
		    && !((PFont_Tab_Type FAR * )CandidateF)->Vertical)))
			FitValue += MagicalWeights[PFVertical];
#endif
		aFaceNameAtom=((PFont_Tab_Type FAR * )CandidateF)->FN_Index;

	    // add the "face name mismatch penalty" only if neither the face
	    // name given in the PFont nor its substitute (if there is one)
	    // match.

	    if(Requested->mlfFaceAtom != aFaceNameAtom)
	    {
		if(Requested->mlfSubstAtom != aFaceNameAtom)
		    FitValue += MagicalWeights[PFaceName];
		else
		    if(! ((Requested->mlfFaceAtom == Tms_Rmn_atom)
		       || (Requested->mlfFaceAtom == Helv_atom)))
		    FitValue += MagicalWeights[PFaceNameSubst];
	    }
	    if(aTempAtom) GDIDeleteAtom(aTempAtom);

	    if(FitValue>lBestMap) return(FitValue);
	}
    }	    // end of face name matching code


    if (Requested->mlfCharSet != Candidate->dfCharSet) {
	FitValue += MagicalWeights[PCharSet];
	if(FitValue>lBestMap)	return(FitValue);
    }	    // end of char set matching code

/* Pitch */
    if ((Requested->mlfPitchAndFamily & PITCH_MASK) != DEFAULT_PITCH)
    {
	if ((Requested->mlfPitchAndFamily & PITCH_MASK) == FIXED_PITCH)
        {
	    if ((Candidate->dfPitchAndFamily) & PF_VARIABLE_PITCH)
                FitValue += MagicalWeights[PPitchFixed];
        }
	else if (!((Candidate->dfPitchAndFamily) & PF_VARIABLE_PITCH))
            FitValue += MagicalWeights[PPitchVariable];
    }
    else
    {
	if (!((Candidate->dfPitchAndFamily) & PF_VARIABLE_PITCH))
            FitValue += MagicalWeights[PDefaultPitchFixed];
    }

/* Family. */

    askFamily  = (Requested->mlfPitchAndFamily & FF_MASK);
    candFamily = (Candidate->dfPitchAndFamily & FF_MASK);
    if ((askFamily) && (askFamily != candFamily))
    {

	if (candFamily)
        {
	    // 15 oct 91 DNW added penalty for script or decorative
	    //	if roman modern swiss requested
	    if ((askFamily <= FF_MODERN) && (candFamily > FF_MODERN))
		FitValue += MagicalWeights[PFamilyUnlikely];
	    else
	    if ((askFamily > FF_MODERN) && (candFamily <= FF_MODERN))
		FitValue += MagicalWeights[PFamilyUnlikely];

            FitValue += MagicalWeights[PFamily];
        }
        else
        {
            FitValue += MagicalWeights[PFamilyUnknown];
        }
    }

    WidthMult = 1;

    if ((Requested->mlfOutPrecision) != OUT_DEFAULT_PRECIS)
    {

	    /* Make sure we get the right type of font for the output precision requested. */
        if ((Requested->mlfOutPrecision) == OUT_STROKE_PRECIS)
        {
		       /* The user wants stroke precision output.
			  Find out if this will give it. */
	    if ((((Candidate->dfType & PF_TYPE_MASK) == PF_VECTOR_TYPE)
		&& (!DevSpecific))	   /* We can do it. */
	       || (dpText & TC_OP_STROKE)) /* The device can do it. */
            {
			    /* Fine. */
            }
	    else	    /* This won't do it. */
	    {
                FitValue += MagicalWeights[POutPrecisMismatch];
            }
        }
        else
	{		/* The user doesn't want stroke precision output. */
	    if ((((Candidate->dfType & PF_TYPE_MASK) == PF_VECTOR_TYPE)
		  && (!DevSpecific))	      // It's a vector font.
		&& (!(dpText & TC_VA_ABLE)))  // The device can't do vector
					      //  fonts itself.
            {
                FitValue += MagicalWeights[POutPrecisMismatch];
            }
        }
    }

    if (((Candidate->dfType & PF_TYPE_MASK) == PF_VECTOR_TYPE)&&(!DevSpecific))
    {

/***********************************************************************\
*									*
*  Vector font specific calculations.					*
*									*
\***********************************************************************/

/* First we do the height. */
        ask = Requested->mlfLogicalHeight;
        cand = lpFontValues->Height;
        if (ask < 0)
        {
/* Deal with negative heights which are requesting by character vs cell. */
            lpFontValues->Height = MulDiv(cand,
                -ask,
                cand - lpFontValues->InternalLeading);
        }
        else
        {
            lpFontValues->Height = ask;
        }

/* Penalize for scaling the height. */
        if (cand > lpFontValues->Height)
        {
            FitValue += MagicalWeights[PFVHeightSmaller] * (cand - lpFontValues->Height);
        }
        else
        {
            FitValue += MagicalWeights[PFVHeightBigger] * (lpFontValues->Height - cand);
        }

/* Now we do the width. */
        if (Requested->mlfLogicalWidth)
        {
/* The user told us what to do. */
            lpFontValues->Width = Requested->mlfLogicalWidth;
        }
        else
        {

/* Scale to maintain the proper aspect ratio. */
            if ((lpFontValues->Width = 
                ((long)lpFontValues->Height * 
                (long)lpFontValues->Width * 
                (long)dpAspectY * 
                (long)Candidate->dfVertRes)
                 / 
                ((long)cand * 
                (long)dpAspectX * 
                (long)Candidate->dfHorizRes)) <= 0) 
                lpFontValues->Width = 1;
        }
    }

    else if((Candidate->dfType & PF_TYPE_MASK) != PF_ENGINE_TYPE)
    {

/***********************************************************************\
*									*
*  Raster font specific calculations.					*
*									*
\***********************************************************************/


/* Don't allow scaling of already scaled fonts. */
        Scalable = Scalable && BaseFont;

/* Height is stored in the LFOverride since it could be defaulted */
        ask = Requested->mlfHeight;
        cand = lpFontValues->Height;
#ifdef JAPAN // for NEC
	if(mapperFlags & NEC_HACK) {
	    if(ask < 0){
		ask = -ask;
            }
	    cand = lpFontValues->Ascent - lpFontValues->InternalLeading;
        }
	else
#endif
	{
	    if(ask < 0){
/* Deal with negative heights which are requesting by character vs cell. */
		ask = -ask;
		cand -= lpFontValues->InternalLeading;
	    }
	}
	/* 9/12/86 - linsh - try to scale as long as the font is larger */

	if (Scalable && ask > cand){
	    HeightMult = (ask + (cand >> 2)) / cand;

            if (HeightMult > MaxVertSynth)   /* enforce maximum scale factor */
                HeightMult = MaxVertSynth;

	/* !!! if font is going to have to be grossly scaled in relation
	** !!! to its actual height, we don't want to use it
	*/
	    if (HeightMult+2 >= cand)
		return(UNUSABLE);

            FitValue += MagicalWeights[PFIntSizeSynth] * HeightMult;
            cand *= HeightMult;
	    FitValue |= ((HeightMult - 1) * MaxHorzSynth); /* sub 1 to bias */
        }
        else
        {
            HeightMult = 1;
        }
        if (ask < cand)
            FitValue += MagicalWeights[PHeightBigger] + 
	    	(MagicalWeights[PFHeightBigger] * (cand - ask));
        else
            FitValue += MagicalWeights[PFHeightSmaller] * (ask - cand);


/* Width */
        if (ask = Requested->mlfWidth)
        {
/* Width matching. */
            cand = lpFontValues->Width;
            if (Scalable && (ask > (cand + (cand / 2))))
            {
                WidthMult = MulDiv(1, ask, cand);  /* Devide with rounding. */
                if (WidthMult > LimHorzSynth)   /* enforce maximum scale factor */
                    WidthMult = LimHorzSynth;
                FitValue += MagicalWeights[PFIntSizeSynth] * WidthMult;
                cand *= WidthMult;
                FitValue |= WidthMult - 1; /* Subtract one to bias */
            }
            FitValue += MagicalWeights[PFWidth] * ABS(ask - cand);
        }
        else
        {
/* Aspect ratio matching. */

            DevAspect = MulDiv(100, dpAspectY, dpAspectX);

            FontAspect = MulDiv(100, Candidate->dfHorizRes, Candidate->dfVertRes);
            FontAspect = MulDiv(FontAspect, 1, HeightMult);

            if (Scalable && (DevAspect > (FontAspect + (FontAspect / 2))))
            {
		WidthMult = MulDiv(1, DevAspect, FontAspect); /* Divide with rounding. */
                if (WidthMult > LimHorzSynth)   /* enforce maximum scale factor */
                    WidthMult = LimHorzSynth;
                FitValue += MagicalWeights[PFIntSizeSynth] * WidthMult;
                FitValue |= WidthMult - 1; /* Subtract one to bias */
            }

            FontAspect = MulDiv(100, Candidate->dfHorizRes, Candidate->dfVertRes);
            FontAspect = MulDiv(FontAspect, WidthMult, HeightMult);

            FitValue += MagicalWeights[PFAspect] * ABS(DevAspect - FontAspect);
        }

/* If this font is scaled, we need to add in it's size penalties. */
        if (!BaseFont)
        {
/* Get a pointer to the base font from which this was synthesized. */
            lpBase = ((PFont_Tab_Type FAR * )CandidateF) - 
                (Cur_Index - (((PFont_Tab_Type FAR * )CandidateF)->ResIndex));

            FitValue += (MagicalWeights[PFIntSizeSynth] * 
                (
                (HeightMult = ((lpFontValues->Height) / (lpBase->PixHeight)))
                 + 
                (WidthMult = ((lpFontValues->Width) / (lpBase->AvgWidth)))
                ));
        }

/* Penalize for Scaling at all. */

        if ((HeightMult > 1) || (WidthMult > 1)) 
            FitValue += MagicalWeights[PSizeSynth];

/* Penalize for uneven size synthesis. */

        if (HeightMult != WidthMult)
        {
            if (HeightMult > WidthMult)
                FitValue += MagicalWeights[PFUnevenSizeSynth] * MulDiv(100, HeightMult, WidthMult);
            else
                FitValue += MagicalWeights[PFUnevenSizeSynth] * MulDiv(100, WidthMult, HeightMult);
        }

    }

/***********************************************************************\
*									*
*  TrueType specific calculations.					*
*									*
\***********************************************************************/

    else   // just check to make sure request is larger than 2 PPEM
    {
	if((Requested->mlfHeight >= -2) && (Requested->mlfHeight <= 2))
	{
	    FitValue += MagicalWeights[PHeightBigger] +
			MagicalWeights[PFHeightBigger];
	    lpFontValues->Height=-2;  // return height to use
	}
    }

/***********************************************************************\
*									*
*  Generic calculations.						*
*									*
\***********************************************************************/

    cand = lpFontValues->Weight;
    if (ask = Requested->mlfWeight)
    {
	if (ask > (cand + ((FW_BOLD - FW_NORMAL) / 2)))
	{
// 19 nov 91 DNW   cand += (FW_BOLD - FW_NORMAL);
	    cand += (((FW_BOLD - FW_NORMAL) * 2) / 5);
	    FitValue |= SYNTHBOLD;
	}
	FitValue += MagicalWeights[PFWeight] *
		    MulDiv((short)MagicalWeights[PFWeightNumer],
		    ABS(ask - cand),
		    (short)MagicalWeights[PFWeightDenom]);
    }
    else
    {
	FitValue += MagicalWeights[PFWeight] *
		    MulDiv((short)MagicalWeights[PFWeightNumer],
		    ABS(FW_NORMAL - cand),
		    (short)MagicalWeights[PFWeightDenom] * 2);
    }


    if ((Requested->mlfItalic)
	&& (!(lpFontValues->Italic))
	&& ((dpText & TC_IA_ABLE)
	 || (dpText & TC_CP_STROKE)
	 || (( ((Candidate->dfType & PF_TYPE_MASK) == PF_RASTER_TYPE)
	    || ((Candidate->dfType & PF_TYPE_MASK) == PF_VECTOR_TYPE)
	     )
	     && (!DevSpecific)
	    )
	   )
       )
    {  // Italics need to be synthesized & either the device or GDI can do so.

	if (!(dpText & TC_IA_ABLE))	// Let the device if it can.
	    FitValue |= SYNTHITALIC;	// Do it if the device can't.
	FitValue += MagicalWeights[PItalicSim];
    }
    else if ((Requested->mlfItalic) != (lpFontValues->Italic))
	FitValue += MagicalWeights[PItalic];

    if (Requested->mlfUnderline && !lpFontValues->Underline)
	FitValue |= SYNTHUNDERLINE;
    else if (Requested->mlfUnderline != lpFontValues->Underline)
	FitValue += MagicalWeights[PUnderline];

    if (Requested->mlfStrikeOut && !lpFontValues->StrikeOut)
	FitValue |= SYNTHSTRIKEOUT;
    else if (Requested->mlfStrikeOut != lpFontValues->StrikeOut)
	FitValue += MagicalWeights[PStrikeOut];

    // DNW For compatibility we if have name collisions choose raster
    //	 simulated over TT simulated, except for rotations which
    //	 I decree to be TT!
    if (   (FitValue & (SYNTHITALIC | SYNTHBOLD))
	&& (Requested->mlfEscapement!= 0 || Requested->mlfOrientation!=0)
	&& (((Candidate->dfType & PF_TYPE_MASK) == PF_RASTER_TYPE)
	  ||((Candidate->dfType & PF_TYPE_MASK) == PF_VECTOR_TYPE)))
	FitValue += MagicalWeights[PSmallPenalty];

    if (   (Requested->mlfOutPrecision == OUT_TT_PRECIS)
	&& (!((Candidate->dfType & PF_TYPE_MASK) == PF_ENGINE_TYPE)))
	FitValue += 2 * MagicalWeights[DeviceFavor];

    return(FitValue);
}
