;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: DEBUG.INC                                                       ;
;                                                                        ;
;------------------------------------------------------------------------;
; 06/07/91 - Bitblt stackvars structure modified - MAD                   ;
; 06/14/91 - Stretchblt stack variables added    - MDA                   ;
; 09/26/91 - trace entry stuff - JGL                                     ;
; 01/02/92 - Stretchblt stack variables removed  - MAD                   ;
;------------------------------------------------------------------------;

trace_entries	equ		0
cursor_trace    equ     0
new_bblt        equ     1
new_scanlines   equ     1
new_output      equ     1
pass_color_brush equ    0
;
palette_support equ     1
;
no_hard_inc     equ     1
protected_code  equ     1
pass_cpu_mode   equ     1
reset_io_traps  equ     1
copy_asciiz     equ     1
check_for_brush equ     1
;
techar_charwdth  equ     "A"     
techar_bitblt    equ     "B"     
techar_colorinfo equ     "C"     
techar_control   equ     "c"     
techar_dibs      equ     "D"     
techar_dibtodev  equ     "d"     
techar_enable    equ     "E"     
techar_disable   equ     "Q"     
techar_inquire   equ     "I"     
techar_enumobj   equ     "e"     
techar_fborder   equ     "F"     
techar_scanlr    equ     "f"     
techar_movecur   equ     "M"     
techar_output    equ     "O"     
techar_pixel     equ     "P"     
techar_setpal    equ     "p"     
techar_robject   equ     "R"     
techar_scanline  equ     "s"     
techar_strblt    equ     "S"     
techar_extextout equ     "T"     
techar_upcolors  equ     "U"     
techar_setxlate  equ     "X"     
techar_getxlate  equ     "x"     
techar_setcur    equ     "Z"     
techar_savescrn  equ     "m"     
techar_getresid  equ     "G"     
techar_exit      equ     "."     

SET_CODE        equ     0
GET_CODE        equ     1

SRC_DATA        equ     1
DEST_DATA       equ     2
SRC_IS_RLE      equ     4
DEST_IS_RLE     equ     8
DOWNLOAD        equ     10h
UPLOAD          equ     20h
BIT4RLE         equ     40h

DEST_NOT_MONO   equ     20h
SRC_NOT_MONO    equ     10h
BRUSH_MONO      equ     2
BRUSH_HATCHED   equ     3
GSPBrushBits    equ     0eh
GSPColorPattern equ     8
GSPHatched      equ     6
GSPMono         equ     4
GSPHollow       equ     2
OPTIMAL_CNT     equ     0c000h

DISTANCE_TO_IMAGESZ     equ     20

SZIMGTOCLRIMPT  equ     16

DIBStkVars      struc
        ScanSize                dw      0
        NumScans                dw      0
        NumScansThisSeg         dw      0
        ExtraBytesThisSeg       dw      0
        ScansPerSeg             dw      0
        FillPerSeg              dw      0
        HostAddr                dd      0
        HostAddrEnd             dd      0
        BackWards               dw      0
        GSPAddr                 dd      0
DIBStkVars      ends

BBltStkVars     struc
        BBScanSize              dw      0
        BBTotalScans            dw      0
        BBScansSent             dw      0
        BBScansPerSeg           dw      0
        BBHostAddr              dd      0
        BBx                     dw      0
        BBy                     dw      0
        BBGSPAddr               dd      0
        BBExpandSize            dw      0               
        BBBackWards             dw      0
        BBSwizzle               dw      0
        BBPsize                 dw      0
        BBHostPitch             dw      0
        BBSegIndex              dw      0
BBltStkVars     ends
