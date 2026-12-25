/******************************Module*Header***********************************
* Module Name:	MATCHCOL.C
* Created By:	GunterZ     [Gunter Zieber]
* History:	First Half of November '88  Created
*
* Copyright (c) 1985-1988 Microsoft Corporation
*
* Color matching routines.
* Most routines needed for color matching have been re-written in assembly
* code.  RgbToHsv is the only function still needed in this module.
******************************************************************************/

#include "gdimisc.h"
#include "gditype.inc"
#include "gdipal.inc"
#ifndef DEBUG
#include "igdi.inc"
#endif

#define abs(x)	((((short int)(x)) > 0) ? (x) : (-(short int)(x)))

#define PALETTESIZE	256
#define DEFAULTSTART	1
#define DEFAULTSTOP	254
#define RCOEFF		1L
#define GCOEFF		1L
#define BCOEFF		1L

#define UNDEFINED	255
#define HUESCALE	40   /* hue will be in the range [0..6*HUESCALE-1] */
#define HALFHUE 	120  /* 3*HUESCALE */

#define THRESHOLD	24
#define HUE		2
#define INTENSITY	1
#define SATURATION	1
#define GREYANDCOLOR	254
#if 0
grrr()
{
}


DWORD RgbToHsv(BYTE, BYTE, BYTE);
DWORD HsvToRgb(BYTE, BYTE, BYTE);

extern WORD wMatchFlag;     /* invoke RGB color matcher by default */

extern FAR PASCAL ColorMatchRGB(LDEVICEPALETTE FAR *, PALETTEHEADER FAR *,
				WORD FAR *, WORD FAR *, WORD);
extern FAR PASCAL ColorMatchHSV(LDEVICEPALETTE FAR *, PALETTEHEADER FAR *,
				WORD FAR *, WORD FAR *, WORD);

BOOL FAR PASCAL SelectColormatcher(wFlag)
WORD wFlag;
{
    wMatchFlag = wFlag;
    return(1);
}

BOOL FAR PASCAL ColorMatch(lpGDIPal, lpLPal, lpTranslateTable, lpErrorTerm, nLStart)
LDEVICEPALETTE FAR *lpGDIPal;
PALETTEHEADER FAR *lpLPal;
WORD FAR *lpTranslateTable, FAR *lpErrorTerm;
WORD nLStart;
{
WORD retval;
    switch(wMatchFlag) {
	case 0:
	    ColorMatchRGB(lpGDIPal, lpLPal, lpTranslateTable, lpErrorTerm, nLStart);
	    retval=1;
	    break;
	case 1:
	    ColorMatchHSV(lpGDIPal, lpLPal, lpTranslateTable, lpErrorTerm, nLStart);
	    retval=1;
	    break;
	default:
	    retval=0;
	    break;
    }
    return(retval);
}

WORD HueDifference(Hue1, Hue2)
WORD Hue1, Hue2;
{
WORD retval;
    if((Hue1==UNDEFINED)&&(Hue2==UNDEFINED))
	return(0);
    if((Hue1==UNDEFINED)||(Hue2==UNDEFINED))
	return(GREYANDCOLOR);
    if((short int)Hue1 > (short int)Hue2) {
	if((retval=Hue1-Hue2) > HALFHUE)
	    retval = 6*HUESCALE-Hue1+Hue2;
    }
    else {
	if((retval=Hue2-Hue1) > HALFHUE)
	    retval = 6*HUESCALE-Hue2+Hue1;
    }
    return(retval);
}

