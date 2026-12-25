

;*********************************Module*Header********************************
;Module name: DITHERS.ASM
;This module contains the new dither routines for the EGA/VGA 4 plane color
;display drivers.
;
; Copyright (c) 1983-1990 Microsoft Corporation.  All rights reserved.
;
;This code will be in the fixed segment of the driver.
;
;This neat algorithm was developed and implemented by Gunter Zieber.  It will
;be commented and described in some detail in a few days.
;History:   Nov 14, 1989    created -by- GÅnter Zieber [GunterZ]
;******************************************************************************

.286
.xlist
include cmacros.inc
include gdidefs.inc
include display.inc
include macros.mac
include debug.inc
.list

PATTERNSIZE	equ 64

sBegin	Code

assumes cs, Code
assumes ds, Data
assumes es, nothing

	externW _cstods



SubDivPlanes	label	word
	dw	128, 128, 0
	dw	-1, 0, 0   
	dw	128, 128, 0
	dw	-1, -1, 0  
	dw	128, 128, 128
	dw	-1, 0, -1  
	dw	255, 255, 0
	dw	-1, 0, 0   

TransformTable	label	byte
	db	32, 32, 0  
	db	-2, 0, 0   
	db	2, -2, 0   
	db	0, 0, 2    
	db	2, 0, 1, 3 		;pts 3, 1, 2, 4

	db	32, 32, 0  
	db	-2, -2, 0  
	db	2, 0, 0    
	db	0, 0, 2    
	db	2, 1, 4, 3 		;pts 3, 2, 5, 4

	db	32, 32, 0  
	db	1, -1, 0   
	db	1, 1, 0    
	db	0, 0, 2    
	db	2, 4, 5, 3 		;pts 3, 5, 6, 4

	db	64, 0, 0   
	db	-2, 0, 0   
	db	0, 1, -1   
	db	1, 0, 1    
	db	4, 3, 5, 6 		;pts 5, 4, 6, 7

PColorMap	label	byte
	db	00h
	db	01h
	db	03h
	db	08h
	db	09h
	db	0bh
	db	0fh

PColorIntensities   label   byte
	db	0	      ;0  black
	db       02      ;1  dark red
	db	03      ;2  dark green
	db      06      ;3  dark yellow
	db	01      ;4  dark blue
	db	04      ;5  dark magenta
	db	05      ;6  dark cyan
	db	0ffh
        db      7           ;7  grey
	db     0ah	      ;9  red
	db     0bh	      ;10 green
	db     0eh	      ;11 yellow
	db     09h	      ;12 blue
	db     0ch	      ;13 magenta
	db     0dh	      ;14 cyan
	db     0fh	      ;15 white

ColorCount  struc
    ccCount db	?
    ccIndex db	?
ColorCount  ends


Transformation	struc
    xOrigin	db  3 dup(0)
    xMatrix	db  9 dup(0)
    xCOrigin	db  0
    xBase	db  3 dup(0)
Transformation	ends



DitherPatternTable  label   byte
    db	 0, 32,  8, 40,  2, 34, 10, 42
    db	48, 16, 56, 24, 50, 18, 58, 26
    db	12, 44,  4, 36, 14, 46,  6, 38
    db	60, 28, 52, 20, 62, 30, 54, 22
    db	 3, 35, 11, 43,  1, 33,  9, 41
    db	51, 19, 59, 27, 49, 17, 57, 25
    db	15, 47,  7, 39, 13, 45,  5, 37
    db	63, 31, 55, 23, 61, 29, 53, 21



;------------------------------------------------------------------------;
;  Host Win286 Driver        Copyright (c) 1989 Texas Instruments, Inc.  ;
;------------------------------------------------------------------------;
;  This module contains functions associated with dithering/stipling.    ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  MonoDither()    - Build 8x8x1 dithered pattern                        ;
;  ColourDither4() - Build 4x4x2 dithered pattern                        ;
;  ColourDither8() - Build 2x2x2 dithered pattern                        ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;------------------------------------------------------------------------;
;page		,132
;title		Dithering Routines
;.286c
;
;.xlist
;include 	BINAR.INC
;include 	CMACROS.INC
;.list
;
;
;sBegin		Code
;assumes 	cs,Code
;assumes 	ds,nothing
;
;
;cProc		RobjectDummy,<FAR>
;	include	robject.inc
;cBegin	<nogen>
;cEnd	<nogen>

;
;
subttl		Monochrome Dithering Tables Etc.
page +
MDGreyFlags	label	byte
;
;The grey_flags table contains the values to OR into the
;accumulated grey flag for colors which mapped to the
;greys which must be special cased.
;
		db	100b		 ;Black      (00)
		db	001b		 ;Dark Grey  (16)
		db	010b		 ;Grey	     (32)
		db	011b		 ;Light Grey (48)
		db	101b		 ;White      (64)
;
;The order in which the rows of the monochrome dither are accessed
;is as follows:
;
;	    0,4,0,4,2,6,2,6
;	    0,4,0,4,2,6,2,6
;	    1,5,1,5,3,7,3,7
;	    1,5,1,5,3,7,3,7
;	    0,4,0,4,2,6,2,6
;	    0,4,0,4,2,6,2,6
;	    1,5,1,5,3,7,3,7
;	    1,5,1,5,3,7,3,7
;
;The order in which bits are turned on is as follows:
;
;	    80,08,08,80,20,02,02,20
;	    20,02,02,20,80,08,08,80
;	    40,04,04,40,10,01,01,10
;	    10,01,01,10,40,04,04,40
;	    40,04,04,40,10,01,01,10
;	    10,01,01,10,40,04,04,40
;	    80,08,08,80,20,02,02,20
;	    20,02,02,20,80,08,08,80
;
;
;If you work in groups of four, the following observations can be made about
;how the pixels are visited:
;
;The rows are always accessed as follows:
;		row n
;		row n+4
;		row n
;		row n+4
;
;The bits are always manipulated as follows:
;		bit n
;		bit n >> 4
;		bit n >> 4
;		bit n
;
;Since base patterns are defined at intervals of four, the algorithm for
;turning on the remaining 1, 2, or 3 bits can be table driven.
;
;The following table will contain the row and the bitmask to
;use for turning on the remaining 1, 2, or 3 bits of the pattern.
;Bits D5:D2 of the mapped color are used to index into this table.
;The format is:
;		db	base row, base bit
;
MDRowsMasks	label	word
	db	0,80h
	db	2,20h
	db	0,20h
	db	2,80h
	db	1,40h
	db	3,10h
	db	1,10h
	db	3,40h
	db	0,40h
	db	2,10h
	db	0,10h
	db	2,40h
	db	1,80h
	db	3,20h
	db	1,20h
	db	3,80h
