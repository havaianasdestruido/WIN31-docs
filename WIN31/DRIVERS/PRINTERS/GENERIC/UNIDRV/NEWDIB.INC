;; newdib.inc   constants and structures.

STANDARD        equ     0h
HALFTONE        equ     010h
FINEGRID        equ     020h
PHOTOGRX        equ     030h
RANDOM          equ     040h

PICK_ONE        equ     0h
AND_MODE        equ     001h
OR_MODE         equ     002h

SRCCOPY_H       equ     00CCh
SRCAND_H        equ     0088h
SRCPAINT_H      equ     00EEh

TAGCONFIG  STRUC
   Seed            dd      0 ; double word
   LineBufSiz      dw      0 ;
   LineBufcSiz     dw      0 ;
   SumBufSiz       dw      0 ;
   DestLen         dw      0 ;
   SrcLen          dw      0 ;
   CountTableSiz   dw      0 ;
   CountTableSiz2  dw      0 ;
   CountTableSiz3  dw      0 ;
   DestXE          dw      0 ;
   SrcXE           dw      0 ;
   greenOffset     dw      0 ;
   blueOffset      dw      0 ;
   wRop            dw      0 ;
       ; near  pointers to bytes
   pColorMap       dw      0 ;
   pRedMap         dw      0 ;
   pGreenMap       dw      0 ;
   pBlueMap        dw      0 ;
   pHalfTone       dw      0 ;
   pLineBufc       dw      0 ;
   InBufCompressSL dw      0 ;
   pCountTable     dw      0 ;
   pCountTable2    dw      0 ;
   pCountTable3    dw      0 ;
       ; near  pointers to words
   pSumBuf         dw      0 ;
       ; bytes  and buffers
   DestHeadroom    db      0 ;
   DestLegroom     db      0 ;
   biBitCount      db      0 ;
   nPlanes         db      0 ;
   TransferMode    db      0 ;
   EndBytes        db   6 dup   (0) ;
   MaskBytes       db   4 dup   (0) ;
TAGCONFIG  ENDS

