    page    ,132
; common.asm - this module contains all assembly helper routines.

    .286     ; this code uses shr ax, 3
    .xlist
    include  cmacros.inc
    .list
    include  newdib.inc

createSeg _DIMAPS,DIMapSeg,word,public,CODE
sBegin  DIMapSeg
    assumes  cs,DIMapSeg
    assumes  ds, nothing
    assumes  es, nothing

; -------------------* StretchScanLine *----------------------
;   reads one DIB scanLine and writes DestXE + filler bytes to LineBuffer.
;   One byte in LineBuffer represents one Dest pixel.  Regardless
;   of the nPlanes or biBitCount.
;   Interprets lpCountTable as indicating the
;   # of Dest Pixels on this line affected
;   affected by one Src Pixel.
;   assume lpTgt and pConfig  occupy the same segment
; 
;   for biBitCount != 24, ColorMap is already formatted for
;   3 bit rgb or 8 bit gray scale.
;   
;   for biBitCount == 24, ColorMap is three 8 bit intensity arrays
;   one for each color if nPlanes = 1  or ColorMap is one array
;   containing only one bit of information: ON or OFF.
; 
;   note: every pixel in every src byte is processed!
;   no special cases to handle.
; -------------------------------------------------------------
cProc   StretchScanLine, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD   lpTgt       ; points to LineBuffer
    parmD   lpSrc       ; DIB scanline  or  SpanBuffer
    parmW   pConfig     ; offset to Configuration Structure

    ;   nWriteCnt is SrcLen if biBitCount < 8,
    ;   else nWriteCnt is CountTableSiz.


    localW  <vSrcLen, vCountTableSiz>
    localW  <RedMap, GreenMap, BlueMap, CountTable, ColorMap>
            ; offsets to various buffers
    localB  <vbiBitCount, vnPlanes>

cBegin
    lds  si, lpSrc
    les  di, lpTgt
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  ax, ES:[bx + pCountTable]  ; ax holds address of CountTable
    mov  CountTable, ax ; local var 'CountTable' has its address
    mov  ax, ES:[bx + CountTableSiz]  ; ax holds CountTableSiz
    mov  vCountTableSiz, ax 
    mov  ax, ES:[bx + pColorMap]  ; ax holds address of ColorMap
    mov  ColorMap, ax   ; the local variable ColorMap holds its address
    mov  ax, ES:[bx + SrcLen]  ; ax holds SrcLen
    mov  vSrcLen, ax
    mov  al, ES:[bx + biBitCount]  ; al holds biBitCount
    mov  vbiBitCount, al
    mov  bl, ES:[bx + nPlanes]  ; bl holds nPlanes
    mov  vnPlanes, bl


    mov  al, vbiBitCount
    cmp  al, 1
    je   StrBC01
    cmp  al, 4
    jne  StrNoMatch01
    jmp  StrBC04
StrNoMatch01:
    cmp  al, 8
    jne  StrNoMatch02
    jmp  StrBC08
StrNoMatch02:   ;  assume  vbiBitCount == 24
    mov  al, vnPlanes
    cmp  al, 1
    jne  StrNoMatch03
    jmp  StrBC24_NP1    ; nPlanes == 1
StrNoMatch03:   ;  assume  vbiBitCount == 24
    jmp  StrBC24_NP3    ; assume nPlanes == 3

StrBC01:
    mov  cx, vSrcLen
StrFor01a:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  dl, al  ; reserve al for stosb
        push cx
        mov  cx, 8      ; for(j = 0 ; j < 8 ; j++)
StrFor01b:  shl dx, 1   ; high order bit in al drifts into dh.
            and dh, 1   ; dh  is either 0 or 1, an index to ColorMap
            mov  bx, ColorMap
            add bl, dh  ; bx points to desired element in ColorMap
            adc bh, 0   ; want to just say add bx, dh
            mov al, ES:[bx] ; Load ColorMap value into al
            push  cx    ; save inner for loop count
            mov  bx, CountTable
            mov  cl, ES:[bx]    ; load cx with CountTable value
            inc  CountTable
            rep  stosb   ; save al to lpTgt  cx times.
            pop  cx
        loop    StrFor01b
        pop  cx
    loop    StrFor01a      ; end  for(i = 0 ; i < SrcLen ; i++)
    jmp     StrCleanUp


StrBC04:
    mov  cx, vSrcLen
StrFor04a:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  dl, al  ; reserve al for stosb
        push cx
        mov  cx, 2      ; for(j = 0 ; j < 2 ; j++)
StrFor04b:
            mov bx, cx  ; must use cl to hold shift count
            mov cl, 4
            shl dx, cl   ; high order nibble in al drifts into dh.
            mov cx, bx  ; ch is cleared
            and dh, 0fh   ; dh  is a 4 bit value, an index to ColorMap
            mov  bx, ColorMap
            add bl, dh  ; bx points to desired element in ColorMap
            adc bh, 0   ; want to just say add bx, dh
            mov al, ES:[bx] ; Load ColorMap value into al
            push  cx    ; save inner for loop count
            mov  bx, CountTable
            mov  cl, ES:[bx]    ; load cx with CountTable value
            inc  CountTable
            rep  stosb   ; save al to lpTgt  cx times.
            pop  cx
            loop    StrFor04b
        pop  cx
    loop    StrFor04a      ; end  for(i = 0 ; i < SrcLen ; i++)
    jmp     StrCleanUp


; no shifting so dx is not used at all.
; we leave the source byte in al and tranlate it immediately
; to rgb color or 8 bit gray scale.

StrBC08:
    mov  cx, vSrcLen
    mov  dx, CountTable
    xor  ah, ah     ; for future add  ax
StrFor08a:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap
        add bx, ax  ; bx points to desired element in ColorMap
        mov al, ES:[bx] ; Load ColorMap value into al
        push  cx    ; save inner for loop count
        xor  ch, ch ; clear upper byte since CountTable only fills low byte
        mov  bx, dx     ;  load bx with pointer to CountTable value.
        mov  cl, ES:[bx]    ; load cx with CountTable value
        inc  dx         ; next CountTable entry
        rep  stosb   ; save al to lpTgt  cx times.
        pop  cx
    loop    StrFor08a      ; end  for(i = 0 ; i < SrcLen ; i++)
    jmp     StrCleanUp



