TITLE  Palette manipulation

SUBTTL IBM Confidential

;/***************************************************************************
;/* Module Name:        Tbinit.asm
;/*
;/* Description:        This module contains the routines for palette
;/*                     manipulations initiated by GDI as well as the Brush
;/*                     modification routines.  Colour values are used as an
;/*                     index into a colour table (a LUT) and the colour value
;/*                     thus obtained is used in the brush whenever it is used
;/*                     by BitBlt (for now).
;/*
;/*
;/* Entry Points:
;/* Publics:            LUTInit
;/*                     TranslatePen
;/*                     TranslateDrawMode
;/*                     TranslateBrush
;/*                     DynamicEight
;/*                     SetPalTrans
;/*                     GetPalTrans
;/*                     SetPalette
;/*                     GetPalette
;/*
;/* Externals:
;/*
;/* Local Routines:
;/*  ?
;/* Programmer:         Roger Campbell
;/*
;/* Date:
;/*  ?
;/* Change Activity:
;/*
;/* Created:            5-Dec-89 from Microsofts 8514 driver.
;/*     Local   Date            Author          Amendments
;/*     01      09-Mar-90       Roger           set data seg in updatecolors
;/*     20      09-Mar-90       RJN             Fixed Palette
;/*
;/*
;/*  <D33<  PRH - 01/06/90  Save/restore 32-bit regs at entry and exit
;/*  <MWC<  MWC - 18/06/90  Critical Section Mode
;/*  <P133< GT  - 02/07/90  Fix update colour code so it works!!!
;/*  <P136< PRH - 12/07/90  Removed redundant IoRegWrite from GetPalette
;/*  <P154< RJN - 23/07/90  Fix for PTR152 sprite flash - prematurely closed!
;/*  <P161< RJN - 27/09/90  Fix for ShowDIB problem - format in UpdateColors
;/* <wet01> WET - 17-06-91  Added a separate segment check for null brushes
;/*                         and drawmodes.
;/* <KJE01> KJE - 08/12/91  Fixed palette/sprite corruption on screen switching
;/*                         in OS/2 Environment. Added READPALETTE function.
;/*
;/* <B0012> TGP - 11/19/91  Build table for 24 bit DIB color translation
;/*
;/******************************************************************************

.286
.xlist
include cmacros.inc
include xgdidefs.inc
include xdata.inc
include xmac.inc
include xequ.inc
.list

TABLESIZE           equ     256
NUMCOLORS           equ     256

START_SEQUENCE  equ     0       ; start on RGB

createSeg       _INIT,InitSeg,word public,CODE
sBegin  InitSeg
assumes cs,InitSeg
assumes ds,Data
;/*----------------------------------------------------------------------------
;/* Routine Name:       LUTInit
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            Initialises the palette entries in Translatetable and
;/*                     ITranslateTable to their index number. ie position 0
;/*                     contains 0, 1 contains 1 .....
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*                     No code change for expressway
;/*----------------------------------------------------------------------------

cProc   LUTInit, <NEAR, PUBLIC>, <di>

cBegin
        sub     ax,ax
        push    bx
        push    di
        push    es
        push    ds
        pop     es
        lea     di, ITranslateTable
        lea     bx, TranslateTable
InitLoop:
        mov     [bx], al                ; initialize Index LUT as identity LUT
        stosb
        inc     bx
        inc     ax
        cmp     ax, 256
        jb      InitLoop
        pop     es
        pop     di
        pop     bx
cEnd
sEnd    InitSeg

sBegin  Code
assumes cs, Code
assumes ds, Data
;/*----------------------------------------------------------------------------
;/* Routine Name:       TranslatePen
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            Translate pen makes a copy of the pen currently used
;/*                     and returns a long pointer to the translated pen in
;/*                     dx:ax.  The current translate table is used for the
;/*                     colour conversion.
;/*
;/*
;/*
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:    lpPen   dword ptr       current pen
;/*
;/*
;/*
;/*
;/* Assumptions:
;/* Entry:
;/*      <register>     <description>
;/*
;/* Exit:
;/*      <register>     <description>
;/*         dx:ax        long pointer to translated pen
;/*
;/*                     This code is unchanged for expressway
;/*----------------------------------------------------------------------------

cProc   TranslatePen, <FAR, PUBLIC>, <es, si, di, bx>
        parmD   lpPen
cBegin
        mov     dx, seg_lpPen           ; make dx:ax point to pen
        mov     ax, off_lpPen
        or      ax, dx
        jz      short TranslatePenEnd
        lea     bx, TranslateTable      ; get the translation table
        les     si, lpPen               ; get the pen structure
        mov     ax, es:[si]             ; load ax with colour|style
        lea     di, PenCopy             ; get the output struc address
        mov     byte ptr [di], al       ; don't change the Style
        mov     al, ah
        xlatb                           ; translate the colour
        mov     byte ptr [di+1], al     ; done the colour xlate so store it
        mov     dx, ds                  ; return a long pointer to the copy of
        mov     ax, di                  ; the modified pen we just made
TranslatePenEnd:
cEnd
;/*----------------------------------------------------------------------------
;/* Routine Name:       TranslateDrawMode
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            Translate DrawMode will pass a pointer to a DrawMode
;/*                     structure to the calling routine in dx:ax.  The
;/*                     foreground and background colour index are translated
;/*                     using the current translate table.  A long pointer to
;/*                     the DrawMode structure (as received from GDI) is passed
;/*                     as parameter on the stack.
;/*
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:    lpDrawMode      dword ptr       Drawmode structure
;/*
;/* Assumptions:
;/*  ?
;/* Entry:
;/*      <register>     <description>
;/*
;/* Exit:
;/*      <register>     <description>
;/*         dx:ax        long pointer to translated pen
;/*
;/*                     This code is mostly unchanged for expressway
;/*----------------------------------------------------------------------------

cProc   TranslateDrawMode, <FAR, PUBLIC, WIN, PASCAL>, <es, si, di, cx, bx>
        parmD   lpDrawMode
cBegin
        mov     dx, seg_lpDrawMode      ; make dx:ax point to drawmode struc

        cmp     dx, 0                   ; <wet01> Added separate seg check
        je      TranslateDrawModeEnd

        mov     ax, off_lpDrawMode

        ; <wet01> Removed uneeded offset check
        ; or      ax, dx                  ; is it null, then abort
        ; jz      short TranslateDrawModeEnd

        push    ds
        pop     es                      ; es = our ds
        lds     si, lpDrawMode          ; ds:si => drawmode struct
        mov     cx, (size DRAWMODE)/2   ; get length of struct
        lea     di, NewDrawMode
        push    di
rep     movsw                           ; copy all of the drawmode structure
        push    es
        pop     ds                      ; restore our ds
        pop     si                      ; ds:si->NewDrawMode
        lea     bx, TranslateTable
        mov     al, byte ptr [si].bkColor
        xlatb                           ; translate background colour
        mov     byte ptr [si].bkColor, al ; store Bgcolour in Newdrawmode
        mov     al, byte ptr [si].TextColor
        xlatb                           ; translate foreground colour
        mov     byte ptr [si].TextColor, al ; store Fgcolour in Newdrawmode
        mov     dx, ds                  ; set dx:ax => NewDrawMode structure
        mov     ax, si
TranslateDrawModeEnd:
cEnd
;/*----------------------------------------------------------------------------
;/* Routine Name:       TranslateBrush
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            Translate Brush expects a long pointer to the physical
;/*                     brush and returns a pointer to the translated brush
;/*                     back in dx:bx, and the translated Bgcolour in ah to be
;/*                     consistent with ConvertBrush (in Brush.asm) This routine
;/*                     will handle solid as well as patterned brushes.
;/*                     This call has to precede the call to ConvertBrush
;/*                     (called by HiresBLTProcessing in 8514.blt)
;/*
;/*
;/* Variables:
;/*  ?
;/* Stack Variables:    lpBrush         dword ptr     Physical brush (lpPBrush)
;/*
;/* Assumptions:
;/* Entry:
;/*      <register>     <description>
;/*
;/* Exit:
;/*      <register>     <description>
;/*         dx:bx        long pointer to translated brush
;/*         ah           translated Bgcolour
;/*
;/*----------------------------------------------------------------------------

cProc   TranslateBrush, <FAR, PUBLIC>, <es, si, di, cx, bx>
        parmD   lpBrush
cBegin
        assumes cs, Code
        assumes ds, Data
        assumes es, nothing

        mov     dx, seg_lpBrush

        cmp     dx, 0                   ; <wet01> Added separate seg check
        je      TranslateBrushError

        mov     ax, off_lpBrush         ; dx:ax => lpPBrush structure

        ; <wet01> Removed uneeded offset check
        ; or      ax, dx
        ; jz      short TranslateBrushError ; if zero give error

        lea     di, BrushCopy           ; es:di points to bcStyle
        push    ds                      ; make es=ds=Data
        pop     es
        sub     ch, ch                  ; ch=0
        lds     si, lpBrush             ; now ds:si->physical brush
        mov     dl, [si].bnStyle        ; keep brush style in dl
;       and     dl, 0fh                 ; look only at lower nibble
        test    dl, 02h                 ; exit in case of monochrome pattern br
        jnz     short SetupPointers     ; note: ds:si points to the PBrush
        lea     bx, TranslateTable
        mov     cl, size NewBrush       ; copy the entire brush
rep     movsb                           ; es:di -> local copy
        push    es
        pop     ds
        lea     si, BrushCopy           ; now ds:si->BrushCopy
        cmp     dl, 05h                 ; is it a dithered brush?
        je      TranslateDitherPattern  ; if yes, go translate the pattern
        cmp     dl, 01h                 ; 0->solid br. 1->hollow br.
        ja      TryColorPattern
        mov     al, [si].bnFgcolour     ; we're dealing with a solid or hollow
        xlatb                           ; put the new colour value into al
        mov     [si].bnFgcolour, al     ; store in private copy of that brush
        jmp     Short SetupPointers     ; we're done now!

TranslateBrushError:
        sub     ax, ax
        cwd
        jmp     short TranslateBrushEnd
TranslateDitherPattern:

; at this point: es=ds=Data, si=offset brush copy, bx=offset Translate table

        push    si
        inc     si                      ; first we want to translate the
        mov     di, si                  ; closest pure colour
        lodsb
        xlatb
        stosb
        add     si, (bnBrushData-2)     ;now translate the pattern bitmap
        mov     di, si
        mov     cx, (PSIZE SHR 1)
TranslateDitherPatternLoop:
        lodsb
        xlatb
        stosb
        loop    TranslateDitherPatternLoop
        pop     si                      ; get pointer to brush copy in DS:SI
        jmp     short SetupPointers

TryColorPattern:
        test    dl, 04h                 ; 4->coloured patterned brush
        jnz     short DoColorPattern    ; don't deal with something weird
        lds     si, lpBrush
        jmp     short SetupPointers
DoColorPattern:
        mov     al, [si].bnBgcolour     ; get the background colour and xlate it
        xlatb
        mov     [si].bnBgcolour, al     ; store in our copy of brush
        mov     al, [si].bnFgcolour     ; do the same with foreground colour
        xlatb
        mov     [si].bnFgcolour, al
SetupPointers:
        mov     dx, ds                  ; return a pointer to our copy of the
        mov     ax, si                  ; initial brush. dx->seg, ax->off
TranslateBrushEnd:
cEnd

sEnd    Code
;/*----------------------------------------------------------------------------
;/* Routine Name:       UpdateColors
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            Performs a redraw of an area already on the screen
;/*                     by reading the pixel, translating the pixels colour
;/*                     index using the translate table and then writing back
;/*                     for all pixels.
;/*
;/* Variables:          ScanLineInc             No. bytes between lines
;/*                                             outside translate area.(wrap)
;/*                     ByteXlatTable           byte-wide copy of translate tbl
;/*
;/*
;/*
;/*
;/* Stack Variables:    wStartX         word            x origin of rectangle
;/*                     wStartY         word            y origin of rectangle
;/*                     wExtX           word            width of rectangle
;/*                     wExtY           word            height of rectangle
;/*                     lpTranslate     dword ptr       translate table
;/*
;/*
;/*
;/* Assumptions:
;/*
;/*
;/* Code:
;/*      copy word-wide translate table to byte-wide
;/*      calculate wrap from end of line to beginning of next
;/*      setup screen window segment
;/*      setup page mapping
;/*
;/*      Do while within area to translate
;/*      {
;/*         Do while ((NOT end of window ) NOR ( segment cross in current line )
;/*         {
;/*            Do while NOT end of line
;/*            {
;/*               translate byte
;/*            }
;/*            setup for next line
;/*         }
;/*         Do while still in current window
;/*         {
;/*            translate byte
;/*         }
;/*         Increment window
;/*         reset indices
;/*         Do while NOT end of line
;/*         {
;/*            translate byte
;/*         }
;/*         setup for next line
;/*      }
;/*
;/*
;/*
;/*----------------------------------------------------------------------------

createSeg   _DEIGHT, DynamicEight, word, public, CODE
sBegin  DynamicEight

cProc   UpdateColors, <FAR, PUBLIC>     ;<D33< save of SI,DI by macro
        parmW   wStartX
        parmW   wStartY
        parmW   wExtX
        parmW   wExtY
        parmD   lpTranslate

        localW  ScanLineInc
        localV  ByteXlatTable,TABLESIZE
        localB  CurrentVRAMPage         ; <P133<
cBegin
.386
        winentry                        ;<D33< save 32-bit regs

        assumes cs, DynamicEight
                                        ;<MWC< No Exit Code Reqd
        Start_Critical SectionExit      ;<MWC< Make Section

;
; Create a byte-wide table for translation.
; Note : this overhead will normally be less than a shl al,1 for
;        each pixel for more than about 1700 translates.

        lds     si,lpTranslate  ; ds:si => word wide translate table
        mov     cx,TABLESIZE
        push    ss
        pop     es              ; byte table lies in stack segment
        lea     di,ByteXlatTable ;es:di => our byte wide version
        mov     bx,di           ; save base for xlat
CreateByteTable:
        lodsw                   ; get the word
        stosb                   ; save the low byte
        loop CreateByteTable    ; do whole table
;
; ok so let's work out all our screen boundary conditions.
; 1st the byte increment between scanlines in our area.
;
        push    DataBase        ; <01> set ds to our data segment
        pop     ds
        xor     ch,ch
        mov     ax,ScreenWidth; wrap = (screenwidth - width)
        sub     ax,wExtX        ; <- gives wrap around in pixels
        mov     ScanLineInc,ax  ; save the end of scan to begin scan increment
;
; setup the first page of screen vram that we need to talk to
;
        movzx   eax,ScreenWidth ; eax = (ScreenWidth * wStartY) + wStartX
        movzx   ecx,wStartY
        mul     ecx
        mov     cx,wStartX
        add     eax,ecx         ; eax = number of bytes before we start
        mov     si,ax           ; set up the indices

        shr     eax, 16         ; <P133<
        ioregwrite      pc_vram_indx,al ; map it in then
        mov     CurrentVRAMPage, al     ; <P133<

        mov     al,03h                  ; <P161< eight bits/pixel
        or      al,motorola             ; <P161< Motorola
        ioregwrite mem_access_mode,al   ; <P161< format


        push    VramWindow      ; load es with segment window for
        pop     es              ; expressway screen.

        mov     di, wExtY       ; <P133< Initialise line count



Public DoNextLine
DoNextLine:
        mov     cx, wExtX


DoWholeWidth:
        mov     al, es:[si]             ; <P133< Read in the pixel
        xlatb   ss:[bx]                 ; translate the colour
        mov     es:[si], al             ; <P133< Store pixel
        add     si, 1                   ; <P133< Move to next byte (ie. pixel)
        jc      NextVRAMPage            ; <P133< Check for segment crossing
NextVRAMPageReturn:                     ; <P133<
        dec     cx
        jnz     DoWholeWidth


        dec     di                      ; <P133< Decrement lines to go
        jz      short UpdateDone        ; <P133< THEN

        add     si,ScanLineInc          ; Move to the next line
        jc      NextVRAMPageEnd         ; <P133< Allow for segment crossing
NextVRAMPageEndReturn:                  ; <P133<
        jmp     DoNextLine



Public NextVRAMPage
NextVRAMPage:                           ; <P133< Move onto the next VRAM page
        mov     al, CurrentVRAMPage     ; <P133<
        inc     al                      ; <P133<
        mov     CurrentVRAMPage, al     ; <P133< NB. Assume si wraps to 0
        ioregwrite      pc_vram_indx,al ; <P133<
        jmp     NextVRAMPageReturn      ; <P133<



Public NextVRAMPageEnd
NextVRAMPageEnd:                        ; <P133< Move onto the next VRAM page
        mov     al, CurrentVRAMPage     ; <P133<
        inc     al                      ; <P133<
        mov     CurrentVRAMPage, al     ; <P133< NB. si contains correct offset
        ioregwrite      pc_vram_indx,al ; <P133< for the next VRAM segment
        jmp     NextVRAMPageEndReturn   ; <P133<



UpdateDone:

SectionExit:                            ;<MWC< Ready To Exit Critical Section
        End_Critical                    ;<MWC< Done

        winexit                         ;<D33< restore 32-bit regs
cEnd

;/*----------------------------------------------------------------------------
;/* Routine Name:       SetPalTrans
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            This routine is used to pass the current translate table
;/*                     from GDI to the driver.  At this point flags are set
;/*                     that the translate table has changed.
;/*
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*                     This code is unchanged for expressway
;/*----------------------------------------------------------------------------
cProc   SetPalTrans, <FAR, PUBLIC, WIN, PASCAL> ;<D33< save of SI,DI by macro
        parmD   lpTransTable            ; array of indices (in WORDS)
cBegin
        winentry                        ;<D33< save 32-bit regs
        assumes cs, DynamicEight
        assumes ds, Data
        assumes es, nothing

        lea     di, TranslateTable      ; we need to put the indices into the
        mov     ax, SEG_lpTransTable    ; flag table
        mov     si, OFF_lpTransTable
        mov     cx, si
        or      cx, ax
        jz      SetPalTransIdentity     ; make identity LUT if null pointer
        push    ds                      ; save ds
        push    ds
        pop     es                      ; now es: Data
        mov     ds, ax
        mov     cx, NUMCOLORS           ; pointers and count are set up
SetPalTransferLoop:
        lodsw                           ; fetch index (al) and flags (ah)
        stosb                           ; store the new index
        inc     bx
        loop    SetPalTransferLoop
        mov     cx, NUMCOLORS
        pop     ds                      ; restore ds
        lea     si, TranslateTable
        push    ds
        pop     es
        lea     di, ITranslateTable
        push    di
        push    cx
        sub     al, al                  ; make all entries in inverse colour
rep     stosb                           ; table initially black (0)
        pop     cx
        pop     di
        sub     bh, bh
        sub     dx, dx                  ; dx=index
MakeInverseTableLoop:
        lodsb
        mov     bl, al
        mov     byte ptr [di+bx], dl
        inc     dx
        loop    MakeInverseTableLoop
        lea     si, PaletteFlags
        or      byte ptr [si], BITBLTACCELERATE
        jmp     short SetPalTransEnd    ; indicate that we need to use tables

SetPalTransIdentity:                    ; make an identity LUT
        mov     ax, ds
        mov     es, ax
        sub     ax, ax
        mov     cx, NUMCOLORS
IDTYXferLoop:
        stosb
        inc     ax
        loop    IDTYXferLoop
        lea     si, PaletteFlags
        and     byte ptr [si], (not BITBLTACCELERATE)
                                        ; no colour Xlate needed while
SetPalTransEnd:                         ; BLTing to or from the screen

;* I don't think this will be used. If it IS needed it relies on the
;* BrushCopy structure in drvpal.inc, which we are not currently
;* linking in.
;*      lea     si, BrushCopy           ; make sure to set the flag that the
;*      mov     al, [si].bcFlags        ; index table has changed
;*      or      al, NEWINDEX
;*      mov     [si].bcFlags, al

        winexit                         ;<D33< restore 32-bit regs
cEnd

assumes cs, DynamicEight
assumes ds, Data
assumes es, nothing
;/*----------------------------------------------------------------------------
;/* Routine Name:       GetPalTrans
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            This routine is used to pass the current translate
;/*                     table to GDI.
;/*
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:
;/*  ?
;/* Assumptions:
;/*  ?
;/*                     This code is unchanged for expressway
;/*----------------------------------------------------------------------------


cProc   GetPalTrans, <FAR, PUBLIC, WIN, PASCAL> ;<D33< save of SI,DI by macro
        parmD   lpTransTable            ; indices in WORDS
cBegin
        winentry                        ;<D33< save 32-bit regs
        assumes ds, Data
        assumes cs, DynamicEight
        cmp     seg_lpTranslate, 0
        je      short GetPalTransEnd    ; don't do anything with a null pointer
        lea     si, TranslateTable      ; set all the pointers and then copy
        les     di, lpTransTable
        mov     es, ax
        mov     cx, NUMCOLORS
        sub     ah, ah
        push    di
GetPalTransferLoop:
        lodsb                           ; index into al
        stosw
        loop    GetPalTransferLoop
GetPalTransEnd:
        winexit                         ;<D33< restore 32-bit regs
cEnd

;/*----------------------------------------------------------------------------
;/* Routine Name:       SetPalette
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            GDI calls this routine to set the physical colours in
;/*                     the hardware palette of expressway .
;/*
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:    nStartIndex     word    offset of 1st index to load into
;/*                     nNumEntries     word    number of entries to load
;/*                     lpPalette      dwordptr table of RGB values to load
;/*
;/*
;/*
;/* Assumptions:        This routine expects the palette in RGB+flags format:
;/*                     first byte red, then green, then blue, then flags,
;/*                     in a dword.
;/*
;/* Code:
;/*     IF pointer to palette valid
;/*     {
;/*        Set base address of first palette entry to update
;/*        For number of entries to save in palette
;/*        {
;/*           load four bytes RGB + Flags from table
;/*           store three bytes RGB in palette
;/*        }
;/*     }
;/*
;/*----------------------------------------------------------------------------
cProc   SetPalette, <FAR, PUBLIC, WIN, PASCAL>  ;<D33< save of SI,DI by macro
        parmW   nStartIndex
        parmW   nNumEntries
        parmD   lpPalette
cBegin
        winentry                        ;<D33< save 32-bit regs

        mov  ax,0                       ;<MWC< Set Result For Critical Failure
        Start_Critical  Section_Exit    ;<MWC< Do Or Die?


        assumes cs, DynamicEight
        assumes ds, data                ;nothing
        assumes es, nothing

        cmp     seg_lpPalette,0         ; check for null pointer
        jz      SetPaletteExit

        mov     ah,START_SEQUENCE       ; start sequence of RGB
        mov     al,palette_sequence     ; sequence register
        ioregwrite      index,ax        ; write it to index

        push    ds                      ; <20< set es to our data segment
        pop     es                      ; <20<

        lds     si,lpPalette            ; ds:si => palette data
        mov     cx,nNumEntries
        mov     bx,nStartIndex

        mov     di, DataOFFSET Palette  ; <20< es:di points to Palette in data
        add     di,bx                   ; <20< segement
        add     di,bx                   ; <20< add index three times, once
        add     di,bx                   ; <20< for each RGB entry

                                        ; Note: dx has been set up to point to
                                        ; the index register so it is now more
                                        ; efficient not to use the macros as
                                        ; we are going to use the same index
                                        ; register for a while.

        mov     al,palette_index_lo
        mov     ah,bl                   ; select palette data location
        out     dx,ax                   ; write it to index
        mov     al,palette_index_write_hi
        mov     ah,bh                   ; palette location hi byte (0)
;       out     dx,ax                   ; <P154< don't write it to index

        mov     al,palette_data         ; load data port address
        out     dx,al                   ; index => palette data
        add     dx,dataio-index         ; data port for expressway

PaletteDataOut:
        lodsw                           ; get the RG data word
        out     dx,ax                   ; write out to data port
        stosw                           ; <20<
        lodsw                           ; get the B+flags data
        out     dx,al                   ; write out B to data port
        stosb                           ; <20<
        loop    PaletteDataOut

        OR      es:[PaletteFlags], REBUILD24DIBTABLE
                                        ; <B0012< set third bit so that
                                        ; dibrame.asm knows to rebuild
                                        ; DIB24ColorTable for 24 bit DIBS.

SetPaletteExit:

Section_Exit:                   ;<MWC< Skip Critical Section Target
        End_Critical            ;<MWC< Critical Section Complete Code

        winexit                         ;<D33< restore 32-bit regs
cEnd
;/*----------------------------------------------------------------------------
;/* Routine Name:       GetPalette
;/*  ?
;/* Routine Type:
;/*  ?
;/* Purpose:            GDI calls this routine to get the physical colours in
;/*                     the hardware palette of expressway.
;/*
;/*  ?
;/* Variables:
;/*  ?
;/* Stack Variables:    nStartIndex     word    offset of 1st index to save
;/*                     nNumEntries     word    number of entries to save
;/*                     lpPalette      dwordptr table of RGB values to fill
;/*
;/*  ?
;/* Assumptions:
;/*  ?
;/* Code:
;/*     IF pointer to palette valid
;/*     {
;/*        Set base address of first palette entry to get
;/*        For number of entries to load from palette
;/*        {
;/*           load three bytes RGB from palette
;/*           store four bytes RGB + Flags(0) in table
;/*        }
;/*     }
;/*----------------------------------------------------------------------------

cProc   GetPalette, <FAR, PUBLIC, WIN, PASCAL>  ;<D33< save of SI,DI by macro
        parmW   nStartIndex
        parmW   nNumEntries
        parmD   lpPalette
cBegin
        winentry                        ;<D33< save 32-bit regs

        assumes ds, Data

        cmp     seg_lpPalette,0         ; check for null pointer
        jz      short GetPaletteExit

        les     di,lpPalette            ; es:di => palette data
        mov     cx,nNumEntries
        mov     bx,nStartIndex

        mov     si, DataOFFSET Palette  ; <20< ds:si points to Palette in data
        add     si,bx                   ; <20< segement
        add     si,bx                   ; <20< add index three times, once
        add     si,bx                   ; <20< for each RGB entry

PaletteDataIn:
        lodsw                           ; <20<
        stosw                           ; save the RG data word
        lodsb                           ; <20<
        mov     ah,0                    ; zero flags
        stosw                           ; store the B data byte + flag byte
        loop    PaletteDataIn           ;

GetPaletteExit:
        winexit                         ;<D33< restore 32-bit regs
cEnd

;/*----------------------------------------------------------------------------
;/* Routine Name:       Read_Palette <KJE01>
;/*
;/* Purpose:            Read the palette from the hardware, so that the
;/*                     palette can be preseved around WINDOWS.
;/*
;/* Stack Variables:    nNumEntries - Number of entries to save.
;/*                     lpPalette   - Table of RGB values to fill.
;/*----------------------------------------------------------------------------
cProc   ReadPalette, <FAR, PUBLIC, WIN, PASCAL>
        parmW   nNumEntries
        parmD   lpPalette
cBegin
        winentry                        ; Save 32-bit regs.

        mov  ax,0                       ; Set Result For Critical Failure.
        Start_Critical  Read_Crit_Exit  ; Check if critical failure and exit if true.

        assumes cs, DynamicEight
        assumes ds, data
        assumes es, nothing

        cmp     seg_lpPalette, 0        ; Check for null pointer.
        jz      ReadPaletteExit

        mov     ah, START_SEQUENCE      ; Start sequence of RGB.
        mov     al, palette_sequence    ; Sequence register.
        ioregwrite  index, ax           ; Write it to index.

        mov     al, 62h                 ; Set Palette Index Lo value WITH PREFETCH!!
                                        ;   (It must be prefetch, do not change this!!)
        mov     ah, 0h                  ; Select Lo address palette data location.
        out     dx, ax                  ; Write it to XGA Hardware.

        mov     al, palette_index_write_hi ; Set Palette Index Hi value WITHOUT PREFETCH!!
        mov     ah, 0h                  ; Set palette location Hi byte.
        out     dx, ax                  ; Write it to XGA Hardware.

        mov     al, palette_data        ; Set up the XGA Hardware for palette data
        out     dx, al                  ;   transfer.
        add     dx, dataio-index        ; Set up address for DATA port in XGA.

        push    ds                      ; Set ES to our data segment
        pop     es

        les     di, lpPalette           ; Set ES:DI <= palette data buffer.
        mov     cx, nNumEntries         ; Set loop count.

ReadPaletteIn:
        in      ax,dx                   ; Read R,G,B data from port, first in
        stosw                           ;   AX (R & G) then in AL (B) and then
        in      al,dx                   ;   buffer with a zero in the 4th byte,
        mov     ah, 0                   ;   storing the data in the palette buffer
        stosw                           ;   specified.
        loop    ReadPaletteIn           ; Read data until done.

ReadPaletteExit:

Read_Crit_Exit:

        End_Critical

        winexit

cEnd  ReadPalette

sEnd    DynamicEight

end
