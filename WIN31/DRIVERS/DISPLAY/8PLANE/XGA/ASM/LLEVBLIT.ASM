page 80,132
TITLE  transfer.asm
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*             Transfer.asm
;/* Description:
;/*             This module contains the low level routine used within bitblit
;/*             to transfer data in and out of the 64k off screen work space.
;/* Entry Points:
;/*             None
;/* Publics:
;/*             BlockToVram
;/*             ReadScreen
;/*             VramBppConvert
;/* Externals:
;/*             None
;/* Local Routines:
;/*             Fast
;/*             Expand
;/*             Compress8
;/*             Compress4
;/*             Translate
;/*             SetUpForTransfer
;/* Programmer:
;/*             RJN
;/* Date:
;/*             02/19/90
;/* Change Activity:
;/*  <P133< GT  - 02/07/90  Read bits WITHIN palette flags
;/*  <B010< PRH - 19/6/90  Only read DrawMode if required - may not get it
;/*                        if not.
;/* <P0013< OPG - 23/07/91  Palette Management Problem - This fix modified
;/*                         BlockToVram. Now 8bpp -> 8bpp case will call
;/*                         Translate or Fast based on PaletteXlateFlag.
;/* <123W>  TA  - 10/29/91  Lotus 123/Windows Problem - 123/Windows uses
;/*                         Bitblt function from VRAM (8bpp color) to PC
;/*                         memory (1bpp mono). In this case, VramBppConvert
;/*                         check the back ground color of the VRAM using
;/*                         sBgColour, but this valiable is Intel format and
;/*                         contents of the VRAM is Motorola format! So I
;/*                         added the conversion routine from Intel format to
;/*                         Motorola format.
;/***************************************************************************


.286

; Include files
.xlist
        include         cmacros.inc
        include         xequ.inc
        include         xmac.inc
        include         xgdidefs.inc
        include         xdata.inc
.list


sBegin  Data                       ;<P0013<
  externB PaletteXlateFlag         ;<P0013< This flag is defined in BITBLT.ASM

Moto2Intel  label   byte
            db      00000000B       ;<123W> 00h -> 0000B -> 0000B
            db      00001000B       ;<123W> 01h -> 0001B -> 1000B
            db      00000100B       ;<123W> 02h -> 0010B -> 0100B
            db      00001100B       ;<123W> 03h -> 0011B -> 1100B
            db      00000010B       ;<123W> 04h -> 0100B -> 0010B
            db      00001010B       ;<123W> 05h -> 0101B -> 1010B
            db      00000110B       ;<123W> 06h -> 0110B -> 0110B
            db      00001110B       ;<123W> 07h -> 0111B -> 1110B
            db      00000001B       ;<123W> 08h -> 1000B -> 0001B
            db      00001001B       ;<123W> 09h -> 1001B -> 1001B
            db      00000101B       ;<123W> 0Ah -> 1010B -> 0101B
            db      00001101B       ;<123W> 0Bh -> 1011B -> 1101B
            db      00000011B       ;<123W> 0Ch -> 1100B -> 0011B
            db      00001011B       ;<123W> 0Dh -> 1101B -> 1011B
            db      00000111B       ;<123W> 0Eh -> 1110B -> 0111B
            db      00001111B       ;<123W> 0Fh -> 1111B -> 1111B

sEnd    Data                       ;<P0013<

sBegin          Code
                .386
assumes         cs,Code
assume          ds:DGROUP

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             BlockToVram
;/* Routine Type:
;/*             Public
;/* Purpose:
;/*             This routine moves data from PC bitmaps to Vram
;/* Variables:
;/*
;/*
;/* Stack Variables:
;/*
;/* Assumptions:
;/*
;/*----------------------------------------------------------------------------

cProc           BlockToVram,<NEAR,PUBLIC>,<ds>

                parmW   sBufferByteWidth        ;Width of vram buffer in bytes
                parmW   sByteWidth              ;Width of pc data in bytes
                parmW   syExt                   ;Height of blit
                parmB   sBitsPixel              ;Bpp of vram buffer
                parmD   slpDevPtr               ;Pointer to pc bitmap
                parmW   sxOrg                   ;
                parmW   syOrg                   ;
                parmW   sBufferOffset           ;
                parmW   syOffset                ;
                parmD   slpDrawMode             ;

                LocalW  sbmSegmentIndex
                LocalW  sbmWidthBytes
                LocalW  sSegment
                LocalW  sOffset
                LocalW  sxOffset
                LocalW  sEndOfLineDelta
                LocalB  sBgColour
                LocalB  sFgColour
                LocalD  sMapBase
                LocalW  sxStart


cBegin

;First save the data segment into fs for later use
                mov     ax,ds
                mov     fs,ax

; PRH 19/6/90 <B010< -----------------------------Delete---- Start ---------
;;Get the fg and bg colours from the draw mode structure and
;;save them locally for the expand and compress routines
;
;                les     di, slpDrawMode
;                mov     al,byte ptr es:[di].bkColor
;                and     al,[WriteEnable]
;                mov     sBgColour,al
;                mov     al,byte ptr es:[di].TextColor
;                mov     sFgColour,al
; PRH 19/6/90 <B010< -----------------------------Delete---- End ---------

                cCall   SetUpForTransfer        ; to calculate segment:offset
                                                ; of first byte of data to move
                                                ; from the pc bitmap



;Next set up bx as index to correct routine in jump table
;Relys on dl = bmBitsPixel set in SetUpForTransfer

                and     dl,0eh                  ;lose bottom bit
                shl     dl,1                    ;get into bits 3 and 4
                mov     bl,sBitsPixel           ;get dest bpp
                xor     bh,bh
                shr     bl,1                    ;lose bottom bit
                or      bl,dl                   ;combine with srce bits
                cmp     bl,14h                  ;Check if 8bpp -> 8bpp
                jne     Routine_Selected        ;jump if not

;By <P0013<               test    fs:[PaletteFlags],BITBLTACCELERATE ; <P133<

                ;<P0013< Check PaletteXlateFlag instead of PaletteFlags.
                test    fs:[PaletteXlateFlag], 01h ;<P0013<

                jz      Routine_Selected        ; <P133< is translate required?
                add     bl,2                    ;select translating routine

Routine_Selected:

; PRH 19/6/90 <B010< ------------------------------------- Start ---------
;Only CompressN, Expand and Translate routines need the DrawMode structure
;for the foreground/background colours.
;Fast not only does not need Drawmode, but as from Windows 3.00a does not
;always get it!. Therefore the DrawMode structure is only accessed for those
;cases that need it. We must do it here because ES/DS are about to be loaded
;up for the blit routines.

                cmp  bl,14h                     ;8bpp -> 8bpp?
                je   Go_To_Routine              ; skip Drawmode stuff
                cmp  bl,0Ah                     ;4bpp -> 4bpp?
                je   Go_To_Routine              ; skip Drawmode stuff
                cmp  bl,0h                      ;1bpp -> 1bpp?
                je   Go_To_Routine              ; skip Drawmode stuff

;Get the fg and bg colours from the draw mode structure and
;save them locally for the expand and compress routines

                les     di, slpDrawMode
                mov     al,byte ptr es:[di].bkColor
                and     al,[WriteEnable]
                mov     sBgColour,al
                mov     al,byte ptr es:[di].TextColor
                mov     sFgColour,al

Go_To_Routine:
; PRH 19/6/90 <B010< ------------------------------------- End ---------
                add     bx,offset cs:BlitJmpTable

                mov     ax,sSegment             ;ds:si = Pc bitmap
                mov     ds,ax                   ;
                mov     si,sOffset              ;

                mov     ax,fs:[VramWindow]      ;es:di = Vram buffer
                mov     es,ax                   ;
                mov     di,sBufferOffSet        ;

                mov     dx,syExt                ; set line count

                cCall   cs:[bx]                 ; call relevant routine

BTVEnd:

cEnd

; Jump table for low level routines
; bit   0 =  0
; bits 21 =  00   dest 1Bpp
;            01   dest 4Bpp
;            10   dest 8Bpp
;            11   unused
; bits 43 =  00   srce 1Bpp
;            01   srce 4Bpp
;            10   srce 8Bpp
;            11   unused

BlitJmpTable:   dw      Fast                    ;1bpp  ->  1bpp
                dw      Expand                  ;1bpp  ->  4bpp
                dw      Expand                  ;1bpp  ->  8bpp
                dw      Unused                  ;
                dw      Compress4               ;4bpp  ->  1bpp
                dw      Fast                    ;4bpp  ->  4bpp
                dw      Unused                  ;4bpp  ->  8bpp
                dw      Unused                  ;
                dw      Compress8               ;8bpp  ->  1bpp
                dw      Unused                  ;8bpp  ->  4bpp
                dw      Fast                    ;8bpp  ->  8bpp
                dw      Translate               ;8bpp  ->  8bpp


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             ReadScreen
;/* Routine Type:
;/*             Public
;/* Purpose:
;/*             This routine moves data from Vram to PC bitmaps
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*----------------------------------------------------------------------------

cProc           ReadScreen,<NEAR,PUBLIC>,<ds>

                parmW   sBufferByteWidth
                parmW   sByteWidth
                parmW   syExt
                parmB   sBitsPixel
                parmD   slpDevPtr
                parmW   sxOrg
                parmW   syOrg
                parmW   sBufferOffset
                parmW   syOffset                ;
                parmD   slpDrawMode

                LocalW  sbmSegmentIndex
                LocalW  sbmWidthBytes
                LocalW  sSegment
                LocalW  sOffset
                LocalW  sxOffset
                LocalW  sEndOfLineDelta

cBegin
;First save the data segment into fs for later use
                mov     ax,ds
                mov     fs,ax

                cCall   SetUpForTransfer        ; to caculate segment:offset
                                                ; of first byte of data to be
                                                ; written in the  pc bitmap

                mov     ax,sSegment             ; es:di = Pc bitmap
                mov     es,ax                   ;
                mov     di,sOffset              ;

                mov     ax,fs:[VramWindow]      ; ds:si = Vram buffer
                mov     ds,ax                   ;
                mov     si,sBufferOffSet        ;

                mov     dx,syExt                ; set line count

ReadLine:
                push    di                      ; save pc ptr
                push    si                      ; save vram ptr

                mov     cx,sByteWidth           ; get length of line in bytes
                mov     ax,cx                   ; save local copy of line count
                shr     cx,2                    ; calculate number of dwords
                rep     movsd                   ; move all dwords
                and     ax,03                   ; get bytes remaining
ReadBytes:
                mov     cx,ax
                rep     movsb                   ; last few bytes to go

                pop     si                      ; restore vram ptr
                add     si,sBufferByteWidth     ; update vram ptr
                pop     di                      ; restore pc ptr

                dec     dx                      ; dec line count
                jz      short ReadExit          ; exit if all lines done

                add     di,sbmWidthBytes        ; get to next line
                jc      ReadNextSeg             ; see if end of Seg
                mov     ax,di                   ; take local copy
                add     ax,sEndOfLineDelta      ; get to end of next line
                jnc     short ReadLine          ; see if end of Seg

ReadNextSeg:
                mov     ax,es                   ; get source seg reg
                add     ax,sbmSegmentIndex      ; add segment index
                mov     es,ax
                mov     di,sxOffset             ; point to seg start
                                                ; plus xoffset

                jmp     short ReadLine
ReadExit:
cEnd

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             SetUpForTransfer
;/* Routine Type:
;/*             Local
;/* Purpose:
;/*             This procedure is called by BlockToVram and ReadScreen.
;/*             It sets up the address of the first byte in the pc bitmap
;/*             to be operated on.
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/* Functionality:
;/*
;/*
;/*----------------------------------------------------------------------------


cProc           SetUpForTransfer,<NEAR,PUBLIC>

cBegin  <nogen>

                memregbase                      ; we must do this to avoid
                waitshort                       ; overwriting the blit buffer
                                                ; if it is still in use!

;Begin by setting up the A000 window to the format of the destination
;bitmap, and always motorola.

                mov     bl,sBitsPixel
                xor     bh,bh
                bsf     ax,bx
                or      al,motorola             ; access to motorola
                ioregwrite mem_access_mode,al   ; format

;Also set the Vram index register to overlay the 64K blit buffer

                mov     al, byte ptr [VramBufferWindow]
                ioregwrite      pc_vram_indx, al

                les     di,slpDevPtr            ; get PDevice ptr

;Now we must calculate the Segment:offset of the first byte we want to
;work on. The calculation is as follows:-
;
; Segment = ( mod( YOrg/bmScanSegment ) *  bmSegmentIndex ) + bmBits.Segment
;
; Offset  = ( rem( YOrg/bmScanSegment ) *  bmWidthBytes ) + bmBits.Offset
;
; This assumes that there are Always bmScanSegment scanlines in each segment
; of the bitmap, even the first one.


                mov     ax,es:[di].bmSegmentIndex
                mov     sbmSegmentIndex,ax
                or      ax,ax                   ; if so skip calcs
                jz      SetUpSmallBMap

                mov     ax,[syOrg]
                mov     bx,es:[di].bmScanSegment
                cmp     ax,bx
                jl      SetUpSmallBMap

                xor     dx,dx
                div     bx

                mov     cx,dx

                mov     bx,es:[di].bmSegmentIndex
                mul     bx
                add     ax,word ptr es:[di].bmBits+2
                mov     sSegment,ax

                xor     bx,bx

                jmp     SetUpOffset

SetUpSmallBMap:
                mov     ax,word ptr es:[di].bmBits+2
                mov     sSegment,ax

                mov     cx,[syOrg]
                mov     bx,word ptr es:[di].bmBits

;Now we need to add the xOrg onto the Offset
;
; Offset = Offset + ( ( xOrg*Bpp ) / 8 )
;

SetUpOffset:

                mov     ax,es:[di].bmWidthBytes
                mov     sbmWidthBytes,ax
                mul     cx
                add     ax,bx                           ;add in offset
                                                        ;0 if not top segment
                movzx   ebx,[sxOrg]
                xor     dh,dh
                mov     dl,es:[di].bmBitsPixel
                bsf     cx,dx
                shl     ebx,cl
                shr     ebx,3
                mov     sxOffset,bx
                add     ax,bx
                mov     sOffset,ax

                mov     ax,sbmWidthBytes
                sub     ax,bx
                dec     ax
                mov     sEndOfLineDelta,ax

                ret
cEnd   <nogen>


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             Fast
;/* Routine Type:
;/*             Local
;/* Purpose:
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*----------------------------------------------------------------------------


cProc           Fast,<NEAR,PUBLIC>

cBegin  <nogen>

NextLine_Fast:
                push    si                      ; save pc ptr
                push    di                      ; save vram ptr

                mov     cx,sByteWidth           ; get length of line in bytes
                mov     ax,cx                   ; save local copy of line count
                shr     cx,2                    ; calculate number of dwords
                rep     movsd                   ; move all dwords
                and     ax,03                   ; get bytes remaining

NextBytes_Fast:
                mov     cx,ax
                rep     movsb                   ; last few bytes to go

                pop     di                      ; restore vram ptr
                add     di,sBufferByteWidth     ; set vram ptr to next line
                pop     si                      ; restore pc ptr

                dec     dx                      ; dec line counter
                jz      short Exit_Fast         ; exit if all lines done

                add     si,sbmWidthBytes        ; set pc ptr to next line
                jc      NextSeg_Fast            ; see if end of Seg
                mov     ax,si                   ; take local copy
                add     ax,sEndOfLineDelta      ; get to end of next line
                jnc     short NextLine_Fast     ;

NextSeg_Fast:
                mov     ax,ds                   ; get source seg reg
                add     ax,sbmSegmentIndex      ; add segment index
                mov     ds,ax                   ;
                mov     si,sxOffset             ; point to seg start
                                                ; plus xoffset
                jmp     short NextLine_Fast     ;

Exit_Fast:
                ret
cEnd    <nogen>


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             Expand
;/* Routine Type:
;/*             Local
;/* Purpose:
;/*        To expand a mono pc bitmap to 8bpp or 4Bpp in a vram buffer
;/*        Only called from BlockToVram
;/*
;/*        Mono to colour conversion
;/*             Any pixels that are set = 0 become the backround colour held
;/*             at offset 8 into lpDrawMode.
;/*             Any pixels that are set = 1 become the foreground colour held
;/*             at offset 4 into lpDrawMode.
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*----------------------------------------------------------------------------


cProc           Expand,<NEAR,PUBLIC>

cBegin  <nogen>

                push    dx
                mov     al,one_bit_per_pixel + motorola
                mov     dx,fs:[IoRegBase]        ;
                add     dx,mem_access_mode       ; replaces ioregwrite
                out     dx,al                    ; because Ds is not setup
                pop     dx                       ;


;Now set up hardware ready to expand data for us

;               memregbase                      ; get access to hardware
                lgs     bx,fs:[MemRegBaseAddr]  ; expand macro to avoid ds

                waitshort                       ; wait for not busy
                memregwrite     mix.foreground,overpaint_mix
                memregwrite     mix.background,overpaint_mix

                mov     al,sBgColour            ; get the background colour
                memregwrite     fg_colour,ax    ; write to hardware
                mov     al,sFgColour            ; get the foreground colour
                memregwrite     bg_colour,ax    ; write to hardware

                memregwrite     pi_map_index,mapc       ; set pixel map C

                memregwrite     pi_map_height,0         ;always 1 high blit
                memregwrite     dim2,0                  ;

                memregwrite     pi_map_format, one_bit_per_pixel

                mov     eax,dword ptr fs:[VramBufferBase]
                add     ax,sBufferOffset
                mov     sMapBase,eax

                mov     ax,sByteWidth                   ;width BEFORE expansion
                shl     ax,3                            ;width in pixels
                dec     ax
                memregwrite     dim1,ax
                memregwrite     pi_map_width,ax         ;
                mov             sxStart,ax

                mov     ax,syOffset
                memregwrite     dest_map.ycoord,ax      ; dest map start


NextLine_Expand:
                push    si                      ; save pc ptr
                push    di                      ; save vram ptr
                mov     cx,sByteWidth           ; get length of line in bytes


                mov     ax,cx                   ; save local copy of line count
                shr     cx,2                    ; calculate number of dwords
                rep     movsd                   ; move all whole dwords
                and     ax,03                   ; get bytes remaining
NextBytes_Expand:
                mov     cx,ax                   ;
                rep     movsb                   ; move remaining bytes

LineDone_Expand:


                waitshort                       ; wait for not busy

                mov             ax,sxStart
                memregwrite     patt_map.xcoord,ax      ;must start blit in
                                                        ;top right corner

                memregwrite     dest_map.xcoord,ax      ; dest map start

                memregwrite     patt_map.ycoord,0       ;always start at top

                mov     eax,sMapBase
                memregwrite     pi_map_base_ptr,eax

                add     ax,sBufferByteWidth     ; assumes no overflow
                mov     sMapBase,eax            ; as Vram on 64K boundary

                mov     eax,08023005h                   ; oct = top right
                memregwrite     pixel_op,eax            ; now do the blit


                pop     di                      ; restore vram ptr
                add     di,sBufferByteWidth     ; set vram ptr to next line
                pop     si                      ; restore pc ptr

                dec     dx                      ; dec line counter
                jz      short Exit_Expand       ; exit if no lines left

                add     si,sbmWidthBytes        ; set pc ptr to next line
                jc      NextSeg_Expand          ; see if end of Seg
                mov     ax,si                   ; take local copy
                add     ax,sEndOfLineDelta      ; get to end of next line
                jnc     short NextLine_Expand   ; see if end of Seg

NextSeg_Expand:
                mov     ax,ds                   ; get source seg reg
                add     ax,sbmSegmentIndex      ; add segment index
                mov     ds,ax                   ;
                mov     si,sxOffset             ; point to seg start
                                                ; plus xoffset
                jmp     short NextLine_Expand   ;

Exit_Expand:
                ret
cEnd    <nogen>


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             Compress8
;/* Routine Type:
;/*             Local
;/* Purpose:
;/*        To compress 8Bpp data in pc to 1Bpp data in vram
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*----------------------------------------------------------------------------


cProc           Compress8,<NEAR,PUBLIC>

cBegin  <nogen>

NextLine_Comp8:
                push    dx                      ; number of lines to do
                push    si                      ; save pc ptr
                push    di                      ; save vram ptr

                mov     cx,sByteWidth           ; bytes/line BEFORE compression
                mov     dx,cx                   ;
                shr     cx,3                    ; do whole compressed bytes
                jz      PartByte_Comp8
NextByte_Comp8:
                push    cx
                mov     cx,8
                xor     ah,ah
NextBit_Comp8:
                shl     ah,1                    ;
                lodsb                           ; get source pixel from pc
                cmp     al,sBgColour            ; zero flag set if the same
                sete    bl                      ; bl = ffh if we found a fg pel
                or      ah,bl                   ; put into new pixel
                dec     cx
                jnz     NextBit_Comp8

                mov     al,ah
                stosb

                pop     cx
                dec     cx
                jnz     NextByte_Comp8


;All whole bytes done
PartByte_Comp8:

                and     dx,07h                  ; see whats left
                jz      DoneLine_Comp8
                mov     cx,dx                   ; get bytes to do
                xor     ah,ah
Next_Comp8:
                shl     ah,1
                lodsb                           ; get source pixel from pc
                cmp     al,sBgColour            ; zero flag set if the same
                sete    bl                      ; bl = ffh if we found a fg pel
                or      ah,bl                   ; put into new pixel
                dec     cx
                jnz     Next_Comp8

                mov     cl,8                    ; Need to rotate to align
                sub     cl,dl                   ;
                shl     ah,cl                   ;
                mov     al,ah                   ;
                stosb

DoneLine_Comp8:
                pop     di                      ; restore vram ptr
                add     di,sBufferByteWidth     ; set vram ptr to next line
                pop     si                      ; restore pc ptr

                pop     dx                      ; get line counter
                dec     dx                      ;
                jz      short Exit_Comp8        ; exit if all lines done

                add     si,sbmWidthBytes        ; set pc ptr to next line
                jc      NextSeg_Comp8           ; see if end of Seg
                mov     ax,si                   ; take local copy
                add     ax,sEndOfLineDelta      ; get to end of next line
                jnc     short NextLine_Comp8    ; see if end of Seg

NextSeg_Comp8:
                mov     ax,ds                   ; get source seg reg
                add     ax,sbmSegmentIndex      ; add segment index
                mov     ds,ax                   ;
                mov     si,sxOffset             ; point to seg start
                                                ; plus xoffset
                jmp     short NextLine_Comp8    ; see if end of Seg

Exit_Comp8:
                ret

cEnd    <nogen>

;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             Compress4
;/* Routine Type:
;/*             Local
;/* Purpose:
;/*        To compress 4Bpp data in pc to 1Bpp data in vram
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*----------------------------------------------------------------------------


cProc           Compress4,<NEAR,PUBLIC>

cBegin  <nogen>

NextLine_Comp4:
                push    dx                      ; number of lines to do
                push    si                      ; save pc ptr
                push    di                      ; save vram ptr

                mov     cx,sByteWidth           ; bytes/line BEFORE compression
                mov     dx,cx                   ;
                shr     cx,2                    ; do whole compressed bytes
                jz      PartByte_Comp4

NextByte_Comp4:
                push    cx
                mov     cx,4
                xor     ah,ah
NextBit_Comp4:
                shl     ah,1
                lodsb                           ; get source pixel from pc
                mov     bh,al                   ; save for second 4bit pixel

                shr     al,4                    ; shift into place
                cmp     al,sBgColour            ; zero flag set if the same
                sete    bl                      ; bl = 01h if we found a bg pel
                or      ah,bl                   ; put into new pixel
                shl     ah,1

                and     bh,0fh                  ; mask off second pixel
                cmp     bh,sBgColour            ; zero flag set if the same
                sete    bl                      ; bl = 01h if we found a bg pel
                or      ah,bl                   ; put into new pixel

                dec     cx
                jnz     NextBit_Comp4

                mov     al,ah
                stosb

                pop     cx
                dec     cx
                jnz     NextByte_Comp4


;All whole bytes done
PartByte_Comp4:
                and     dx,03h                  ; see whats left
                jz      DoneLine_Comp4
                mov     cx,dx                   ; get bytes to do
                xor     ah,ah
Next_Comp4:
                shl     ah,1                    ;
                lodsb                           ; get source pixel from pc
                mov     bh,al                   ; save second pixel for later

                shr     al,4                    ; get into position
                cmp     al,sBgColour            ; zero flag set if the same
                sete    bl                      ; bl = 01h if we found a bg pel
                or      ah,bl                   ; put into new pixel
                shl     ah,1

                and     bh,0fh                  ; mask off second pixel
                cmp     bh,sBgColour            ; zero flag set if the same
                sete    bl                      ; bl = ffh if we found a fg pel
                or      ah,bl                   ; put into new pixel

                dec     cx
                jnz     Next_Comp4

                mov     cl,8                    ; Need to rotate to align
                shl     dl,1                    ; 2 rotates per byte
                sub     cl,dl                   ;
                shl     ah,cl                   ;
                mov     al,ah                   ;
                stosb

DoneLine_Comp4:
                pop     di                      ; restore vram ptr
                add     di,sBufferByteWidth     ; set vram ptr to next line
                pop     si                      ; restore pc ptr

                pop     dx                      ; get line counter
                dec     dx
                jz      short Exit_Comp4        ; do next line

                add     si,sbmWidthBytes        ; set pc ptr to next line
                jc      NextSeg_Comp4           ; see if end of Seg
                mov     ax,si                   ; take local copy
                add     ax,sEndOfLineDelta      ; get to end of next line
                jnc     NextLine_Comp4          ; see if end of Seg

NextSeg_Comp4:
                mov     ax,ds                   ; get source seg reg
                add     ax,sbmSegmentIndex      ; add segment index
                mov     ds,ax                   ;
                mov     si,sxOffset             ; point to seg start
                                                ; plus xoffset
                jmp     NextLine_Comp4          ; see if end of Seg

Exit_Comp4:
                ret

cEnd    <nogen>


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*             Translate
;/* Routine Type:
;/*  ?
;/* Purpose:
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*----------------------------------------------------------------------------


cProc           Translate,<NEAR,PUBLIC>

cBegin  <nogen>

NextLine_Translate:
                push    si                      ; save pc ptr
                push    di                      ; save vram ptr
                mov     bx,offset fs:[TranslateTable]
                mov     cx,sByteWidth           ; get length of line in bytes
NextByte_Translate:
                lodsb                           ; fetch source data byte
                xlatb   fs:[bx]                 ; translate data through table
                stosb                           ; write data to destination
                dec     cx
                jnz     NextByte_Translate      ; get the next byte

                pop     di                      ; restore vram ptr
                add     di,sBufferByteWidth     ; set vram ptr to next line
                pop     si                      ; restore pc ptr

                dec     dx                      ; dec line counter
                jz      short Exit_Translate    ; exit if all lines done

                add     si,sbmWidthBytes        ; set pc ptr to next line
                jc      NextSeg_Translate       ; see if end of Seg
                mov     ax,si                   ; take local copy
                add     ax,sEndOfLineDelta      ; get to end of next line
                jnc     short NextLine_Translate  ; see if end of Seg

NextSeg_Translate:
                mov     ax,ds                   ; get source seg reg
                add     ax,sbmSegmentIndex      ; add segment index
                mov     ds,ax                   ;
                mov     si,sxOffset             ; point to seg start
                                                ; plus xoffset
                jmp     short NextLine_Translate  ; see if end of Seg

Exit_Translate:
                ret

cEnd    <nogen>


;/*----------------------------------------------------------------------------
;/* Routine Name:
;/*              Unused
;/* Routine Type:
;/*  ?
;/* Purpose:
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*----------------------------------------------------------------------------

cProc           Unused

cBegin  <nogen>
                ret
cEnd    <nogen>


;/*----------------------------------------------------------------------------
;/* Routine Name:  VramBppConvert
;/* Routine Type:  Local
;/* Purpose:
;/*    Copy from screen VRAM to buffer VRAM, compressing on the way
;/* Variables:
;/* Stack Variables:
;/* Assumptions:
;/*----------------------------------------------------------------------------

cProc           VramBppConvert,<NEAR,PUBLIC>,<si,di>

        ParmW   sBufferByteWidth        ; Byte width of buffer destination
        ParmW   sByteWidth              ; Bytes to transfer from source
        ParmW   syExt                   ; Height in bytes
        ParmW   sXOffset                ; X/Y srce offset
        ParmW   sYOffset
        ParmW   sBufferOffset           ; Offset of buffer within Buffer window
        ParmD   slpDrawMode             ; Draw mode


        LocalB  sBgColour               ; Local copy of current background col
        LocalB  sSrceWindow             ; Eway VRAM window value
        LocalW  sEndToStartDelta        ; Offset from line end to start of next


cBegin

        lfs     si, slpDrawMode                 ; Access draw mode
        mov     al, byte ptr fs:[si].bkColor    ; Get background colour
        and     al, [WriteEnable]               ; remove top bits if 4Bpp
        mov     sBgColour, al                   ; and save it


        mov     ax, word ptr VramWindow         ; Set segment for data access
        mov     es, ax
        mov     di, sBufferOffset               ; Offset of dest buffer



          ; Set up offset of srce data
        movzx   si, BitsPixel                   ; Convert srce bpp to index
        shr     si, 1
        mov     cx, ShiftMaskTable[si]          ; Get srce shift/mask data
                                                ;  ch is the mask
                                                ;  cl is the shift factor
        movzx   ebx, ScreenWidth                ; Get screen width
        shr     ebx, cl                         ; Convert to bytes


        mov     ax, bx                          ; Calculate offset from end of
        sub     ax, sByteWidth                  ; line to start of next line
        mov     sEndToStartDelta, ax            ; Store it


        movzx   eax, sYOffset                   ; Get YOffset
        mul     ebx                             ; Convert into byte offset
        movzx   ebx, sXOffset                   ;
        shr     ebx, cl                         ; Convert to bytes
        add     eax, ebx                        ; Find address of first byte

        mov     si, ax                          ; Save offset within window
        shr     eax, 16                         ; /64K
        mov     sSrceWindow, al                 ; Save 64K window number
        mov     dx, syExt


        memregbase                              ; we must do this to avoid
        waitshort                               ; overwriting the blit buffer
                                                ; if it is still in use!

        cmp     BitsPixel, 8                    ; IF VRAM is 8bpp
        jne     Vram4To1Bpp                     ; THEN



;/*----------------------------------------------------------------------------
;/* FROM SCREEN TO BUFFER: 8BPP TO 1BPP
;/*----------------------------------------------------------------------------
Vram8To1Bpp:

        lea     ebx, Moto2Intel         ;<123W> Set the conversion table
        mov     al, sBgColour           ;<123W> Get back ground colour
        and     al, 0Fh                 ;<123W> Convert the lower 4 bits
        xlatb                           ;<123W>
        shl     ax, 12                  ;<123W> Save the bits into higher 4 bits of AH
        mov     al, sBgColour           ;<123W> Get back ground colour again
        shr     al, 4                   ;<123W> Convert the higher 4 bits
        xlatb                           ;<123W>
        or      al, ah                  ;<123W> Merge the these 8 bits and save into
        mov     sBgColour, al           ;<123W> sBgColour again

NextLine_VramComp8:
        push    dx                      ; number of lines to do
        push    di                      ; save dest ptr

        mov     cx, sByteWidth          ; bytes/line BEFORE compression
        push    cx
        shr     cx, 3                   ; do whole compressed bytes
        jz      short PartByte_VramComp8

NextByte_VramComp8:
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al

        push    cx
        mov     cx,8
        xor     bh,bh
NextBit_VramComp8:
        shl     bh,1


          ; Get srce byte
        mov     bl, es:[si]             ; Get srce pixel from VRAM
        add     si, 1                   ; Move to next byte
                                        ; NB. inc won't CARRY!!
        jc      NextSeg8Full


LoadedFull_VramComp8:
        cmp     bl, sBgColour           ; zero flag set if the same
        sete    al                      ; al = 01h if we found a fg pel
        or      bh, al                  ; put into new pixel
        dec     cx
        jne     short NextBit_VramComp8


          ; Store dest byte
        mov     al, VramBufferWindow     ; Set VRAM window to dest
        ioregwrite pc_vram_indx, al
        mov     es:[di], bh              ; Store dest byte
        inc     di                       ; Move to next byte
                                         ; NB. Dest is in one 64K seg

        pop     cx
        dec     cx
        jne     short NextByte_VramComp8


;All whole bytes done
PartByte_VramComp8:

        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al

        pop     dx                      ; ioregwrite wipes out dx!
        and     dx, 07h                 ; see whats left
        jz      short DoneLine_VramComp8
        push    dx
        mov     cx, dx                  ; get bytes to do
        xor     bh, bh
Next_VramComp8:
        shl     bh, 1


          ; Get srce byte
        mov     bl, es:[si]             ; Get srce pixel from VRAM
        add     si, 1                   ; Move to next byte
                                        ; NB. inc won't CARRY!!
        jc      short NextSeg8Part


LoadedPart_VramComp8:
        cmp     bl, sBgColour           ; zero flag set if the same
        sete    al                      ; al = 01h if we found a fg pel
        or      bh, al                  ; put into new pixel
        dec     cx
        jne     short Next_VramComp8


        pop     dx
        mov     cl, 8                   ; Need to rotate to align
        sub     cl, dl
        shl     bh, cl

          ; Store dest byte
        mov     al, VramBufferWindow     ; Set VRAM window to dest
        ioregwrite pc_vram_indx, al
        mov     es:[di], bh              ; Store dest byte


DoneLine_VramComp8:
        pop     di                        ; restore dest ptr
        add     di, sBufferByteWidth      ; set dest ptr to next line
        add     si, sEndToStartDelta      ; set srce ptr to next line
        jc      short NextSeg_VramComp8   ; see if end of Seg

SegSet_VramComp8:
        pop     dx                        ; get line counter
        dec     dx
        jnz     NextLine_VramComp8        ; do next line
        jmp     Exit_VramComp


; Deal with 64K window/segment overflows
NextSeg_VramComp8:
        inc     sSrceWindow             ; next srce segment
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al
        jmp     short SegSet_VramComp8


NextSeg8Full:
        inc     sSrceWindow
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al
        jmp     LoadedFull_VramComp8

NextSeg8Part:
        inc     sSrceWindow
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al
        jmp     short LoadedPart_VramComp8

;/*----------------------------------------------------------------------------
;/* FROM SCREEN TO BUFFER: 4BPP TO 1BPP
;/*----------------------------------------------------------------------------
Vram4To1Bpp:

        lea     ebx, Moto2Intel         ;<123W> Set the conversion table
        mov     al, sBgColour           ;<123W> Get back ground colour
        and     al, 0Fh                 ;<123W> Convert the lower 4 bits
        xlatb                           ;<123W>
        mov     sBgColour, al           ;<123W> Save the bits into sBgColour again

NextLine_VramComp4:
        push    dx                      ; number of lines to do
        push    di                      ; save vram ptr

        mov     cx, sByteWidth          ; bytes/line BEFORE compression
        push    cx                      ;
        shr     cx, 2                   ; do whole compressed bytes
        jz      short PartByte_VramComp4

NextByte_VramComp4:
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al

        push    cx
        mov     cx, 4
        xor     bh, bh
NextBit_VramComp4:
        shl     bh, 1



          ; Get srce byte
        mov     bl, es:[si]             ; Get srce pixel from VRAM
        add     si, 1                   ; Move to next byte
                                        ; NB. inc won't CARRY!!
        jc      NextSeg4Full



LoadedFull_VramComp4:
        mov     ah, bl                  ; save for second 4bit pixel

        shr     bl, 4                   ; shift into place
        cmp     bl, sBgColour           ; zero flag set if the same
        sete    al                      ; bl = 01h if we found a bg pel
        or      bh, al                  ; put into new pixel
        shl     bh, 1

        and     ah, 0Fh                 ; mask off second pixel
        cmp     ah, sBgColour           ; zero flag set if the same
        sete    al                      ; bl = 01h if we found a bg pel
        or      bh, al                  ; put into new pixel

        dec     cx
        jne     short NextBit_VramComp4


          ; Store dest byte
        mov     al, VramBufferWindow     ; Set VRAM window to dest
        ioregwrite pc_vram_indx, al
        mov     es:[di], bh              ; Store dest byte
        inc     di                       ; Move to next byte
                                         ; NB.Dest is in one 64K seg

        pop     cx
        dec     cx
        jne     short NextByte_VramComp4


;All whole bytes done
PartByte_VramComp4:
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al

        pop     dx
        and     dx, 03h                 ; see whats left
        jz      short DoneLine_VramComp4

        push    dx
        mov     cx, dx                  ; get bytes to do
        xor     bh, bh
Next_VramComp4:
        shl     bh,1


          ; Get srce byte
        mov     bl, es:[si]             ; Get srce pixel from VRAM
        add     si, 1                   ; Move to next byte
                                        ; NB. inc won't CARRY!!
        jc      short NextSeg4Part



LoadedPart_VramComp4:
        mov     ah, bl                  ; save second pixel for later

        shr     bl, 4                   ; get into position
        cmp     bl, sBgColour           ; zero flag set if the same
        sete    al                      ; bl = 01h if we found a bg pel
        or      bh, al                  ; put into new pixel
        shl     bh, 1

        and     ah, 0Fh                 ; mask off second pixel
        cmp     ah, sBgColour           ; zero flag set if the same
        sete    al                      ; bl = 01h if we found a fg pel
        or      bh, al                  ; put into new pixel

        dec     cx
        jne     short Next_VramComp4

        pop     dx
        mov     cl, 8                   ; Need to rotate to align
        shl     dl, 1                   ; 2 rotates per byte
        sub     cl, dl                  ;
        shl     bh, cl                  ;


          ; Store dest byte
        mov     al, VramBufferWindow     ; Set VRAM window to dest
        ioregwrite pc_vram_indx, al
        mov     es:[di], bh              ; Store dest byte


DoneLine_VramComp4:
        pop     di                        ; restore dest ptr
        add     di, sBufferByteWidth      ; set dest ptr to next line
        add     si, sEndToStartDelta      ; set srce ptr to next line
        jc      short NextSeg_VramComp4   ; see if end of Seg

SegSet_VramComp4:
        pop     dx                        ; get line counter
        dec     dx
        jnz     NextLine_VramComp4      ; do next line
        jmp     short Exit_VramComp


; Deal with 64K window/segment overflows
NextSeg_VramComp4:
        inc     sSrceWindow             ; next srce segment
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al
        jmp     short SegSet_VramComp4


NextSeg4Full:
        inc     sSrceWindow
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al
        jmp     LoadedFull_VramComp4

NextSeg4Part:
        inc     sSrceWindow
        mov     al, sSrceWindow         ; Set VRAM window to srce
        ioregwrite pc_vram_indx, al
        jmp     short LoadedPart_VramComp4

Exit_VramComp:

cEnd

sEnd
                 end