void FAR PASCAL OColorMatch(lpGDIPal, lpLPal, lpTranslateTable, lpErrorTerm, nLStart)
LDEVICEPALETTE FAR *lpGDIPal;
PALETTEHEADER FAR *lpLPal;
WORD FAR *lpTranslateTable, FAR *lpErrorTerm;
WORD nLStart;
{
WORD iLoop, oLoop, nIndex, nRestart, nLoopStart, nLoopEnd;
DWORD lCurrent, lMin;
    nRestart=lpGDIPal->ldpNumEntries-(lpGDIPal->ldpNumReserved>>1);
    for(oLoop=nLStart; oLoop<lpLPal->phNumEntries; oLoop++) {
	if(!nLStart) {
	    lMin = 0x7fffffffL;
	    nLoopStart = 0;
	    nLoopEnd = lpGDIPal->ldpCurStart;
	}
	else {
	    if(lpErrorTerm[oLoop] == 0xffff)
		lMin = 0x7fffffff;
	    else
		lMin = (DWORD)lpErrorTerm[oLoop];
	    nIndex = lpTranslateTable[oLoop];
	    nLoopStart = lpGDIPal->ldpCurStart;
	    nLoopEnd = nRestart;
	}

	for(iLoop=nLoopStart; iLoop<nLoopEnd; iLoop++) {
	    lCurrent = RCOEFF*(DWORD)((WORD)(lpGDIPal->ldpColors[iLoop].pcRed -
			lpLPal->phColors[oLoop].peColor.pcRed) * (WORD)
			(lpGDIPal->ldpColors[iLoop].pcRed -
			lpLPal->phColors[oLoop].peColor.pcRed))
		     + BCOEFF*(DWORD)((WORD)(lpGDIPal->ldpColors[iLoop].pcBlue-
			lpLPal->phColors[oLoop].peColor.pcBlue) * (WORD)
			(lpGDIPal->ldpColors[iLoop].pcBlue -
			lpLPal->phColors[oLoop].peColor.pcBlue))
		     + GCOEFF*(DWORD)((WORD)(lpGDIPal->ldpColors[iLoop].pcGreen-
			lpLPal->phColors[oLoop].peColor.pcGreen) * (WORD)
			(lpGDIPal->ldpColors[iLoop].pcGreen -
			lpLPal->phColors[oLoop].peColor.pcGreen));
	    if(lCurrent < lMin) {
		lMin = lCurrent;
		nIndex = iLoop;
	    }
	    if (!lCurrent) break;
	}
	if(!nLStart) {
	    for(iLoop=nRestart; iLoop<lpGDIPal->ldpNumEntries; iLoop++) {
		lCurrent = RCOEFF*(DWORD)((WORD)(lpGDIPal->ldpColors[iLoop].pcRed -
			    lpLPal->phColors[oLoop].peColor.pcRed) * (WORD)
			    (lpGDIPal->ldpColors[iLoop].pcRed -
			    lpLPal->phColors[oLoop].peColor.pcRed))
			 + BCOEFF*(DWORD)((WORD)(lpGDIPal->ldpColors[iLoop].pcBlue-
			    lpLPal->phColors[oLoop].peColor.pcBlue) * (WORD)
			    (lpGDIPal->ldpColors[iLoop].pcBlue -
			    lpLPal->phColors[oLoop].peColor.pcBlue))
			 + GCOEFF*(DWORD)((WORD)(lpGDIPal->ldpColors[iLoop].pcGreen-
			    lpLPal->phColors[oLoop].peColor.pcGreen) * (WORD)
			    (lpGDIPal->ldpColors[iLoop].pcGreen -
			    lpLPal->phColors[oLoop].peColor.pcGreen));
		if(lCurrent < lMin) {
		    lMin = lCurrent;
		    nIndex = iLoop;
		}
		if (!lCurrent) continue;
	    }
	}
	lpTranslateTable[oLoop] = nIndex;
	if(lMin & 0x00fL)
	    lpErrorTerm[oLoop] = (WORD)(lMin>>4);
	else
	    lpErrorTerm[oLoop] = 1;
	if (lMin & 0xffff0000L)
	    lpErrorTerm[oLoop] = 0xffff;
	else
	    lpErrorTerm[oLoop] = (WORD)lMin;
    }
}