;  add up red , green, blue contributions to total intensity.
;  the intensity is an 8 bit value accumulated in ah.
;  we first translate the intensities obtained from the dib
;  using  gamma correction and color weighting.
;  a lookup table for each color is used to reduce repetitive calculations.
;  note - note: the 3 bytes in a 24 bit DIB represent the intensities
;  of BLUE - GREEN - RED  respectively.  not the usual order of RGB.

StrBC24_NP1:    ; biBitCount = 24, nPlanes = 1
    xor  ah, ah
    xor  dh, dh
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, ES:[bx + pGreenMap]  ; bx holds address of GreenMap
    mov  GreenMap, bx   ; the local variable GreenMap holds its address
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, ES:[bx + pBlueMap]  ; bx holds address of BlueMap
    mov  BlueMap, bx   ; the local variable BlueMap holds its address
    mov  cx, vCountTableSiz
StrFor24a:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  bx, BlueMap  
        add bx, ax  ; bx points to desired element in blueMap
        mov dl, ES:[bx] ; Load BlueMap value into dl
        lodsb   ; al = *lpSrc++
        mov  bx, GreenMap  
        add bx, ax  ; bx points to desired element in greenMap
        add dl, ES:[bx] ; add GreenMap value into red value already in dl
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap  ; this is actually RedMap
        add bx, ax  ; bx points to desired element in redMap
        add dl, ES:[bx] ; add redMap value into value already in dl
        mov al, dl  ; prepare for transmission to lpTgt.
        push  cx    ; save inner for loop count
        xor  ch, ch
        mov  bx, CountTable
        mov  cl, ES:[bx]    ; load cx with CountTable value
        inc  CountTable
        rep  stosb   ; save al to lpTgt  cx times.
        pop  cx
    loop    StrFor24a      ; end  for(i = 0 ; i < SrcLen ; i++)
    jmp     StrCleanUp



StrBC24_NP3:    ; biBitCount = 24, nPlanes = 3
    xor  ah, ah
    xor  dh, dh
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, ES:[bx + pGreenMap]  ; bx holds address of GreenMap
    mov  GreenMap, bx   ; the local variable GreenMap holds its address
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, ES:[bx + pBlueMap]  ; bx holds address of BlueMap
    mov  BlueMap, bx   ; the local variable BlueMap holds its address
    mov  cx, vCountTableSiz
StrFor24b:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap  ; ColorMap is array of 1 bit rgb values
        add bx, ax  ; bx points to desired element in ColorMap
        mov dl, ES:[bx] ; Load ColorMap value into dl
        ror dl, 1
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap  ; ColorMap is array of 3 bit rgb values
        add bx, ax  ; bx points to desired element in ColorMap
        or  dl, ES:[bx] ; Load ColorMap value into dl
        ror dl, 1
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap  ; ColorMap is array of 3 bit rgb values
        add bx, ax  ; bx points to desired element in ColorMap
        or  dl, ES:[bx] ; Load ColorMap value into dl
        rol dl, 2   ; result is bit 2 = blue, bit 1 = green , bit 0 = red.
        mov al, dl  ; prepare for transmission to lpTgt.
        push  cx    ; save inner for loop count
        xor  ch, ch     ; since CountTable does not initialize this.
        mov  bx, CountTable
        mov  cl, ES:[bx]    ; load cx with CountTable value
        inc  CountTable
        rep  stosb   ; save al to lpTgt  cx times.
        pop  cx
    loop    StrFor24b      ; end  for(i = 0 ; i < SrcLen ; i++)

StrCleanUp:
cEnd


; ---------------------* OneToOneScanLine *--------------------
; performs specialized case of StretchScanLine 
; where scaling is one to one.
; -------------------------------------------------------------

cProc   OneToOneScanLine, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD   lpTgt       ; points to LineBuffer
    parmD   lpSrc       ; DIB scanline  or  SpanBuffer
    parmW   pConfig     ; offset to Configuration Structure

    ;   nWriteCnt is SrcLen if biBitCount < 8,
    ;   else nWriteCnt is SrcXE


    localW  <vSrcXE, vSrcLen, RedMap, GreenMap, BlueMap, ColorMap>
            ; offsets to various buffers
    localB  <vbiBitCount, vnPlanes>

cBegin
    lds  si, lpSrc
    les  di, lpTgt
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  ax, ES:[bx + SrcXE]  ; ax holds SrcXE
    mov  vSrcXE, ax 
    mov  ax, ES:[bx + pColorMap]  ; ax holds address of ColorMap
    mov  ColorMap, ax   ; the local variable ColorMap holds its address
    mov  ax, ES:[bx + SrcLen]  ; ax holds SrcLen
    mov  vSrcLen, ax
    mov  al, ES:[bx + biBitCount]  ; al holds biBitCount
    mov  vbiBitCount, al
    mov  bl, ES:[bx + nPlanes]  ; bl holds nPlanes
    mov  vnPlanes, bl

    
    
    mov  al, vbiBitCount
    cmp  al, 1
    je   OTOBC01
    cmp  al, 4
    jne  OTONoMatch01
    jmp  OTOBC04
OTONoMatch01:
    cmp  al, 8
    jne  OTONoMatch02
    jmp  OTOBC08
OTONoMatch02:   ;  assume  vbiBitCount == 24
    mov  al, vnPlanes
    cmp  al, 1
    jne  OTONoMatch03
    jmp  OTOBC24_NP1    ; nPlanes == 1
OTONoMatch03:   ;  assume  vbiBitCount == 24
    jmp  OTOBC24_NP3    ; assume nPlanes == 3

OTOBC01:
    mov  cx, vSrcLen
OTOFor01a:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  dl, al  ; reserve al for stosb
        push cx
        mov  cx, 8      ; for(j = 0 ; j < 8 ; j++)
OTOFor01b:  shl dx, 1   ; high order bit in al drifts into dh.
            and dh, 1   ; dh  is either 0 or 1, an index to ColorMap
            mov  bx, ColorMap
            add bl, dh  ; bx points to desired element in ColorMap
            adc bh, 0   ; want to just say add bx, dh
            mov al, ES:[bx] ; Load ColorMap value into al
            stosb
        loop    OTOFor01b
        pop  cx
    loop    OTOFor01a      ; end  for(i = 0 ; i < SrcLen ; i++)
    jmp     OTOCleanUp


OTOBC04:
    mov  cx, vSrcLen
OTOFor04a:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  dl, al  ; reserve al for stosb
        push cx
        mov  cx, 2      ; for(j = 0 ; j < 2 ; j++)
