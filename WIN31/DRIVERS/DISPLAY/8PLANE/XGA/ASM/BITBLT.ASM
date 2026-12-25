page            ,132
TITLE  BITBLT.ASM
SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:
;/*  BitBlt
;/* Description:
;/*  The code which deals with BLITs performed via the card
;/*  Forms necessary buffers, decodes ROP and performs copies required
;/* Entry Points:
;/*  None
;/* Publics:
;/*  BitBlt             - Perform function required of this module
;/* Externals:
;/*  BlockToVram        - Copy PC bitmap to a buffer
;/*  ReadScreen         - Copy buffer back to PC bitmap
;/*  HandleBrush        - Pattern into a buffer/screen
;/*  VramToVram         - Copy from one Vram area to another
;/*  VramBppConvert     - Copy one Vram area to a Vram buffer, changing bpp
;/* Local Routines:
;/*  DecodeRasterOp     - Perform necessary steps to decode a raster op
;/* Programmer:  G.Thulbourn
;/* Date:        19/3/90
;/* Version:     3.6
;/* Change Activity:
;/*  <01<    GT  -           Change to work at dest bpp, not card bpp
;/*  <02<    GT  -           Change to identify bitmaps by their address
;/*  <03<    GT  -           Work with unaligned data to/from the PC
;/*  <04<    GT  -           Lower level routines set Dim1 Dim2 and Vram window
;/*  <05<    GT  -           VramBppConvert routine parameters changed
;/*  <06<    GT  - 27/02/90  Bug fix: expand into CORRECT buffer!!!
;/*  <07<    GT  - 27/02/90  Bug fix: Get buffer offsets correct
;/*  <08<    GT  - 19/03/90  Changed translation code
;/*  <09<    GT  - 19/03/90  Horizontal banding added
;/*  <10<    GT  - 02/04/90  Overlapped horizontal banding added
;/*  <D33<   PRH - 01/06/90  Save/restore 32-bit regs at entry and exit
;/*  <MWC<   MWC - 18/06/90  Critical Section Coding
;/*  <P117<  GT  - 19/06/90  Ensure pattern aligned when banding
;/* <wet01>  WET - 06/06/90  Change to force all mono->mono (with mono pen
;/*                          or brush) to execute irregardless of driver
;/*                          focus state.  Also added checks for null
;/*                          drawmode segment.
;/*  <B010<  PRH - 20/6/91   ROPs 0 and 256 are now performed without the use
;/*                          of a brush (some apps don't pass a brush for these
;/*                          ROPs, and we can manage quite well without.)
;/*  <P0013< OPG - 23/07/91  Palette Management Problem - Bitmap that need
;/*                          to reset system palette is not displayed of the
;/*                          right color.This is becaused bitblt translate the
;/*                          color to the current system palette which at this
;/*                          moment is not the bmp palette. Subsequently the
;/*                          system palette is changed to the bmp palette but
;/*                          the bmp was not translated according to this new palette.
;/*                          The solution is not to do any translate in the 1st
;/*                          place! This is achieved by maintaining another flag
;/*                          PaletteXlateFlag and BlockToVram will call a Translate
;/*                          or Fast according to this PaletteXlateFlag.
;/*  <P0038< OPG - 16/09/91  NULL DrawMode is check at the very begining and
;/*                          caused the BitBlt to process only those calls
;/*                          that DrawMode is not NULL. This is incorrect and
;/*                          this NULL DrawMode check is moved to dmBitBlt which
;/*                          this NULL check is meant for.
;/***************************************************************************
;/*
; NB. Since it is NOT possible to access variables like this:
;     push      [bp + XXX]   [edx * 2]
; ie.           Local var    Index
; , the cmacros won't work for us, and parameters accessed in this way have to
; be placed in the data segment.
; If ebp were available in the macro we wouldn't need to have fudged it!

; NB. It should be possible to pass all parameters with arg
; However, when I want to say   arg word ptr xxxxxx, it replaces it by
; push word. Hence I have to push ALL parameters myself. I don't like it either


.286
.xlist
        include         cmacros.inc
        include         xmac.inc        ; Global definitions
        include         xequ.inc
        include         xgdidefs.inc    ; For lpDestDev structure etc..
        include         xdata.inc       ; General data definitions
.list

public PaletteXlateFlag  ;<P0013< This is for BlockToVram in llevblit.asm



sBegin  Data
        include         xrop.inc        ; Raster operation code templates

        PaletteXlateFlag db 0           ;<P0013< Requires color translation?

sEnd    Data



externFP    dmBitBlt                    ; <wet01> in XBITBLT.ASM
externFP    ChkAllMono                  ; <wet01> in XBITBLT.ASM



sBegin  Code
.386

XlateBitMask    label   word            ;<P0013< Added
        dw      0                       ;<P0013< no source --> patcopy of some sort
        dw      0ac0h                   ;<P0013< w/ source --> may involve bitmap

        assumes cs, Code
        assumes ds, Data
        assumes es, nothing



          ; Lower level routines:
        externNP  VramToVram                    ; Defined in VRAMVRAM.ASM

        externNP  VramBppConvert                ; Defined in LLEVBLIT.ASM
        externNP  BlockToVram                   ; Defined in LLEVBLIT.ASM
        externNP  ReadScreen                    ; Defined in LLEVBLIT.ASM

        externNP  HandleBrush                   ; Defined in BRUSH.ASM

        externFP  TranslateBrush                ; Defined in TBINIT.ASM
        externFP  TranslateDrawMode             ; Defined in TBINIT.ASM



;/*----------------------------------------------------------------------------
;/* Routine Name:       BitBlt
;/* Routine Type:       Public
;/* Purpose:
;/*   To perform 3 term ROP BLITs via the card.
;/*   Form necessary buffers, fill them, then decode ROP and perform
;/*   necessary mixes with them. Worry about banding and overlap TOO.
;/*   Also carries out all the necessary clipping, (why doesn't Windows?!)
;/*
;/* Variables:
;/*   VramBufferBase    - Absolute address of buffer area
;/*   BitsPixel         - Number of bits/pixel in usable format
;/*   CardBitsPixel     - Number of bits/pixel in card format
;/*   SrceXOffset       - X offset of source in buffered & nonbuffered cases
;/*   SrceYOffset       - Y
;/*   DestXOffset       - X offset of dest in buffered & nonbuffered cases
;/*   DestYOffset       - Y
;/*
;/*
;/* Constants:
;/*   PCBITMAP          - Bitmap descriptor code for a PC bitmap
;/*   BANDUP/BANDDOWN   - Used for setting direction of banding
;/*   BANDLEFT/BANDRIGHT
;/*   BUFFERED/
;/*   NONBUFFERED       - Select offset for buffered/non-buffered data
;/*   BITBLTACCELERATE  - Indicate when no translate needed
;/*
;/* Global Data:
;/*   BlitMap           - Indicate maps occupied by buffered/non-buffered data
;/*   PaletteFlags      - Indicate if translate required
;/*   ShiftMaskTable    - Allow rounding/aligning at various bpp
;/*
;/* Stack Variables:
;/*   See below
;/*   The following had to be taken off the stack and placed in
;/*   the data segment because the 80386 can't do:
;/*       mov ax, word ptr [bp + 10][edx * 2]
;/*        ; Two field variables indicating offset used by this process
;/*        ;   s..Offset[0] = Offset of non-buffered data
;/*        ;   s..Offset[2] = Offset of buffered data (if it exists)
;/*        ; LocalD  SrceXOffset
;/*        ; LocalD  SrceYOffset
;/*        ; LocalD  DestXOffset
;/*        ; LocalD  DestYOffset
;/*
;/*
;/* Assumptions:
;/*   Screen is 4 or 8bpp
;/*   Dim1 and Dim2 AND Vram window are set by lower level routines
;/*   Horizontal banding is present for functionality NOT performance
;/*   PC bitmaps can be only 32K wide, (since coords are -32K to +32K)
;/*   IN:  as parameters
;/*         lpDestDev   - Destination descriptor
;/*         DestxOrg    - Destination x address
;/*         DestyOrg                  y
;/*         lpSrcDev    - Source descriptor
;/*         SrcxOrg     - Source x address
;/*         SrcyOrg              y
;/*         xExt        - Blit width
;/*         yExt               height
;/*         Rop         - Required ROP code
;/*         lpMyPBrush  - Pointer to brush strcuture if required
;/*         lpDrawMode  - Draw mode
;/*
;/*   OUT:             None
;/*   SIDE EFFECTS:    All registers overwritten
;/*----------------------------------------------------------------------------

cProc           BitBlt,<FAR,PUBLIC>     ;<D33< save of SI,DI replaced by macro

        parmD   lpDestDev               ; pointer to destination's PDEVICE
        parmW   DestxOrg                ; X-origin on destination bitmap
        parmW   DestyOrg                ; Y-origin on destination bitmap
        parmD   lpSrcDev                ; pointer to source's PDEVICE
        parmW   SrcxOrg                 ; X-origin on source bitmap
        parmW   SrcyOrg                 ; Y-origin on source bitmap
        parmW   xExt                    ; length in X
        parmW   yExt                    ; length in Y
        parmD   Rop                     ; tertiary raster operation code
        parmD   lpMyPBrush              ; pointer to physical brush
        parmD   lpDrawMode              ; pointer to DRAWMODE data structure

; Local variable definitions for the bit blit routine
        LocalW  sBufferLines            ; Number of lines in current band
        LocalW  sBufferInc              ; Size of buffer in bytes


        LocalB  sHorzBandingRequired    ; <09< Is horizontal banding necessary?
        LocalB  sHorzBandDirection      ; <10< Banding goes left or right?

        LocalB  sVertBandingRequired    ; Is vertical banding necessary?
        LocalB  sVertBandDirection      ; Banding goes up or down?



          ; Variables indicating if buffers have been defined or not
          ; Note that these are use to index into a coordinate strcuture
          ; and thus must be 1 if buffer used, 0 (NONBUFFERED) if not
        LocalB  sPCDestBuffered         ; Is the dest buffered from the PC?
        LocalB  sDestCopyBuffered       ; Could be from VRAM OR PC
        LocalB  sPCSrceBuffered         ; Is the srce buffered from the PC?
        LocalB  sVRAMSrceBuffered       ; <01< Is the srce buffered from VRAM?
          ; <01< NB. These latter two can not BOTH be set


        LocalW  sDestBufferOffset       ; Offset of buffers within VRAM window
        LocalW  sSrceBufferOffset       ; ie. address offset

        LocalW  sDestCopyYOffset        ; Y offset of bffers from start of MapB
                                        ; Offsets for others are in sY..Offset
        LocalW  sSrceEndYOffset         ; Y offset of the end of the source
        LocalW  sWidthToGo              ; <09< Number of pels left to band horz


          ; <01< Variables used to hold the dest bpp
        LocalB  sDestBitsPixel          ; <01< Dest bpp as read from BITMAP
        LocalB  sDestCardBitsPixel      ; <01< Dest bpp in card format
        LocalB  sSrceBitsPixel          ; <01< Dest bpp as read from BITMAP

          ; <02< Variables to uniquely identify the bitmaps were dealing with
        LocalD  sSrceBits               ; <02< Pointer to bitmap definition
        LocalD  sDestBits               ; <02<    "          "        "



        LocalW  sSrceByteWidth          ; <03< No. bytes to bring from PC srce
        LocalW  sDestByteWidth          ; <03< No. bytes to bring from PC dest

        LocalW  sByteBufferWidth        ; <03< Byte width of VRAM buffer (mapB)
        LocalW  sPixelBufferWidth       ; <03< Pixel width of VRAM buffer (mapB)

        localB  BoardBltFlags           ;<P0013< Save ROP's flag to test whether
                                        ;<P0013< this ROP has a src operand.
        localW  DestType                ;<P0013< Save bmp's Dest dev type


cBegin
        winentry                        ;<D33< save 32-bit regs

        ; <wet01> Original location of Start_Critical macro

        mov     ax, 1                   ; <wet01> Set up to void operation

;<P0038<        mov     bx, seg_lpDrawMode      ; <wet01> Check for null drawmode
;<P0038<        cmp     bx, 0                   ; <wet01> Null ?
;<P0038<        je      Section_Exit            ; <wet01> Yes, so void it.

        arg     lpSrcDev                ; <wet01> set up call
        arg     lpDestDev               ; <wet01> set up call
        arg     <0h, 0h>                ; <wet01> set up call, no pen
        arg     lpMyPBrush              ; <wet01> set up call
        cCall   <FAR PTR ChkAllMono>    ; <wet01> Call checking function
        cmp     ax, OUTALLMONO          ; <wet01> mono?
        jnz     UseBoard                ; <wet01> Not mono, check focus

        ; <wet01> Well its for special processing.

        arg     <lpDestDev,  DestxOrg,   DestyOrg>
        arg     <lpSrcDev,   SrcxOrg,    SrcyOrg>
        arg     <xExt,       yExt>
        arg     <Rop,        lpMyPBrush, lpDrawMode>

        cCall   dmBitBlt                ; <wet01> yes, call s/w only
        jmp     RtnFromDmBitBlt         ; <wet01> set return and return

        ; <wet01> Moved macro to here.  Only use it if the dest is NOT a
        ;         "wholly" monochrome operation (see ChkAllMono()).

UseBoard:                               ; <wet01> Added label
        mov  ax,1                       ;<MWC< Set result for critical failure
        Start_Critical  Section_Exit    ;<MWC< Test critical section

        cld             ; Set direction = Up

          ; Calculate the number of buffers required & perform clipping
          ; Maintain   xExt in cx
          ;            yExt in dx   during this process

        mov     cx, xExt
        mov     dx, yExt

          ; NB. I SHOULD clip this to ensure that width and height are
          ; not negative, but Microsoft don't on the VGA or 8514 driver
          ; so I'd BETTER support that 'feature'.
          ; or    cx, cx
          ; jle   GoodExitBitBlt
          ; or    dx, dx
          ; jle   GoodExitBitBlt


;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
;+ DEAL WITH DESTINATION +++++++++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public DealWithDestination      ; !!!!
DealWithDestination:

          ; Start looking to see if we need a destination buffer
        les     bx, lpDestDev           ; Get pointer to dest device data struct

        ;<P0013< Save Dest dev type
        mov     ax, es:[bx].bmType      ;<P0013<
        mov     DestType, ax            ;<P0013<

          ; Put BitsPixel in here to operate in card bpp format
        mov     al, es:[bx].bmBitsPixel ; <01< Get destination bpp
        mov     sDestBitsPixel, al      ; <01<
        mov     eax, es:[bx].bmBits     ; <01< Get pointer to dest bitmap
        mov     sDestBits, eax          ; <01<


        cmp     es:[bx].bmType, PCBITMAP; Check type of dest,0 => PC  >0 => VRAM
        sete    sPCDestBuffered         ; Set flag = 1 if dest is PC, else 0
        je      short ClipDestXRight    ; If dest is PC then go on to clip it

          ; The dest wasn't the PC, so it must be our device: translate Brush
          ; and DrawMode if need be.

        test    [PaletteFlags], BITBLTACCELERATE
        je      short ClipDestXRight


          ; Perform translation of brush and draw mode
        push    cx                      ; <08< Correct translate problem
        push    dx                      ; <08<
        cCall   <FAR PTR TranslateBrush>, <lpMyPBrush>
        mov     seg_lpMyPBrush, dx
        mov     off_lpMyPBrush, ax
        cCall   <FAR PTR TranslateDrawMode>, <lpDrawMode>
        mov     seg_lpDrawMode, dx
        mov     off_lpDrawMode, ax
        pop     dx                      ; <08<
        pop     cx                      ; <08<


          ; GDI clips dest rect to 0,0 .. 7FFF,7FFF
          ; In PC case need to clip the right and bottom edges of the dest
          ; Also do the same for Eway, since Blit could be outside of 4K!!
          ; NB. This code relies upon device descriptor for device
          ; containing the screen width & height in relevant locations


Public ClipDestXRight           ; !!!!
ClipDestXRight:
        mov     ax, DestxOrg
          ; Clip the right hand edge of destination rect
        add     ax, cx                  ; Compute right edge+ 1: DestxOrg + xExt
        sub     ax, es:[bx].bmWidth     ; Compute overhang over right hand edge
        jle     short ClipDestYBot      ; IF overhang exists THEN
        sub     cx, ax                  ; Adjust xExt to remove overhang
        jle     GoodExitBitBlt          ; Exit if no source rect left in bitmap

Public ClipDestYBot             ; !!!!
ClipDestYBot:
        mov     ax, DestyOrg
        add     ax, dx                  ; Compute bottm edge + 1: DestyOrg +yExt
        sub     ax, es:[bx].bmHeight    ; Compute overhang over bottom edge
        jle     short CheckDestCopy     ; IF overhang exists THEN
        sub     dx, ax                  ; Adjust yExt to remove overhang
        jle     GoodExitBitBlt          ; Exit if no source rect left in bitmap



;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; DEAL WITH DESTINATION COPY +++++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public DealWithDestinationCopy  ; !!!!
DealWithDestinationCopy:

Public CheckDestCopy            ; !!!!
CheckDestCopy:
          ; Do we need a second copy of the destination?
        movzx   eax, word ptr [Rop+2]   ; Get the significant number of the ROP
                                        ; (Throw the ls word away)
        or      al, al                  ; IF ROP code > 127
        jns     short GetTableAddress   ; THEN
        not     al                      ; make it < 128

Public GetTableAddress          ; !!!!
GetTableAddress:
          ; Load flags for this ROP code
          ; NB. 3 bytes per ROP, and flags are in the third byte
        mov     al, byte ptr ds:ROP_TABLE[eax+eax*2]+2  ; Get ROP flags

        mov     BoardBltFlags, al        ;<P0013< save ROP flags

        test    al, DstCopyPresent      ; Does dest need copying?
        setne   sDestCopyBuffered       ; Set flag indicating if buffer required

;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; <B010< CHECK POINTERS ++++++++++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public CheckPointers            ; !!!!                                   <B010<
CheckPointers:                  ;                                        <B010<

        ; While we have the Rop flags we'll check the DrawMode and Brush <B010<
        ; pointers. We'll assume DrawMode is needed if Brush is needed   <B010<
        ; although that's not always true.                               <B010<

        test    al, PatternPresent      ; IF there IS a pattern          <B010<
        jz      DealWithSource          ;   THEN                         <B010<
        cmp     seg_lpMyPBrush,0        ; Quit if Brush pointer is NULL  <B010<
        je      BadExitBitBlt           ;                                <B010<
        cmp     seg_lpDrawMode,0        ; Quit if DrawMode pointer NULL  <B010<
        je      BadExitBitBlt           ;                                <B010<

;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; DEAL WITH SOURCE +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public DealWithSource           ; !!!!
DealWithSource:

        ; NB. The GDI does not clip the input to this routine
        ; Clip the source 'rectangle' in SrcXOrg, SrcYOrg and xExt, yExt
        ; so that it lies WITHIN the source bitmap (ie. screen OR PC).
        ; If source does not exist then no clipping is performed
        ; If the resulting rectangle is null then skip the blit
        ; As input we need:
        ;    ROP flags in al

        ; Register usage:
        ;    ax - work
        ;    bx - pointer to lpSrceDev structure


Public ClipInput                ; !!!!
ClipInput:
          ; Set up variables which are not initialied when no source exists
        mov     sPCSrceBuffered,   0    ; Set source unbuffered
        mov     sVRAMSrceBuffered, 0    ; <01<   "        "

        mov     sSrceBits, 0            ; <01< Set null data
        mov     sSrceBitsPixel, 0       ; <01< Set null data



        cmp     seg_lpSrcDev, 0         ; IF a source exists
        je      short CheckSize         ; THEN   (look at clipping)
          ; NB. Windows may supply srce info even if you don't need it!!
        test    al, SrcPresent          ; This should produce same results
        jz      short CheckSize         ; THEN   (look at clipping)


        les     bx, lpSrcDev            ; Get pointer to srce device data struct

          ; <02< NB. Need to change init code to set this up for display device
        mov     eax, es:[bx].bmBits     ; <02< Get pointer to srce bitmap
        mov     sSrceBits, eax          ; <02<

        mov     al, es:[bx].bmBitsPixel ; <01< Get source bpp
        mov     sSrceBitsPixel, al      ; <01<


        cmp     sDestBitsPixel, al      ;                                 <B010<
        je      short SetTheSourceFlag  ;                                 <B010<
          ; Since we will need the DrawMode structure to convert the      <B010<
          ; bits/pixel, make sure we have it                              <B010<
        cmp     seg_lpDrawMode,0        ; Quit if DrawMode pointer NULL   <B010<
        je      BadExitBitBlt           ;                                 <B010<


SetTheSourceFlag:                                                        ;<B010<
        cmp     es:[bx].bmType, PCBITMAP; Get type of srce device
        sete    sPCSrceBuffered         ; Set flag if PC buffer required
          ; NB. This code relies upon device descriptor for screen
          ; containing the screen width & height in relevant locations
        je      short ClipSrceXLeft      ; <01<


          ; <01< At this point the source must be VRAM

        cmp     sDestBitsPixel, 1       ; <01< IF the destination is 1bpp
        jne     short ClipSrceXLeft     ; <01< THEN
          ; <01< At this point we know the srce is NOT the PC, and the dest
          ; <01< is in mono.
          ; <01< IF we assume the card won't operate at 1bpp, this tells us
          ; <01< the blit must be Colour (VRAM) to Mono (PC)
          ; <01< IF we let the card work at 1bpp we'd better replace the
          ; <01< above test with a comparison of SrceBitsPixel and
          ; <01< DestBitsPixel, and create a buffer if they differ.
          ; <01< mov     al, sDestBitsPixel
          ; <01< cmp     al, sSrceBitsPixel
          ; <01< je      ClipSrceXLeft
          ; <01<
          ; <01< VramBppConvert may then need to expand as well as compress


        mov     sVRAMSrceBuffered, 1    ; <01< Indicate VRAM srce buffer needed




Public ClipSrceXLeft            ; !!!!
ClipSrceXLeft:
        mov     ax, SrcxOrg             ; Take work copy of SrcxOrg
        or      ax, ax                  ; IF SrcexOrg < 0
        jns     short ClipSrceXRight    ; THEN   (clip to left edge of bitmap)


          ; Clip the Srce to get its left edge to start at the bitmap left edge:
          ; move SrcxOrg and DestyOrg right by the appropriate amount,
          ; adjusting xExt to leave the right hand edge of the blit unaltered.

        add     cx, ax                  ; xExt = xExt - left overhang   (ax -ve)
        jle     GoodExitBitBlt          ; Exit if no source rect left in bitmap
        sub     DestxOrg, ax            ; Move DestxOrg right
        xor     ax, ax                  ; SrcxOrg = 0  (left edge of bitmap)
        mov     SrcxOrg, ax


Public ClipSrceXRight           ; !!!!
ClipSrceXRight:
          ; Clip the right hand edge:  NB no need to adjust destination offset
        add     ax, cx                  ; Compute right edge + 1: SrcxOrg + xExt
        sub     ax, es:[bx].bmWidth     ; Compute overhang over right hand edge
        jbe     short ClipSrceYTop      ; IF overhang exists THEN
        sub     cx, ax                  ; Adjust xExt to remove overhang
        jle     GoodExitBitBlt          ; <09<





Public ClipSrceYTop             ; !!!!
ClipSrceYTop:
          ; Clip the Y coords as above
        mov     ax, SrcyOrg             ; Take work copy of SrcyOrg
        or      ax, ax                  ; IF SrceyOrg < 0
        jns     short ClipSrceYBot      ; THEN   (clip to top edge of bitmap)


          ; The srce rectangle starts above the bitmap. Adjust srce and dest
          ; rectangle start offsets to force this to the srce bit map edge
        add     dx, ax                  ; Subtract overhang from Y extent
        jle     GoodExitBitBlt          ; Wasn't enough, nothing to BLT
        sub     DestyOrg, ax            ; Move destination down
        xor     ax, ax                  ; Set new source Y origin
        mov     SrcyOrg, ax


Public ClipSrceYBot             ; !!!!
ClipSrceYBot:
        add     ax, dx                  ; Compute bottm edge + 1: SrcyOrg + yExt
        sub     ax, es:[bx].bmHeight    ; Compute overhang over bottom edge
        jbe     short CheckSize         ; IF overhang exists THEN
        sub     dx, ax                  ; Adjust yExt to remove overhang
        jle     GoodExitBitBlt          ; <09<






Public CheckSize                ; !!!!
CheckSize:

          ; Exit if srce rectangle is non-existant: ie. zero width or height
        or      cx, cx                  ; IF xExt = 0 THEN exit
        jz      GoodExitBitBlt

        or      dx, dx
        jz      GoodExitBitBlt          ; IF yExt = 0 THEN exit

          ; NB. The code can handle blits > 4K tall: by banding vertically
          ; NB. The code can handle blits > 4K wide: by banding horizontally


        mov     xExt, cx                ; Save new width
        mov     yExt, dx                ; Save new height

          ; At this point the parameters have been adjusted to clip blit area

;<P0013<
;<P0013<  Set PaletteXlateFlag to tell BlockToVram whether to call Fast or
;<P0013<  Translate when it is handling  8bpp -> 8bpp case.
;<P0013<
public SetXlateFlag                     ;<P0013<
SetXlateFlag:                           ;<P0013<
        push    cx                      ;<P0013<
        push    si                      ;<P0013<
        push    dx                      ;<P0013<

        mov     PaletteXlateFlag, 0     ;<P0013< assume no translation will be needed
        test    [PaletteFlags], BITBLTACCELERATE ;<P0013<
        jz      BBNoTranslation         ;<P0013<

        mov     cx, DestType            ;<P0013<
        sub     bx, bx                  ;<P0013< use bx to accumulate flags
        sub     si, si                  ;<P0013< use si to select proper LUT entry
        or      cx, cx                  ;<P0013< CX: DestType
        jnz     BBGotDstType            ;<P0013< jump if it is not a bitmap
        mov     al, [BitsPixel]         ;<P0013< is it a color bitmap
        cmp     sDestBitsPixel, al      ;<P0013<
        cmc                             ;<P0013<
        adc     bh, bh                  ;<P0013< CY if dest in color
BBGotDstType:                           ;<P0013<
        or      bh, ch                  ;<P0013<
        test    BoardBltFlags, SrcPresent ;<P0013< IF a source exists for this ROP
        jz      BBNoSource              ;<P0013<
        cmp     seg_lpSrcDev, 0         ;<P0013< this should produce the same
        je      BBNoSource              ;<P0013< result
        inc     si                      ;<P0013< Make si a word pointer
        inc     si                      ;<P0013<
        push    bx                      ;<P0013<
        les     bx, lpSrcDev            ;<P0013< Get pointer to srce device data struct
        mov     dx, es:[bx].bmType      ;<P0013< mov Src type to dx
        pop     bx                      ;<P0013<
        or      dx, dx                  ;<P0013<
        jnz     BBGotSrcType            ;<P0013<
        mov     al, [BitsPixel]         ;<P0013<
        cmp     sSrceBitsPixel, al      ;<P0013<
        cmc                             ;<P0013<
        adc     bl, bl                  ;<P0013<
BBGotSrcType:                           ;<P0013<
        or      bl, dh                  ;<P0013<
BBNoSource:                             ;<P0013<
        mov     ax, bx                  ;<P0013<
        shl     al, 1                   ;<P0013<
        or      al, ah                  ;<P0013<
        mov     ah, al                  ;<P0013<
        and     ah, 03h                 ;<P0013<
        and     al, 60h                 ;<P0013<
        shr     al, 3                   ;<P0013<
        or      al, ah                  ;<P0013<
        mov     cl, al                  ;<P0013<
        add     si, CodeOFFSET XlateBitMask ;<P0013<
        mov     ax, cs:[si]             ;<P0013<
        shr     ax, cl                  ;<P0013<
        and     al, 01h                 ;<P0013<
        mov     ah, PaletteFlags        ;<P0013<
        and     al, ah                  ;<P0013<
        shr     ah, 1                   ;<P0013<
        and     al, ah                  ;<P0013<
        or      PaletteFlags, NOMEMSTRBLT ;<P0013<
        mov     PaletteXlateFlag, al    ;<P0013< Keep for later use
BBNoTranslation:                        ;<P0013<
        pop     dx                      ;<P0013<
        pop     si                      ;<P0013<
        pop     cx                      ;<P0013<


;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; SET LOCAL X/Y VARIABLES WITH PARAMETER VALUES ++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

Public SetUpVariables           ; !!!!
SetUpVariables:
          ; Set up offset variables and deal with special case of no buffers

          ; Set local copies of Source and Dest offsets = parameter offsets
        mov     ax, SrcxOrg
        mov     word ptr SrceXOffset[NONBUFFERED], ax
        mov     ax, SrcyOrg
        mov     word ptr SrceYOffset[NONBUFFERED], ax
        mov     ax, DestxOrg
        mov     word ptr DestXOffset[NONBUFFERED], ax
        mov     ax, DestyOrg
        mov     word ptr DestYOffset[NONBUFFERED], ax


;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; CHECK IF HORIZONTAL BANDING IS REQUIRED ++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

Public CheckHorzBanding         ; !!!!
CheckHorzBanding:
          ; <09< Check to see if horiztonal banding is required (ie. PC PC blit)
          ; <09< of width > 4K is going on
          ; <09< NB. Check against width-16 since alignment could cause the
          ; <09< buffer to be up to 14 PELs wider than anticipated
        mov     sHorzBandingRequired, FALSE  ; <09<
        cmp     cx, max_width-16        ; <09< IF xExt > maximum width (4K)
        jbe     short XYCoordsSet       ; <09< THEN

          ; Blit must be done in several columns
        mov     ax, xExt                ; <09< Get desired width
        mov     sWidthToGo, ax          ; <09< and store it
        mov     xExt, max_width-16      ; <09< Deal with widest column possible
        mov     sHorzBandingRequired, TRUE   ; <09<


          ; <10< Check to see if banding direction needs be changed
        mov     sHorzBandDirection, BANDRIGHT   ; <10<
        mov     eax, sSrceBits                  ; <10< Get addres of srce bitmap
        cmp     eax, sDestBits                  ; <10< IF Srce is same as Dest
        jne     short XYCoordsSet               ; <10< THEN


        mov     ax, SrcxOrg                     ; <10< Compare X offsets
        mov     bx, DestxOrg                    ; <10<
        cmp     ax, bx                          ; <10< IF Srce left of Dest
        jae     short XYCoordsSet               ; <10< THEN


Public BandToTheLeft    ; !!!!
BandToTheLeft:
        mov     sHorzBandDirection, LEFT        ; <10< Swap direction

          ; Calculate new Srce X offset
        add     ax, sWidthToGo                  ; <10< Srce right hand edge+1
        sub     ax, max_width-16                ; <10< Left coord of first blit
        mov     word ptr SrceXOffset[NONBUFFERED], ax   ; <10< Store it

          ; Calculate new Dest X offset
        add     bx, sWidthToGo                  ; <10< Dest right hand edge+1
        sub     bx, max_width-16                ; <10< Left coord of first blit
        mov     word ptr DestXOffset[NONBUFFERED], bx   ; <10< Store it




;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; CHECK BUFFER COUNT +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
          ; At this point  dx = yExt  still


Public XYCoordsSet      ; !!!!
XYCoordsSet:
          ; IF the buffer count was zero, then skip the buffering and banding
          ; code => fast path
        movzx   bx, sPCDestBuffered
        add     bl, sDestCopyBuffered
        add     bl, sPCSrceBuffered
        add     bl, sVRAMSrceBuffered   ; <01< Remember: these two are exclusive
        je      NoBufferFastPath




;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; PERFORM BUFFER CALCULATIONS ++++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public PerformBufferCalculations; !!!!
PerformBufferCalculations:
          ; Generate buffer lines, widths, widths in bytes, alignment, etc...
          ; Need bx = buffer count
          ;      dx = blit height

        mov     sVertBandingRequired, TRUE  ; Assume banding is required for now

          ; Calculate the y offset of the end of the blit
        add     dx, word ptr SrceYOffset[NONBUFFERED]   ; Start Y offset+height
        dec     dx                              ; Point to last line WITHIN blit
        mov     sSrceEndYOffset, dx
          ; NB. Access to yExt through dx is lost here


          ; <03< Calculate:
          ; <03< The number of bytes to fetch from the PC source
          ; <03< The number of bytes to fetch from the PC destination
          ; <03< The number of bytes across the VRAM buffer
          ; <03< The number of pixels across the VRAM buffer
          ; <03< The srce and dest offsets within the VRAM buffer


        mov     si, xExt                ; <03< Set for DestCopy ONLY, or NO srce

Public SrceCalculations         ; !!!!
SrceCalculations:                       ; <03< Calculated if srce is buffered
        mov     al, sPCSrceBuffered     ; <03< IF srce is the PC
        or      al, sVramSrceBuffered   ; <03< OR buffered from VRAM
                                        ; <03< VramBppConvert doesn't align data
        je      short DestCalculations  ; <03< THEN


          ; <03< Calculations performed:
          ; <03< ^ = NOT       >> x  = Shift right by x
          ; <03< Pixel X offset of data within VRAM buffer = SrceXOrg AND Mask
          ; <03< Aligned RH edge coord + 1 = (SrceXOrg + Width + Mask) AND ^Mask
          ; <03< Aligned LH edge coord     = SrceXOrg AND ^Mask
          ; <03< Aligned pixel width       = (Aligned RH+1) - (Aligned LH)
          ; <03< No. bytes to transfer     = Aligned Pixel >> Shift

        movzx   si, sSrceBitsPixel              ; <03< Convert srce bpp to index
        shr     si, 1                           ; <03<
        mov     cx, ShiftMaskTable[si]          ; <03< Get srce shift/mask data
                                                ; <03<  ch is the mask
                                                ; <03<  cl is the shift factor

        mov     dx, word ptr SrceXOffset[NONBUFFERED]  ; <03< Srce start coord

          ; NB. I want to mask only the ls byte: clear the top one
        movzx   ax, dl                          ; <07< Copy it
        and     al, ch                          ; <03< Get offset within buffer
        mov     word ptr SrceXOffset[BUFFERED], ax    ; <03< Save pel offset

        mov     ax, dx                  ; <03< Copy start coord of srce
        add     dx, xExt                ; <03< dx = (Coord of RH edge + 1)
        add     dl, ch                  ; <03< Round up right edge coord
        adc     dh, 0                   ; <03<

        not     ch                      ; <03< Invert the mask
        and     dl, ch                  ; <03< Round RH edge to nearest byte
                                        ; <03< (based on srce Bpp)
        and     al, ch                  ; <03< Align LH edge to nearest byte
                                        ; <03< (based on srce Bpp)


        sub     dx, ax                  ; <03< Generate aligned width (in pels)
        mov     si, dx                  ; <03< Save PIXELS across source

        shr     dx, cl                  ; <03< Get no. bytes to read from srce
        mov     sSrceByteWidth, dx      ; <03< Save it








Public DestCalculations         ; !!!!
DestCalculations:                       ; <03< Calculated if dest is buffered
        movzx   di, sDestBitsPixel      ; <03< Convert dest bpp into index
        bsf     ax, di                  ; <03< Set card bits pixel
        mov     sDestCardBitsPixel, al  ; <03< from MS format
        shr     di, 1                   ; <03<
        mov     cx, ShiftMaskTable[di]  ; <03< Get dest shift/mask data
                                        ; <03<  ch is the mask
                                        ; <03<  cl is the shift factor

        mov     al, sPCDestBuffered     ; <03< IF dest is PC
          ; <03< NB. If ONLY DestCopy is buffered, si gives width xExt
          ; <03< Also: still no need for a DestCopy x offset.
        or      al, al                  ; <03<
        je      short WidthSet          ; <03< THEN

          ; <03< Calculations performed:
          ; <03< ^ = NOT       >> x  = Shift right by x
          ; <03< Pixel X offset of data within VRAM buffer = SrceXOrg AND Mask
          ; <03< Aligned RH edge coord + 1 = (SrceXOrg + Width + Mask) AND ^Mask
          ; <03< Aligned LH edge coord     = SrceXOrg AND ^Mask
          ; <03< Aligned pixel width       = (Aligned RH+1) - (Aligned LH)
          ; <03< No. bytes to transfer     = Aligned Pixel >> Shift

        mov     dx, word ptr DestXOffset[NONBUFFERED]    ; <03< Dest start coord

          ; NB. I want to mask only the ls byte: clear the top one
        movzx   ax, dl                          ; <07< Copy it
        and     al, ch                          ; <03< Get offset within buffer
        mov     word ptr DestXOffset[BUFFERED], ax       ; <03< Save pel offset

        mov     ax, dx                  ; <03< Copy start coord of dest
        add     dx, xExt                ; <03< dx = (Coord of RH edge + 1)
        add     dl, ch                  ; <03< Round up right edge coord
        adc     dh, 0                   ; <03<

        not     ch                      ; <03< Invert the mask

        and     dl, ch                  ; <03< Round RH edge to nearest byte
                                        ; <03< (based on dest Bpp)
        and     al, ch                  ; <03< Align LH edge to nearest byte
                                        ; <03< (based on dest Bpp)

        not     ch                      ; <03< Restore the mask


        sub     dx, ax                  ; <03< Generate aligned width (in pels)
        mov     ax, dx                  ; <03< Copy aligned width
        shr     ax, cl                  ; <03< Get no. bytes to read from dest
        mov     sDestByteWidth, ax      ; <03< Save it


          ; <03< Determine largest width to set mapB to.
          ; <03< NB. If no srce so far then si=xExt
          ; <03<     If ONLY a srce then this section is skipped

        cmp     si, dx                  ; <03< IF SrceWidth > DestWidth (pel)
        jae     short WidthSet          ; <03< THEN

        xchg    si, dx                  ; <03< Get largest width into si



Public WidthSet                 ; !!!!
WidthSet:                               ; <03<
          ; <03< NB. si = max width in pixels even if you ONLY have a srce
          ; <03<     cx = DestBpp shift/mask  ALWAYS at this point

        mov     ax, si          ; <03< Align these pixels at dest bpp
        add     al, ch          ; <03< (eg 4bpp non-aligned to 1 bpp
        adc     ah, 0           ; <03< => pixel width may NOT be byte
        not     ch              ; <03< aligned at DEST bpp)
        and     al, ch          ; <03<
        mov     si, ax          ; <03<

        mov     sPixelBufferWidth, si   ; <03< Save Eway pel buffer width
        shr     si, cl                  ; <03< Convert to bytes (at dest bpp)
        mov     sByteBufferWidth, si    ; <03< Save it
          ; <03< NB. I need this in si for the following calculation routine






Public CalcLines                ; !!!!
CalcLines:
          ; Now determine lines/buffer etc..
          ; NB. Buffer size is hardcoded because changing it has far
          ;     reaching implications.
          ; si = Width in bytes upon entry
        mov     ax, 0FFFFh              ; Number of bytes in buffer area
          ; NB   div  si => dx:ax /si
        xor     dx, dx
        div     si                      ; Buffer size/Blit width in bytes
                                        ; Gives total buffer lines in ax
        cmp     ax, max_height          ; IF total height >= 4K
        jb      short CalcLinesPerBuffer ; THEN

        mov     ax, max_height-1        ; Round down to <4K, for Eway



Public CalcLinesPerBuffer       ; !!!!
CalcLinesPerBuffer:
          ; Find number of lines per buffer   (bx = number of buffers)
          ; NB   div  bx =>  dx:ax/bx
        xor     dx, dx
        div     bx                      ; Lines in buffer area/number of buffers
                                        ; NOW ax = max number of lines per bffer
          ; NB. Since width < 4K and no. buffers <=3, there are > 0 lines here


          ; Check if the Blit requires the full buffer space available to it
        cmp     yExt, ax                 ; IF have enough lines in the buffer
        ja      short CalcBytesPerBuffer ; THEN

        mov     ax, yExt                ; Update our local copy of buffer lines
        mov     sVertBandingRequired, FALSE ; No need for more than one band


Public CalcBytesPerBuffer       ; !!!!
CalcBytesPerBuffer:
        mov     sBufferLines, ax        ; Save the number of lines in each bffer

          ; Determine the number of bytes per buffer
        mul     si                      ; Lines per buffer * bytes per line
        mov     sBufferInc, ax


;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; SET UP HARDWARE FOR BLITS ++++++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public SetUpHardware            ; !!!!
SetUpHardware:

        memregbase                      ; Get access to Eway hardware
        waitshort

          ; Set up the hardware map B to our buffer area, so that all our
          ; buffers may be specified by a Y offset from the start of the buffer
        memregwrite     pi_map_index, mapb      ; MapB

        mov             eax, VramBufferBase     ; Get absolute address of bffer
        memregwrite     pi_map_base_ptr, eax

        mov             ax, sPixelBufferWidth   ; <03< Byte aligned pixel width
        dec             ax                      ; Eway wants width - 1
        memregwrite     pi_map_width, ax


        memregwrite     pi_map_height, max_height-1

        mov     al, sDestCardBitsPixel           ; <01< Dest bpp in card fmt
        memregwrite     pi_map_format, al        ; <01<


          ; NB Assume dim1/dim2 and Vram window are set by lower routines

;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; CALCULATE BUFFER OFFSETS AND ADDRESSES +++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public CalculateOffsets         ; !!!!
CalculateOffsets:

        xor     si, si                          ; Address offset of buffer
        xor     di, di                          ; Y Offset of base of buffer
        mov     cx, sBufferInc                  ; Address buffer increment
        mov     dx, sBufferLines                ; Y lines buffer increment


          ; Set up destination buffer if dest is PC
        cmp     sPCDestBuffered, NONBUFFERED    ; If destination is PC?
        je      short CheckForDestCopy          ; THEN
        mov     sDestBufferOffset, si           ; Store 'address' of this buffer
        mov     word ptr DestYOffset[BUFFERED], di      ; Store buffer Y offset

        add     di, dx                          ; Move to next buffer position
        add     si, cx

Public CheckForDestCopy         ; !!!!
CheckForDestCopy:
          ; Set up a read only copy of the destination if one required
        cmp     sDestCopyBuffered, NONBUFFERED  ; IF dest required > once
        je      short CheckPCSrceBuffered       ; THEN
        mov     sDestCopyYOffset, di            ; Store buffer Y offset
          ; NB. VramToVram fills this buffer, thus don't need an address offset

        add     di, dx                          ; Move to next buffer position
        add     si, cx


Public CheckPCSrceBuffered        ; !!!!
CheckPCSrceBuffered:
          ; Set up a copy of the source if it comes from the PC
        mov     al, sPCSrceBuffered             ; <03< IF srce is PC
        or      al, sVRAMSrceBuffered           ; <03< or VRAM for bpp
        je      short ConsiderOverlap           ; THEN
        mov     sSrceBufferOffset, si           ; Store 'address' of this buffer
        mov     word ptr SrceYOffset[BUFFERED], di      ; Store buffer Y offset




;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; DEAL WITH OVERLAPPED SOURCE AND DEST IN SAME BITMAP ++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

Public ConsiderOverlap          ; !!!!
ConsiderOverlap:
        mov     sVertBandDirection, BANDDOWN
        mov     eax, sSrceBits          ; <02< Get address of srce bitmap
        cmp     eax, sDestBits          ; <02< IF Srce is same as Dest
        jne     short NextBand          ; <02< THEN

        cmp     sVertBandingRequired, FALSE ; IF Banding is required
        je      short NextBand          ; THEN
          ; NB. If not required everything fits into buffers => no overlap!

        mov     ax, word ptr SrceYOffset[NONBUFFERED]   ; Cmp src&dest yoffsets
        mov     dx, word ptr DestYOffset[NONBUFFERED]
        cmp     ax, dx                          ; If Srce above Dest
        jae     short NextBand                  ; THEN


        mov     cx, sSrceEndYOffset             ; Get Y offset of srce blit end
        mov     sSrceEndYOffset, ax             ; 'End' of blit = first line

        mov     ax, sBufferLines                ; Get height of BLIT

          ; Form new blit srce y offset
        sub     cx, ax                          ; Srce end y offset- band height
        inc     cx                              ; Include the last line of blit
        mov     word ptr SrceYOffset[NONBUFFERED], cx   ; New srce y coord

          ; Form new blit dest y offset
        add     dx, yExt                        ; Dest y offset + blit height
        sub     dx, ax                          ; - band height
        mov     word ptr DestYOffset[NONBUFFERED], dx   ; New dest y coord


        mov     sVertBandDirection, BANDUP      ; Set new banding direction


;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; FILL THE BUFFERS AS REQUIRED +++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public FillBuffers              ; !!!!
FillBuffers:
          ; Copy data into buffers for each band of data


Public NextBand                 ; !!!!
NextBand:
          ; If destination is buffered then fill that buffer
        cmp     sPCDestBuffered, NONBUFFERED    ; IF destination is the PC
        je      short FillDestCopyBuffer        ; THEN

        push    sByteBufferWidth                ; <03< Byte width of buffer
        push    sDestByteWidth                  ; <03< Byte width of blit
        push    sBufferLines                    ; Height of blit
        push    word ptr sDestBitsPixel         ; <01< Desired bpp of result
        push    lpDestDev                       ; Source descriptor
        push    word ptr DestXOffset[NONBUFFERED]       ; Source X
        push    word ptr DestYOffset[NONBUFFERED]       ; Source Y
        push    sDestBufferOffset       ; Offset of dest buffer in VRAM window
        push    word ptr DestYOffset[BUFFERED]
        push    lpDrawMode
        cCall   BlockToVram


Public FillDestCopyBuffer       ; !!!!
FillDestCopyBuffer:
          ; If read only copy of destination is required, then take a copy
        cmp     sDestCopyBuffered, NONBUFFERED  ; IF read only copy required
        je      short FillPCSrceBuffer          ; THEN

        mov     edx, PIXOP_BLIT                 ; <B010<
        push    edx                             ; <B010< Pixel op

        movzx   edx, sPCDestBuffered            ; Turn buffer flag into pointer

        push    word ptr overpaint_mix          ; Mix
        push    word ptr BlitMap[edx]           ; Source map
        push    word ptr DestXOffset[edx * 2]   ; Source X
        push    word ptr DestYOffset[edx * 2]   ; Source Y
        push    mapb                            ; Destination map
        push    0                               ; Destination X
        push    sDestCopyYOffset                ; Destination Y
        push    xExt                            ; Width  of BLIT
        push    sBufferLines                    ; Height of BLIT
        cCall   VramToVram


Public FillPCSrceBuffer         ; !!!!
FillPCSrceBuffer:
          ; If source is PC then buffer it
        cmp     sPCSrceBuffered, NONBUFFERED    ; IF source is buffered
        je      short FillVRAMSrceBuffer        ; THEN

        push    sByteBufferWidth                ; <03< Byte width of buffer
        push    sSrceByteWidth                  ; <03< Byte width of blit
        push    sBufferLines                    ; Height of blit
        push    word ptr sDestBitsPixel         ; <01< Desired bpp of result
        push    lpSrcDev                        ; Source descriptor
        push    word ptr SrceXOffset[NONBUFFERED]       ; Source X
        push    word ptr SrceYOffset[NONBUFFERED]       ; Source Y
        push    sSrceBufferOffset       ; Offset of dest buffer in VRAM window
        push    word ptr SrceYOffset[BUFFERED]  ; <06< Pass SrceY buffer offset
        push    lpDrawMode              ; Draw mode
        cCall   BlockToVram
        jmp     short PerformRop        ; <01< There can't be a VRAM srce too


Public FillVRAMSrceBuffer         ; !!!!        ; <01<
FillVRAMSrceBuffer:                             ; <01<
        cmp     sVRAMSrceBuffered, NONBUFFERED  ; <01< IF source is buffered
        je      short PerformRop                ; <01< THEN

          ; <01< At this point the blit must be from VRAM to PC
          ; <01< going from one srce bpp to another bpp
          ; <01< Thus source needs to be buffered and compressed/expanded
          ; <01< (With card not running at 1bpp => this can only by compression)


        push    sByteBufferWidth                    ; <05< Byte width of buffer
        push    sSrceByteWidth                      ; <05< Bytes across srce
        push    sBufferLines                        ; <05< Height of BLIT
        push    word ptr SrceXOffset[NONBUFFERED]   ; <05< Source X
        push    word ptr SrceYOffset[NONBUFFERED]   ; <05< Source Y
        push    sSrceBufferOffset                   ; <05< Offset in VRAM wndow
        push    lpDrawMode                          ; <05< Draw mode
        cCall   VramBppConvert                      ; <01< Convert map bpp



;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; PERFORM ROP ON THE BUFFER CONTENTS +++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public PerformRop               ; !!!!
PerformRop:

        cCall   DecodeRasterOp          ; Act upon these buffers


;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; COPY BACK TO PC/PERFORM BANDING ++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public CopyBackAndBand          ; !!!!
CopyBackAndBand:

          ; Copy results back to the PC if it was the destination
        cmp     sPCDestBuffered,NONBUFFERED     ; IF PC was the destination
        je      short CheckNextBand             ; THEN

        push    sByteBufferWidth        ; <03< Byte width of buffer
        push    sDestByteWidth          ; <03< Byte width of blit
        push    sBufferLines            ; Height of blit
        push    word ptr sDestBitsPixel ; <01< Desired bpp of result
        push    lpDestDev               ; Destination descriptor
        push    word ptr DestXOffset[NONBUFFERED]       ; Destination X
        push    word ptr DestYOffset[NONBUFFERED]       ; Destination Y
        push    sDestBufferOffset       ; Offset of dest buffer in VRAM window
        push    word ptr DestYOffset[BUFFERED]
        push    lpDrawMode              ; Draw mode
        cCall   ReadScreen
          ; <01< NB  This does not need to compress or expand



Public CheckNextBand            ; !!!!
CheckNextBand:
          ; Handle the set up of the next band if necessary
        cmp     sVertBandingRequired, TRUE      ; <09< IF no vert bands left
        je      short BandVertically            ; <09< THEN
        cmp     sHorzBandingRequired, TRUE      ; <09< IF no horz bands left
        jne     GoodExitBitBlt                  ; <09< THEN


Public BandHorizontally   ; !!!!
BandHorizontally:
          ; <09< Deal with the case where there are more columns to be moved
        mov     cx, max_width-16                ; <09< Get limiting width
        mov     bx, sWidthToGo                  ; <09< and old pels to transfer
        sub     bx, cx                          ; <09< determine number to go
        mov     sWidthToGo, bx                  ; <09< and save for later
        cmp     bx, cx                          ; <09< IF this is last band
        ja      short MoreColumns               ; <09< THEN

        mov     cx, bx                          ; <09< Set remaining width
        mov     sHorzBandingRequired, FALSE     ; <09< NO bands after this one

Public MoreColumns      ; !!!!
MoreColumns:
        mov     xExt, cx                        ; <09< Set new width



        cmp     sHorzBandDirection, BANDRIGHT   ; <10< Generate different X
        je      BandToRight                     ; <10< coords if banding left

Public BandToLeft       ; !!!!
BandToLeft:
          ; Move onto the next column to the left
        sub     word ptr SrceXOffset[NONBUFFERED], cx   ; <10< NB. cx can be
        sub     word ptr DestXOffset[NONBUFFERED], cx   ; <10<   < max_width-16
        jmp     XCoordsDealtWith                        ; <10<


Public BandToRight      ; !!!!
BandToRight:
          ; Move onto the next column to the right
        add     word ptr SrceXOffset[NONBUFFERED], max_width-16 ; <09<
        add     word ptr DestXOffset[NONBUFFERED], max_width-16 ; <09<




Public XCoordsDealtWith ; !!!!
XCoordsDealtWith:
        mov     ax, SrcyOrg                     ; <09< Go back to top of area
        mov     word ptr SrceYOffset[NONBUFFERED], ax    ; <09<
        mov     ax, DestyOrg                    ; <09< Go back to top of area
        mov     word ptr DestYOffset[NONBUFFERED], ax    ; <09<

        mov     dx, yExt                        ; <09<

          ; <09<  At this point blit XY coords have been reset appropriately
          ; <09<  xExt has been set
          ; <09<  cx = Width of this column of the blit
          ; <09<  dx = Height of BLIT
        jmp     XYCoordsSet                     ; <09<




Public BandVertically   ; !!!!
BandVertically:
        memregbase
        mov     ax, sBufferLines
        cmp     sVertBandDirection, BANDDOWN    ; IF BandDirection = DOWN
        jne     short BandUpwards               ; THEN


        mov     cx, word ptr SrceYOffset[NONBUFFERED]
        add     cx, ax                          ; Move source down to next band
        mov     word ptr SrceYOffset[NONBUFFERED], cx
        add     word ptr DestYOffset[NONBUFFERED], ax   ; Dest down to nxt band

        mov     dx, sSrceEndYOffset             ; Offset of last line of BLIT
        sub     dx, cx                          ; - Current offset
        inc     dx                              ; + 1 (To include the last line)
                                                ; = Lines left to blit
        cmp     dx, ax                          ; IF lines left <= buffer size
        ja      NextBand                        ; <09< THEN

        mov     sVertBandingRequired, FALSE     ; This will be last band
        mov     sBufferLines, dx                ; Set buffer size = lines left
        dec     dx                              ; Eway wants height - 1

        waitshort
        memregwrite     dim2, dx                ; Tell the hardware new height
        jmp     NextBand


Public BandUpwards              ; !!!!
BandUpwards:
        mov     dx, word ptr SrceYOffset[NONBUFFERED]   ; Current offset
        sub     dx, sSrceEndYOffset             ; - End of blit offset
                                                ; = Lines left to blit
          ; NB. No need to inc this: SrceYOffset
        cmp     dx, ax                          ; IF lines left <= buffer size
        ja      short MoveUp                    ; <09< THEN

        mov     sVertBandingRequired, FALSE     ; This will be last band
        mov     sBufferLines, dx                ; Set buffer size = lines left
        mov     ax, dx                          ; ax = sBufferLines value
        dec     dx                              ; Eway wants height - 1

        waitshort
        memregwrite     dim2, dx                ; Tell the hardware new height

Public MoveUp                   ; !!!!
MoveUp:
        sub     word ptr SrceYOffset[NONBUFFERED], ax   ; Move up to next band
        sub     word ptr DestYOffset[NONBUFFERED], ax
        jmp     NextBand



;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; BAD EXIT: RETURN FAILURE CODE ++++++++++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public BadExitBitBlt          ; !!!!
BadExitBitBlt:

        xor     ax, ax
        jmp     short ExitBitBlt    ; Return a bad exit code



;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; HANDLE CASE WHERE NO BUFFERS ARE REQUIRED ++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public NoBufferFastPath         ; !!!!
NoBufferFastPath:

          ; Fast path handling the case where there are no buffers required
        mov     sBufferLines, dx        ; Set height of blit operation

        cCall    DecodeRasterOp         ; Decode and act on the raster op



;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
; GOOD BITBLT EXIT: RETURN SUCCESS CODE ++++++++++++++++++++++++++++++++++++++++
;+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
Public GoodExitBitBlt         ; !!!!
GoodExitBitBlt:

        mov     ax, 1           ; Return a good exit code

Public ExitBitBlt             ; !!!!
ExitBitBlt:

Section_Exit:                   ;<MWC< Skip Critical Section Target
        End_Critical            ;<MWC< Critical Section Complete Code

        jmp     EndExitBlt              ; <wet01> jump around my set

RtnFromDmBitBlt:                        ; <wet01> added label
        mov     ax, 1                   ; <wet01> always gave 1 before!!

EndExitBlt:                             ; <wet01> added label

        winexit                 ;<D33< restore 32-bit regs
cEnd    ; BitBlt




;/*----------------------------------------------------------------------------
;/* Routine Name:       DecodeRasterOp
;/* Routine Type:       Local
;/* Purpose:
;/*   Given a set of buffers, filled, banded etc.., take a three term ROP
;/*   and perform the necessary blits to produce desired results.
;/*
;/* Variables:
;/*   ROP_TABLE - A table containing lengths/flags and pointers for each ROP
;/*   BlitMap   - The map in which buffered/nonbuffered data is to be found
;/*     SrceXOffset   - [0] = nonbuffered address [2] = buffered address
;/*     DestXOffset   - [0] = nonbuffered address [2] = buffered address
;/*     See note in BitBlt header
;/*
;/* Stack Variables:
;/*   Parameters and local variables of the calling routine (bitblt.asm)
;/*     Rop               - The rop code being dealt with
;/*     sPCSrceBuffered   - Is the srce buffered?
;/*     sVramSrceBuffered - Is the srce in VRAM buffered?
;/*     sPCDestBuffered   - Is the dest buffered?
;/*
;/*
;/* Assumptions:
;/*   Lower level routines set Dim1 and Dim2 and the vram window
;/*   All bitmaps are in the same format as the destination will be
;/*   IN:              No parameters
;/*   OUT:             None
;/*   SIDE EFFECTS:    All registers overwritten
;/*----------------------------------------------------------------------------

cProc   DecodeRasterOp,<NEAR,PRIVATE>
cBegin
          ; Get ROP
        movzx   edx, word ptr [Rop+2]   ; Get the significant number of the ROP
                                        ; (Throw the ls word away)
        mov     ecx, edx
        or      cl, cl                  ; IF code > 127
        jns     short GetAddress        ; THEN
        not     cl                      ; make it < 128

Public GetAddress               ; !!!!
GetAddress:
        lea     si, ROP_TABLE[ecx+ecx*2]  ; Get pointer to ROP entry
        mov     cl, ds:[si]+2           ; Get the length of parse string
        and     cl, 0Fh                 ; Throw away associated flags
        jz      ExitDecodeRasterOp      ; If length = 0 then ignore
        mov     si, ds:[si]             ; ds:si points to parse string
        mov     ch, dl                  ; Take a copy of Rop


          ; Now loop through all elements of the parse string
Public ParseLoop                ; !!!!
ParseLoop:
        lodsb                           ; Get next parse string entry
        mov     ah, al                  ; Take a copy of the flags

        cmp     cl, 1                   ; IF this is the last string entry
        jne     short NonInverted       ; THEN

        or      ch, ch                  ; IF ROP > 127
        jns     short NonInverted       ; THEN

        not     al                      ; Invert the mix on last op
Public NonInverted              ; !!!!
NonInverted:
        and     al, 0Fh                 ; Extract the hardware mix to apply


        push    cx                      ; Save registers required for this loop
        push    si



        test    ah, SrcPresent          ; IF this operation involves the source
        je      short TestForPattern    ; THEN

        mov     edx, PIXOP_BLIT                 ; <B010<
        push    edx                             ; <B010< Pixel op

        movzx   edx, sPCSrceBuffered
        or      dl,  sVRAMSrceBuffered          ; <01< Buffer from VRAM??
        movzx   edi, sPCDestBuffered

        push    ax                              ; Mix
        push    word ptr BlitMap[edx]           ; Source map
        push    word ptr SrceXOffset[edx*2]     ; Source X
        push    word ptr SrceYOffset[edx*2]     ; Source Y
        push    word ptr BlitMap[edi]           ; Destination map
        push    word ptr DestXOffset[edi*2]     ; Destination X
        push    word ptr DestYOffset[edi*2]     ; Destination Y
        push    xExt                            ; Width ofBLIT
        push    sBufferLines                    ; Height of BLIT
        cCall   VramToVram
        jmp     NextParseByte

Public TestForPattern           ; !!!!
TestForPattern:
        test    ah, PatternPresent      ; IF the pattern is in this operation
        je      MustBeDestination       ; THEN                          <P117<


        movzx   edx, sPCDestBuffered    ; Get destination buffered flag

        or      dx, dx                  ; IF destination IS buffered    <P117<
        je      BrushAlreadyAligned     ; THEN                          <P117<
                                                                      ; <P117<
Public BrushNeedsAlignment                                            ; <P117<
BrushNeedsAlignment:                                                  ; <P117<

          ; Because the destination at this point lies within a buffer  <P117<
          ; it is necessary to change the brush origin so that the      <P117<
          ; same alignment is produced as if it were not buffered       <P117<
        les     si, lpMyPBrush          ; Get pointer to the brush      <P117<

          ; Adjust X origin of brush                                    <P117<
        mov     cx, es:[si].bnPatX                                    ; <P117<
        push    cx                      ; Save the pattern X origin     <P117<
        sub     cx, word ptr DestXOffset[NONBUFFERED]                 ; <P117<
        mov     es:[si].bnPatX, cx                                    ; <P117<

          ; Adjust Y origin of brush                                    <P117<
        mov     cx, es:[si].bnPatY                                    ; <P117<
        push    cx                                                    ; <P117<
        sub     cx, word ptr DestYOffset[NONBUFFERED]                 ; <P117<
        mov     es:[si].bnPatY, cx                                    ; <P117<


          ; Perform a Handle brush call with the new brush
        push    lpMyPBrush                      ; Pointer to brush structure
        push    lpDrawMode                      ; Pointer to draw mode data
        push    word ptr BlitMap[edx]           ; Destination map
        push    word ptr DestXOffset[edx * 2]   ; Destination X
        push    word ptr DestYOffset[edx * 2]   ; Destination Y
        push    xExt                            ; Width
        push    sBufferLines                    ; Height
        push    ax                              ; Mix
        push    word ptr sDestBitsPixel         ; <01< Bpp of the destination
        cCall   HandleBrush


        les     si, lpMyPBrush

          ; Restore the brush X and Y offsets before returning        ; <P117<
        pop     cx                                                    ; <P117<
        mov     es:[si].bnPatY, cx                                    ; <P117<
        pop     cx                                                    ; <P117<
        mov     es:[si].bnPatX, cx                                    ; <P117<

        jmp     short NextParseByte                                   ; <P117<



Public BrushAlreadyAligned
BrushAlreadyAligned:
        push    lpMyPBrush                      ; Pointer to brush structure
        push    lpDrawMode                      ; Pointer to draw mode data
        push    word ptr BlitMap[edx]           ; Destination map
        push    word ptr DestXOffset[edx * 2]   ; Destination X
        push    word ptr DestYOffset[edx * 2]   ; Destination Y
        push    xExt                            ; Width
        push    sBufferLines                    ; Height
        push    ax                              ; Mix
        push    word ptr sDestBitsPixel         ; <01< Bpp of the destination
        cCall   HandleBrush
        jmp     short NextParseByte

Public MustBeDestination        ; !!!!
MustBeDestination:

        ; EITHER it must be the destination, OR it must be ROPs 0/256.   <B010<
        ; test the ROP flag to find out which. The only difference at    <B010<
        ; this point is the pixel op to be passed.                       <B010<

        test    ah, DstCopyPresent  ; IF the destination is in this op   <B010<
        jz      MustBeBlackOrWhite  ;  THEN                              <B010<
        mov     edx, PIXOP_BLIT                 ; <B010<
        push    edx                             ; <B010< Pixel op
        jmp     PushTheRest                     ;                        <B010<

MustBeBlackOrWhite:                             ;                        <B010<
        mov     edx, BKORWH_BLIT                ; <B010<
        push    edx                             ; <B010< Pixel op
        ; The source parms pushed below will be ignored by Expressway    <B010<

PushTheRest:                                    ;                        <B010<
        movzx   edx, sPCDestBuffered
        push    ax                              ; Mix
        push    mapb                            ; Source map
        push    0                               ; Source X
        push    sDestCopyYOffset                ; Source Y
        push    word ptr BlitMap[edx]           ; Destination map
        push    word ptr DestXOffset[edx * 2]   ; Destination X
        push    word ptr DestYOffset[edx * 2]   ; Destination Y
        push    xExt                            ; Width ofBLIT
        push    sBufferLines                    ; Height of BLIT
        cCall   VramToVram


Public NextParseByte            ; !!!!
NextParseByte:
        pop     si                      ;Restore registers required for loop
        pop     cx


        dec     cl
        jne     ParseLoop

Public ExitDecodeRasterOp       ; !!!!
ExitDecodeRasterOp:

cEnd    ; DecodeRasterOp



sEnd    Code
end
