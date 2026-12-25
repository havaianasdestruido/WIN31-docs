;/*		GDIMETA.INC

;		Constants for GDI metafile functions

; NOTE for people adding new MAGIC numbers. The high byte of the magic number
; is the number of words of parameter that the API takes, the low byte is 
; related to the ordinal number of the API. Look into the default: case of
; PlayMetafileRecord in META.C
;
; -amitc- 10/16/91.

METAVERSION			equ	0300h	;supports DIBS
METAVERSION100			equ	0100h	;device dependendent BM
METAFILEFAILURE 		equ	1
MEMORYMETAFILE			equ	1
DISKMETAFILE			equ	2

METASETBKCOLOR			equ	0201h
METASETBKMODE			equ	0102h
METASETMAPMODE			equ	0103h
METASETROP2			equ	0104h
METASETRELABS			equ	0105h
METASETPOLYFILLMODE		equ	0106h
METASETSTRETCHBLTMODE		equ	0107h
METASETTEXTCHAREXTRA		equ	0108h
METASETTEXTCOLOR		equ	0209h
METASETTEXTJUSTIFICATION	equ	020ah

METASETWINDOWORG		equ	020bh
METASETWINDOWEXT		equ	020ch
METASETVIEWPORTORG		equ	020dh
METASETVIEWPORTEXT		equ	020eh
METAOFFSETWINDOWORG		equ	020fh

; METASCALEWINDOWEXT was defined as 400h in Windows 3.0. This was a bug, in
; META.C we use the low byte of the MAGICNUMBER to get an ordinal number for
; the API and 0 is an invalid ordinal number. The value should be 410h and 
; that is what we are going to use in 3.1. Note: This is not going to cause
; any problem for 3.0 metafiles, because, in 3.0 you would GP fault in trying
; to record this API in a metafile (this bug was fixed by RonG in 7/90).
;
; -amitc- 10/16/91.

METASCALEWINDOWEXT		equ	0410h
METAOFFSETVIEWPORTORG		equ	0211h
METASCALEVIEWPORTEXT		equ	0412h
METALINETO			equ	0213h
METAMOVETO			equ	0214h

METAEXCLUDECLIPRECT		equ	0415h
METAINTERSECTCLIPRECT		equ	0416h
METAARC 			equ	0817h
METAELLIPSE			equ	0418h
METAFLOODFILL			equ	0419h
METAPIE 			equ	081ah
METARECTANGLE			equ	041bh
METAROUNDRECT			equ	061ch
METAPATBLT			equ	061dh
METASAVEDC			equ	001eh

METASETPIXEL			equ	041fh
METAOFFSETCLIPRGN		equ	0220h
METATEXTOUT			equ	0521h
METABITBLT			equ	0922h
METASTRETCHBLT			equ	0b23h
METAPOLYGON			equ	0324h
METAPOLYLINE			equ	0325h
METAESCAPE			equ	0626h
METARESTOREDC			equ	0127h
METAFILLREGION			equ	0228h

METAFRAMEREGION			equ	0529h
METAINVERTREGION		equ	012ah
METAPAINTREGION 		equ	012bh
METASELECTCLIPREGION		equ	012ch
METASELECTOBJECT		equ	012dh

METASETTEXTALIGN		equ	012eh
METADRAWTEXT			equ	062fh
METACHORD			equ	0830h
METASETMAPPERFLAGS		equ	0231h
METAEXTTEXTOUT                  equ     0a32h	; changed 9/16/87 from 732

METASETDIBTODEV			equ	0d33h
METASELECTPALETTE		equ	0234h
METAREALIZEPALETTE		equ	0035h
METAANIMATEPALETTE		equ	0436h
METASETPALENTRIES		equ	0037h
METAPOLYPOLYGON			equ	0538h
METARESIZEPALETTE		equ	0139h

; new records created for DIB metafiles 
METADIBBITBLT			equ	0940h
METADIBSTRETCHBLT		equ	0b41h
METADIBCREATEPATTERNBRUSH	equ	0142h

; new record for StretchDIBits
METASTRETCHDIB			equ	0f43h

; new record for extended flood fill
METAEXTFLOODFILL		equ	0548h

; new print control functions	10/23/90  LinS
METARESETDC			equ	014Ch
METASTARTDOC			equ	014Dh
METASTARTPAGE			equ	004Fh
METAENDPAGE			equ	0050h
METAABORTDOC			equ	0052h
METAENDDOC			equ	005Eh

METADELETEOBJECT 		equ	01f0h

METACREATEPALETTE 		equ	00f7h
METACREATEBRUSH 		equ	00f8h
METACREATEPATTERNBRUSH		equ	01f9h
METACREATEPENINDIRECT		equ	02fah
METACREATEFONTINDIRECT		equ	02fbh
METACREATEBRUSHINDIRECT 	equ	02fch
METACREATEBITMAPINDIRECT	equ	02fdh
METACREATEBITMAP		equ	06feh
METACREATEREGION		equ	06ffh


DATASIZE			equ	100
HANDLETABLESIZE 		equ	10


METAVECTORTABLESIZE		equ	84



;	?TMFMacro is the macro that the other metafile macros invoke
;	for the conditions they need
;
;	Usage:
;		?TMFMacro x,mi,tv,cj,exitlabel,alt
;	Where
;		x	is the name of the DC parameter (usually hDC)
;		mi	is the metafile index (so called magic number)
;		tv	is the DC type test value
;		cj	is the conditional jump to skip the metafile call
;		exitlabel is the place to jump to if we aren't supposed to return
;		alt	if non-blank, then fall through if x is an OBJ_METADC

?TMFMacro	macro	x, mi, tv, cj, exitlabel, alt
	local	bs

	mov	bx, x
	LMHtoP	bx
	cmp	byte ptr ilObjType[bx], low(tv)
	cj	bs

	ifnb	<alt>
	SAVE	<bx>
	endif
	mov	ax, mi
	cCall	CheckMetaFile,<ax>

	ifnb	<alt>
	cmp	byte ptr ilObjType[bx], low(OBJ_METADC)
	je	bs
	endif

	ifnb	<exitlabel>
	jmp	exitlabel
	endif

bs:
	endm
	
; Make sure we can use LOW(OBJ_XXX) safely in macros...

errnz	high(OBJ_DC)-high(OBJ_METADC)

;	MetaFile? is the macro for testing for ...

TMetaFile?	macro	x, mi, exitlabel
	?TMFMacro	x, mi, OBJ_METADC, jl, exitlabel
	endm

;	RealMetaFile? is the macro for testing for ...

TRealMetaFile?	macro	x, mi, exitlabel
	?TMFMacro	x, mi, OBJ_METAFILE, jne, exitlabel
	endm

;       AltMetaFile? is the macro for testing for ...
TAltMetaFile?	macro	x, mi, exitlabel
	?TMFMacro	x, mi, OBJ_METADC, jl, exitlabel, alt
	endm

	if	0
*/
#define     METAVERSION     0x0300   
#define	    METAVERSION100  0x0100	     
#define     METAFILEFAILURE 1

