page   60,132
TITLE  Handle all the sprite functions
SUBTTL IBM Confidential
;/***************************************************************************
;/* Module Name:        Sprite.asm
;/*
;/* Description:        Provides all the cursor functions
;/*
;/*
;/* Entry Points:
;/* Publics:            Inquire
;/*                     SetCursor
;/*                     MoveCursor
;/*                     CheckCursor
;/*
;/* Externals:          NONE
;/*
;/* Local Routines:     SavePalette
;/*                     DrawSprite
;/*                     SetupSprite
;/*
;/* Programmer:         Roger Campbell
;/*
;/* Date:               04-Jan-90
;/*
;/* Change Activity:
;/*   <01<   04/04/90  GT  Get the cursor to turn off as it should!!
;/*   <P039> 15/05/90 PRH  Correct set of sTransfersToSprite so that it works
;/*                        for rectangular bitmaps as well as square ones.
;/*   <D33<  01/06/90 PRH  Save/restore 32-bit regs at entry and exit
;/*   <P136< 12/07/90 PRH  Add Start_Critical to SetCursor/MoveCursor
;/*   <P154< 25/07/90 RJN  Change to stop cursor flash - don't turn it
;/*                        off while moving it.
;/*
;/* <P0032<  13/08/91 OPG  popf in MoveCursor is replaced by RestoreInterrupt
;/*                        macro. This macro is in XMAC.INC
;/***************************************************************************
.286

.xlist
include CMACROS.INC
include xequ.inc
include xdata.inc
include xmac.inc
include xgdidefs.inc
.list

sBegin  Code

calltable       label   word

        dw      SetupSprite
        dw      DrawSprite

;       specific equates
                                        ; for savepalette
SETUP_SPRITE    equ     00              ; so the call [bx] calls SetupSprite
DRAW_SPRITE     equ     02              ; so the call [bx] calls DrawSprite

CURSOR_MOVE     equ     1
SPRITE_DIM      equ     64

dpXRate         equ     1               ; horizontal MICKY to PIXEL ratio
dpYRate         equ     2               ; vertical MICKY to PIXEL ratio

if 0               ; Temporarily comment out, as this is still in Hwsetup.asm
sEnd Code
createSeg  _INIT,InitSeg,word public,CODE
sBegin InitSeg
;/*----------------------------------------------------------------------------
;/* Routine Name:       Inquire
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Gets the mouse's mickey-to-pixel ratio, this is
;/*                     fixed at x-y of 1-2, and returns it in cursorinfo
;/*
;/* Variables:          NONE
;/*
;/*
;/* Stack Variables:    lpCursorInfo    dword ptr       cursorinfo struct
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         NONE
;/*
;/* Exit:
;/*      <register>     <description>
;/*          AX         number of bytes written to data structure
;/*
;/* Used:
;/*
;/* Code:
;/*     Get pointer to cursorinfo structure
;/*     Fill horizontal `mickey to pixel' ratio
;/*     Fill vertical `mickey to pixel' ratio
;/*     Return AX = number of bytes copied
;/*
;/*----------------------------------------------------------------------------
cProc   Inquire, <FAR, PUBLIC>          ;<D33< save of SI,DI by macro

        parmD   lpCursorInfo

cBegin
.386
        winentry                            ;<D33< save 32-bit regs

        les     di, lpCursorInfo            ; address of CURSORINFO into ES:DI
        mov     word ptr es:[di], dpXRate   ; horizontal MICKY to PIXEL ratio
                                            ; into return string
        mov     word ptr es:[di+2], dpYRate ; get vertical MICKY to PIXEL ratio
                                            ; into return string
        mov     ax, 4                       ; return num bytes passed in AX

        winexit                             ;<D33< restore 32-bit regs
cEnd

sEnd InitSeg
sBegin Code
endif
;/*----------------------------------------------------------------------------
;/* Routine Name:       SetCursor
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            This routine sets the bitmap that defines the cursor
;/*                     shape. Each call replaces the previous bitmap with
;/*                     the one pointed to by lpCursorshape. If the pointer
;/*                     is null, the cursor has no shape and its image is
;/*                     removed from the screen.
;/*
;/* Variables:          CursorX         word    current X coordinate
;/*                     CursorY         word    current Y coordinate
;/*                     CurHotX         word    point within cursor to start
;/*                     CurHotY         word    point within cursor to start
;/*                     CurHeight       byte    Height of sprite in pixels
;/*
;/*
;/*
;/*
;/* Stack Variables:    lpCursorShape   dword ptr       cursorshape struct
;/*                                                     specifies appearance
;/*
;/* Assumptions:
;/*
;/* Entry:
;/*      <register>     <description>
;/*         NONE
;/*
;/* Exit:
;/*      <register>     <description>
;/*         NONE
;/*
;/* Code:
;/*     If pointer is zero
;/*        disable sprite
;/*     Else
;/*     {
;/*        Copy variables from stack into driver global storage
;/*        Calculate start address of second bitmap
;/*        Calculate number of dwords of data to send to expressway
;/*        FOR whole bitmap
;/*           Insert alternate bits from each bitmap into sTempBitmap
;/*        save palette and send to expressway
;/*     }
;/*     Return
;/*
;/*
;/*----------------------------------------------------------------------------
;       The structure is as follows :-
;
;       CursorShape     =       Cursor Data structure
;       {
;       word    CsHotX          A point within the cursor shape to be aligned
;                               with the cursor position when displaying the
;                               cursor. Negative coords are allowed so the
;       word    CsHotY          'Hot Spot' may lie outside the cursor shape.
;       word    CsWidth         Width of cursor shape in pixels
;       word    CsHeight        Height of cursor shape in raster lines
;       word    CsWidthBytes    Width of cursor shape in bytes. Currently four
;       word    CsColour        Format of colour information in pixel array.(0)
;       byte(s) CsBits          Array of two masks defining cursor shape. The
;                               first being the AND mask the second the XOR mask
;                               The number of bytes =
;                                   (CsWidth * CsHeight * 2) / BitsPerPixel
;       }
;----------------------------------------------------------------------------

cProc   SetCursor, <PUBLIC, FAR>,       ;<D33< save of SI,DI by macro

        parmD   lpCursorShape

        localb  sTransfersToSprite
        localV  sTempBitmap,1024        ;  256 bytes for a 32 by 32 cursor
                                        ; 1024 bytes for a 64 by 64 cursor
cBegin
.386
        winentry                        ;<D33< save 32-bit regs
        assumes ds,data
        assumes cs,code

        mov  ax,1                       ;<P136< Set result for critical failure
        Start_Critical  SectionExit     ;<P136< Test critical section

        push    ecx                     ; save 32-bit registers
        cmp     seg_lpCursorShape, 0    ; check if pointer is zero
        jnz     short DoSetup           ; If 0, has no shape (invisible).
        mov     CursorTurnedOn, FALSE   ; <01< No cursor
        mov     ax, sprite_hwinvis      ; set sprite to invisible
        ioregwrite      index, ax
        jmp      ExitSet
DoSetup:
        mov     CursorTurnedOn, TRUE    ; <01< Cursor should be displayed now
        or      CursorState,CURSOR_MOVE ; mark new state as `busy moving'
        les     si, lpCursorShape       ; save the following cursor parameters
        mov     ax, es:[si].CsHotX      ; in global storage 'cos MoveCursor
        mov     CurHotX, ax             ; will need them.
        mov     ax, es:[si].CsHotY
        mov     CurHotY, ax

        mov     bx, es:[si].CsWidth     ;<P039> use BX for width
        mov     ah,SPRITE_DIM           ; set up the x preset for draw
        sub     ah,bl                   ;<P039> sprite never > 64 x 64
        mov     al,horiz_sprite_preset
        mov     SavedHSpritePreset,ax

        mov     ax, es:[si].CsHeight    ;<P039> use AX for height
        mov     CurHeight, al           ;<P039> save the cursor pixel height
        mov     ah,SPRITE_DIM           ; set up the y preset for draw
        sub     ah,al                   ;<P039> sprite never > 64 x 64
        mov     al,vert_sprite_preset
        mov     SavedVSpritePreset,ax

        mov     ax, es:[si].CsHeight    ;<P039> BX still = width
        mul     bx                      ;<P039> Ht * Wdth / 8
                                        ; = bytes to transfer
        shr     ax, 3                   ; (gives loop count)
        shr     bx, 4                   ;<P039> width*2/(8*4) = number of
        mov     sTransfersToSprite, bl  ;<P039> packed pixel double-words to
                                        ;<P039> transfer per line

        mov     cx, ax                  ; save loop count
        mov     bx, ax                  ; save offset between tables

        push    ds
        push    es                      ; segment from lpCursorshape
        pop     ds
        push    ss
        pop     es                      ; table lies in our stack segment
        lea     di, sTempBitmap         ; get the offset
MakeSprite:
        push    cx
        mov     cx,4                    ; do next eight bits from two bytes
        mov     ah, [si].CsBits         ; get the AND mask
        mov     dh, [si+bx].CsBits      ; get the XOR mask
MakeByte:
        rol     dh, 1                   ; get the next bit in carry from XOR
        rcr     al, 1                   ; insert bit into al
        rol     ah, 1                   ; get the next bit in carry from AND
        rcr     al, 1                   ; insert bit into al
                                        ; put the AND bit in al
        loop    MakeByte                ; done the byte ?
        stosb
        mov     cx, 4                   ; do next eight bits from two bytes
MakeNextByte:
        rol     dh, 1                   ; get the next bit in carry from XOR
        rcr     al, 1                   ; insert bit into al
        rol     ah, 1                   ; get the next bit in carry from AND
        rcr     al, 1                   ; insert bit into al
        loop    MakeNextByte            ; done the byte ?
        stosb
        inc     si
        pop     cx
        loop    MakeSprite              ; have we done the whole bitmap ?
        pop     ds

        mov     bx, SETUP_SPRITE        ; setup call type from savepalette
        call    SavePalette             ; save context
        and     CursorState,NOT CURSOR_MOVE ; allow mouse to redraw
        mov     ax,1                    ;return success code
ExitSet:
        pop     ecx

SectionExit:                    ;<P136< Skip Critical Section Target
        End_Critical            ;<P136< Critical Section Complete Code

        winexit                         ;<D33< restore 32-bit regs
cEnd
;/*----------------------------------------------------------------------------
;/* Routine Name:       MoveCursor
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Moves the cursor to the given coordinates whether
;/*                     or not the cursor is displayed.
;/*                     This function is called at mouse interrupt time
;/*                     and consequently may even interrupt its own processing.
;/*
;/* Variables:          CursorX         word    current X coordinate
;/*                     CursorY         word    current Y coordinate
;/*                     CursorState     byte    flag to guard against reentry
;/*
;/*
;/* Stack Variables:    absX    word    X screen coordinate
;/*                     absY    word    Y screen coordinate
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         NONE
;/*
;/* Exit:
;/*      <register>     <description>
;/*         NONE
;/*
;/* Code:
;/*     Disable interrupts
;/*     set state as currently in cursor code
;/*     get new X & Y coordinates and save in driver global storage
;/*     restore interrupt state
;/*     IF previous state NOT in cursor code
;/*        save palette and redraw sprite
;/*     Return
;/*
;/*----------------------------------------------------------------------------
cProc   MoveCursor, <PUBLIC, FAR>       ;<D33< save of SI,DI by macro

        Parmw   absX
        Parmw   absY

cBegin
        winentry                        ;<D33< save 32-bit regs

        mov  ax,1                       ;<P136< Set result for critical failure
        Start_Critical  Section_Exit    ;<P136< Test critical section

        pushf
        cli
        mov     cl, CursorState
        or      CursorState, CURSOR_MOVE; mark new state as `busy moving'
        mov     ax, absX                ; get the X-coordinate
        mov     bx, absY                ; get the Y-coordinate
        mov     CursorX, ax             ; save for the move
        mov     CursorY, bx             ;   "   "   "   "
;<P0032<        popf                            ; restore interrupt state
        RestoreInterrupt b              ; <P0032< use register bx
        cmp     cl, 0                   ; check if re-entered
        jnz     short MoveCursorExit    ; If so, then we can't do a lot.
                                        ; if re-interrupted CursorX & Y will
                                        ; always be a valid pair but not
                                        ; necessarily the original pair.
        mov     bx, DRAW_SPRITE         ; setup the call type from savepalette
        call    SavePalette             ; OK, do the move.
        and     CursorState, NOT CURSOR_MOVE
        mov     ax,1                    ;return success code

MoveCursorExit:

Section_Exit:                   ;<P136< Skip Critical Section Target
        End_Critical            ;<P136< Critical Section Complete Code

        winexit                         ;<D33< restore 32-bit regs
cEnd
;/*----------------------------------------------------------------------------
;/* Routine Name:       SavePalette
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Save the common palette registers, do our work then
;/*                     restore the registers, since we may have
;/*                     interrupted someone who was using them.
;/*
;/*
;/* Variables:          NONE
;/*
;/*
;/* Stack Variables:    NONE
;/*
;/* Assumptions:        NONE
;/*
;/* Entry:
;/*      <register>     <description>
;/*         BX          indicates which procedure to call
;/*
;/* Exit:
;/*      <register>     <description>
;/*         NONE
;/* Code:
;/*     Save palette registers
;/*     Call either drawsprite or setupsprite
;/*     restore palette registers
;/*
;/*----------------------------------------------------------------------------
SavePalette     proc    near

; Use ioregread to set up dx to point to the index register
; thereafter we will refrain from using the macro on account of speed,
; since we are always using the index register and the extra overhead of
; 6 cycles per access seems excessive.
;
;       Save common palette registers
;
        ioregread    al, index
        push    ax              ; save state of index

        mov     al, sprite_index_lo
        out     dx, al          ; set up the index
        in      ax, dx          ; read the data byte
        push    ax              ; save state of sprite index lo

        mov     al, sprite_index_write_hi
        out     dx, al          ; set up the index
        in      ax, dx          ; read the data byte
        push    ax              ; save state of sprite index hi

        mov     al, palette_red
        out     dx, al          ; set up the index for red
        in      ax, dx          ; read the data byte
        push    ax              ; save the red

        mov     al, palette_green ; point to the green
        out     dx, al          ; set up the index for green
        in      ax, dx          ; read the data byte
        push    ax

        mov     al, palette_blue ; point to the blue
        out     dx, al          ; set up the index for red
        in      ax, dx          ; read the data byte
        push    ax

        mov     al, sprite_save_restore
        out     dx, al          ; set up the index for prefetch
        in      ax, dx          ; read the data byte
        push    ax

;       mov     ax, sprite_hwinvis      ; <P154< set sprite to invisible
;       out     dx, ax                  ; <P154< MUST be done before writing to
                                        ; <P154< any sprite regs NOT just RAM!

        call    word ptr [bx+calltable] ; DrawSprite or SetupSprite.
;
; dx still points to the index register
;
; Restore common palette registers
;                               ; note AL still points
                                ; to the relevent port when
                                ; ax is popped. AH has data.

        pop     ax
        out     dx, ax          ; sprite_save_restore

        pop     ax
        out     dx, ax          ; palette_blue

        pop     ax
        out     dx, ax          ; palette_green

        pop     ax
        out     dx, ax          ; palette_red

        pop     ax
        out     dx, ax          ; sprite_index_write_hi

        pop     ax
        out     dx, ax          ; sprite_index_lo

        pop     ax
        out     dx, al          ; index
        ret

SavePalette     endp
;/*----------------------------------------------------------------------------
;/* Routine Name:       DrawSprite
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Reposition the cursor at CursorX, CursorY
;/*
;/*
;/*
;/* Variables: CursorX                 word    current X coordinate
;/*            CursorY                 word    current Y coordinate
;/*            CurHotX                 word    point within cursor to start
;/*            CurHotY                 word    point within cursor to start
;/*            SavedHSpritePreset      word    preset value to out to E'way
;/*            SavedVSpritePreset      word    preset value to out to E'way
;/*
;/*
;/*
;/* Stack Variables:    NONE
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         dx          index register on expressway
;/*
;/* Exit:
;/*      <register>     <description>
;/*         dx          index register on expressway
;/*
;/* Code:
;/*     Set sprite to invisible
;/*     adjust start X-position of sprite
;/*     IF (cursor off-screen to left)
;/*     {
;/*        set preset to display remaining part of sprite
;/*        set X-Coord to zero
;/*     }
;/*     ELSE
;/*     {
;/*        set preset to display 32 pixel width sprite
;/*        set X-Coord to supplied value
;/*     }
;/*     adjust start Y-position of sprite
;/*     IF (cursor off-screen to top)
;/*     {
;/*        set preset to display remaining part of sprite
;/*        set Y-Coord to zero
;/*     }
;/*     ELSE
;/*     {
;/*        set preset to display 32 pixel height sprite
;/*        set Y-Coord to supplied value
;/*     }
;/*     set sprite visible
;/*     Return
;/*
;/*----------------------------------------------------------------------------
DrawSprite      proc    near

DoXCoord:
        mov     bx, CursorX             ; Subtract hot position within cursor
        sub     bx, CurHotX             ; from cursor position. Gives edge of
                                        ; sprite coords.

        jns     short XOnScreen         ; If result is negative (off left of
                                        ; screen)

        neg     bx                      ; Negate result
        mov     ax, SavedHSpritePreset ; Write to hardware sprite
        add     ah, bl                  ; preset x
        out     dx, ax

                                                ; Set hardware sprite
        mov     ax, horiz_sprite_start_lo       ; load al, clear ah
        out     dx, ax                          ; set Xcoord low byte
        mov     al, horiz_sprite_start_hi
        out     dx, ax                          ; set Xcoord high byte

        jmp     short DoYCoord


XOnScreen:                              ; If result positive
                                        ; Write to hardware sprite
                                        ; x = 64 - CurWidth
        mov     ax, SavedHSpritePreset ; Write to hardware sprite
        out     dx, ax

        mov     al, horiz_sprite_start_lo
        mov     ah, bl                  ; get the low byte
        out     dx, ax                  ; set Xcoord low byte
        mov     al, horiz_sprite_start_hi
        mov     ah, bh                  ; get the high byte
        out     dx, ax                  ; set Xcoord high byte

                                        ; Set hardware sprite preset x = 0

DoYCoord:
        mov     bx, CursorY     ; Subtract hot position within cursor
        sub     bx, CurHotY     ; from cursor position. Gives edge of
                                ; sprite coords.
        jns     short YOnScreen ; If result is negative (off top of
                                ; screen)
        neg     bx              ; Negate result

                                ; Write to hardware sprite preset y
        mov     ax, SavedVSpritePreset
        add     ah, bl
        out     dx, ax
                                                ; Set hardware sprite y = 0
        mov     ax, vert_sprite_start_lo        ; load al, clear ah
        out     dx, ax
        mov     al, vert_sprite_start_hi
        out     dx, ax
        jmp     short SpriteOn


YOnScreen:                                      ; result positive
                                                ; Write to hardware sprite y
        mov     ax, SavedVSpritePreset          ; set preset = 64 - CurHeight
        out     dx, ax

        mov     al, vert_sprite_start_lo        ; set vertical position
        mov     ah, bl
        out     dx, ax
        mov     al, vert_sprite_start_hi
        mov     ah, bh
        out     dx, ax

SpriteOn:
        cmp     CursorTurnedOn, FALSE           ; <01< Don't turn cursor on
        je      ExitDrawSprite                  ; <01< if it shouldn't be
        mov     ax, sprite_hwvis        ; set sprite to visible
        out     dx, ax

ExitDrawSprite:                                 ; <01<
        ret


DrawSprite      endp
;/*----------------------------------------------------------------------------
;/* Routine Name:       SetupSprite
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Setup the cursor data in E'way SRAM
;/*
;/*
;/*
;/* Variables: SavedHSpritePreset   word    preset value to out to E'way
;/*            SavedVSpritePreset   word    preset value to out to E'way
;/*            CurHeight               byte    Height of sprite in pixels
;/*
;/*
;/* Stack Variables:    sTransfersToSprite      byte    no. of dwords to output
;/*                     sTempBitmap             array   table of sprite data
;/*
;/* Assumptions:        A cursor bitmap is a whole number of dwords wide
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         dx          index register on expressway
;/*
;/* Exit:
;/*      <register>     <description>
;/*         dx          index register on expressway
;/*
;/* Code:
;/*     Set sprite to invisible
;/*     select relevent area of sprite data ram
;/*     setup to receive data
;/*     set address to data port
;/*     For ( each displayed scanline of sprite)
;/*     {
;/*        Output padding dwords to undisplayed Ram in Sprite width
;/*        Output data dwords to sprite
;/*     }
;/*     set colour 0 and colour 1 for sprite
;/*     draw the sprite
;/*     Return
;/*
;/*----------------------------------------------------------------------------
SetupSprite     proc    near

        mov     ax, sprite_hwinvis      ; <P154< set sprite to invisible
        out     dx, ax                  ; <P154< MUST be done before writing to
                                        ; <P154< any sprite regs NOT just RAM!

        push    dx
        mov     al, SavedVSpritePreset.high_byte
        mov     bl, SPRITE_DIM / 4
        mul     bl
        mov     bx, ax

        mov     al, sprite_index_lo     ; start writing data at offset in sprite
        mov     ah, bl                  ;
        out     dx, ax                  ;
        mov     al, sprite_index_write_hi
        mov     ah, bh                  ; high byte
        out     dx, ax
        mov     al, sprite_data         ; set up for data reg
        out     dx, al
        add     dx, dataio-index        ; set up to data port
        lea     esi, sTempBitmap        ; get address of table
        xor     ecx, ecx
;       mov     eax, 0AAAAAAAAh         ; set to transparent (unnecessary)
        mov     cl, CurHeight           ;
LoadSprite:
        push    cx
        mov     cl, SavedHSpritePreset.high_byte
        shr     cl, 4
        cmp     cl,0
        jnz     PadOut
        mov     cl,64/4
        jmp     short SendLine
PadOut:
        out     dx, eax
        loop    PadOut
        mov     cl, sTransfersToSprite  ; loop count
SendLine:
rep     outs    dx,dword ptr ss:[si]    ; send to sprite ram
        pop     cx
        loop    LoadSprite
        pop     dx                      ; restore index to dx
;****************************************
; Windows does not pass a colour to us to define the sprite, so we
; have power!! How about pukey pink or yukky yellow ! Okay, Okay white then.
;
        mov     ah, 00h
        mov     al, sprite_colour_0_red         ; first the colour 0 values
        out     dx, ax
        mov     al, sprite_colour_0_green
        out     dx, ax
        mov     al, sprite_colour_0_blue
        out     dx, ax
        mov     ah, 0ffh
        mov     al, sprite_colour_1_red         ; next the colour 1 values
        out     dx, ax
        mov     al, sprite_colour_1_green
        out     dx, ax
        mov     al, sprite_colour_1_blue
        out     dx, ax
;****************************************
        call    DrawSprite
        ret

SetupSprite     endp

;/*----------------------------------------------------------------------------
;/* Routine Name:       CheckCursor
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            This function is called on EVERY timer tick interrupt.
;/*                     It allows the cursor to be displayed if it is no longer
;/*                     excluded. Since we have a hardware cursor which will
;/*                     never be excluded this routine has no function.
;/* Variables:
;/*
;/*
;/*
;/* Stack Variables:    NONE
;/*
;/* Assumptions:
;/*
;/*
;/*
;/* Entry:
;/*      <register>     <description>
;/*         NONE
;/*
;/* Exit:
;/*      <register>     <description>
;/*         NONE
;/*
;/*
;/*
;/*
;/*
;/*----------------------------------------------------------------------------
cProc   CheckCursor, <FAR,PUBLIC>       ;<D33< save of SI,DI by macro
cBegin

; Do nothing at all. 'Pity windows can't decide we've got a hardware cursor, so
; not bother calling us.
;       winentry                        ;<D33< save 32-bit regs
;       winexit                         ;<D33< restore 32-bit regs
cEnd

sEnd
end