;
;
MDBasePatterns	label	byte
	db	000h,000h,000h,000h
	db	088h,000h,000h,000h
	db	088h,000h,022h,000h
	db	0AAh,000h,022h,000h
	db	0AAh,000h,0AAh,000h
	db	0AAh,044h,0AAh,000h
	db	0AAh,044h,0AAh,011h
	db	0AAh,055h,0AAh,011h
	db	0AAh,055h,0AAh,055h
	db	0EEh,055h,0AAh,055h
	db	0EEh,055h,0BBh,055h
	db	0FFh,055h,0BBh,055h
	db	0FFh,055h,0FFh,055h
	db	0FFh,0DDh,0FFh,055h
	db	0FFh,0DDh,0FFh,077h
	db	0FFh,0FFh,0FFh,077h
	db	0FFh,0FFh,0FFh,0FFh
;
GreyPatterns	label	word
	db	088h,022h		;Dark grey dither
	db	0AAh,055h		;Grey dither
	db	0DDh,077h		;Light grey dither
;
;
subttl		Monochrome Dithering Process
page +
cProc		MonoDither,<NEAR,PUBLIC>
;
cBegin
;
;The brush was not pure black or white.  We therefore must create a monochrome
;dither pattern. Why is this necessary?  Well, oft-times it is necessary to
;draw into a monochrome bitmap, even on a colour board.  This is especially
;true when a printer driver uses the so-called "brute" method in which it
;calls a display driver to draw scanlines into its bitmap instead of drawing
;them itself.  Since the board may be colour, we must have a mechanism by
;which we can simulate the "colours" on the monochrome printer.  This is
;when we use the monochrome dithered brush.  In our drawing routines, we'll
;check to see if we're drawing with a solid brush into a monochrome bitmap.
;If we are, we'll check the flags to see if the colour is pure black or pure
;white.  If it's not, we use the monochrome dither pattern.
;
;Entry:
;	AX contains the logical RED & GREEN.
;	DL contains the logical BLUE.
;	DH contains the solid brush flags.
;	ES:DI --> place in physical brush to put mono dither pattern.
;
;Remarks:
;
;The following algorithm is supplied courtesy of Presentation Manager.
;
;Create the monochrome dither pattern. We get the pattern by
;doing a weighted average of the logical RGB colour.  Graphics masters
;would be happiest if we mixed about 11% Blue with 30% Red and
;59% Green to get the Mono Brightness.	For simplicity here we
;will approximate this as GREEN/2 + (RED+BLUE)/4
;
	add	dl,al				;add RED + BLUE
	rcr	dl,1				;now DL has (RED+BLUE)/2
	add	dl,ah				;add GREEN
	rcr	dl,1				;now DL has desired dither index
;
;This function takes value between 0 - 255 and uses it to create
;an 8x8 monochrome pattern.   It does this by reducing the input value
;to a number between 0 - 64 and then turns on that many bits in the 8x8 field.
;Thus the value 0 leads to brush of all zeros, a 255 value leads to a brush
;of all 1's, and a value of 128 leads to grey.
;
;The algorithm involves turning on bits in an 8 by 8 array where given a
;value between 0 - 64, turn on the bit if the array value is less then the
;desired value.
;
;	 0 32  8 40  2 34 10 42
;	48 16 56 24 50 18 58 26
;	12 44  4 36 14 46  6 38
;	60 28 52 20 62 30 54 22
;	 3 35 11 43  1 33  9 41
;	51 19 59 27 49 17 57 25
;	15 47  7 39 13 45  5 37
;	63 31 55 23 61 29 53 21
;
;Undesirable patterns are generated for light and dark grey.  These will be
;flagged when encountered.  We then can substitute the correct grey
;
;Reference:  A Survey of Techniques for the Display of Continuous
;	     Tone Pictures on Bilevel Displays,;
;	     Jarvis, Judice, & Ninke;
;	     COMPUTER GRAPHICS AND IMAGE PROCESSING 5, pp 13-40, (1976)
;
	mov	cx,4			;we use this number a lot
	xor	bx,bx			;we need 0 quite a bit too!
	shr	dl,1			;convert value 0-255 into
	adc	dl,bl			;value 0 - 64
	shr	dl,1			;
	mov	bl,dl			;base_pattern index is bits 6-2
	and	bl,11111100b		;get rid of bits 1 & 0
;
;Now it's time to copy the base pattern into the physical brush which is
;pointed to by ES:DI.
;
	lea	si,MDBasePatterns[bx]	;
	movs	word ptr es:[di],word ptr cs:[si]
	movs	word ptr es:[di],word ptr cs:[si]
	sub	si,cx			;Duplicate for second half of brush
	movs	word ptr es:[di],word ptr cs:[si]
	movs	word ptr es:[di],word ptr cs:[si]
;
;See if the pattern is a "base pattern":
;
	test	dl,00000011b		;
	jnz	MDNotBasePattern	;it's not a base pattern, go adjust it
;
;See if the pattern is one of the greys that we must special case:
;
	test	dl,00001111b		;
	jnz	MDExit			;it's not a grey scale
	shr	bx,cl			;bits 6 thru 4 is index into MDGreyFlags
	mov	bl,cs:MDGreyFlags[bx]	;get the grey flag
	xor	bh,bh			;make grey flags a word in BX
	jmp	short MDSpecialCaseGreys;and we're done