#define     READ	0
#define     WRITE	1
#define     READ_WRITE	2

#define     MEMORYMETAFILE	    1
#define     DISKMETAFILE	    2

#define     METASETBKCOLOR		    0x0201
#define     METASETBKMODE		    0x0102
#define     METASETMAPMODE		    0x0103
#define     METASETROP2 		    0x0104
#define     METASETRELABS		    0x0105
#define     METASETPOLYFILLMODE 	    0x0106
#define     METASETSTRETCHBLTMODE	    0x0107
#define     METASETTEXTCHAREXTRA	    0x0108
#define     METASETTEXTCOLOR		    0x0209
#define     METASETTEXTJUSTIFICATION	    0x020a

#define     METASETWINDOWORG		    0x020b
#define     METASETWINDOWEXT		    0x020c
#define     METASETVIEWPORTORG		    0x020d
#define     METASETVIEWPORTEXT		    0x020e
#define     METAOFFSETWINDOWORG 	    0x020f
#define     METASCALEWINDOWEXT		    0x0410
#define     METAOFFSETVIEWPORTORG	    0x0211
#define     METASCALEVIEWPORTEXT	    0x0412
#define     METALINETO			    0x0213
#define     METAMOVETO			    0x0214

#define     METAEXCLUDECLIPRECT 	    0x0415
#define     METAINTERSECTCLIPRECT	    0x0416
#define     METAARC			    0x0817
#define     METAELLIPSE 		    0x0418
#define     METAFLOODFILL		    0x0419
#define     METAPIE			    0x081a
#define     METARECTANGLE		    0x041b
#define     METAROUNDRECT		    0x061c
#define     METAPATBLT			    0x061d
#define     METASAVEDC			    0x001e

