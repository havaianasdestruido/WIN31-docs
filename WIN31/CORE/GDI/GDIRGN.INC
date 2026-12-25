;/*	GDIRGN.INC

createSeg   _RGNDATA,RGNDATA,PARA,PUBLIC,RGNDATA

SCAN		struc							;*/  typedef struct {     /*
  scnPntCnt	dw	?		;Scan point count		;*/  INTEGER scnPntCnt;   /*
  scnPntTop	dw	?		;Top of scan			;*/  INTEGER scnPntTop;   /*
  scnPntBottom	dw	?		;Bottom of scan 		;*/  INTEGER scnPntBottom;/*
  scnPntsX	dw	2 dup (?)	;Start of points in scan	;*/  INTEGER scnPntsX[2]; /*
  scnPtCntToo	dw	?		;=scnPntCnt (for UP travel)	;*/  INTEGER scnPtCntToo; /*
SCAN		ends							;*/  } SCAN;		  /*

RGN		struc							;*/  typedef struct {     /*
  rgnHead	db	SIZE ilObjHead dup (?)				;*/  ILOBJHEAD rgnHead;   /*
  rgnSize	dw	?		;Size in bytes			;*/  INTEGER rgnSize;     /*
  rgnSCnt	dw	?		;# scanlines. 0=empty, 1=rect	;*/  INTEGER rgnSCnt;     /*
					; =BBox or has one scan list
  rgnMaxScan	dw	?		;the size of the biggest scan	;*/  INTEGER rgnMaxScan;  /*
  rgnBBox	db	SIZE RECT dup (?)				;*/  RECT rgnBBox;        /*
  rgnScnList	db	SIZE SCAN dup (?)				;*/  SCAN rgnScnList[1];  /*
RGN		ends							;*/  }RGN;		  /*

									;*/  extern _segment rgn_data; /*
									;*/  typedef INTEGER _based(rgn_data) *BPINT; /*
									;*/  typedef RECT    _based(rgn_data) *BPRECT; /*
									;*/  typedef RGN     _based(rgn_data) *BPRGN; /*

RGNSTATE	struc							;*/  typedef struct {      /*
  rgsHRgn	dw	?		;Handle to region to be walked	;*/  HRGN   rgsHRgn;       /*
  rgsFlags	dw	?		;Direction of region walk	;*/  WORD   rgsFlags;	   /*
  rgsInterRect	db  SIZE RECT dup (?)	;rectangle to intersect with	;*/  RECT   rgsInterRect;  /*
  rgsRetRect	db  SIZE RECT dup (?)	;resultant rectangle		;*/  RECT   rgsRetRect;    /*
ifdef	N386
  rgsScan	dd	?		;current scan being done	;*/  DWORD rgsScan;	 /*
  rgsXInterval	dd	?		;point offset in current scan	;*/  DWORD rgsXInterval; /*
else									;*/  } RGNSTATE;	 /*
  rgsScan	dw	2 dup(?)	;current scan being done	;*/typedef RGNSTATE *PRGNSTATE;	/*
  rgsXInterval	dw	2 dup(?)	;point offset in current scan
endif
RGNSTATE	ends

DOINTERSECTION	equ	256
STARTWALK	equ	128
WALKUP		equ	0
WALKDOWN	equ	2
WALKLEFT	equ	0
WALKRIGHT	equ	1                                                                          	

NULLREGION	equ	1
SIMPLEREGION	equ	2
COMPLEXREGION	equ	3
NULLRGNSIZE	equ	(SIZE RGN) - (SIZE SCAN)
RECTRGNSIZE	equ	(SIZE RGN)


RGN_AND 	equ	1		;CombineRgn style arguments
RGN_OR		equ	2
RGN_XOR 	equ	3
RGN_DIFF	equ	4
RGN_COPY	equ	5


;GDI region segment addressing macros

dsEQdgp	macro
	push	dgroup
	pop	ds
	assumes ds,data
	endm

stupds	macro	reg,sreg		;;Setup segment register
ifnb	<reg>
;	mov	reg,RGNDATA		;;Use reg for speed
	mov	reg,DGROUP		;;Use single segment for checking
	ifnb	<sreg>
		mov	sreg,reg
		assumes sreg,nothing
	else
		mov	ds,reg
		assumes ds,nothing
	endif
else
;	push	RGNDATA			;;Use stack for size or no avail reg
	push	DGROUP			;;Use single segment for checking
	ifnb	<sreg>
		pop	sreg
		assumes sreg,nothing
	else
		pop	ds
		assumes ds,nothing
	endif
endif
	endm


svupds	macro	reg,sreg
ifnb	<sreg>				;;Save current value
	push	sreg
else
	push	ds
endif
	stupds	reg,sreg
	endm

rstrds	macro	sreg			;;Restore segment register
ifnb	<sreg>
	pop	sreg
else
	pop	ds
endif
	endm

	if	0
*/

#define LMHtoBP(hRgn)	(*(rgn_data:>((BPRGN _based(void) *)hRgn)))

#define	DOINTERSECTION	256
#define	STARTWALK	128
#define WALKUP		0
#define WALKDOWN	2
#define WALKLEFT	0
#define WALKRIGHT	1

#define ERROR		0
#define NULLREGION	1
#define SIMPLEREGION	2
#define COMPLEXREGION	3
#define NULLRGNSIZE	sizeof(RGN)-sizeof(SCAN)
#define RECTRGNSIZE	sizeof(RGN)


#define RGN_AND		1		/* CombineRgn style arguments	*/
#define RGN_OR		2
#define RGN_XOR		3
#define RGN_DIFF	4
#define RGN_COPY	5

/*

	endif


;*/