void FAR PASCAL ColorMatch(lpGDIPal, lpLPal, lpTranslateTable, lpErrorTerm, nLStart)
LDEVICEPALETTE FAR *lpGDIPal;
PALETTEHEADER FAR *lpLPal;
WORD FAR *lpTranslateTable, FAR *lpErrorTerm;
WORD nLStart;
{
WORD iLoop, oLoop, nIndex, nRestart, nLoopStart, nLoopEnd, wMin, wCurrent;
DWORD lHSVL, lHSVGDI[PALETTESIZE];
WORD HueL, HueGDI, HueDiff, SatL, SatGDI, SatDiff, ValL, ValGDI;
BYTE bExact;
    nRestart=lpGDIPal->ldpNumEntries-(lpGDIPal->ldpNumReserved>>1);
    if(!nLStart) {
	nLoopStart = 0;
	nLoopEnd = lpGDIPal->ldpCurStart;
    }
    else {
	nLoopStart = lpGDIPal->ldpCurStart;
	nLoopEnd = nRestart;
    }
    for(iLoop=0; iLoop<lpGDIPal->ldpNumEntries; iLoop++)
	lHSVGDI[iLoop] = RgbToHsv(lpGDIPal->ldpColors[iLoop].pcRed,
				  lpGDIPal->ldpColors[iLoop].pcGreen,
				  lpGDIPal->ldpColors[iLoop].pcBlue);
    for(oLoop=nLStart; oLoop<lpLPal->phNumEntries; oLoop++) {
	if(!nLStart)
	    wMin = 0x7fff;
	else {
	    wMin = lpErrorTerm[oLoop];
	    nIndex = lpTranslateTable[oLoop];
	}

	/* don't match RESERVED requests to anything.  set to black */
	if (lpLPal->phColors[oLoop].peColor.pcFlags & PC_RESERVED) {
	    nIndex = 0;
	    goto FillTranslate;
	}
	if (lpLPal->phColors[oLoop].peColor.pcFlags & PC_EXPLICIT) {
	    nIndex = oLoop;
	    wMin=0;
	    goto FillTranslate;
	}

	lHSVL = RgbToHsv(lpLPal->phColors[oLoop].peColor.pcRed,
			lpLPal->phColors[oLoop].peColor.pcGreen,
			lpLPal->phColors[oLoop].peColor.pcBlue);
	HueL = (WORD)(lHSVL & 0x000000ffL);
	ValL = lHSVL>>16;
	SatL = (WORD)((lHSVL>>8) & 0x000000ffL);
	bExact = 0;
	for(iLoop=nLoopStart; iLoop<nLoopEnd; iLoop++) {

	    /* don't match on anything reserved */
	    if (lpGDIPal->ldpColors[iLoop].pcFlags & PC_RESERVED)
	    {
		grrr();
	        continue;
	    }

	    HueGDI = (WORD)(lHSVGDI[iLoop] & 0x000000ffL);
	    ValGDI = (WORD)(lHSVGDI[iLoop]>>16);
	    SatGDI = (WORD)((lHSVGDI[iLoop]>>8) & 0x000000ff);
	    SatDiff = abs(SatL-SatGDI);
	    if((HueDiff = HueDifference(HueL, HueGDI)) == GREYANDCOLOR)
		HueDiff = SatDiff;
	    wCurrent = (WORD)(INTENSITY*abs(ValL-ValGDI)) +
		       (WORD)(SATURATION*SatDiff) +
		       (WORD)(HUE*HueDiff);
	    if(wCurrent<wMin) {
		wMin = wCurrent;
		nIndex = iLoop;
	    }
	    if(!wCurrent) {
		bExact = 1;
		break;
	    }
	}
	if((!nLStart)&&(!bExact)) {
	    for(iLoop=nRestart; iLoop<lpGDIPal->ldpNumEntries; iLoop++) {
		HueGDI = (WORD)(lHSVGDI[iLoop] & 0x000000ffL);
		ValGDI = (WORD)(lHSVGDI[iLoop]>>16);
		SatGDI = (WORD)((lHSVGDI[iLoop]>>8) & 0x000000ff);
		SatDiff = abs(SatL-SatGDI);
		if((HueDiff = HueDifference(HueL, HueGDI)) == GREYANDCOLOR)
		    HueDiff = SatDiff;
		wCurrent = (WORD)(INTENSITY*abs(ValL-ValGDI)) +
			   (WORD)(SATURATION*SatDiff) +
			   (WORD)(HUE*HueDiff);
		if(wCurrent<wMin) {
		    wMin = wCurrent;
		    nIndex = iLoop;
		}
		if(!wCurrent)
		    break;
	    }
	}

FillTranslate:
	lpTranslateTable[oLoop] = nIndex;
	lpErrorTerm[oLoop] = wMin;
    }
}

