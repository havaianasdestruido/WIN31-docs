
;/*	GDIBRUSH.INC

;	Brush styles defined by GDI

BS_SOLID	equ	0
BS_HOLLOW	equ	1
BS_HATCHED	equ	2
BS_PATTERN	equ	3
BS_INDEXED	equ	4
BS_DIBPATTERN	equ	5

MaxBrushStyle	equ	5



;	Hatched Brush hatching styles defined by GDI

HS_HORIZONTAL	equ	0		;Horizontal		-----
HS_VERTICAL	equ	1		;Vertical		|||||
HS_FDIAGONAL	equ	2		;Foreward Diagonal	\\\\\
HS_BDIAGONAL	equ	3		;Backward Diagonal	/////
HS_CROSS	equ	4		;Cross			+++++
HS_DIAGCROSS	equ	5		;Diagonal Cross 	XXXXX

MaxHatchStyle	equ	5


	if	0
*/
/*	Brush Style definitions used by GDI support routines written in C */

#define BS_SOLID	0
#define BS_HOLLOW	1
#define BS_HATCHED	2
#define BS_PATTERN	3
#define BS_INDEXED	4
#define	BS_DIBPATTERN	5

#define MaxBrushStyle	5



/*	Hatch Style definitions used by GDI support routines written in C */

#define HS_HORIZONTAL	0			/* ----- */
#define HS_VERTICAL	1			/* ||||| */
#define HS_FDIAGONAL	2			/* \\\\\ */
#define HS_BDIAGONAL	3			/* ///// */
#define HS_CROSS	4			/* +++++ */
#define HS_DIAGCROSS	5			/* xxxxx */

#define MaxHatchStyle	5
/*
	endif



;	Logical Brush Structure

LogBrush	struc							    ;*/ typedef struct {		    /*
  lbStyle	dw	0		;Style of logical BRUSH 	    ;*/ unsigned short int lbStyle;	    /*
  lbColor	dd	0		;RGB color			    ;*/ unsigned long  int lbColor;	    /*
  lbHatch	dw	0		;Hatching style 		    ;*/ unsigned short int lbHatch;	    /*
LogBrush	ends							    ;*/ } LOGBRUSH;			    /*
									    ;*/ typedef LOGBRUSH FAR *LPLOGBRUSH;   /*

lbPattern	equ	lbColor 	;Pointer to physical pattern




ilBrushBLK	 struc							    ;*/ typedef     struct  {		    /*
		   db	SIZE ilObjHead dup (?)				    ;*/ ILOBJHEAD	   ilBrushHead;     /*
  ilBrushOverhead  db	SIZE LogBrush dup (?)				    ;*/ LOGBRUSH	   ilBrushOverhead; /*
  ilBrushBkColor   dd	0		;Bk color for hatched brushes	    ;*/ unsigned long  int ilBrushBkColor;  /*
  ilBrushhBitmap   dw	0		;Handle to original bitmap if	    ;*/ unsigned short int ilBrushhBitmap;  /*
ilBrushBLK	  ends			;  patterned brush		    ;*/ } ILBRUSHBLK;			    /*



ipBrushBLK	  struc 						    ;*/ typedef     struct  {		    /*
		  db	SIZE ipObjHead dup (?)				    ;*/ IPOBJHEAD	   Dummy;	    /*
  ipBrushDevice   dd	?						    ;*/ unsigned long  int ipBrushDevice;   /*
  ipBrushBkColor  dd	?		;Phys bk color if hatched	    ;*/ unsigned long  int ipBrushBkColor;  /*
  ipBrushOrg      dd    ?               ;brush origin                       ;*/ unsigned long  int ipBrushOrg;      /*
  ipBrushUnrel    dw    ?               ;flag for indicating unrealiztaion  ;*/ int                ipBrushUnrel;    /*
  ipBrushOverhead db    ?                                                   ;*/ Byte               ipBrushOverhead; /*
ipBrushBLK	  ends							    ;*/ } IPBRUSHBLK;			    /*


;*/