;
MDNotBasePattern:
	shr	bx,1			;D5:D2 will index into abRowsMasks
	and	bl,0FEh 		;Indexing into words, must be 0
	mov	ax,cs:MDRowsMasks[bx]	;AL = base row, AH = base mask
	mov	bl,al			;Set base row
	sub	bx,8			;Adjust for di pointing past brush
	mov	al,ah			;Shift pattern for proper use
	shr	al,cl			;AH is base pattern, AL is base >> 4
	and	dl,11b			;Dispatch as needed
	cmp	dl,2			;
	jb	MDFirstBit		;
	je	MDSecondBit		;

MDThirdBit:
	or	es:[di][bx][0],al	;Set third bit

MDSecondBit:
	or	es:[di][bx][4],al	;Set second bit

MDFirstBit:
	or	es:[di][bx][0],ah	;Set first bit
	jmp	short MDExit		;and we're done
;
public	MDSpecialCaseGreys
MDSpecialCaseGreys:
;
;The mono_dither algorithm may generate an undesirable gray (for 404040
;and C0C0C0), so these are special cased to a known grey that will be
;uniform across the devices, and is known to have a satisfactory appearance.
;
;At this point:
;	BX can contain any one of the following values for grey-scale fixup:
;		    001b for dark  grey
;		    010b for grey
;		    011b for light grey
;		    100b for black
;		    101b for white
;		    0 if no grey fixup needed.
;
	test	bx,100b 		;If black or white, ignore it
	jnz	MDExit			;it was black or white
	add	bx,bx			;special case the grey
	mov	ax,cs:GreyPatterns[bx-2];
	sub	di,8			;rewind to start of mono dither pattern
	stosw				;put in the "fixed up" grey pattern
	stosw				;
	stosw				;
	stosw				;
;
MDExit:
cEnd
sEnd		Code
;
;
subttl		Colour Dithering Algorithm for 4 Bits Per Pixel
page +
createSeg	_PLANE4,Plane4Seg,word,public,CODE
sBegin		Plane4Seg
assumes 	cs,Plane4Seg
assumes 	ds,nothing
;
;
subttl		4 Plane Dithering Tables Etc.
page +
IndexToBitmask		label	byte
	db	00000000b
	db	00000001b
	db	00000010b
	db	00000100b
	db	00001000b
	db	00010000b
	db	00100000b
	db	01000000b
	db	10000000b
;
;
CD4IntensityTable	label	byte
;
; For each possible intensity of a color between 0 and 8, the following
; table shows how many pixels in the 2 by 2 dither pattern, must have
; their intensity bit turned on.  In the routine, we determine the most
; intense colour present in the logical RGB.  The most intense colour
; determines how many intense pixels will be present in the dither
; pattern.
;
; We use this bitwise representation so that the max of the three
; intensity numbers can be calculated with a logical OR.
;
	db	0000b			; 0
	db	0000b			; 1
	db	0000b			; 2
	db	0000b			; 3
	db	0000b			; 4
	db	0001b			; 5
	db	0011b			; 6
	db	0111b			; 7
	db	1111b			; 8
;
CD4DitherIndexTable	label	byte
;
;Following is the dispatch table to access the dither patterns.  It is
;based on the number of intense pixels present in the dither pattern.
;
	db	(CL2Intensity0-CD4DitherIndexTable)
	db	(CL2Intensity1-CD4DitherIndexTable)
	db	0
	db	(CL2Intensity2-CD4DitherIndexTable)
	db	0
	db	0
	db	0
	db	(CL2Intensity3-CD4DitherIndexTable)
	db	7 dup(0)
	db	(CL2Intensity4-CD4DitherIndexTable)
;
page
ColourLevelTables2	label	byte
;
;Following are a set of tables containing the dither order.  These contain
;the order of pixel setting for all the colours in the dither.	We order
;these tables based on the number of intense pixels are involved in the
;dither.  If there are 0 intense pixels, we use CD4Intensity0 as the
;dither pattern lookup table.  If there is 1 intense pixel, we use
;CD4Intensity1 etc.  Note that the order of the way we turn on
;pixels is:
;
;		-------
;		|0 | 1|
;		-------
;		|2 | 3|
;		-------
;
;Why the different tables based on the number of intense pixels?  Well, we
;weight intense pixels as 2 and non-intense pixels as 1.  Let's say we have
;a GREEN of intensity 5 and a RED of intensity 1 and a BLUE of intensity
;6.  There will be 2 intense pixels turned on (since the BLUE is the most
;intense colour and from entry 6 in CD4IntensityTable we see that
;3 intense pixels are turned on).  Thus, we would place a BLUE in each of
;the "intense positions" in the dither pattern, two GREENS in two of the
;"intense positions" and one GREEN in a "non-intense position", and a RED
;in a "non-intense position".  The tables simply tell us where to put
;the pixels in the dither pattern!
;
;Since our palette is setup with BLUE in the 1's bit, GREEN in the 2's bit,
;RED in the 4's bit, and INTENSITY in the 8's bit, we can use one set of
;tables for BLUE, GREEN, and RED.  We simply shift over by 1 for GREEN and
;2 for RED and then add in the intensity bits in the proper order.
;
CL2Intensity0		label	word
	dw	0000h			;intensity mask for dither pattern
	db	00000101b		;bit mask for bad 2x2 dithers (1,3)
	dw	0000h			;colour level = 0
	dw	1000h			;colour level = 1
	dw	1100h			;colour level = 2
	dw	1110h			;colour level = 3
	dw	1111h			;colour level = 4
;
CL2Intensity1		label	word
;
;The intensity pixel will be at position 00I0.
;
	dw	0080h			;intensity mask for dither pattern
	db	00001101b		;bit mask for bad 2x2 dithers (1,3,4)
	dw	0000h			;colour level = 0
	dw	1000h			;colour level = 1
	dw	1100h			;colour level = 2
	dw	1101h			;colour level = 3
	dw	1110h			;colour level = 4
	dw	1111h			;colour level = 5