WORD NRonHatesThis(lRGB, lpGDIPal) /* lRGB = XXBBGGRR */
DWORD lRGB;
PALETTEHEADER FAR *lpGDIPal;
{
WORD iLoop, nIndex;
DWORD lCurrent, lMin=0x7fffffff;
BYTE bRed, bGreen, bBlue;
    bRed = (BYTE)(lRGB & 0x000000ffL);
    bGreen = (BYTE)((lRGB>>8) & 0x000000ffL);
    bBlue = (BYTE)((lRGB>>16) & 0x000000ffL);
    for(iLoop=0; iLoop<lpGDIPal->phNumEntries; iLoop++) {
	lCurrent = RCOEFF*(DWORD)((WORD)(lpGDIPal->phColors[iLoop].peColor.pcRed -
		    bRed) * (WORD)
		    (lpGDIPal->phColors[iLoop].peColor.pcRed - bRed))
		 + BCOEFF*(DWORD)((WORD)(lpGDIPal->phColors[iLoop].peColor.pcBlue-
		    bBlue) * (WORD)
		    (lpGDIPal->phColors[iLoop].peColor.pcBlue - bBlue))
		 + GCOEFF*(DWORD)((WORD)(lpGDIPal->phColors[iLoop].peColor.pcGreen-
		    bGreen) * (WORD)
		    (lpGDIPal->phColors[iLoop].peColor.pcGreen - bGreen));
	if(lCurrent < lMin) {
	    lMin = lCurrent;
	    nIndex = iLoop;
	}
	if (!lCurrent) break;
    }
    return(nIndex);
}

WORD ORonHatesThis(lRGB, lpGDIPal) /* lRGB = XXBBGGRR */
DWORD lRGB;
PALETTEHEADER FAR *lpGDIPal;
{
DWORD lHSVL, lHSVGDI;
WORD iLoop, nIndex, wMin=0x7fff, wCurrent;
WORD HueL, HueGDI, HueDiff, SatL, SatGDI, SatDiff, ValL, ValGDI;

    lHSVL = RgbToHsv((BYTE)lRGB, (BYTE)(lRGB>>8), (BYTE)(lRGB>>16));
    HueL = (WORD)(lHSVL & 0x000000ffL);
    ValL = (WORD)((lHSVL>>16) & 0x000000ffL);
    SatL = (WORD)((lHSVL>>8) & 0x000000ffL);
    for(iLoop=0; iLoop<lpGDIPal->phNumEntries; iLoop++) {
	lHSVGDI = RgbToHsv(lpGDIPal->phColors[iLoop].peColor.pcRed,
			   lpGDIPal->phColors[iLoop].peColor.pcGreen,
			   lpGDIPal->phColors[iLoop].peColor.pcBlue);
	HueGDI = (WORD)(lHSVGDI & 0x000000ffL);
	ValGDI = (WORD)((lHSVGDI>>16) & 0x000000ff);
	SatGDI = (WORD)((lHSVGDI>>8) & 0x000000ff);
	SatDiff = abs(SatL-SatGDI);
	if((HueDiff = HueDifference(HueGDI, HueL)) == GREYANDCOLOR)
	    HueDiff = SatDiff;
	wCurrent = (WORD)(INTENSITY*abs(ValGDI-ValL)) +
		   (WORD)(SATURATION*SatDiff) +
		   (WORD)(HUE*HueDiff);
	if(wCurrent<wMin) {
	    wMin = wCurrent;
	    nIndex = iLoop;
	}
	if(!wCurrent)
	    break;
    }
    return(nIndex);
}
#endif