OTOFor04b:
            mov bx, cx  ; must use cl to hold shift count
            mov cl, 4
            shl dx, cl   ; high order nibble in al drifts into dh.
            mov cx, bx  ; ch is cleared
            and dh, 0fh   ; dh  is a 4 bit value, an index to ColorMap
            mov  bx, ColorMap
            add bl, dh  ; bx points to desired element in ColorMap
            adc bh, 0   ; want to just say add bx, dh
            mov al, ES:[bx] ; Load ColorMap value into al
            stosb
            loop    OTOFor04b
        pop  cx
    loop    OTOFor04a      ; end  for(i = 0 ; i < SrcLen ; i++)
    jmp     OTOCleanUp


; no shifting so dx is not used at all.
; we leave the source byte in al and tranlate it immediately
; to rgb color or 8 bit gray scale.

OTOBC08:
    mov  cx, vSrcLen
    xor  ah, ah     ; for future add  ax
OTOFor08a:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap
        add bx, ax  ; bx points to desired element in ColorMap
        mov al, ES:[bx] ; Load ColorMap value into al
        stosb
    loop    OTOFor08a      ; end  for(i = 0 ; i < SrcLen ; i++)
    jmp     OTOCleanUp



;  add up red , green, blue contributions to total intensity.
;  the intensity is an 8 bit value accumulated in ah.
;  we first translate the intensities obtained from the dib
;  using  gamma correction and color weighting.
;  a lookup table for each color is used to reduce repetitive calculations.

OTOBC24_NP1:    ; biBitCount = 24, nPlanes = 1
    xor  ah, ah
    xor  dh, dh
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, ES:[bx + pGreenMap]  ; bx holds address of GreenMap
    mov  GreenMap, bx   ; the local variable GreenMap holds its address
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, ES:[bx + pBlueMap]  ; bx holds address of BlueMap
    mov  BlueMap, bx   ; the local variable BlueMap holds its address
    mov  cx, vSrcXE
OTOFor24a:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  bx, BlueMap  
        add bx, ax  ; bx points to desired element in blueMap
        mov dl, ES:[bx] ; Load blueMap value into dl
        lodsb   ; al = *lpSrc++
        mov  bx, GreenMap  
        add bx, ax  ; bx points to desired element in greenMap
        add dl, ES:[bx] ; add GreenMap value into red value already in dl
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap  ; this is actually RedMap
        add bx, ax  ; bx points to desired element in redMap
        add dl, ES:[bx] ; add redMap value into value already in dl
        mov al, dl  ; prepare for transmission to lpTgt.
        stosb
    loop    OTOFor24a      ; end  for(i = 0 ; i < SrcLen ; i++)
    jmp     OTOCleanUp



OTOBC24_NP3:    ; biBitCount = 24, nPlanes = 3
    xor  ah, ah
    xor  dh, dh
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, ES:[bx + pGreenMap]  ; bx holds address of GreenMap
    mov  GreenMap, bx   ; the local variable GreenMap holds its address
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, ES:[bx + pBlueMap]  ; bx holds address of BlueMap
    mov  BlueMap, bx   ; the local variable BlueMap holds its address
    mov  cx, vSrcXE
OTOFor24b:    ;  for(i = 0 ; i < pConfig->SrcLen ; i++)
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap  ; ColorMap is array of 1 bit rgb values
        add bx, ax  ; bx points to desired element in ColorMap
        mov dl, ES:[bx] ; Load ColorMap value into dl
        ror dl, 1
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap  ; ColorMap is array of 3 bit rgb values
        add bx, ax  ; bx points to desired element in ColorMap
        or  dl, ES:[bx] ; Load ColorMap value into dl
        ror dl, 1
        lodsb   ; al = *lpSrc++
        mov  bx, ColorMap  ; ColorMap is array of 3 bit rgb values
        add bx, ax  ; bx points to desired element in ColorMap
        or  dl, ES:[bx] ; Load ColorMap value into dl
        rol dl, 2
        mov al, dl  ; prepare for transmission to lpTgt.
        stosb
    loop    OTOFor24b      ; end  for(i = 0 ; i < SrcLen ; i++)

OTOCleanUp:
cEnd




; -------------------* CreateOnePlaneDest *----------------------
;   if DitherMode == STANDARD, uses only 8 bit value in LineBuffer
;   to determine whether corresponding bit in lpTgt should be
;   set or cleared.
;   if DitherMode == HALFTONE, compares 8 bit value in LineBuffer to
;   corresponding 8 bit value in HalfTone array to decide.
;   if DitherMode == RANDOM, it decides based on a random number.
; 
;   the number of bytes to write to lpTgt is DestLen
;   8 bytes are read from lpSrc for every byte written to lpTgt.
; 
;   assume lpSrc and pConfig  occupy the same segment
;   assume nPlanes = 1.
; 
;   note: every pixel in every dest byte is processed!
;   but the useless Headroom and Legroom bits are overwritten
;   with the original dest bits saved in EndBytes[].
; -------------------------------------------------------------
cProc   CreateOnePlaneDest, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD   <lpTgt, lpSrc>
    parmW   pConfig

    localW  <HalfToneArray, vDestLen, hiSeed, loSeed, ROPmode>
    localB  <vTransferMode, HeadByte, TailByte>

cBegin
    lds  si, lpSrc
    les  di, lpTgt
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  ax, DS:[bx + wRop]     ; move raster op to ax
    mov  ROPmode, ax
    mov  ax, DS:[bx + pHalfTone]  ; ax holds address of HalfToneArray
    mov  HalfToneArray, ax ;
    mov  al, DS:[bx + TransferMode]  ; al holds  TransferMode
    mov  vTransferMode, al ;
    mov  ax, DS:[bx + DestLen]  ; ax holds DestLen
    mov  vDestLen, ax ;

    ;  preserve EndBytes
    mov  ah, DS:[bx + MaskBytes]
    mov  al, DS:[bx + MaskBytes + 1]
    or   ah, ES:[di]        ; head byte of Dest ScanLine
    mov  bx, vDestLen;
    or   al, ES:[di+bx-1]   ; tail byte of Dest ScanLine
    mov  HeadByte, ah
    mov  TailByte, al

    mov  al, vTransferMode
    and  al, 0F0h            ; look only at high nibble
    cmp  al, HALFTONE
    jz   C3PDhalftone

    cmp  al, PHOTOGRX
    jz   C3PDgoPhotogrx

    cmp  al, RANDOM
    jnz  C3PDstandard
    jmp  C3PDrandom

C3PDgoPhotogrx:
    jmp   C3PDphotogrx