;
CL2Intensity2		label	word
;
;The intensity pixels will be at positions 00II.
;
	dw	0088h			;intensity mask for dither pattern
	db	00010001b		;bit mask for bad 2x2 dithers (1,5)
	dw	0000h			;colour level = 0
	dw	1000h			;colour level = 1
	dw	1100h			;colour level = 2
	dw	1010h			;colour level = 3
	dw	0011h			;colour level = 4
	dw	1011h			;colour level = 5
	dw	1111h			;colour level = 6
;
CL2Intensity3		label	word
;
;The intensity pixels will be at positions 0III.
;
	dw	0888h			;intensity mask for dither pattern
	db	00110011b		;bit mask for bad 2x2 dithers (1,2,5,6)
	dw	0000h			;colour level = 0
	dw	1000h			;colour level = 1
	dw	0100h			;colour level = 2
	dw	1100h			;colour level = 3
	dw	0011h			;colour level = 4
	dw	1011h			;colour level = 5
	dw	0111h			;colour level = 6
	dw	1111h			;colour level = 7
;
CL2Intensity4		label	word
;
;The intensity pixels will be at all positions.
;
	dw	8888h			;intensity mask for dither pattern
	db	01100011b		;bit mask for bad 2x2 dithers (1,2,6,7)
	dw	0000h			;colour level = 0
	dw	1000h			;colour level = 1 (this is impossible)
	dw	1000h			;colour level = 2
	dw	0011h			;colour level = 3 (this is impossible)
	dw	0011h			;colour level = 4
	dw	0011h			;colour level = 5 (this is impossible)
	dw	1110h			;colour level = 6
	dw	1110h			;colour level = 7 (this is impossible)
	dw	1111h			;colour level = 8
CI2x2TableLen	equ	$-ColourLevelTables2
;
;
page
ColourLevelTables4	label	byte
;
;Since some dithers look poor when using a 2x2 dither, we use a 4x1 dither
;(doubled to a 4x2 dither with the bytes swapped in the second word).
;Here are the tables for the 4x1 dither case:
;
CL4Intensity0		label	word
	dw	0000h			;intensity mask for dither pattern
	db	0			;bad dither mask (not relevant)
	dw	0000h			;colour level = 0
	dw	0001h			;colour level = 1
	dw	0011h			;colour level = 2
	dw	0111h			;colour level = 3
	dw	1111h			;colour level = 4
;
CL4Intensity1		label	word
;
;The intensity pixel will be at position 000I.
;
	dw	0008h			;intensity mask for dither pattern
	db	0			;bad dither mask (not relevant)
	dw	0000h			;colour level = 0
	dw	0010h			;colour level = 1
	dw	0110h			;colour level = 2
	dw	1110h			;colour level = 3
	dw	1101h			;colour level = 4
	dw	1111h			;colour level = 5
;
CL4Intensity2		label	word
;
;The intensity pixels will be at positions 00II.
;
	dw	0088h			;intensity mask for dither pattern
	db	0			;bad dither mask (not relevant)
	dw	0000h			;colour level = 0
	dw	0100h			;colour level = 1
	dw	1100h			;colour level = 2
	dw	0101h			;colour level = 3
	dw	1101h			;colour level = 4
	dw	0111h			;colour level = 5
	dw	1111h			;colour level = 6
;
CL4Intensity3		label	word
;
;The intensity pixels will be at positions 0III.
;
	dw	0888h			;intensity mask for dither pattern
	db	0			;bad dither mask (not relevant)
	dw	0000h			;colour level = 0
	dw	1000h			;colour level = 1
	dw	0001h			;colour level = 2
	dw	1001h			;colour level = 3
	dw	0011h			;colour level = 4
	dw	1011h			;colour level = 5
	dw	0111h			;colour level = 6
	dw	1111h			;colour level = 7
;
CL4Intensity4		label	word
;
;The intensity pixels will be at all positions.
;
	dw	8888h			;intensity mask for dither pattern
	db	0			;bad dither mask (not relevant)
	dw	0000h			;colour level = 0
	dw	0001h			;colour level = 1 (this is impossible)
	dw	0001h			;colour level = 2
	dw	0011h			;colour level = 3 (this is impossible)
	dw	0011h			;colour level = 4
	dw	0011h			;colour level = 5 (this is impossible)
	dw	0111h			;colour level = 6
	dw	0111h			;colour level = 7 (this is impossible)
	dw	1111h			;colour level = 8
CI4x1TableLen	equ	$-ColourLevelTables4
.errnz		CI4x1TableLen-CI2x2TableLen
;
;
subttl		4 Plane Dithering Process
page +
;
;The following algorithm is supplied courtesy of Presentation Manager.
;
cProc		ColourDither4,<FAR,PUBLIC>
;
cBegin		<nogen>
;
;Entry:
;	DX:AX = RGB color to dither.
;	ES:DI --> place to put the dither pattern.
;Exit:
;	ES:DI --> address where colour dither pattern is.
;
;Map R, G, and B into indices from 0 to 8.  Note that this mapping is
;consistent with the exact mapping done in MapColour4 (see COLOUR.ASM).
;The cube around each pure color is contained completely in the convex
;region around the pure color.
;
	push	di			;save address of where to put dither
	mov	si,cs			;make DS --> Plane4Seg
	mov	ds,si			;
	assumes ds,Plane4Seg
	shr	al,4			;the RED
	inc	al			;
	shr	al,1			;
	mov	cl,al			;save the RED in CL

	shr	ah,4			;the GREEN
	inc	ah			;
	shr	ah,1			;
	mov	ch,ah			;save the GREEN in CH

	shr	dl,4			;the BLUE
	inc	dl			;
	shr	dl,1			;