/******************************Public*Routine**********************************
* This routine converts any given RGB into corresponding HSV values.
* R, G, or B are assumed to be in the range [0..255].  The returned Hue is in
* the range of [0..239] while value and saturation are in the range [0..255].
* HSV is returned in a long word (DWORD) as XXVVSSHH.
* J. D. Foley and A. van Dam, `Fundamentals of Interactive Computer Graphics'
* provided the basic idea of the algorithm (pp 613), although I found his
* Hue computation inconsistent with the model and computed it My Way.
******************************************************************************/

DWORD RgbToHsv(bRed, bGreen, bBlue)
BYTE bRed, bGreen, bBlue;
{
BYTE bMax, bMin, bHue, bSat, bVal, bMaxMin;
    bMax = (bRed > bGreen) ? bRed : bGreen;
    bMax = (bBlue > bMax) ? bBlue : bMax;
    bMin = (bRed < bGreen) ? bRed : bGreen;
    bMin = (bBlue < bMin) ? bBlue : bMin;
    bVal = bMax;	    /* value (similar to lightness) in range 0..255 */
    bMaxMin = bMax - bMin;
    bSat = bMaxMin;	    /* Want saturation in the range of 0..255 */
    if(!bSat)		    /* want hue in the range of 0..6*HUESCALE-1 */
	bHue = UNDEFINED;
    else {
	if(bRed == bMax) {
	    bHue = (BYTE)(((short)(bGreen-bBlue)*HUESCALE)/(short)bMax);
	    if((char)bHue < (char)0)
		bHue += 6*HUESCALE;
	}
	else if (bGreen == bMax)
	    bHue = (BYTE)(((short)(bBlue-bRed)*HUESCALE)/(short)bMax + 2*HUESCALE);
	else
	    bHue = (BYTE)(((short)(bRed-bGreen)*HUESCALE)/(short)bMax + 4*HUESCALE);
    }	     /* return result as 00VVSSHH */
    return(((DWORD)bVal<<16)+((DWORD)bSat<<8)+((DWORD)bHue));
}
#if 0
DWORD HsvToRgb(bHue, bSat, bVal)
BYTE bHue, bSat, bVal;
{
BYTE bRed, bGreen, bBlue, bRem, bP, bQ, bT;
    if(!bSat)
	bRed = bGreen = bBlue = bVal;
    else {
	if(bHue == 6*HUESCALE)
	    bHue = 0;
	bRem = bHue % HUESCALE;
	bHue /= HUESCALE;
	bT = bVal-bSat + (bSat*bRem)/HUESCALE; /* *(HUESCALE-bRem)/HUESCALE; */
	bQ = bVal-bSat + (bSat*(HUESCALE-bRem))/HUESCALE; /*bVal-(bSat*bRem)/HUESCALE;*/
	bP = bVal-bSat;
	switch(bHue) {
	    case 0:
		bRed = bVal;
		bGreen = bT;
		bBlue = bP;
		break;
	    case 1:
		bRed = bQ;
		bGreen = bVal;
		bBlue = bP;
		break;
	    case 2:
		bRed = bP;
		bGreen = bVal;
		bBlue = bT;
		break;
	    case 3:
		bRed = bP;
		bGreen = bQ;
		bBlue = bVal;
		break;
	    case 4:
		bRed = bT;
		bGreen = bP;
		bBlue = bVal;
		break;
	    case 5:
		bRed = bVal;
		bGreen = bP;
		bBlue = bQ;
		break;
	}
    }
    return(((DWORD)bBlue<<16)+((DWORD)bGreen<<8)+((DWORD)bRed));
}
#endif