#define     METASETPIXEL		    0x041f
#define     METAOFFSETCLIPRGN		    0x0220
#define     METATEXTOUT 		    0x0521
#define     METABITBLT			    0x0922
#define     METASTRETCHBLT		    0x0b23
#define     METAPOLYGON 		    0x0324
#define     METAPOLYLINE		    0x0325
#define     METAESCAPE			    0x0626
#define     METARESTOREDC		    0x0127
#define     METAFILLREGION		    0x0228

#define	    METAFRAMEREGION		    0x0529
#define     METAINVERTREGION		    0x012a
#define     METAPAINTREGION		    0x012b
#define     METASELECTCLIPREGION	    0x012c
#define     METASELECTOBJECT		    0x012d
#define     METASETTEXTALIGN		    0x012e
#define     METADRAWTEXT		    0x062f
#define     METACHORD			    0x0830
#define     METASETMAPPERFLAGS		    0x0231
					/* changed 9/16/87 from 732 */
#define     METAEXTTEXTOUT                  0x0a32 

#define	    METASETDIBTODEV		    0x0d33
#define	    METASELECTPALETTE		    0x0234
#define	    METAREALIZEPALETTE		    0x0035
#define	    METAANIMATEPALETTE		    0x0436
#define	    METASETPALENTRIES		    0x0037
#define     METAPOLYPOLYGON		    0x0538
#define	    METARESIZEPALETTE		    0x0139

/* new records created for DIB metafiles */
#define	    METADIBBITBLT		    0x0940
#define	    METADIBSTRETCHBLT		    0x0b41
#define	    METADIBCREATEPATTERNBRUSH	    0x0142

/* new record for extended flood fill */
#define	    METAEXTFLOODFILL		    0x0548

/* new record for StretchDIBits */
#define	    METASTRETCHDIB		    0x0f43

// new print control functions	 10/23/90  LinS
#define     METARESETDC 		    0x0149
#define     METASTARTDOC		    0x0150
#define     METASTARTPAGE		    0x0051
#define     METAENDPAGE 		    0x0052
#define     METAENDDOC			    0x0053
#define     METAABORTDOC		    0x0054

#define	    METADELETEOBJECT		    0x01f0

#define	    METACREATEPALETTE	 	    0x00f7
#define     METACREATEBRUSH		    0x00f8
#define     METACREATEPATTERNBRUSH	    0x01f9
#define     METACREATEPENINDIRECT	    0x02fa
#define     METACREATEFONTINDIRECT	    0x02fb
#define     METACREATEBRUSHINDIRECT	    0x02fc
#define     METACREATEBITMAPINDIRECT	    0x02fd
#define     METACREATEBITMAP		    0x06fe
#define     METACREATEREGION		    0x06ff

#define     ETO_DELTA			    0x0001

#define     METAEXITCODE		    0x00	/* arbitrary value */






// This macros will test for both real metafile DC and regular DC's which need
// to be metafiled for banding purpose
#define ISMETAFILE(x)	(RealObjType(((DCTYPE *)(*(HANDLE *)(x)))->SayWhatBro.ilObjType) >= OBJ_METADC)

// This macros only test for real metafile DC
#define ISREALMETAFILE(x)   (RealObjType(((DCTYPE *)(*(HANDLE *)(x)))->SayWhatBro.ilObjType) == OBJ_METAFILE)

#define DATASIZE	    100L
#define HANDLETABLESIZE     10

#define METAVECTORTABLESIZE 84

	/* max chunk to read/write from a file */
#define MAXFILECHUNK	((unsigned)63*(unsigned)1024)

/*
	endif
;*/