C3PDhalftone:           ; select ROPmode
    mov  ax, ROPmode
    cmp  ax, SRCPAINT_H
    jne  C3PDHguessAgain
    jmp  C3PDHSrcOr
C3PDHguessAgain:
    cmp  al, SRCAND_H
    jne  C3PDHgoSrcCopy
    jmp  C3PDHSrcAnd
C3PDHgoSrcCopy:
    jmp  C3PDHSrcCopy


C3PDstandard:           ; select ROPmode
    mov  ax, ROPmode
    cmp  ax, SRCPAINT_H
    jne  C3PDSguessAgain
    jmp  C3PDSSrcOr
C3PDSguessAgain:
    cmp  al, SRCAND_H
    jne  C3PDSgoSrcCopy
    jmp  C3PDSSrcAnd
C3PDSgoSrcCopy:
    jmp  C3PDSSrcCopy


    
C3PDHSrcCopy:
    ; accumulate only the high bit from 8 lpSrc bytes  into
    ; ah, then store it to lpTgt.
    mov   bx, HalfToneArray
    mov cx, vDestLen
C3PDfor03a:
        push  cx
        mov   cx, 8
C3PDfor04a:
            lodsb
            cmp al, DS:[bx] ;  compare intensity vs. threshold in HalfTone
            rcl ah, 1       ;  turn on pixel if al < halftone (CF set)
            inc bx          ;  next halfTone value
        loop  C3PDfor04a
        mov   al, ah
        not   al            ;  this inverts bits.
        stosb
        sub   bx, 8         ;  reset halftone array
        pop   cx
    loop  C3PDfor03a
    jmp  C3PDcleanUp

C3PDHSrcOr:
    ; accumulate only the high bit from 8 lpSrc bytes  into
    ; ah, then store it to lpTgt.
    mov   bx, HalfToneArray
    mov cx, vDestLen
C3PDfor03b:
        push  cx
        mov   cx, 8
C3PDfor04b:
            lodsb
            cmp al, DS:[bx] ;  compare intensity vs. threshold in HalfTone
            rcl ah, 1       ;  turn on pixel if al < halftone (CF set)
            inc bx          ;  next halfTone value
        loop  C3PDfor04b
        not   ah            ;  this inverts bits.
        or   es:[di], ah
        inc  di
        sub   bx, 8         ;  reset halftone array
        pop   cx
    loop  C3PDfor03b
    jmp  C3PDcleanUp

C3PDHSrcAnd:
    mov   bx, HalfToneArray
    mov cx, vDestLen
C3PDfor03c:
        push  cx
        mov   cx, 8
C3PDfor04c:
            lodsb
            cmp al, DS:[bx] ;  compare intensity vs. threshold in HalfTone
            rcl ah, 1       ;  turn on pixel if al < halftone (CF set)
            inc bx          ;  next halfTone value
        loop  C3PDfor04c
        not   ah            ;  this inverts bits.
        and   es:[di], ah
        inc  di
        sub   bx, 8         ;  reset halftone array
        pop   cx
    loop  C3PDfor03c
    jmp  C3PDcleanUp




    
C3PDphotogrx:                   ; only SrcCopy mode is availible
    mov cx, vDestLen            ; each byte in dest requires 8 src bytes
    xor ah, ah                  ; use as carry flag
C3PDfor03d:
        mov   dx, 8000h         ; set high bit in dh, this is our mask bit
                                ; also serves a loop counter to 8
                                ; and clear dl  which accumulates dest bits
C3PDfor04d:
            lodsb           ; convert this to a value from 0 to 32
            inc ax          ; ninth bit set if al == 0FFh
            shr ax, 3       ; divide by 8  results in value from 0 to 32
            mov   bx, HalfToneArray
                            ; this is a pointer to array of 33 one
                            ; byte bit fields.  each byte represents
                            ; one row from an 8 x 8 halftone pattern.
            add bx, ax      ; select byte of appropriate intensity.
            mov al, DS:[bx]
            and al, dh      ; al has only one bit turned on if any.
            or  dl, al      ; accumulate bits from al into dl    
            shr dh, 1       ;  move mask to next bit in halfTone grid
        jnz  C3PDfor04d     ;  if dl not zero, loop again
        mov   al, dl        ; store result in dl
        stosb
    loop  C3PDfor03d
    jmp  C3PDcleanUp




C3PDSSrcCopy:
    ; accumulate only the high bit from 8 lpSrc bytes  into
    ; ah, then store it to lpTgt.
    mov cx, vDestLen
C3PDfor01a:
        xchg  bx, cx    ; faster than push cx
        mov   cx, 8
C3PDfor02a:
            lodsb
            shl ax, 1       ;  move high order bit of al to low bit of ah
        loop  C3PDfor02a
        mov   al, ah
        stosb
        xchg  bx, cx    ; faster than pop cx
    loop  C3PDfor01a
    jmp  C3PDcleanUp

C3PDSSrcOr:
    ; accumulate only the high bit from 8 lpSrc bytes  into
    ; ah, then store it to lpTgt.
    mov cx, vDestLen
C3PDfor01b:
        xchg  bx, cx    ; faster than push cx
        mov   cx, 8
C3PDfor02b:
            lodsb
            shl ax, 1       ;  move high order bit of al to low bit of ah
        loop  C3PDfor02b
        or   es:[di], ah
        inc  di
        xchg  bx, cx    ; faster than pop cx
    loop  C3PDfor01b
    jmp  C3PDcleanUp

C3PDSSrcAnd:
    mov cx, vDestLen
C3PDfor01c:
        xchg  bx, cx    ; faster than push cx
        mov   cx, 8
C3PDfor02c:
            lodsb
            shl ax, 1       ;  move high order bit of al to low bit of ah
        loop  C3PDfor02c
        and   es:[di], ah
        inc  di
        xchg  bx, cx    ; faster than pop cx
    loop  C3PDfor01c
    jmp  C3PDcleanUp




    
C3PDrandom:
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  ax, WORD  PTR  DS:[bx + seed]  ; bx holds address of DWORD  seed
    mov  loSeed, ax ;
    mov  ax, WORD  PTR  DS:[bx + seed + 2]  
    mov  hiSeed, ax ;
    mov   bx, HalfToneArray  ;  DS:bx  points to HalfToneArray
    mov cx, vDestLen
C3PDfor05:
        push  cx
        push  si
        push  di
        mov   si, 0DCDh     ; 'A' -  see bRand routine in utils.asm
        mov   cx, 8
