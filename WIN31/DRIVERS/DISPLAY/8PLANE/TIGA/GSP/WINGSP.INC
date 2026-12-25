;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains definitions and data types used by the 340       ;
;                                                                        ;
;  Updated: 11/18/91 - BLK_FUNCMOVE - JGL                                ;
;------------------------------------------------------------------------;

TRUECOLOR .set  0
GSP_34010 .set  0
GSP_34020 .set  1

;  Bit positions for hardware present flags
HP10      .set  0
HP20      .set  1
HPLBC     .set  2
HPVRAM    .set  3
        
;  Bits 0 of flags indicates transparent mode
B_TRANS   .set  0

;  Bits 1-3 inclusive of flags are the brush type
B_SOLID   .set  0               
B_HOLLOW  .set  1               
B_MONO    .set  2               
B_HATCH   .set  3               
B_COLOR   .set  4              

;  Bit 4 Src bitmap pixel size 0=mono, 1=oem
B_SRCBM   .set  4

;  Bit 5 Dst bitmap pixel size 0=mono, 1=oem
B_DSTBM   .set  5

;------------------------------------------------------------------------;
;  Constants                                                             ;
;------------------------------------------------------------------------;
FONTMAX .set    8               ;must be sizeof(extern *font[])
HDRSIZE .set    20              ;sizeof font header   

;------------------------------------------------------------------------;
;  Font Header (internal format)                                         ;
;------------------------------------------------------------------------;
First    .set    0                      ;First char defined 
Last     .set    010h                   ;Last char defined
Default  .set    020h                   ;Default character
Break    .set    030h
Width    .set    040h                   ;Font width (0 if proportional)
Height   .set    050h                   ;Font height
Pitch    .set    060h                   ;Font pitch in bits (mult of 16)
Data     .set    070h                   ;address of data table
NextGlyph .set   090h                   ;next glyph insertion offset
; Next entry is the 'NEW' offset width table. It contains
; (cLast-Cfirst+1) entries:
OwTbl    .set    0A0h                   ;array of ow entries

;------------------------------------------------------------------------;
;  Font "Offset/Width" table (internal format)                           ;
;------------------------------------------------------------------------;
;  The entry size is defined to be 128 bits (a power of 2) for indexing
owWIDE    .set    0      ;width of character
owTALL    .set    010h   ;height of trans char (no whitespace)
owYADJ    .set    020h   ;Ascending white space line count 
owDWSPACE .set    030h   ;Descending white space line count
owOOFFSET .set    040h   ;bit address of data (for opaque strblts)
owTOFFSET .set    060h   ;bit address of data (for transparent strblts)


BLK_FUNCMOVE    .set 04h ;Call block function on move
