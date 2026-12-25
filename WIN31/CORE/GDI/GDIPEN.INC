;/*     GDIPEN.INC


;       Line Style definitions used by GDI support routines

LS_SOLID        equ     0
LS_DASHED       equ     1
LS_DOTTED       equ     2
LS_DOTDASHED    equ     3
LS_DASHDOTDOT   equ     4
LS_NOLINE       equ     5
LS_INSIDEFRAME  equ	6

MaxLineStyle    equ     LS_INSIDEFRAME


        if      0
*/
/*      Line Style definitions used by GDI support routines written in C */

#define LS_SOLID        0
#define LS_DASHED       1
#define LS_DOTTED       2
#define LS_DOTDASHED    3
#define LS_DASHDOTDOT   4
#define LS_NOLINE       5
#define	LS_INSIDEFRAME	6
#define	MaxLineStyle    LS_INSIDEFRAME
/*
        endif


;       Logical Pen Structure

LogPen          struc                                                       ;*/ typedef struct {              /*
  lopnStyle     dw      0               ;(solid, hollow, dashed..)          ;*/ unsigned short int lopnStyle; /*
  lopnWidth     dw      0               ;This is really a point type        ;*/ PTTYPE             lopnWidth; /*
                dw      0
  lopnColor     dd      0                                                   ;*/ unsigned long  int lopnColor; /*
LogPen          ends                                                        ;*/ } LOGPEN;                     /*

                errnz   <(SIZE PTTYPE) -4>



ilPenBLK        struc                                                       ;*/ typedef     struct  {        /*
                db      SIZE ilObjHead dup (?)                              ;*/ ILOBJHEAD     ilPenHead;     /*
  ilPenOverhead db      SIZE LogPen dup (?)                                 ;*/ LOGPEN        ilPenOverhead; /*
ilPenBLK        ends                                                        ;*/ } ILPENBLK;                  /*



ipPenBLK        struc                                                       ;*/ typedef     struct  {              /*
                  db    SIZE ipObjHead dup (?)                              ;*/ IPOBJHEAD          ADummy;         /*
  ipPenDevice     dd    ?                                                   ;*/ unsigned long int  ipPenDevice;    /*
  ipWidthPixelsX  dw    ?                                                   ;*/ short int          ipWidthPixelsX; /*
  ipWidthPixelsY  dw    ?                                                   ;*/ short int          ipWidthPixelsY; /*
  ipPenOverhead   db    ?                                                   ;*/ Byte               ipPenOverhead;  /*
ipPenBLK        ends                                                        ;*/ } IPPENBLK;                        /*

;*/