C3PDfor06:  ; initialize Halftone array with 8 random numbers
            ; obtain seed from local variables loSeed, hiSeed.
            ; save results after generating 8 numbers.
            push cx         ; save loop counter
            mov  ax, loSeed
            mov  cx, ax
            mul  si         ; now ax has low word and dx hiword of loSeed * A
            mov  di, dx     ; di has hiword(loSeed * A)
            inc  ax
            mov  loSeed, ax ; loSeed = loword(loSeed * A + 1)
            mov  ax, hiSeed
            mul  si         ; ax = loword(hiSeed * A)
            add  ax, cx
            add  ax, di
            mov  hiSeed, ax ; hiSeed = loword(hiSeed * A + hiword(loSeed * A)
                            ;           + loSeed)
            pop  cx
            or   ah, ah     ; is ah zero?  avoid this value.
            jz   tryAgain
            mov  DS:[bx], ah    ; load high byte into HalfToneArray
            inc  bx             ; advance to next byte in HalfToneArray
            jmp  continue01
tryAgain:
            inc  cx
continue01:
        loop   C3PDfor06
        sub   bx, 8         ;  reset halftone array
        pop   di
        pop   si
            
        mov   cx, 8         ; the rest is idential with halftone case.
C3PDfor07:
            lodsb
            cmp al, DS:[bx] ;  compare intensity vs. threshold in HalfTone
            rcl ah, 1       ;  turn on pixel if al < halftone (CF set)
            inc bx          ;  next halfTone value
        loop  C3PDfor07
        mov   al, ah
        not   al            ;  this inverts bits.
        stosb
        sub   bx, 8         ;  reset halftone array
        pop   cx
    loop  C3PDfor05

    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  ax, loSeed      ;
    mov  WORD  PTR  DS:[bx + seed], ax  ; save loSeed to Config struct
    mov  ax, hiSeed      ;
    mov  WORD  PTR  DS:[bx + seed + 2], ax  ; save hiSeed to Config struct
    jmp  C3PDcleanUp


C3PDcleanUp:
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  ah, DS:[bx + MaskBytes + 2]
    mov  al, DS:[bx + MaskBytes + 3]
    les  di, lpTgt          ; reload since stosb moved offset.
    or   ES:[di], ah        ; white out Headroom bits of head byte
    mov  bx, vDestLen       ; other bits are unaffected
    or   ES:[di+bx-1], al   ; white out Legroom bits of tail byte
    mov  ah, HeadByte
    mov  al, TailByte
    and  ES:[di], ah        ; restore original headroom bits to dest scanline
    and  ES:[di+bx-1], al   ; restore original legroom bits to dest scanline
cEnd


; -------------------* CreateThreePlaneDest *----------------------
;   DitherMode == STANDARD, uses the 3 bit value in LineBuffer
;   to determine whether corresponding bit in corresponding lpTgt 
;   plane should be set or cleared.
;   
;   DestLen is number of bytes to write to lpTgt
;   8 bytes are read from lpSrc for every RGB triple byte written.
; 
;   assume lpSrc and pConfig  occupy the same segment
;   assume nPlanes = 3.
; 
;   note: every pixel in every dest byte is processed!
;   but the useless Headroom and Legroom bits are overwritten
;   with the original dest bits saved in EndBytes[].
; -------------------------------------------------------------
cProc   CreateThreePlaneDest, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD   <lpTgt, lpSrc>
    parmW    pConfig

    localW  <redLine, greenLine, blueLine>  ;  points to start of first
            ;  written byte of the appropriate color.
    localW  <vgreenOffset, vblueOffset, pEndBytes, vDestLen>
    localW   <redByte, greenByte, blueByte>
            ;points to each dest byte in turn.

cBegin
    lds  si, lpSrc
    les  di, lpTgt
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, DS:[bx + greenOffset]  
    mov  vgreenOffset, bx ;
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, DS:[bx + blueOffset]  
    mov  vblueOffset, bx ;
    mov  redLine, di
    mov  redByte, di
    mov  ax, di
    add  ax, vgreenOffset  ; in reality, one arg must be a register.
    mov  greenLine, ax
    mov  greenByte, ax
    add  ax, vgreenOffset    ; just like adding blueOffset to di.
    mov  blueLine, ax
    mov  blueByte, ax
    mov  bx, pConfig    ; bx now holds offset to Config struct
    add  bx, EndBytes  ; bx holds address of EndBytes
    mov  pEndBytes, bx ;
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  bx, DS:[bx + DestLen]  ; bx holds address of DestLen
    mov  vDestLen, bx ;

    ; we have just initialized  redLine, redByte, green..., blue...,
    ; pEndBytes, vDestLen

    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  dh, DS:[bx + MaskBytes]    ; dh contains  firstByteMask
    mov  dl, DS:[bx + MaskBytes + 1]  ; dl contains  lastByteMask

    push  si
    push  di
    mov   si, pEndBytes
    mov   di, redLine
    mov   bx, vDestLen
    mov   al, ES:[di]     ; ax = redLine[0]
    or    al, dh
    mov   DS:[si], al     ; EndBytes[0] = ax
    mov   al, ES:[di+bx-1]     ; ax = redLine[DestLen -1]
    or    al, dl
    mov   DS:[si+1], al     ; EndBytes[0] = ax
    mov   di, greenLine
    mov   al, ES:[di]
    or    al, dh
    mov   DS:[si+2], al
    mov   al, ES:[di+bx-1]
    or    al, dl
    mov   DS:[si+3], al
    mov   di, blueLine
    mov   al, ES:[di]
    or    al, dh
    mov   DS:[si+4], al
    mov   al, ES:[di+bx-1]
    or    al, dl
    mov   DS:[si+5], al
    ;  just saved original scanline bytes into EndBytes
    pop   di
    pop   si
    mov  cx, vDestLen

    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  ax, DS:[bx + wRop]     ; move raster op to ax
    cmp  ax, SRCPAINT_H
    jne  C1PDguessAgain
    jmp  C1PDSrcOr
C1PDguessAgain:
    cmp  al, SRCAND_H
    jne  C1PDSrcCopy
    jmp  C1PDSrcAnd
C1PDSrcCopy:

C1PDfor01:
        push cx
        mov cx, 8
