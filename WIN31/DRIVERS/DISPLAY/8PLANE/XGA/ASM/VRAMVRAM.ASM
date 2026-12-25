page            ,132
TITLE  VRAMVRAM.ASM
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*  VramVram
;/* Description:
;/*  The code which performs a blit from VRAM to VRAM with the hardware
;/* Entry Points:
;/*  None
;/* Publics:
;/*  VramToVram         - Perform function required of this module
;/* Externals:
;/*  None
;/* Local Routines:
;/*  None
;/* Programmer:
;/*  G.Thulbourn
;/* Date:
;/*  2/1/90
;/* Change Activity:
;/*  <B010< PRH 20/6/91 The pixel op is passed as a parameter. This allows
;/*                     ROPs 0 and 256 to be performed withot the use of a
;/*                     brush (some apps don't pass a brush for these ROPs.
;/***************************************************************************

.286
.xlist
        include         cmacros.inc
        include         xmac.inc        ; Global definitions
        include         xequ.inc
        include         xdata.inc
.list




sBegin          Code
.386
        assumes cs, Code
        assumes ds, Data
        assumes es, nothing


;/*----------------------------------------------------------------------------
;/* Routine Name:       VramToVram
;/* Routine Type:       Public
;/* Purpose:
;/*   Blit from one parameter source to a parameter destination.
;/*   These may be within mapa or mapb
;/*   If they are both in map a then this routine takes care of overlap
;/*
;/* Variables:
;/*   None
;/*
;/* Stack Variables:
;/*   None
;/*
;/* Assumptions:
;/*   MapA is the screen
;/*   Overlaps can only occur on the screen (not in buffer areas)
;/*   IN: See below
;/*   OUT: None
;/*   SIDE EFFECTS: eax, esi, edi corrupted
;/*----------------------------------------------------------------------------

cProc           VramToVram,<NEAR,PUBLIC>

          ; Parameter definitions
        ParmD   PixelOp                 ;<B010< Pixel op to be used
        ParmB   BlitMix                 ; Mix to supply to hardware

        ParmB   From                    ; The source map
        ParmW   FromXOffset             ; The source x y offsets
        ParmW   FromYOffset

        ParmB   To                      ; The destination map
        ParmW   ToXOffset               ; The dest x y offsets
        ParmW   ToYOffset

        ParmW   BlitWidth               ; Width of the BLIT in pixels
        ParmW   BlitHeight              ; Height of the BLIT in pixels


cBegin

        memregbase
        WaitShort                       ; Wait for Eway not busy

        mov     ax, BlitWidth           ; Write out the blit width
        dec     ax
        memregwrite     dim1, ax

        mov     ax, BlitHeight          ; Write out the blit height
        dec     ax
        memregwrite     dim2, ax

        movzx   ax, BlitMix             ; Write out the mix to use
        memregwrite     mix,    ax


        movzx   ax, From                ; Get srce map number
        shl     eax, 4                  ; Make room for dest map number
        or      al, To                  ; Add in dest map number
        shl     eax, 16                 ; Move into Pixop fields


        mov     si, FromYOffset         ; Get Y offsets for later use
        mov     di, ToYOffset


        cmp     eax, MAPATOMAPA         ; Check if going from screen to screen
        jne     NoOverlap


          ; Change data according to Y overlap
        cmp     si, di                  ; IF srce is above dest
        jae     NoYOverlap              ; THEN

        or      eax, oct_dy_bit         ; Blit upwards
        mov     cx, BlitHeight          ; Generate new Y co-ordinates
        dec     cx                      ; Specify bottom edge coord
        add     si, cx                  ; si = From Y Offset
        add     di, cx                  ; di = To   Y Offset


NoYOverlap:
        shl     esi, 16                 ; Place Y offsets in upper words
        shl     edi, 16                 ; Place Y offsets in upper words

          ; Change data according to X overlap
        mov     si, FromXOffset        ; Get X offsets
        mov     di, ToXOffset
        cmp     si, di                  ; IF srce is left of dest
        jae     ExitVramToVram          ; THEN

        or      eax, oct_dx_bit         ; Blit to the left
        mov     cx, BlitWidth           ; Generate new X co-ordinates
        dec     cx                      ; Specify right edge coord
        add     si, cx
        add     di, cx
        jmp     ExitVramToVram




NoOverlap:        ; Blit was not from screen to screen, forget about overlap
        shl     esi, 16                 ; Place Y offsets in upper words
        shl     edi, 16                 ; Place Y offsets in upper words
        mov     si, FromXOffset         ; Get X offsets
        mov     di, ToXOffset



ExitVramToVram:
        memregwrite     src_map, esi     ; Write source X and Y address
        memregwrite     dest_map, edi    ; Write dest X and Y address
        or              eax, PixelOp     ; <B010< Form correct pixel operation
;<B010<        or              eax, PIXOP_BLIT  ; Form pixel operation
        memregwrite     pixel_op, eax    ; And get Eway to do it


cEnd              ; VramToVram



sEnd            Code
end

