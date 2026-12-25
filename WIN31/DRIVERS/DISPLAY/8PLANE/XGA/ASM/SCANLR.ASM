TITLE  Scanlr.asm
SUBTTL IBM Confidential
page 80,132

;/***************************************************************************
;/* Module Name:
;/*            Scanlr.asm
;/* Description:
;/*    This function scans the surface of the bitmap specified by
;/*    the lpDestDev parameter, moving either right or left, looking
;/*    for pixels which either match or do not match the colour given
;/*    in the sPhysColour parameter.
;/*    The direction, and type of comparison are indicated by the Style
;/*    parameter.
;/*
;/* Entry Points:       ScanLR
;/* Publics:            ScanLR
;/* Externals:          None
;/* Local Routines:     None
;/* Programmer:         RJN
;/* Date:               09/03/90
;/* Change Activity:
;/*     <01<  19/3/90  GT   Wait for h/w not busy before looking in buffer!!
;/*     <D33<  1/6/90  PRH  Save/restore 32-bit regs at entry and exit
;/*     <MWC< 18/6/90  MWC  Critcal Section Made
;/*   <JTG01<  1/6/91  Modify critical section to allow memory bitmaps
;                      to be handled whether or not the driver is focused
;/***************************************************************************

.286

.xlist
        include         cmacros.inc
        include         xequ.inc
        include         xmac.inc
        include         xgdidefs.inc
        include         xdata.inc
.list


STEP_LEFT       equ     00000010b       ;For testing sStyle parameter
FIND_MATCH      equ     00000001b


createSeg       _SCANLR,ScanLRSeg,word,public,CODE
sBegin          ScanLRSeg
                .386
assumes         cs,ScanLRSeg
assumes         ds,Data

;/*----------------------------------------------------------------------------
;/* Routine Name:       ScanLR
;/* Routine Type:       Public
;/* Purpose:            See description above
;/* Variables:          None
;/* Stack Variables:
;/*  sCount  - number of pixels checked so far
;/*  sMask   - mask used in 1bpp case
;/*  sRotate - rotate factor used in 1bpp case
;/* Assumptions:
;/*  Performance is not vitally important
;/*----------------------------------------------------------------------------

cProc           ScanLR,<FAR,PUBLIC>     ;<D33< save of SI,DI by macro

        ParmD   slpDestDev              ;Destination bitmap
        ParmW   sX                      ;x coord to start at
        ParmW   sY                      ;y coord of line to scan
        ParmD   sPhysColour             ;Colour to search against
        ParmW   sStyle                  ;Bit0 set = look for match
                                        ;Bit1 set = step left

        LocalW  sCount                  ;Number of pixels checked
        LocalB  sMask                   ;Used in 1bpp case
        LocalB  sRotate                 ;to check pixels within a byte

cBegin
        winentry                        ;<D33< save 32-bit regs

        les     di, slpDestDev          ;<JTG01< get dest PDEVICE struct
        mov     dx, es:[di].bmType      ;<JTG01< get device type into DX
        cmp     dx, PCBITMAP            ;<JTG01< is dest is a PC bitmap?
        jnz     Scan_DoCritSec          ;<JTG01< no, only run if focused code
        jmp     Scan_DontDoCritSec      ;<JTG01< yes, run always

Scan_DoCritSec:                         ;<JTG01<

        mov     ax,-1                   ;<MWC< Set Exit Value
        Start_Critical SectionExit      ;<MWC< And Enter Critical Section

Scan_DontDoCritSec:                     ;<JTG01<

        les     di,slpDestDev           ; Get pointer to bitmap to be scanned

          ; Check input coords are valid
        mov     ax, sX
        or      ax, ax                          ; IF x >= 0
        js      Scan_XY_Error                   ; THEN
        cmp     ax, word ptr es:[di].bmWidth    ; IF x <= bitmap width
        jae     Scan_XY_Error                   ; THEN

        mov     ax, sY
        or      ax, ax                          ; IF y >= 0
        js      Scan_XY_Error                   ; THEN
        cmp     ax, word ptr es:[di].bmHeight   ; IF y <= bitmap height
        jae     Scan_XY_Error                   ; THEN


          ; Now split depending upon type of bitmap we are dealing with
        cmp     word ptr es:[di], PCBITMAP      ; IF bitmap is NOT in PC
        je      Scan_PcBitmap                   ; THEN



public  Scan_DeviceBitmap
Scan_DeviceBitmap:
          ; Blit copy a whole line from the screen into BitBlt buffer
          ; then treat that as if it were a PC bitmap scanline

        memregbase                              ; NB Still have ds access here
        waitshort

        memregwrite pi_map_index, mapc          ; Set up map C over scan line

        mov     eax, [VramBufferBase]           ; Copy to BitBlt buffer
        memregwrite pi_map_base_ptr, eax

        mov     ax, [ScreenWidth]               ; Set widths
        dec     ax
        memregwrite pi_map_width, ax
        memregwrite Dim1, ax

        memregwrite pi_map_height, 0            ; Set heights
        memregwrite Dim2, 0

        mov     al, [CardBitsPixel]
        memregwrite pi_map_format, al
        or      al,motorola                     ; Set window access to motorola
        ioregwrite mem_access_mode,al           ; format

        memregwrite src_map.xcoord,0            ; Copy entire line
        mov     ax,sY
        memregwrite src_map.ycoord,ax
        memregwrite dest_map,0                  ; ie. dest is (0, 0)

        memregwrite mix.foreground, overpaint_mix

        memregwrite pixel_op, 28138000h         ; overpaint blit




          ; Find address offset of start position
        movzx   si, [BitsPixel]         ; Convert srce bpp to index
        shr     si, 1
        mov     cx, ShiftMaskTable[si]  ; Get srce shift/mask data
                                        ;  cl is the shift factor
        mov     si, sX                  ; Get starting x coord
        shr     si, cl                  ; Convert to bytes


          ; Set VRAM window over buffered data
        mov     al, byte ptr [VramBufferWindow]
        ioregwrite pc_vram_indx, al
        mov     ax, word ptr [VramWindow]
        mov     ds, ax                          ; NB ds access lost here



          ; Wait for the hardware to finish before continuing search
          ; NB. try to get as much work done as possible in this time
        waitshort                       ; <01< Let blit finish BEFORE searching



          ; NB. Loading bx here loses us access to the hardware
        mov     bx, si                  ; Put byte offset into bx

        jmp     Scan_SetUp




public  Scan_PcBitmap
Scan_PcBitmap:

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
        or      ax,ax                   ; if so skip calcs
        jz      SetUpSmallBMap

        mov     ax, sY
        mov     bx,es:[di].bmScanSegment
        cmp     ax,bx
        jl      SetUpSmallBMap

        xor     dx,dx
        div     bx

        mov     cx,dx

        mov     bx,es:[di].bmSegmentIndex
        mul     bx
        add     ax,word ptr es:[di].bmBits+2
        push    ax

        xor     bx,bx

        jmp     SetUpOffset

SetUpSmallBMap:
        mov     ax,word ptr es:[di].bmBits+2
        push    ax

        mov     cx,sY
        mov     bx,word ptr es:[di].bmBits

;Now we need to add the xOrg onto the Offset
;
; Offset = Offset + ( ( xOrg*Bpp ) / 8 )
;

SetUpOffset:

        mov     ax,es:[di].bmWidthBytes
        mul     cx
        add     ax,bx                           ;add in offset
                                                ;0 if not top segment

        movzx   si, es:[di].bmBitsPixel
        shr     si, 1
        mov     cx, ShiftMaskTable[si]         ; Get srce shift/mask
                                               ;  ch is the mask
                                               ;  cl is shift
        mov     bx, sX                         ;
        shr     bx, cl                         ; Convert to bytes
        add     ax,bx                          ; We need bx later
        mov     si,ax
        pop     ds

public Scan_SetUp
Scan_SetUp:

;When we get here ds:si points to the bitmap we are working in
;                 es:di points to lpDestDev structure
;                    bx is sX in Bytes

;First calculate the number of bytes to check (this includes partial ones)

        test    sStyle,STEP_LEFT                ;
        jnz     ScanLeft                        ;
ScanRight:
        mov     dx,es:[di].bmWidthBytes         ; bx = sX in bytes
        sub     dx,bx                           ; dx is our byte count
        cld                                     ; make lods inc si
        jmp     short Scan_CountSet

ScanLeft:
        mov     dx,bx                           ; bx = sX in bytes
        inc     dx                              ; dx is our byte count
        std                                     ; make lods dec si

Scan_CountSet:
        mov     bl,byte ptr sPhysColour         ; Get colour value
        mov     sCount,0                        ; Initialise pixel count


        cmp     es:[di].bmBitsPixel,8           ;
        jne     Scan_4                          ; jump if not 8bpp

;This is the code for 8Bpp case

        test    sStyle,FIND_MATCH
        jz      Not_Match_8
Match_8:
        lodsb                                   ; Get byte from bitmap
        cmp     al,bl                           ; cmp with colour
        je      Scan_Found                      ; jump if the same
        inc     sCount                          ; inc pixel count
        dec     dx                              ; check if finished
        jnz     Match_8                         ; jump if not

        jmp     Scan_Error                      ; pixel not found

Not_Match_8:
        lodsb                                   ; Get byte from bitmap
        cmp     al,bl                           ; cmp with colour
        jne     Scan_Found                      ; jump if NOT the same
        inc     sCount                          ; inc pixel count
        dec     dx                              ; check if finished
        jnz     Not_Match_8                     ; jump if not

        jmp     Scan_Error                      ; not pixel not found


Scan_4:
        cmp     es:[di].bmBitsPixel,4           ;
        jne     Scan_1                          ; jump if not 4bpp

;The design for 4bpp is as follows:-
;    The 4bpp color value is copied into both nibbles of bl
;    A mask of either 0fh or f0h is used to select the required pixel
;    A counter is used to indicate when to read the next pixel pair
;    where 0= 1 nibble, 1=full byte

                                                        ; bl holds colour
        and     bl,0fh                          ; remove redundant bits
        mov     bh,bl                           ; copy into both nibbles
        shl     bh,4                            ;
        or      bl,bh                           ;

        xor     ch,ch                           ; zero nibble count
        test    sStyle,STEP_LEFT                ; if stepping right
        sete    ch                              ; start with full byte

        mov     cl,0f0h                         ; cl = nibble mask
        mov     ax,sX                           ; to use in bit loops
        and     ax,01h                          ; test for X odd
        jz      Common_Mask_4                   ; jump if even
        not     cl                              ; if odd invert mask
        xor     ch,01h                          ; toggle count

Common_Mask_4:
        test    sStyle,FIND_MATCH
        jz      Not_Match_4

public Match_4
Match_4:
        lodsb                                   ; get two pels
Match_4_Next:
        mov     ah,al                           ; take copy
        and     ah,cl                           ; mask off a nibble

        mov     bh,bl                           ; take copy of colour
        and     bh,cl                           ; mask off a nibble

        cmp     ah,bh                           ; cmp color with pel
        je      Scan_Found                      ; jmp if match
        inc     sCount                          ; inc pel count
        not     cl                              ; invert nibble mask
        dec     ch                              ; check if need to
        jns     Match_4_Next                    ; test second nibble

        mov     ch,1                            ; set to full byte

        dec     dx                              ; check if finished
        jnz     Match_4                         ; jump if not

        jmp     Scan_Error                      ; pixel not found


public Not_Match_4
Not_Match_4:
        lodsb                                   ; get two pels
Not_Match_4_Next:
        mov     ah,al                           ; take copy
        and     ah,cl                           ; mask off a nibble

        mov     bh,bl                           ; take copy of colour
        and     bh,cl                           ; mask off a nibble

        cmp     ah,bh                           ; cmp color with pel
        jne     Scan_Found                      ; jmp if match
        inc     sCount                          ; inc pel count
        not     cl                              ; invert nibble mask
        dec     ch                              ; check if need to
        jns     Not_Match_4_Next                ; test second nibble

        mov     ch,1                            ; set to full byte

        dec     dx                              ; check if finished
        jnz     Not_Match_4                     ; jump if not

        jmp     Scan_Error                      ; pixel not found

;This is the code for 1Bpp case
Scan_1:
        mov     cx,sX                           ; Get offset into byte
        and     cl,07h                          ; of first pixel

        test    sStyle,STEP_LEFT                ; jump if going left
        jnz     Scan_Left_1                     ; else right

Scan_Right_1:
        mov     sMask,80h                       ; start at left of byte
        mov     sRotate,1                       ; move 1 right each time
        jmp     Scan_Common_1                   ;

Scan_Left_1:
        inc     cl                              ; initial rotate
        mov     sMask,01h                       ; start at right of byte
        mov     sRotate,7                       ; move 1 left each time
                                                        ; clearly = move 7 right
Scan_Common_1:
                                                        ; bl holds colour
        and     bl,01h                          ; only keep bottom bit
        xor     bx,sStyle                       ; if different we are

;This works as follows:
; If sStyle =     match (1)  & colour = 1  we look for a one
; If sStyle =     match (1)  & colour = 0  we look for a zero
; If sStyle = not match (0)  & colour = 1  we look for a zero
; If sStyle = not match (0)  & colour = 0  we look for a one
; If you look at this table you'll see that if botth bits are the same
; we want to look for a one, otherwise a zero.

        test    bl,01h                          ; if this is set
        jnz     Scan_Zero                       ; we look for zero
Scan_One:
        lodsb                                   ; get first byte
        mov     bh,sMask                        ;
        ror     bh,cl                           ; work out initial mask

        jmp     Bit_One                         ;

Byte_One:
        lodsb                                   ;get 8 pels
        cmp     al,0                            ;if all not match
        jne     Found_Byte_One                  ;keep going
        add     sCount,8

Byte_One_Entry:
        dec     dx
        jnz     Byte_One

        jmp     Scan_Error

Found_Byte_One:

        mov     bh,sMask

Bit_One:
        test    al,bh
        jnz     Scan_Found
        inc     sCount
        mov     cl,sRotate
        ror     bh,cl
        cmp     bh,sMask
        jne     Bit_One

        jmp     Byte_One_Entry           ;only get here if first pel
                                         ;falls through!

Scan_Zero:
        lodsb
        mov     bh,sMask
        ror     bh,cl

        jmp     Bit_Zero

Byte_Zero:
        lodsb                                   ;get 8 pels
        cmp     al,0ffh                         ;if all not match
        jne     Found_Byte_Zero                 ;keep going
        add     sCount,8

Byte_Zero_Entry:
        dec     dx
        jnz     Byte_Zero

        jmp     Scan_Error

Found_Byte_Zero:
        mov     bh,sMask

Bit_Zero:
        test    al,bh
        jz      Scan_Found
        inc     sCount
        mov     cl,sRotate
        ror     bh,cl
        cmp     bh,sMask
        jne     Bit_Zero

        jmp     Byte_Zero_Entry          ;only get here if first pel
                                         ;falls through!


Scan_XY_Error:
        mov     ax,8000h                        ; X or Y outside bitmap
        jmp     Scan_Exit

Scan_Error:
        mov     ax,0FFFFh                       ; Pixel not found
        jmp     Scan_Exit


public Scan_Found
Scan_Found:
        mov     ax,sX                           ; get starting x
        test    sStyle,STEP_LEFT                ;
        jnz     Scan_Found_Left                 ;
        add     ax,sCount                       ; moving right
        jmp     Scan_Exit                       ; so add count

Scan_Found_Left:
        sub     ax,sCount                       ; subtract count

Scan_Exit:
        cld

SectionExit:                            ;<MWC< Section Ends
        End_Critical

        winexit                         ;<D33< restore 32-bit regs
cEnd
sEnd

        end