C1PDfor02:
            lodsb
            shr al, 1       ;  move blue bit of al to carry 
            rcl ah, 1       ;  move carry to low bit of ah  (blue byte)
            shr al, 1       ;  move green bit of al to carry 
            rcl dl, 1       ;  move carry to low bit of dl  (green byte)
            shr al, 1       ;  move red bit of al to carry 
            rcl dh, 1       ;  move carry to low bit of dh  (red byte)
        loop  C1PDfor02

        mov  bx, redByte
        mov  ES:[bx], dh    ; *redByte++ = dh
        inc  redByte

        mov  bx, greenByte
        mov  ES:[bx], dl    ; *greenByte++ = dl
        inc  greenByte

        mov  bx, blueByte
        mov  ES:[bx], ah    ; *blueByte++ = ah
        inc  blueByte

        pop  cx
    loop  C1PDfor01
    jmp   C1PDEndBytes

C1PDSrcAnd:
C1PDfor03:
        push cx
        mov cx, 8
C1PDfor04:
            lodsb
            shr al, 1       ;  move blue bit of al to carry 
            rcl ah, 1       ;  move carry to low bit of ah  (blue byte)
            shr al, 1       ;  move green bit of al to carry 
            rcl dl, 1       ;  move carry to low bit of dl  (green byte)
            shr al, 1       ;  move red bit of al to carry 
            rcl dh, 1       ;  move carry to low bit of dh  (red byte)
        loop  C1PDfor04

        mov  bx, redByte
        and  ES:[bx], dh    ; *redByte++ = dh
        inc  redByte

        mov  bx, greenByte
        and  ES:[bx], dl    ; *greenByte++ = dl
        inc  greenByte

        mov  bx, blueByte
        and  ES:[bx], ah    ; *blueByte++ = ah
        inc  blueByte

        pop  cx
    loop  C1PDfor03
    jmp   C1PDEndBytes

C1PDSrcOr:
C1PDfor05:
        push cx
        mov cx, 8
C1PDfor06:
            lodsb
            shr al, 1       ;  move blue bit of al to carry 
            rcl ah, 1       ;  move carry to low bit of ah  (blue byte)
            shr al, 1       ;  move green bit of al to carry 
            rcl dl, 1       ;  move carry to low bit of dl  (green byte)
            shr al, 1       ;  move red bit of al to carry 
            rcl dh, 1       ;  move carry to low bit of dh  (red byte)
        loop  C1PDfor06

        mov  bx, redByte
        or   ES:[bx], dh    ; *redByte++ = dh
        inc  redByte

        mov  bx, greenByte
        or   ES:[bx], dl    ; *greenByte++ = dl
        inc  greenByte

        mov  bx, blueByte
        or   ES:[bx], ah    ; *blueByte++ = ah
        inc  blueByte

        pop  cx
    loop  C1PDfor05
C1PDEndBytes:
    ;  the remainer of this function deals with restoring the
    ;  original Headroom and Legroom bits. (which were saved in EndBytes)
    ;  dh  = firstByteMask,  dl = lastByteMask
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  dh, DS:[bx + MaskBytes + 2]
    mov  dl, DS:[bx + MaskBytes + 3]

    mov   bx, vDestLen
    mov  si, pEndBytes      ; DS:si
    mov  di, redLine        ; ES:di
    mov  al, ES:[di]
    or   al, dh
    and  al, DS:[si]
    mov  ES:[di], al
    mov  al, ES:[di+bx-1]
    or   al, dl
    and  al, DS:[si+1]
    mov  ES:[di+bx-1], al

    mov  di, greenLine        ; ES:di
    mov  al, ES:[di]
    or   al, dh
    and  al, DS:[si+2]
    mov  ES:[di], al
    mov  al, ES:[di+bx-1]
    or   al, dl
    and  al, DS:[si+3]
    mov  ES:[di+bx-1], al

    mov  di, blueLine        ; ES:di
    mov  al, ES:[di]
    or   al, dh
    and  al, DS:[si+4]
    mov  ES:[di], al
    mov  al, ES:[di+bx-1]
    or   al, dl
    and  al, DS:[si+5]
    mov  ES:[di+bx-1], al
cEnd





cProc   InitLineBuf, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD   lpConfig

;  init the LineBuffer with zeros or ones
;  and to init the SumBuffer with zeros
;  depending if the operation is
;  OR , AND, ADD.

    localW  i
    localB  initValue

cBegin
    lds  si, lpConfig             ; si holds pointer to lpConfig
    les  di, lpConfig
    xor  ax, ax
    mov  cx, DS:[si + SumBufSiz]  
    jcxz    ILB_noSumBuf
    mov  di, DS:[si + pSumBuf]    ; di  points to SumBuf
    shr  cx, 1 ; convert nBytes to nWords
    rep  stosw      ; fill SumBuf with zeros.
    mov  cl, DS:[si + DestHeadroom]  ; ch is automatically zero from prevs op.
    mov  di, DS:[si + pLineBufc]  ; bx now holds offset to LineBufc
    mov  al, 1
    rep  stosb          ; write ones to Headroom bytes
    xor  ax, ax         ;  prepare to write zeros everywhere else.
    mov  cx, DS:[si+LineBufcSiz]
    xor  dx, dx
    mov  dl, DS:[si + DestHeadroom]  ; can't subtract bytes from words.
    add  dl, DS:[si + DestLegroom]   ; must go thru intermediate step.
    sub  cx, dx
    rep  stosb
    mov  cl, DS:[si + DestLegroom]  ; ch is automatically zero from prevs op.
    mov  al, 1
    rep  stosb  ; write ones to Legroom bytes.

    jmp  ILBexit

ILB_noSumBuf:
    mov  bl, DS:[si + TransferMode]
    and  bl, 0Fh
    cmp  bl, AND_MODE
    jnz  ILBwithZeros
    mov  al, 0FFh

ILBwithZeros:
    mov  di, DS:[si + pLineBufc]  ; bx now holds offset to LineBufc
    mov  cx, DS:[si+LineBufcSiz]
    rep  stosb      ; fill LineBuf with zeros  or  0xFF  
ILBexit:
cEnd



cProc   CloneDestScanline, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD    lpDestScan
    parmW    <SrcSel, SrcOffset>
    parmD    lpConfig

;    this appears to the calling function as:
;    parmD   <lpDestScan, lpSrcScan, lpConfig>

;   since  DestScan and SrcScan cannot be assumed to lie in the
;   same segment, (two adjacent scanlines may not lie in the same seg)
;   and lpConfig obviously lies in another segment, we must pass selectors
;   to all three pointers.
;   This function saves end bytes of tgt scanline, whitens
;   bits to be overwritten.
;   performs copy of src scanline to dest scanline
;   and restores modified end bytes using AND.
;   This is repeated for each plane in the dest bitmap.

    localB   <HeadByte, TailByte, MaskB0, MaskB1, MaskB2, MaskB3>
    localW   <vgreenOffset, vDestLen, vSrcScan, vDestScan>