#if 0
******************************************************
******************************************************
ASM code for color matchting HSV
******************************************************
******************************************************
PaletteHsv  struc			; an array of this structure is used in
  phsvSat   db	?			; ColorMatch to store the transformed
  phsvHue   db	?			; GDI-maintained color table
  phsvVal   db	?			; (corresponds to colors in physical
  phsvFlags db	?			; palette).
PaletteHsv  ends

GDIHVSTABLESIZE 	equ	1024
INITIALERROR		equ	7fffh
ZERO			equ	0
GREYANDCOLOR		equ	254
UNDEFINED		equ	255
HALFHUE 		equ	120
SIXHUESCALE		equ	240
SATURATION		equ	1
HUE			equ	4
VALUE			equ	3
LINITIALERRORLOW	equ	0ffffh
LINITIALERRORHIGH	equ	0ffh

;******************************Private*Routine*********************************
;Given the device's physical palette and the logical palette to be matched to
;the physical palette, this routine returns an array of mapping values and an
;array of error terms.	The mapping value is the index of the first closest
;match, and the error term is a measure for the degree of accuracy of the
;actual color matching. (The smaller the error term, the better the matching).
;Color matching is performed by minimizing the arithmetic distance (in HSV
;euclidian space) between the logical colors and the physical colors.  The
;color matching weights are specified in HUE(=4), VALUE(=3), and SATURATION(=1)
;******************************************************************************

cProc	ColorMatchHSV, <FAR, PUBLIC>, <si, di>
	parmD	dwRGB
	parmD	lpPhysPal

	localW	wMin
	localW	wIndex
	localW	nEnd
	localV	pGDIHvsTable, GDIHVSTABLESIZE

cBegin
	lds	si, lpPhysPal		; ds:si -> physical Palette
	mov	ax,[si].ldpNumEntries
	mov	cx, ax
	mov	nEnd, ax

	add	si,ldpColors
	smov	es,ss			; es:di->HVS table on stack of colors
	lea	di, pGDIHvsTable	; to match to (what is in hardw. pal.)

MakeHsvTableLoop:
	push	cx
	sub	ah, ah
	.errnz	(pcRed) 		; make sure the structure we assume is
	.errnz	(pcGreen-pcRed-1)	; indeed there
	.errnz	(pcBlue-pcGreen-1)
	.errnz	(pcBlue-pcFlags+1)
	.errnz	((size PaletteColor)-4)
	lodsb				; red in al
	push	ax
	lodsb				; green in al
	push	ax
	lodsb				; blue in al
	push	ax
	call	far ptr RgbToHsv
	pop	cx
	xchg	al, ah
	stosw				; ah->hue, al->saturation
	mov	ah, dl			; dl->value
	lodsb				; fetch flags
	xchg	al, ah			; al->value, ah->flags
	stosw
	loop	MakeHsvTableLoop


	mov	wMin, 07FFFh
	mov	wIndex, 0


	sub	ah, ah
	mov	al,byte ptr OFF_dwRGB[0]	; logical red in al
	push	ax
	mov	al,byte ptr OFF_dwRGB[1]	; logical green in al
	push	ax
	mov	al,byte ptr SEG_dwRGB[0]	; logical blue in al
	push	ax
	call	far ptr RgbToHsv


	mov	bx, ax			; log. hue->bl, sat->bh, val->dl
	sub	dh, dh			; dh->bExact

	mov	cx,nEnd
	smov	ds,ss
	assumes	ds,nothing
	lea	si, pGDIHvsTable	; DS:SI --> HSV table on stack

