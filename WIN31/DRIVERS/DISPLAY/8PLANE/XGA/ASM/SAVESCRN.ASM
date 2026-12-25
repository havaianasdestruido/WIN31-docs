page 80,132
TITLE  savescrn.asm
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*     SaveScrn.asm
;/* Description:
;/*     The code to save/restore sections of screen bitmap to/from VRAM
;/* Entry Points:
;/*     SaveScreenBitmap
;/* Publics:            None
;/* Externals:          None
;/* Local Routines:     None
;/* Programmer:         G.Thulbourn
;/* Date:               9/3/90
;/* Global data accessed:
;/*     ScreenBitmapSaved       - Byte indicating if we have VALID data saved
;/*     SecondaryFontEnd        - Offset of next free byte of font cache
;/*     VramBufferBase          - Absolute address of start of BitBlt buffer
;/*     VramBase                - Absolute address of VRAM start
;/*  <01<   SaveScreenBufferBase  - Absolute location of Save screen buffer VRAM
;/* Change Activity:
;/*     <01<   15/3/90 GT   Use ALL memory from font end to BitBlt buffer start
;/*     <P026> 26/4/90 PRH  Allow for zero height/width rectangles
;/*     <D33<   1/6/90 PRH  Save/restore 32-bit regs at entry and exit
;/*     <MWC<  18/6/90 MWC  Critical Section Included
;/***************************************************************************


.286

; Include files
.xlist
        include         cmacros.inc
        include         xgdidefs.inc
        include         xequ.inc
        include         xmac.inc
        include         xdata.inc
.list


sBegin          Code
                .386
assumes         cs,Code
assumes         ds,Data




cProc   SaveScreenBitmap,<FAR,PUBLIC,WIN,PASCAL>  ;<D33< save of SI,DI by macro
        parmD   lpRect          ; Rectangle to save/restore
        parmW   Command         ; The command which we are asked to perform


        ; Command = 0 => Save rect
        ; Command = 1 => Restore rect
        ; Command = 2 => Discard rect

cBegin
        winentry                        ;<D33< save 32-bit regs

        xor     ax,ax                   ; <MWC< Prepare Result
        Start_Critical SectionExit      ; <MWC< For Critical Section


          ; Select out bad commands and the discard command
        mov     dx, Command                     ; Get action item
        cmp     dx, 2                           ; Check possibilities
        ja      FailExit                        ; Jump if command invalid
        je      DiscardRect                     ; Jump if command = discard


          ; Extract rectangle data from parameter data structure
        les     si, lpRect                      ; Get pointer to rect struct

        mov     di, es:[si].top                 ; Get top coord
        mov     cx, es:[si].bottom              ; Get bottom coord
        sub     cx, di                          ; Convert to a height

        shl     edi, 16                         ; Form h/w dest X,Y

        mov     di, es:[si].left                ; Get left coord
        mov     bx, es:[si].right               ; Get right coord
        sub     bx, di                          ; Convert to a width

        xor     esi, esi                        ; Set srce = (0,0)


          ; Here:
          ; bx  = Width
          ; cx  = Height
          ; dx  = Command
          ; esi = h/w Srce coord  (Default TO screen)
          ; edi = h/w Dest coord



          ; Having set up local variables jump to the relevant routine
        or      dx, dx                          ; Check the command
        jz      short SaveRect                  ; Jump if command = Save



;------------------------------------------------------------------------------
; Windows has told us that it wants to restore a rect to the screen

RestoreRect:
        cmp     ScreenBitmapSaved, TRUE         ; Is there data saved already?
        jne     FailExit                        ; If NOT so then fail

        or      cx,cx                           ;<P026> is height valid?
        jle     SuccessExit                     ;<P026> no, just return success

        or      bx,bx                           ;<P026> is width valid?
        jle     SuccessExit                     ;<P026> no, just return success

                                                ; Coords set already TO screen
        mov     edx, 028318000h                 ; Perform BLIT copy
                                                ; From map C buffer to screen

        jmp     short PerformBlit


;------------------------------------------------------------------------------
; Windows has told us that it wants to save a rect from the screen

public SaveRect         ; !!!!!
SaveRect:
        cmp     ScreenBitmapSaved, TRUE         ; Is there data saved already?
        je      FailExit                        ; If so then fail

        or      cx,cx                           ;<P026> is height valid?
        jle     SuccessExit                     ;<P026> no, just return success

        or      bx,bx                           ;<P026> is width valid?
        jle     SuccessExit                     ;<P026> no, just return success


          ; Do a calculation to see if the data will fit in our buffer area
          ; <01< Changes made to code to generate length in eax (could be > 64K)
        movzx   eax, bx                         ; <01< Put width in pels into ax
        movzx   ecx, cx                         ; <01<
        mul     ecx                             ; <01< Generate # pels in area in ax

        cmp     BitsPixel, 4                    ; IF 4bpp
        jne     short BytesCalculated           ; THEN

          ; Divide number of bytes required by two
        shr     eax, 1                          ; <01< Generate width in bytes
        inc     eax                             ; Allow for one partial byte


BytesCalculated:
; <01< Windows can at most save the WHOLE screen, which wouldn't cause edx
; <01< to fill up due to an overflow.

          ; <01< NB. Start close to VRAM buffer to avoid a font overwriting area
        mov     edx, VramBufferBase             ; <01< Address of VRAM buffer
        sub     edx, eax                        ; <01< Take away length field
        mov     SaveScreenBufferBase, edx       ; <01< Save start OFFSET

        mov     eax, SecondaryFontEnd           ; <01< Determine font address
        add     eax, VramBase                   ; <01< in absolute terms
        cmp     eax, edx                        ; <01< Fail if start <= font end
        ja      short FailExit

        mov     ScreenBitmapSaved, TRUE         ; Screen bitmap was saved OK


        xchg    esi, edi                        ; Move data FROM screen
        mov     edx, 028138000h                 ; Perform BLIT copy
                                                ; From screen to map C buffer





public PerformBlit      ; !!!!!
PerformBlit:
          ; Set up the hardware to blit to/from the buffer

        mov     ax, bx                          ; Save width before memregbase!
        memregbase                              ; Get access to h/w
        waitshort

        memregwrite pi_map_index, mapc          ; Make mapC the offscreen buffer

        dec     ax                              ; Decrement the width
        memregwrite pi_map_width, ax            ; NB no padding data
        memregwrite dim1, ax

        dec     cx                              ; Decrement the height
        memregwrite pi_map_height, cx
        memregwrite dim2, cx


        mov     eax, SaveScreenBufferBase       ; <01< Start at end of font
        memregwrite pi_map_base_ptr, eax


        mov     al, CardBitsPixel               ; Doesn't matter about Intel
        memregwrite pi_map_format, al           ; /Motorola format


        memregwrite mix.foreground, overpaint_mix  ; Write over buffer

        memregwrite src_map,  esi               ; Set Srce and dest coords
        memregwrite dest_map, edi


        memregwrite pixel_op, edx               ; Perform BLIT copy

        jmp     short SuccessExit




DiscardRect:
          ; Windows has told us that it wants to throw away any data it saved
        mov     ScreenBitmapSaved, FALSE
        jmp     short SuccessExit




          ; Exit code:
public FailExit         ; !!!!!
FailExit:
        xor     ax, ax                          ; Return failure code
        jmp     ExitPoint

public SuccessExit      ; !!!!!
SuccessExit:
        mov     ax, 1                           ; Return sucess code

ExitPoint:


SectionExit:                            ;<MWC< Section Now Ends
        End_Critical                    ;<MWC<


        winexit                         ;<D33< restore 32-bit regs
cEnd

sEnd            Code
end