;
;Compute the intensity level of the most intense colour:
;
	xor	bx,bx			;make sure BH = 0
;
;Get the number of intensity pixels required for the RED component:
;
	mov	bl,al			;
	mov	al,CD4IntensityTable[bx];
;
;Get the number of intensity pixels required for the GREEN component and
;OR this with those required for the RED component.  This will give the
;maximum of the two.
;
	mov	bl,ah			;
	or	al,CD4IntensityTable[bx];
;
;Similarly for the BLUE component.  The result in AL is the number of
;intensity pixels required for the most intense colour.
;
	mov	bl,dl			;
	or	al,CD4IntensityTable[bx]; AL is one of {0,1,3,7,15}
;
;Find the correct dithering table, depending on the intensity:
;
	mov	bl,al			;
	mov	si,Plane4SegOFFSET CD4DitherIndexTable
	mov	bl,[bx+si]		;
	add	si,bx			;DS:SI --> correct dithering table
;
;If there are an odd number of RED or GREEN pixels in a dither pattern (BLUE
;doesn't matter because it's so dark), we must use a 4 by 2 dither instead of
;a 2 by 2 pattern.  This tends to "even-out" the checkerboarding effect seen
;with odd numbers of RED or GREEN.  We make the determination here and
;if needed, point to the corresponding 4 by 2 table.
;
	mov	bx,Plane4SegOFFSET IndexToBitmask
	xor	ah,ah			;assume we can use the 2x2 tables
	mov	al,cl			;get the bitmask for this RED level
	xlat	cs:IndexToBitmask	;now AL has the bitmask for RED level
	test	al,[si+2]		;if result is 0, 2x2 table is OK
	jnz	CD4Use4x2Table		;we must use the 4x2 table
	mov	al,ch			;get the bitmask for this GREEN level
	xlat	cs:IndexToBitmask	;now AL has the bitmask for GREEN level
	test	al,[si+2]		;if result is 0, 2x2 table is OK
	jz	CD4GetIntensityMask	;
;
CD4Use4x2Table:
	dec	ah			;flag that we must use the 4x2 tables
	add	si,CI2x2TableLen	;point at corresponding 4x2 table
;
CD4GetIntensityMask:
;
;Get the intensity mask for the dither pattern. This is the first word
;in each of the tables.  Thus, we are pointing to it in CS:SI!	We'll
;build the 2 by 2 dither pattern in AX.
;
	push	ax			;save 2x2 or 4x2 flag in AH
	lodsw				;get the intensity part of the dither
	inc	si			;bump past the "bad dither" mask
;
;At this point:
;	CL has the RED level (0 thru 8).
;	CH has the GREEN level (0 thru 8).
;	DL has the BLUE level (0 thru 8).
;	DS:SI --> colour level table.
;
;Now, get the BLUE component of the dither pattern.
;
	xor	bx,bx			;make sure BH is clear
	mov	bl,dl			;now BX has index for BLUE level
	add	bl,bl			;it's a word lengthed table
	mov	dx,[bx+si]
	shl	dx,2
	or	ax,dx