InnerMatchLoop1:
	test	[si].phsvFlags, PC_USED	; is entry being used?
	jz	InnerMatchLoop1Bottom	;   no. skip it.

	test	[si].phsvFlags, PC_RESERVED
	jnz	InnerMatchLoop1Bottom	; Don't match to reserved colors


	mov	ah, SATURATION
	.errnz	(phsvSat)
	lodsb				; (physical) saturation in al
	sub	al, bh
	ja	PosSatDiff1
	neg	al
PosSatDiff1:
	mul	ah
	mov	di, ax			; SatDiff in di
	lodsb				; (physical) hue in al

	call	HueDiff 		; returns hue difference in ax
	mov	ah, HUE
	mul	ah
;	 shl	 ax, 1			 ; weight for huediff equ 2, all other 1
	add	di, ax
	mov	ah, VALUE
	lodsb				; (physical) value in al
	sub	al, dl
	ja	PosValDiff1
	neg	al
PosValDiff1:
	mul	ah
	add	di, ax			; now wCurrent is in di
	jz	ExactMatch1		; same as jumping to FillTranslateError
	cmp	di, wMin		; have we found a closer match?
	jnb	InnerMatchLoop1Bottom	;  no.  continue

SetMinIndex1:
	mov	wMin, di
	mov	wIndex, cx

InnerMatchLoop1Bottom:
	inc	si			; skip over the flags
	loop 	InnerMatchLoop1
	jmps	HSVmatch_done

	.errnz	phsvSat
	.errnz	phsvHue-phsvSat-1
	.errnz	phsvVal-phsvHue-1
	.errnz	phsvFlags-phsvVal-1
	.errnz	(SIZE PaletteHsv)-phsvFlags-1

ExactMatch1:
	mov	wIndex,cx
	mov	wMin,0

HSVmatch_done:
	mov	ax,nEnd
	sub	ax,wIndex

	mov	dx,wMin

cEnd

;*****************************Private*Routine**********************************
;assumes al=Hue1, bl=Hue2, ah, al may be modified.  This procedure computes
;the difference between the two hue values modulo 6*HUESCALE.
;******************************************************************************

HueDiff proc near
	assumes cs, PaletteStuff
	assumes ds, nothing
	assumes es, nothing

	mov	ah, UNDEFINED
	cmp	al, ah
	je	Hue1Undefined
	cmp	bl, ah
	je	Hue2Undefined
	mov	ah, al
	sub	al, bl			; now al=Hue1-Hue2
	jc	Hue2GreaterHue1
	cmp	al, HALFHUE		; now al > 0
	ja	WrapAroundHue1MinusHue2
	ret				; now al <= HALFHUE
Hue2GreaterHue1:
	mov	dh, bl			; save bl
	sub	bl, ah			; now bl=Hue2-Hue1 > 0
	cmp	bl, HALFHUE
	ja	WrapAroundHue2MinusHue1
	mov	al, bl			; al <= HalfHue
	mov	bl, dh			; restore bl
	ret
WrapAroundHue1MinusHue2:
	mov	al, SIXHUESCALE
	sub	al, ah
	add	al, bl			; al=6*HUESCALE-Hue1+Hue2 > 0
	ret
WrapAroundHue2MinusHue1:
	add	al, SIXHUESCALE 	; al=6*HUESCALE-Hue2+Hue1 > 0
	mov	bl, dh
	ret
Hue1Undefined:
	cmp	bl, ah
	je	Hue1Hue2Undefined
Hue2Undefined:
	mov	ax, di			; Hue1 Or Hue == UNDEFINED
	ret				; return SatDiff
Hue1Hue2Undefined:
	sub	al, al			; Hue1==Hue2==UNDEFINED -> return 0
	ret
HueDiff endp
******************************************************
******************************************************
ASM code for color matchting HSV
******************************************************
******************************************************
#endif
