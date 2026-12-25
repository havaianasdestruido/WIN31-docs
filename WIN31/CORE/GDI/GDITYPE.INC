;/*     GDITYPE.INC
;       basic types used by gdi

createSeg _DATA,Data,word,public,DATA,DGROUP
defgrp DGROUP,Data

createSeg _TEXT,Code,word,public,CODE,IGROUP

createSeg _GPFIX0,GPFIX0,WORD,PUBLIC,CODE,IGROUP      ; GP fault trapping
createSeg _GPFIX, GPFIX, WORD,PUBLIC,CODE,IGROUP
createSeg _GPFIX1,GPFIX1,WORD,PUBLIC,CODE,IGROUP

defgrp IGROUP,Code

ifndef DEBUG 
include igdi.inc
endif

MAXINT  equ     7fffh
MININT  equ     8000h

        if      0
*/
#define Byte    BYTE
#define Word    WORD

#define MAXINT  0x7fff
#define MININT  0x8000
/*
        endif


PTTYPE          struc                                                       ;*/ typedef     struct {        /*
  xcoord        dw      0               ;x coordinate of point  : INTEGER;  ;*/ short int xcoord;           /*
  ycoord        dw      0               ;y coordinate of point  : INTEGER;  ;*/ short int ycoord;           /*
PTTYPE          ends                                                        ;*/ } PTTYPE;                   /*
                                                                            ;*/ typedef PTTYPE *PPOINT;     /*
                                                                            ;*/ typedef PTTYPE FAR *LPPOINT;/*
        if      0
*/
#define POINT   PTTYPE
/*
        endif


BOXTYPE         struc                                                       ;*/ typedef     struct {        /*
  min           db      SIZE pttype dup (?)     ;x,y starting coord : PTTYPE;*/ PTTYPE min;                 /*
  ext           db      SIZE pttype dup (?)     ;x,y extents        : PTTYPE;*/ PTTYPE ext;                 /*
BOXTYPE         ends                                                        ;*/ } BOXTYPE;                  /*

RECT            struc                                                       ;*/ typedef struct {            /*
  left          dw      0                                                   ;*/ short int left,             /*
  top           dw      0                                                   ;*/           top,              /*
  right         dw      0                                                   ;*/           right,            /*
  bottom        dw      0                                                   ;*/           bottom;           /*
RECT            ends                                                        ;*/ } RECT;                     /*
                                                                            ;*/ typedef RECT  *PRECT;       /*
                                                                            ;*/ typedef RECT  FAR * LPRECT; /*

POLY struc                                                       	;*/ typedef struct {            /*
	polySize	dw 0						;*/    INTEGER polySize;	/*
	polyPoints	dw 0						;*/    POINT   polyPoints[1];	/*
POLY ends								;*/} POLY;			/*
									;*/typedef POLY	    *PPOLY;	/*
									;*/typedef POLY FAR *LPPOLY;	/*

ObjMetaList	struc							;*/ typedef struct {		/*
  omlCount	dw	?	; number of metafiles in list		;*/ WORD	omlCount;	/*
  omlMetaDC	dw	?	; array of metaDC handles		;*/ HANDLE	omlMetaDC[1];	/*
ObjMetaList	ends							;*/ } OBJMETALIST;		/*

;!!! in win3, the object header was changed to accomodate the MetaList.
;!!! this resulted in problems with recording METACREATEREGION records
;!!! in metafiles which used the win2 object header.  to keep patches in 
;!!! the metafile code alive, all additions to this structure need to be
;!!! appended, as opposed to inserted.

ilObjHead       struc
                dw      ?           ; pointer to next obj in chain
  ilObjType     dw      ?           ; defines type of object
  ilObjCount    dd      ?           ; the count of the object
  ilObjMetaList dw      ?           ; handle to the list of metafile

ifdef   DEBUG
  ilObjSelCount dw      ?           ; the #DCs object is selected into
  ilObjTask     dw      ?           ; the owner task of object
endif;  DEBUG

ilObjHead       ends

; private structure for Lock/UnlockTempBuffer
TBUFARRAY struc
hTBuf   dw      ?       ; global discardable memory handle
TBufSize  dd      ?       ; current size of memory block
TBufInUse dw      ?       ; non-zero if block in use
TBUFARRAY ends

; constants used by Temp. Buffer manager (Lock/UnlockTempBuffer)
TBUF_NUMBUFTYPES        equ     1
TBUF_INCREMENT  equ     (SIZE TBUFARRAY)
TBUF_POINTS     equ     (0*TBUF_INCREMENT)

TBUFERR_INUSE   equ     1       ; requested buffer in use by another function
TBUFERR_NOMEM   equ     2       ; not enough memory to satisfy request

        if      0
*/

/* private structure for Lock/UnlockTempBuffer */
struct TBUFARRAY {
        WORD    hTBuf; /* global discardable memory handle */
        DWORD   TBufSize; /* current size of memory block */
        WORD    TBufInUse; /* non-zero if block in use */
};

/* constants used by Temp. Buffer manager (Lock/UnlockTempBuffer) */
#define TBUF_NUMBUFTYPES        1
#define TBUF_INCREMENT  sizeof(struct TBUFARRAY)
#define TBUF_POINTS     (0*TBUF_INCREMENT)

#define TBUFERR_INUSE   1   /* requested buffer in use by another function */
#define TBUFERR_NOMEM   2   /* not enough memory to satisfy request */

LPSTR NEAR PASCAL LockTempBuffer(WORD wBufType,DWORD dwSize);
LPSTR FAR PASCAL farLockTempBuffer(WORD wBufType,DWORD dwSize);
void FAR PASCAL farUnlockTempBuffer(WORD wBufType);
void NEAR PASCAL UnlockTempBuffer(WORD wBufType);

typedef     struct {
        unsigned short int nextinchain;
        short int          ilObjType;
        long  int          ilObjCount;
        HANDLE             ilObjMetaList;

#ifdef  DEBUG
        short int          ilObjSelCount;
        short int          ilObjTask;
#endif

}       ILOBJHEAD;

/*
        endif

ipObjHead       struc                                                       ;*/ typedef     struct {           /*
                dw      ?           ; pointer to next obj in chain          ;*/ unsigned short int nextinchain;/*
ipObjHead       ends                                                        ;*/ } IPOBJHEAD;                   /*

;*/