cBegin
    lds  si, lpConfig
    les  di, lpDestScan
    mov  al, DS:[si + MaskBytes]        ; copy all 4 mask bytes to
    mov  MaskB0, al                     ; local variables because
    mov  al, DS:[si + MaskBytes + 1]    ; we don't want to keep
    mov  MaskB1, al                     ; reloading selectors just
    mov  al, DS:[si + MaskBytes + 2]    ; to access lpConfig.
    mov  MaskB2, al
    mov  al, DS:[si + MaskBytes + 3]
    mov  MaskB3, al
    mov  ax, DS:[si + greenOffset]
    mov  vgreenOffset, ax 
    mov  ax, DS:[si + DestLen]  ; ax holds  DestLen
    mov  vDestLen, ax ;
    xor  ch, ch
    mov  cl, DS:[si + nPlanes] 
    mov  si, SrcOffset      ;  don't need to access lpConfig anymore
    mov  ax, SrcSel         ;  load selector for SrcScanLine (Model)
    mov  DS, ax             ;  should load selector into DS


ClonePlane:    ;  preserve EndBytes
        push  cx

        mov  vSrcScan, si       ; save pointer to start of scanline
        mov  vDestScan, di
        mov  ah, MaskB0
        mov  al, MaskB1
        or   ah, ES:[di]        ; head byte of Dest ScanLine
        mov  bx, vDestLen;
        or   al, ES:[di+bx-1]   ; tail byte of Dest ScanLine
        mov  HeadByte, ah
        mov  TailByte, al

        mov  cx, bx             ;  vDestLen
        rep  movsb          ; Copy(lpDestScan, lpSrcScan, DestLen)

        mov  si, vSrcScan       ; restore to point to start of ScanLine.
        mov  di, vDestScan

        mov  ah, MaskB2
        mov  al, MaskB3
        or   ES:[di], ah        ; white out Headroom bits of head byte
        or   ES:[di+bx-1], al   ; white out Legroom bits of tail byte
        mov  ah, HeadByte       ; bx should still hold  DestLen
        mov  al, TailByte
        and  ES:[di], ah        ; restore original headroom bits to dest scanline
        and  ES:[di+bx-1], al   ; restore original legroom bits to dest scanline

        add  si, vgreenOffset   ; advance to next plane.
        add  di, vgreenOffset
        pop  cx
    loop  ClonePlane
cEnd



cProc   StretchLineBuf, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD   <lpTgtBuf, lpSrcBuf>
    parmW   vpCountTable
    parmW   nSrcBytes       ;   number of source bytes to copy

;   all pointers point to same data segment
;   this copies with stretching directed by lpCountTable
;   from SrcLineBuf to a new TgtLineBuf.

cBegin
    lds  si, lpSrcBuf
    les  di, lpTgtBuf
    mov  cx, nSrcBytes
    mov  bx, vpCountTable
    xor  dx, dx             ;   when initializing only cl, ensure ch is zero.
SLBfor01:
        xchg cx, dx
        mov  cl, DS:[bx]    ;   cx = pCountTable[i]
        inc  bx             ;   prepare to access next countTable entry
        lodsb
        rep  stosb
        xchg cx, dx
    loop  SLBfor01
cEnd


cProc   InitMaskBytes, <NEAR, PASCAL, PUBLIC>,<si,ds>
    parmD   lpConfig     ; offset to Configuration Structure
    parmB   <Headroom, Legroom>

cBegin
    lds  si, lpConfig
    mov  al, 0FFh
    mov  cl, Headroom
    shl  al, cl
    shr  al, cl
    mov  DS:[si+MaskBytes], al

    mov  al, 0FFh
    mov  cl, Legroom
    shr  al, cl
    shl  al, cl
    mov  DS:[si+MaskBytes+1], al

    mov  al, 0FFh
    mov  cl, 8
    sub  cl, Headroom
    shr  al, cl
    shl  al, cl
    mov  DS:[si+MaskBytes+2], al

    mov  al, 0FFh
    mov  cl, 8
    sub  cl, Legroom
    shl  al, cl
    shr  al, cl
    mov  DS:[si+MaskBytes+3], al
cEnd


    
; ---------------------* NormalizeSumBuf *---------------------
;  This function called immediately before ReadLineBuf is
;  used.  It normalizes the values in sum buf and stores them
;  in  LineBuf.  Normalizes filler bytes also!
; -------------------------------------------------------------

cProc   NormalizeSumBuf, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD   lpLineBuf       ; points to LineBuffer
    parmD   lpSumBuf
    parmW   vLineBufcSiz    ; number of elements to process

cBegin
    lds  si, lpSumBuf  
    les  di, lpLineBuf
    mov  cx, vLineBufcSiz

Norm01:
    lodsw   ; one SumBuf entry into ax
    mov  bl, DS:[di]  ; load count to divide by (since ES = DS, just use DS)
    div  bl           ; al holds quotient
    stosb             ; store quotient in lpLineBuf, increment di
    loop  Norm01

cEnd





;-------------------* CompressScanLine *----------------------
;   calls StretchScanLine to
;   read one DIB scanLine and write SrcXE + filler bytes to LineBuffer.
;   a dummy CntTable is used to accomplish 1 to 1 scaling.
;   
;   The actual Compress code will used CntTable2 to accumulate
;   the bytes in one or more LineBuffers  to LineBufc  or
;   SumBuf.
;
; -------------------------------------------------------------

cProc   CompressScanLine, <NEAR, PASCAL, PUBLIC>,<si,di,ds,es>
    parmD   lpTgt       ; points to LineBuffer
    parmD   lpSrc       ; DIB scanline  or  SpanBuffer
    parmW   pConfig     ; offset to Configuration Structure


    localW  <LineBufc, SumBuf, CountTable, vCountTableSiz, vDestHeadroom>
            ; offsets to various buffers
    localB  <vTransferMode>