;
;Now, get the GREEN component of the dither pattern (we need to SHL 1 the
;colour level because GREEN is in the 2's bit of the palette).
;
	mov	bl,ch			;now BX has index for GREEN level
	add	bl,bl			;it's a word lengthed table
	mov	dx,[bx+si]		;get the GREEN mask into DX
	shl	dx,1			;but shift it into the GREEN position
	or	ax,dx			;now AX has INTENSITY, BLUE & GREEN
;
;Similarly, obtain the RED component of the dither.  SHL by 2 this time since
;RED is in the 4's bit of the palette.
;
	mov	bl,cl			;now BX has index for RED level
	add	bl,bl			;it's a word lengthed table
	mov	dx,[bx+si]		;get the RED mask into DX
	or	ax,dx			;now AX has the completed dither pattern
	pop	bx			;now BH has the flag
					;	0 if we used a 2x2 dither
					;	0ffh if we used a 4x1 dither
;
;It is quite possible that the dither pattern generated is really a solid
;brush.  This is true if all of the nibbles in the dither are equal to the
;solid colour which is currently located at es:[di-3].	Since solid brushes
;are MUCH faster than dither brushes, it behooves us to check this here.
;
	cmp	ax,es:[di-3]		;get solid colour from brush
	jne	CD4ExpandDither 	;yes, go finish creating it
	mov	byte ptr es:[di-1],1	;set pure solid brush flag
	jmp	short CD4Exit		;and we're done
;
CD4ExpandDither:
;
;make the nibbles in ax into byte indexes
;taking care to adjust to point to top of dac
; if index is greater than 7

;	cmp	LocalColourFormat,4
	assumes	ds,nothing
	je	is16
	mov	cl,4
	inc	bh
	jz	nibblesok
	ror	ax,cl
nibblesok:
	mov	dl,ah
	mov	ah,al
	and	al,0fh
	shr	ah,cl	
	cmp	ah,7
	jbe	ahok
	or	ah,0f0h
ahok:
	cmp	al,7
	jbe	alok
	or	al,0f0h
alok:
	mov	dh,dl
	mov	cl,4
	and	dl,0fh
	shr	dh,cl	
	cmp	dh,7
	jbe	dhok
	or	dh,0f0h
dhok:
	cmp	dl,7
	jbe	dlok
	or	dl,0f0h
dlok:
	stosw
	mov	ax,dx
	stosw
	jmp	short CD4Exit
is16:
;
;We now have either a 2x2 or 4 x 1 dither pattern in AX.
;We want to expand it into a 4x2 dither pattern.
;
	inc	bh			;was it a 4x1 dither?
	jz	CD4Expand4x1		;yes, go do it that way
;
public	CD4Expand2x2
CD4Expand2x2:
	ror	ax,4			;
	stosw				;store a 4 x 2 pattern
	xchg	al,ah			;
	stosw				;
	jmp	short CD4Exit		;
;
CD4Expand4x1:
	mov	dx,ax			;copy pattern into DX
	xchg	dh,dl			;now DX:AX has 4x2 dither pattern
	stosw				;put completed dither into brush
	mov	ax,dx			;
	stosw				;
;
CD4Exit:
	pop	di			;restore start address of dither pattern
	retf				;that's it
cEnd		<nogen>
sEnd	Plane4Seg
;
;














subttl		Colour Dithering Algorithm for 8 Bits Per Pixel
page +
createSeg	_PLANE8,Plane8Seg,word,public,CODE
sBegin		Plane8Seg
assumes 	cs,Plane8Seg
;assumes 	ds, nothing
;assumes         es, nothing
;assumes         ss, nothing


;
;The following algorithm is supplied courtesy of Presentation Manager.
;
;	We will duplicate a 2 pel by 2 pel square to make our dithered brush.
;Thus we seemingly have 4 times as many shades of red, of green and of
;blue.	This gives 64*256 = 16K simultaneous colors.
;
;The method is very similar to the way MapColour8 works.  However, we start
;with the assumption that we have 14 bits in which to represent our colour
;instead of only 8.  We utilize these 14 bits per pixel as 5 bits RED,
;5 bits GREEN, and 4 bits BLUE.
;
;Now we spread this out evenly over the 4 pixels in the dither pattern.
;This means dividing by four and painting each pixel accordingly.
;We can do this because we actually have hardware shades at those values.
;Additionally we must keep track of the remainder of the division and increment
;by one the intensity of that many pels.
;
;We will follow this order in setting the pixels:
;
;     ---------    ---------	---------    ---------	   ---------
;     |   |   |    | 1 |   |	| 1 |	|    | 1 | 3 |	   | 1 | 3 |
;     |   |   |    |   |   |	|   |	|    |	 |   |	   |   |   |
;     ---------    ---------	---------    ---------	   ---------
;     |   |   |    |   |   |	|   | 2 |    |	 | 2 |	   | 4 | 2 |
;     |   |   |    |   |   |	|   |	|    |	 |   |	   |   |   |
;     ---------    ---------	---------    ---------	   ---------
;
;But we'll put the GREENS in backwards to prevent "holes" in the pattern:
;
;     ---------    ---------	---------    ---------	   ---------
;     |   |   |    |   |   |	|   | G |    |	 | G |	   | G | G |
;     |   |   |    |   |   |	|   |	|    |	 |   |	   |   |   |
;     ---------    ---------	---------    ---------	   ---------
;     |   |   |    | G |   |	| G |	|    | G | G |	   | G | G |
;     |   |   |    |   |   |	|   |	|    |	 |   |	   |   |   |
;     ---------    ---------	---------    ---------	   ---------
;
;Thus if there are 3 green and 1 red, or vice versa, there won't be any
;"holes" in the pattern.  Hopefully this will give a more uniform dither,
;but it is likely that this effect will be hard to see.
;
;Another important question:  How many (dithered) colors do we now have?
;In the palette we divide the BLUE into 4 intervals giving 4 dividers
;and 3 intervals:
;
;  |-----------------------|-----------------------|-----------------------|
;  0			  55h			  AAh			  FFh
;
;We have two addtional bits of color information because of the 2x2=4
;pel dithered pattern.	You might think that we now have 2^(2+2)=16 dividers
;giving 15 intervals and that the size of each interval is 256/15.
;
;  |---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
;  0		  40h		  80h		  C0h		  FFh
;
;Wrong!  Our extra bits serve only to break up the existing intervals.
;Think of it physically, with the different dithered combos we get.
;So we lose a little information at the high end.  The picture looks like:
;
;  |-----|-----|-----|-----|-----|-----|-----|-----|-----|-----|-----|-----|
;  0			  55h			  AAh			  FFh
;
;So we have 2^(2+2) - 3 = 13 dividers giving 12 BLUE intervals.
;Therefore, the size of each interval is 256/12.
;
;For RED and GREEN there were 7 intervals, so now we have 7*4 = 28 intervals.
;The size of each interval is 256/28.
;
;
;
;
;We will set the intensities of each of the 4 pixels in the dither in the
;following registers:
;
;	CL = pixel 1
;	CH = pixel 2
;	DL = pixel 3
;	DH = pixel 4
;
;First, compute the BLUE portion of the dither:
;


cProc	Compute256Indices, <NEAR, PUBLIC>,<si>
cBegin
jcxz	comp256_exit
comp256_loop:
	lods	word ptr ss:[si]
	cmp	ah,8
	jb	comp256_loop2          ;jb
	and	ah,7
	add	ah,0f8h
	mov	ss:[si-1],ah
;
comp256_loop2:
	loop	comp256_loop
;
comp256_exit:
cEnd


cProc	ComputeSymmetry, <NEAR, PUBLIC>
cBegin
	sub	ax, ax
	mov	ch, dl			;now: BL: red, CL: green, CH: blue
	cmp	bl, ch			;is red greater of equal blue?
	jnc	CheckPlane2		;if so, don't transpose R and B
	xchg	bl, ch			;transpose R and B
CheckPlane2:
	rcl	ax, 1			;put carry flag into LSB of AX
	cmp	cl, ch			;is green greater or equal blue?
	jnc	CheckPlane3
	xchg	cl, ch
CheckPlane3:
	rcl	ax, 1
	cmp	bl, cl			;is red greater or equal green?
	jnc	ComputeSymmetryDone
	xchg	bl, cl                  ; my change
ComputeSymmetryDone:
	rcl	ax, 1
cEnd


cProc	ComputeSubSpace, <NEAR, PUBLIC>
cBegin
	mov	si, CodeOFFSET SubDivPlanes
	push	bp
        push    es
        push    ax
        mov     ax, _TEXT
        mov     es, ax
        pop     ax
CSSMainLoop:
	sub	di, di			;BL: red, CH: blue, CL: green
	mov	bp, 3
CSSLoop:
	sub	ax, ax
	mov	al, bl
	sub	ax, word ptr es:[si]
	imul	word ptr es:[si][6]
	inc	si
	inc	si
	xchg	bl, cl
	xchg	cl, ch
	add	di, ax
	dec	bp
	jnz	CSSLoop
	inc	bh
	add	si, 6
	or	di, di
	js	CSSMainLoop
	mov	al, bh
	dec	ax
        pop     es
	pop	bp
cEnd


cProc	ComputeTransform, <NEAR, PUBLIC>
cBegin
        push    es
        push    ax
        mov     ax, _TEXT
        mov     es, ax
        pop     ax
	xchg	bx, bp			;SS:BP->RGB,CS:SI->Xform,SS:BX->locals
	sub	di, di			;DI: index.
	mov	cx, 3
CTMoveOriginLoop:
	lods	byte ptr es:[si]
	sub	[bp][di], ax
	inc	di
	inc	di
	loop	CTMoveOriginLoop

	push	bx			;save offset to local variables
	mov	cx, 3
CTMainLoop:
	push	cx
	sub	di, di
	sub	bx, bx
	mov	cx, 3
CTXformLoop:
	lods	byte ptr es:[si]
	imul	byte ptr [bp][di]
	inc	di
	inc	di
	add	bx, ax
	loop	CTXformLoop

	pop	cx
	shr	di, 1
	sub	di, cx
	shl	di, 1
	mov	[bp][di][6], bx
	loop	CTMainLoop

	pop	bx
	add	bp, 6
	xchg	bx, bp
        pop     es
cEnd


cProc   ComputePColor, <NEAR, PUBLIC>, <si>
cBegin
        push    es
        push    ax
        mov     ax, _TEXT
        mov     es, ax
        pop     ax
	mov	ch, al
CPCMainLoop:
	lods	word ptr ss:[si]
	mov	al, ah
        xlatb     es:[bx]
	shr	al, 1
	sbb	dl, dl
	shr	al, 1
	sbb	dh, dh
	shr	al, 1
	sbb	ah, ah
	push	ax
	mov	al, ch
	shr	al, 1
	jnc	CPCNoSwap_10
	xchg	dl, dh
CPCNoSwap_10:
	shr	al, 1
	jnc	CPCNoSwap_20
	xchg	dh, ah
CPCNoSwap_20:
	shr	al, 1
	jnc	CPCNoSwap_30
	xchg	dl, ah
CPCNoSwap_30:
	shr	ah, 1
	pop	ax
	rcl	al, 1
	shr	dh, 1
	rcl	al, 1
	shr	dl, 1
	rcl	al, 1
	mov	ss:[si][-1], al
	dec	cl
	jnz	CPCMainLoop
        pop     es
cEnd


cProc   MakeColorCntTable, <NEAR, PUBLIC>
cBegin
        push    es
        push    ax
        mov     ax, _TEXT
        mov     es, ax
        pop     ax
	sub	dx, dx
	xchg	bp, bx
	mov	ax, PATTERNSIZE
	sub	ax, ss:[di][0]
	sub	ax, ss:[di][2]
	sub	ax, ss:[di][4]
	mov	ah, al
	lods	byte ptr es:[si]
	jz	MCTNoBaseCount
	xchg	al, ah
	mov	[bp], ax
	inc	dx
	inc	bp
	inc	bp
MCTNoBaseCount:
	mov	cx, 3
MCTCopyLoop:
	mov	ah, ss:[di]
	inc	di
	inc	di
	lods	byte ptr es:[si]
	or	ah, ah
	jz	MCTBottomOfLoop
	xchg	al, ah
	mov	[bp], ax
	inc	bp
	inc	bp
	inc	dx
MCTBottomOfLoop:
	loop	MCTCopyLoop

	mov	ax, dx
	shl	dx, 1
	sub	bp, dx
	xchg	bp, bx
        pop     es
cEnd


cProc   SortColorCntTable, <NEAR, PUBLIC>
cBegin
        push    es
        push    ax
        mov     ax, _TEXT
        mov     es, ax
        pop     ax
	cmp	cl, 1
	jbe	SCTExit
	push	bp
	mov	ax, cx
	shl	ax, 1
	sub	sp, ax
	mov	bp, sp
	push	ax
	mov	dh, cl
	mov	di, bx
SCTOuterLoop:
	push	cx
	push	si
	sub	bx, bx
	mov	cl, dh
	mov	dl, -1
SCTInnerLoop:
	lods	word ptr ss:[si]
	mov	al, ah
	xchg	bx, di
	xlatb	es:[bx]
	xchg	bx, di
	cmp	al, dl
	ja	SCTNextIteration
	mov	dl, al
	mov	bh, bl
SCTNextIteration:
	inc	bx
	loop	SCTInnerLoop

	pop	si
	mov	bl, bh
	sub	bh, bh
	shl	bx, 1
	mov	ax, ss:[bx][si]
	mov	[bp], ax
	inc	bx
	inc	bp
	inc	bp
	mov	byte ptr ss:[si][bx], 07h
	pop	cx
	loop	SCTOuterLoop

	mov	cl, dh
	pop	dx
	sub	bp, dx
	xchg	si, bp
	mov	di, bp
SCTCopyLoop:
	lods	word ptr ss:[si]
	mov	[bp], ax
	inc	bp
	inc	bp
	loop	SCTCopyLoop

	add	sp, dx
	pop	bp
	mov	si, di
SCTExit:
        pop     es

cEnd


cProc	MakeDitherBitmap, <NEAR, PUBLIC>, <di>
	parmW	nNumberOfColors

	localW	nOldColorCount
	localW	iLoop
cBegin
        push    es
        push    ax
        mov     ax, _TEXT
        mov     es, ax
        pop     ax
	sub	ax, ax
	mov	nOldColorCount, ax
MDBMainLoop:
	mov	iLoop, 8
	push	di
	push	dx
	push	bx
	mov	ax, nOldColorCount
	add	al, ss:[si]
;	.errnz	ccCount
	mov	nOldColorCount, ax
	mov	ch, al			;CH: value to compare with
	inc	si

MDBOuterLoop:
	xchg	dx, bp			;SS:BP-->pattern bit mask
	mov	ah, [bp]		;get the previous pattern into AH
	mov	cl, 8			;a byte has 8 bits

MDBInnerPatternLoop_10: 		;compute next bit mask in AL
	cmp	es:[bx], ch		;if CY make that bit a 1
	rcl	al, 1
	inc	bx
	dec	cl
	jnz	MDBInnerPatternLoop_10

	mov	[bp], al		;save new bitmask
	inc	bp
	xor	al, ah			;exclude bits from previous mask
	mov	ah, al
	mov	al, ss:[si]		;get color index in AL
	mov	cl, 8

MDBInnerPatternLoop_20:
	shl	ah, 1
	jnc	MDBInnerPatternLoop_30
	mov	ss:[di], al

MDBInnerPatternLoop_30:
	inc	di
	dec	cl
	jnz	MDBInnerPatternLoop_20

	xchg	dx, bp			;can access local variables again
	dec	iLoop
	jnz	MDBOuterLoop

	inc	si			;SS:SI-->next color index count
	pop	bx
	pop	dx
	pop	di
	dec	nNumberOfColors
	jnz	MDBMainLoop
        pop     es
cEnd

cProc	Write4PBrush, <NEAR, PUBLIC>
cBegin

	; write the color portion of the brush
         push   di
         mov     cx,SIZE_PATTERN*SIZE_PATTERN ;this is the loop counter
writeout:
         mov   al, byte ptr ss:[si]
         inc    si
         shiftl al, 4
         add    al, byte ptr ss:[si]
         inc    si
         mov   byte ptr es:[di], al
         inc    di
         loop   writeout
         pop    di
cEnd





cProc	WritePBrush, <NEAR, PUBLIC>
cBegin

	; write the color portion of the brush
         push   di
         mov    cx,SIZE_PATTERN*SIZE_PATTERN ;this is the loop counter
         rep    movs byte ptr es:[di], byte ptr ss:[si]
         pop    di
cEnd




;*********************************Public*Routine*******************************
;This routine contains the main procedure body for color dithering.
;
;On entry:  ES:DI-->output object
;******************************************************************************

cProc   ColourDither8,<FAR,PUBLIC>
	localW	nColors
	localV	wMappedColors, 15
	localV	BitMask, 8
	localV	BrushPixels, 8
	localV	TempPatternBitmap, 64
	localV	wRGB,4
	localB	nSymmetryIndex
        localB  nPixelSize
cBegin
;
        push    es
        mov     nPixelSize, dh
        xor     cx, cx
	mov	cl,bh			;save the GREEN in CH
        xor     bh, bh
        xor     dh, dh
	cCall	ComputeSymmetry 	;make R >= G >= B
	mov	nSymmetryIndex,al
	mov	byte ptr [wRGB], bl	;save this for possible color dithering
	mov	word ptr [wRGB][1], cx	;later on BL: red, CL: green, CH: blue
	sub	ax, ax			;need to initialize a few local
	mov	word ptr BitMask[0], ax ; variables to zero
	mov	word ptr BitMask[2], ax
	mov	word ptr BitMask[4], ax
	mov	word ptr BitMask[6], ax
	mov	bl, byte ptr [wRGB]	;fetch RGB.  They were computed in
	mov	cx, word ptr [wRGB][1]	;rgb_to_ipc; no need to do it again
	sub	bh, bh
        push    di 
	cCall	ComputeSubSpace 	;compute which subspace to use
	shiftl	ax, 4
	.errnz	(size Transformation)-16
	mov	si, ax
	add	si, CodeOFFSET TransformTable
	mov	al, bl
	shr	al, 1
	adc	al, ah
	shr	al, 1
	mov	word ptr wMappedColors[0], ax
	mov	al, cl
	shr	al, 1
	adc	al, ah
	shr	al, 1
	mov	word ptr wMappedColors[2], ax
	mov	al, ch
	shr	al, 1
	adc	al, ah
	shr	al, 1
	mov	word ptr wMappedColors[4], ax
	lea	bx, wMappedColors
	cCall	ComputeTransform	;on ret. CS:SI-->xCOrigin and
	mov	di, bx			;  SS:BX-->transformed colors
	lea	bx, BrushPixels 	;SS:BX-->where to put color cnt. struc.
	cCall	MakeColorCntTable
	mov	nColors, ax
	mov	si, bx			;SS:SI-->color cnt struc.
	mov	bx, CodeOFFSET PColorMap
	mov	cx, ax			;CX: number of colors to Xform
        xor     ax,ax
	mov	al, [nSymmetryIndex]	;AL: operation to perform
	cCall	ComputePColor		;on ret.: P colors in clr. cnt. struc.
	mov	cx, nColors
	mov	bx, CodeOFFSET PColorIntensities
	cCall	SortColorCntTable
	mov	cx,nColors		; convert to 256 color indices
        mov     al, nPixelSize
        cmp     al, 08
        jne     OverIndex
	cCall	Compute256Indices
OverIndex:
        lea     di, TempPatternBitmap   ;SS:DI-->output obj., SS:SI--> clr.c.
	lea	dx, BitMask		;SS:DX-->previous pattern bitmask
	mov	bx, CodeOFFSET DitherPatternTable
	arg	nColors 		;CS:BX-->pattern generation table
	cCall	MakeDitherBitmap	;go do the magic.  SS:DI-->tmp bmp
        mov	si, di			;SS:SI-->tmp pattern bitmap (8x8 bytes)
        pop	di			;ES:DI-->output object
        pop    es
        mov     al, nPixelSize
        cmp     al, 08
        jne     FourBppBrush
	cCall	WritePBrush		;convert to ?GA format
        jmp     Ditherend
FourBppBrush:
        cCall   Write4PBrush
Ditherend:
cEnd
sEnd    Plane8Seg
end