cBegin
    arg   <lpTgt, lpSrc, pConfig>

    cCall  OneToOneScanLine

    ;    lds  si, lpSrc do this after data segment is accessed.
    
    lds  si, lpTgt      ; pointer to linebuffer
    les  di, lpTgt      ; just to load ES.
    mov  bx, pConfig    ; bx now holds offset to Config struct
    mov  si, DS:[bx + InBufCompressSL]   ; start reading bytes from DS:si

    xor  dx, dx     ; use to temporarily store DestHeadroom
    mov  dl, DS:[bx + DestHeadroom]  ; ax holds address of DestHeadroom
    mov  vDestHeadroom, dx ; local var 'DestHeadroom' has its address
    mov  ax, DS:[bx + pCountTable2]  ; ax holds address of CountTable
    mov  CountTable, ax ; local var 'CountTable' has its address
    mov  di, DS:[bx + pLineBufc]  ; ax holds address of LineBufc
    add  di, dx     ; leave Headroom bytes free
    mov  LineBufc, di ; local var 'LineBufc' has its address
    mov  ax, DS:[bx + pSumBuf]  ; ax holds address of SumBuf
    add  ax, dx     ; leave Headroom bytes free
    add  ax, dx     ; leave Headroom bytes free  (words are twice as big)
    mov  SumBuf, ax ; local var 'SumBuf' has its address
    mov  cx, DS:[bx + CountTableSiz2]  ; ax holds CountTableSiz
    mov  vCountTableSiz, cx

    ;    expects no filler bytes in CountTable and CountTableSiz

    mov  al, DS:[bx + TransferMode]  ; al holds TransferMode
    mov  bx, CountTable
    xor  dx, dx         ; clears high order byte.


    test al, 0F0h       ; grayscale? non-zero means dithering on.
    jz  CSLnotGray
    jmp  CSLgrayScale
CSLnotGray:
    and  al, 0Fh        ; select low nibble and test for pick_one.
    jnz   CSLguessAgain
    jmp  CSLforPICKa
CSLguessAgain:
    cmp  al, AND_MODE
    jz   CSLforANDa    ;  go to AND mode
    jmp  CSLforORa      ;  assume its or_mode


    ;---------------* AND_MODE *---------------------
    ; DS:si   points to src LineBuf
    ; DS:di   points to dest LineBufc
    ; bx      points to count table entry
    ; cx      pre initialized to loop count (CountTable size)
    ; al      is the accumulator
    ; dx      holds count table value  or  outer loop count (previously
    ;           zeroed to clear dh.
    ;------------------------------------

CSLforANDa:     ;   for each dest pixel
        xchg  cx, dx   ; save outer loop count
        mov   cl, DS:[bx]  ; place count table value in cl
        inc   bx            ; prepare to access next entry in count table
        mov   al, 0FFh         ; al now serves to accumulate SrcPixel
                            ; values either 8 or 3 bit .
CSLforANDb:     ;   for each src byte per dest pixel.
            and   al, DS:[si]     ; accumulate one src pixel.
            inc   si            ; next src pixel
        loop  CSLforANDb

        and  DS:[di], al        ; and accumulator to LineBuf
        inc  di                 ; next byte  entry in LineBuf
        xchg  cx, dx        ; restore  outer loop count
    loop  CSLforANDa

    jmp     CSLcleanUp



    ;---------------* OR_MODE *---------------------
    ; DS:si   points to src LineBuf
    ; DS:di   points to dest LineBufc
    ; bx      points to count table entry
    ; cx      pre initialized to loop count (CountTable size)
    ; al      is the accumulator
    ; dx      holds count table value  or  outer loop count (previously
    ;           zeroed to clear dh.
    ;------------------------------------

CSLforORa:     ;   for each dest pixel
        xchg  cx, dx   ; save outer loop count
        mov   cl, DS:[bx]  ; place count table value in cl
        inc   bx            ; prepare to access next entry in count table
        xor   al, al         ; al now serves to accumulate SrcPixel
                            ; values either 8 or 3 bit .
CSLforORb:     ;   for each src byte per dest pixel.
            or   al, DS:[si]     ; accumulate one src pixel.
            inc   si            ; next src pixel
        loop  CSLforORb

        or  DS:[di], al        ; add accumulator to SumBuf
        inc  di             ; next dest pixel
        xchg  cx, dx        ; restore  outer loop count
    loop  CSLforORa

    jmp     CSLcleanUp


    ; -------------------* PICK_ONE *-----------------------------
    ; dx serves to hold  number of pixels to skip over.
    ;-------------------------------------------------

CSLforPICKa:     ;   for each dest pixel
        mov   al, DS:[si]     ; accumulate one src pixel.
        stosb               ; write src pixel to  LineBufc
        mov   dl, DS:[bx]  ; place count table value in dx
        add   si, dx            ; this determines next src pixel
        inc   bx            ; prepare to access next entry in count table
    loop  CSLforPICKa

    jmp     CSLcleanUp



CSLgrayScale:
    ;------- register usage ---------
    ;  ES:di  points to  LineBufc entry
    ;  cx    holds  vCountTableSiz   (no filler bytes)
    ;  si    replaced by CountTable
    ;  dx    holds pLineBuf  (the source)
    ; 
    ;  the first task is to add values in CountTable to LineBufc.
    ;----------------------------------------------------------

    xchg si, dx     ; save  pLineBuf  to dx
    mov  si, CountTable     ; DS:si  points to CountTable
AddCountValues:
    lodsb           ; extract one value from CountTable
    add  DS:[di], al   ;  add count value to LineBufc
    inc  di
    loop  AddCountValues

    xchg si, dx     ; restore  pLineBuf  to si
    mov  di, SumBuf  ; di holds address of SumBuf
    ;  mov  bx, CountTable   -  already done 
    xor  dx, dx         ; clears high order byte.

    ;------------------------------------
    ; DS:si   points to src LineBuf
    ; DS:di   points to dest SumBuf
    ; bx      points to count table entry
    ; al      is the accumulator
    ; dx      holds count table value  or  outer loop count
    ;------------------------------------
    mov  cx,  vCountTableSiz  ; init loop count
CSLForADDa:     ;   for each dest pixel
        xchg  cx, dx   ; save outer loop count
        mov   cl, DS:[bx]  ; place count table value in cl
        inc   bx            ; prepare to access next entry in count table
        xor  ax, ax         ; al now serves to accumulate SrcPixel
                            ; values either 8 bit only.
CSLForADDb:     ;   for each src byte per dest pixel.
            add   al, DS:[si]     ; accumulate one src pixel.
            adc   ah, 0
            inc   si            ; next src pixel
        loop  CSLForADDb

        add  DS:[di], ax        ; add accumulator to SumBuf
        add  di, 2             ; next WORD in sumBuf
        xchg  cx, dx        ; restore  outer loop count
    loop  CSLForADDa

    jmp     CSLcleanUp

CSLcleanUp:
cEnd




sEnd    DIMapSeg
end
