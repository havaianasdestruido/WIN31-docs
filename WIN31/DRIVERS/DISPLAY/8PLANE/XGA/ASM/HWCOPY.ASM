;******************************************************************************
;
;   NAME: HWCOPY.ASM
;
;   CHANGE HISTORY:
;
;   <01< 06/03/90  MJC Removed setup of MemoryPolyline and MemoryScanline
;   <02< 19/03/90  RJN Removed commented out code to do the above
;   <20< 21/03/90  RJN Fixed Palette
;                      Added setup of PaletteColors and SystemPaletteColors
;                      Also initialised PhysicalIndexTable
;                  GT  Fixed palette load
;   <03< 03/04/90  PRH Added >64K font support
;   <04< 03/04/90  RJN Added conditional Windows3 statements
;   <05< 09/04/90  MJC Added polygon support in Windows2
;   <06< 10/04/90  RJN New monitor patch procedure for enhanced flexibility
;   <P032< 23/04/90  GT  Fixed palette load made symmetical
;   <P044< 14/05/90 RJN  Removed polygon support for Windows2
;   <P055< 14/05/90 RJN  Added mono palette for mono monitors
;   <P045< 15/05/90 RJN  Added special 4bpp palette load for Windows2
;   <P058< 21/05/90 RJN  Removed special 4bpp palette load for Windows2!
;   <P106<  6/06/90 PRH  Alter logical pixels if swapping resolution for colours
;   <B011< 24/06/91 PRH  Register Bolding support in GDIInfo
;   <KJE01> KJE     09/16/91     Change syntax of setting XGA resolution.
;   <P0039< 25Sep91 OPG  Change the Enable() to handle request from other driver
;                        which request our GDIINFO setup after Windows is up and
;                        runing.An example is HPPCL printer driver.
;
;   <KJE04> 12Dec91 Added resolution preferred checking for 4 Bits Per Pel
;                   mode on a 1024x768 resolution display with 0.5 meg VRAM.
;                   This is needed for the inplementation of loading a
;                   different color table for the 4BPP mode to avoid massive
;                   flickering with dithered colors.
;
;******************************************************************************
name hwcopy
page ,130
.286
.xlist
IncDevice = 1
include XGdiDefs.inc
include cMacros.inc
include xdata.inc
include xequ.inc
.list

;<P0039<     Count=1

;<P0039< mlab macro src1,src2            ;; Make A "Label:"
;<P0039< &src1&src2:
;<P0039<      endm

;<P0039< mmov macro src1,src2            ;; Make A "mov si,offset Label"
;<P0039<      mov si,offset &src1&src2
;<P0039<      endm

;<P0039< mjmp macro src1,src2            ;; Make A "Jump Label"
;<P0039<      jmp &src1&src2
;<P0039<      endm

;<P0039< CopyBlock macro                 ;; Set Up A Copy Block
;<P0039<      BlockSize=0
;<P0039<      mjmp Lab,%(Count+1)
;<P0039<      mlab Lab,%Count
;<P0039<      endm

;<P0039< CopyStart macro dest            ;; Do A Copy Block
;<P0039<      mlab Lab,%(Count+1)
;<P0039<      mov cx,BlockSize
;<P0039<      mmov Lab,%Count
;<P0039<      rep movsb
;<P0039<      Count=Count+2
;<P0039<      endm

;<P0039< StrValW macro  Comment,Value   ;; Note A Value
;<P0039<      BlockSize=BlockSize+2
;<P0039<      dw Value
;<P0039<      endm

StrValW macro  Comment,Value   ;<P0039<
     dw Value                  ;<P0039<
     endm                      ;<P0039<


; NB. The following structure is duplicated in HWSETUP.ASM
PhyDevInfo struc                                ; <06<
PdiVramSize    dw ?                             ; <06<
PdiPelsPerInch dw ?                             ; <06<
PdiHorzSize    dw ?                             ; <06<
PdiVertSize    dw ?                             ; <06<
PdiLogicalPels dw ?                             ; <06<
PdiHorzRes     dw ?                             ; <06<
PdiVertRes     dw ?                             ; <06<
PdiBitsPixel   dw ?                             ; <06<
PhyDevInfo ends                                 ; <06<


Pdi_Case struc
Pdi_Value      dw ?
Pdi_Exec_2     dw ?
Pdi_Exec_468   dw ?
Pdi_Case ends


RESERVED equ  0         ; We Are Not Allowed To Define This Field
DYNAMIC  equ -1         ; We Will Decide This At Run Time
DECIDE   equ -2         ; We Either Dont Know, or Dont Care About This

sBegin DATA                                    ;<P0039<
;<P0039< GdiInfoData -
;<P0039<   This structure is moved out from the _INIT code segment to DATA
;<P0039<   segment. This structure will be updated after the information has
;<P0039<   been modified by FixupGDIinformation().
public GdiInfoData                             ;<P0039<
GdiInfoData            label   word            ;<P0039<
IF WIN3
     StrValW dpVersion,   < 030AH >            ; Version
ELSE                                           ; <04<
     StrValW dpVersion,   < 0201H >            ; Version
ENDIF                                          ; <04<
     StrValW dpTechnology,< DT_RASDISPLAY >    ; Device classification
     StrValW dpHorzSize,  < DYNAMIC >          ; Horizontal size in millimeters
     StrValW dpVertSize,  < DYNAMIC >          ; Vertical   size in millimeters
     StrValW dpHorzRes,   < DYNAMIC >          ; Horizontal width in pixels
     StrValW dpVertRes,   < DYNAMIC >          ; Vertical   width in pixels
     StrValW dpBitsPixel, < DYNAMIC >          ; Number of bits per pixel
     StrValW dpPlanes,    <  1 >               ; Number of planes
     StrValW dpNumBrushes,< -1 >               ; Number of brushes
     StrValW dpNumPens,   < DYNAMIC >          ; Number of pens
     StrValW ,RESERVED                         ;
     StrValW dpNumFonts,  < 0 >                ; Number of fonts
     StrValW dpNumColors, < DYNAMIC >          ; Number of colors in table
     StrValW dpDEVICEsize,< 32      >          ; Size reqd for the descriptor
     StrValW dpCurves,    < CC_NONE >          ; Curve abilities
     StrValW dpLines,     < LC_POLYLINE >      ; Line abilities
     StrValW dpPolygonals,< PC_SCANLINE        \
                          + PC_INTERIORS       \
                          + PC_RECTANGLE >     ; <P044> Polygon abilities
     StrValW dpText,      < TC_RA_ABLE         \
                          + TC_CP_STROKE       \
                          + TC_EA_DOUBLE >     ; <B011<
     StrValW dpClip,      < CP_RECTANGLE >     ; Clipping abilities
     StrValW dpRaster,    < RC_BITBLT          \
                          + RC_GDI20_OUTPUT    \
                          + RC_BITMAP64        \
                          + RC_DI_BITMAP       \
                          + RC_DIBTODEV        \
                          + RC_SAVEBITMAP >    ;
     StrValW dpAspectX,   <   10    >          ; Length of X leg
     StrValW dpAspectY,   <   10    >          ; Length of Y leg
     StrValW dpAspectXY,  <   14    >          ; Length of hypotenuse
     StrValW dpStyleLen,  <   28    >          ; Length of seg for line styles
     StrValW dpMLoWin,    <  254    >          ; Metric  Lo res WinX
     StrValW         ,    <  254    >          ;                WinY
     StrValW dpMLoVpt,    < DYNAMIC >          ; Metric  Lo res VptX [*See Note]
     StrValW         ,    < DYNAMIC >          ;                VptY
     StrValW dpMHiWin,    <  2540   >          ; Metric  Hi res WinX
     StrVAlW         ,    <  2540   >          ;                WinY
     StrValW dpMHiVpt,    < DYNAMIC >          ; Metric  Hi res VptX
     StrValW         ,    < DYNAMIC >          ;                VptY
     StrValW dpELoWin,    <  100    >          ; English Lo res WinX
     StrValW         ,    <  100    >          ;                WinY
     StrValW dpELoVpt,    < DYNAMIC >          ; English Lo res VptX
     StrValW         ,    < DYNAMIC >          ;                VptY
     StrValW dpEHiWin,    <  1000   >          ; English Hi res WinX
     StrValW         ,    <  1000   >          ;                WinY
     StrValW dpEHiVpt,    < DYNAMIC >          ; English Hi res VptX
     StrValW         ,    < DYNAMIC >          ;                VptY
     StrValW dpTwpWin,    <  1440   >          ; Twips          WinX
     StrValW         ,    <  1440   >          ;                WinY
     StrValW dpTwpVpt,    < DYNAMIC >          ; Twips          VptX
     StrValW         ,    < DYNAMIC >          ;                VptY
     StrValW dpLogPixelsX,< DYNAMIC >          ; Logical pixels/inch in X
     StrValW dpLogPixelsY,< DYNAMIC >          ; Logical pixels/inch in Y
     StrValW dpDCManage,  <    4    >          ; DC Management flags
     StrValW ,RESERVED
     StrValW ,RESERVED
     StrValW ,RESERVED
     StrValW ,RESERVED
     StrValW ,RESERVED
     StrValW dpPalColors,  <0>                 ; Simultaneous palette colours
     StrValW dpPalReserved,<DYNAMIC>           ; Number reserved system colours
     StrValW dpPalResolut, <3*6>               ; Number Of DAC bits
sEnd                                           ;<P0039<
;
;
createSeg       _INIT,InitSeg,word public,CODE
sBegin  InitSeg
assumes cs,InitSeg
assumes ds,nothing
assumes es,nothing
.386
;
IF WIN3                                        ; <04<
externA   __WinFlags                           ; <03< in Windows kernel
ENDIF                                          ; <04<
;
;******************************************************************************
;******************************************************************************
cProc CopyGDIinformation,<NEAR,PUBLIC>,<ds,es,di,si,cx>
      ParmD pDestination
cBegin
        assumes ds,Data                           ;<P0039<
        cld
        les     di,pDestination                   ; Load Destination pointer
        mov     si,DataOFFSET GdiInfoData         ;<P0039<
        mov     cx,SIZE GDIINFO                   ;<P0039<
        rep     movsb                             ;<P0039<
        mov     ax,SIZE GDIINFO                   ;<P0039< Return nbr of bytes
                                                  ;<P0039< copied.
;
; [*] A Note About ViewPoint Stuff.
;     ============================
;
;     If you care to read MicroSoft's DDK Notes About These Wierd And
;     Wonderful Ratios I Predict You'll End Up With a Nasty Headache.
;     I Have  Gone  Against  The Grain A Little, And 'Normalised' The
;     Whole Lot. Using The Fact  That IBM Monitors Use Square Pixels,
;     Each  Four-Tuplet Will Now End Up Containing {x,x,p,-p}.  Where
;     x depends  on the ViewPoint Type (Eg Metric-Low, Twip) And p is
;     The REAL  Number Of Pixels  Per  Inch, dependent on the Monitor
;     Type.  For  The  8514,  I'm Told  This  Is About 92. Here Is An
;     Example For The 8514 At High Res:
;
;     Screen Width  = 1024 * 25.4 / 92    (~ 280)
;     Screen Height = 768  * 25.4 / 92    (~ 210)
;     Metric X-Lo   = 10 * (Screen Width  ) * (Scale Factor_1)
;                   = 10 * (1024 * 25.4/92) * (92 / 1024     )
;                   = 10 * (25.4)
;                   = 254                                         <=  x
;     Metric Y-Lo   = 10 * (Screen Height ) * (Scale Factor_2)
;                   = 10 * ( 768 * 25.4/92) * (92 / 768)
;                   = 10 * (25.4)
;                   = 254                                         <=  x
;     Metric X-Vpt  = (Screen Width) * (Scale Factor_1)
;                   = (1024) * (92 /1024)
;                   = 92                                          <=  p
;     Metric Y-Vpt  = - (Screen Height) * (Scale Factor_2)
;                   = - (768) * (92 / 768)
;                   = -92                                         <= -p
;
;     Unlike MicroSoft I have Chosen The Scale Fators To Cancel
;     Things Out And Make Life Easier For MySelf. Also Since It
;     Is Etremly Unlikely That We Will Ever Have Monitors With
;     A Pixel Res In Excess Of 32K Per Inch This Method Is Going
;     To Win Every Time.
cEnd


;******************************************************************************
;******************************************************************************
;******************************************************************************


cProc FixupGDIinformation,<NEAR,PUBLIC>         ; <06<
cBegin                                          ; <06<

; <06< Patch the GDI info to reflect the type of monitor we have, the memory
; <06< the adapter has, and what colour preferrence the user has...
; <06< NB. Assumes:
; <06<       ds:si points to correct entry in monitor id table
; <06<       es:di points to destination for GDI data
; <06<       This routine is free to corrupt all registers

        mov     ax, Seg FixedPalette    ; <20< Get access to data seg
        mov     fs, ax                  ; <20<


IF WIN3                                 ; <04<
        mov     ax,__WinFlags           ; <06< Get Windows flags
        and     ax,5                    ; <06< Isolate 386 and protect flags
        cmp     ax,5                    ; <06< IF NOT in 386 protect mode
        je      short SFSBigFont        ; <06< THEN

SFSSmallFont:
        mov     fs:[CharTableDelta],0   ; <06< We don't support > 64K fonts
        jmp     short SFSDone

SFSBigFont:                             ; <06< ELSE we do support > 64K fonts
        mov     fs:[CharTableDelta],FONTINFOEXTRA     ; <06< Indicate in flag
        add     word ptr es:[di].dpRaster,RC_BIGFONT  ; <06< and GDI info

SFSDone:
ENDIF                                   ; <04<


          ; <06< Read data from the monitor table and copy into GDI structure

        mov     ax, ds:[si].PdiHorzSize         ; <06<
        mov     es:[di].dpHorzSize, ax          ; <06<

        mov     ax, ds:[si].PdiVertSize         ; <06<
        mov     es:[di].dpVertSize, ax          ; <06<


        mov     ax, ds:[si].PdiPelsPerInch      ; <06<
        mov     es:[di].dpMLoVpt, ax            ; <06<
        mov     es:[di].dpMHiVpt, ax            ; <06<
        mov     es:[di].dpELoVpt, ax            ; <06<
        mov     es:[di].dpEHiVpt, ax            ; <06<
        mov     es:[di].dpTwpVpt, ax            ; <06<

        neg     ax                              ; <06< See GDI structure defn
        mov     es:[di+2].dpMLoVpt, ax          ; <06<
        mov     es:[di+2].dpMHiVpt, ax          ; <06<
        mov     es:[di+2].dpELoVpt, ax          ; <06<
        mov     es:[di+2].dpEHiVpt, ax          ; <06<
        mov     es:[di+2].dpTwpVpt, ax          ; <06<

        mov     ax, ds:[si].PdiHorzRes          ; <06<

        mov     bx, ds:[si].PdiVertRes          ; <06<

        mov     cx, ds:[si].PdiBitsPixel        ; <06<

        mov     dx, ds:[si].PdiLogicalPels      ;<P106< moved, now uses DX <06<

        cmp     fs:[ResPreferred], RES_640x480x256
                                                ; <06< <KJE01><KJE04>
        je      Set_Low_Res                     ; <06<

        cmp     fs:[ColourPreferred], FALSE     ; <06<
        je      Patch_Continue                  ; <06<

        cmp     ax, 640                         ; <06<
        je      Patch_Continue                  ; <06<

        cmp     cx, 8                           ; <06<
        je      Patch_Continue                  ; <06<

                                                ;  Set up stuff for low res ???
Set_Low_Res:
        mov     ax, 640                         ; <06<
        mov     bx, 480                         ; <06<
        mov     cx, 8                           ; <06<
        mov     dx, 96                          ;<P106< get correct log pixels

Patch_Continue:
        mov     es:[di].dpHorzRes, ax           ; <06<
        mov     es:[di].dpVertRes, bx           ; <06<
        mov     es:[di].dpLogPixelsX, dx        ;<P106< moved, now uses DX <06<
        mov     es:[di].dpLogPixelsY, dx        ;<P106< moved, now uses DX <06<

        ; <06< Now branch based upon monitor table bits per pel information
        cmp     cx,8
        je      Patch_8

        ; <06< Monitor is being run at 4bpp
        mov     fs:[ResPreferred], RES_1024x768x4  ; <KJE04>

        mov     fs:FixedPalette, TRUE              ; <06< Palette is fixed 4bpp
        mov     word ptr es:[di].dpBitsPixel, 4    ; <06< Patch the bpp
        mov     word ptr es:[di].dpNumPens, 6*16   ; <06< Patch no. of pens
        mov     word ptr es:[di].dpNumColors, 16   ; <06< Patch no. of colours
IF WIN3
          ; <06< Indicate the number of system colours to Windows 3.0
        mov     word ptr es:[di].dpPalReserved, 16
        mov     word ptr es:[di].dpPalColors, 16
ENDIF
        jmp     Patch_done


Patch_8:
          ; <06< Monitor is being run at 8bpp
        mov     word ptr es:[di].dpBitsPixel, 8    ; <06< Patch the bpp
        mov     word ptr es:[di].dpNumPens, 6*256  ; <06< Patch no. of pens
        mov     word ptr es:[di].dpNumColors, 256  ; <06< Patch no. of colours
IF WIN3
          ; <06< Indicate the number of colours to Windows 3.0
        mov     word ptr es:[di].dpPalReserved, 256
        mov     word ptr es:[di].dpPalColors, 256

        cmp     fs:FixedPalette, TRUE            ; <20< Skip palette manager
        je      Patch_done                       ; <20< registration?


          ; <06< If we have the palette manager then drop to 20 colours  etc...
        mov     word ptr es:[di].dpNumPens,6*20    ; No. of pens
        mov     word ptr es:[di].dpNumColors,20    ; No. of colors in table
        mov     word ptr es:[di].dpPalReserved,20  ; No. reserved system colours

          ; <06< Register Palette manager support
        mov     dx,  word ptr es:[di].dpRaster     ; Get Raster Capabilities
        add     dx,  RC_PALETTE                    ; Patch in Palette Manager
        mov     word ptr es:[di].dpRaster,dx       ;
ENDIF



Patch_done:
          ; <06< The GDI info has been patched up: now calculate various
          ; <06< driver constants...
        mov     dx, ds:[si].PdiVramSize         ; <06< Number of 256K pages

        cCall VramCalcs,<0,ax,0,bx,0,cx,dx>     ; <06< Set driver constants

cEnd                                            ; <06<

;*****************************************************************************
;*****************************************************************************
;*****************************************************************************
cProc VramCalcs
      ParmD ScrnWidth
      parmD ScrnHeight
      ParmD NoBitsPerPixel
      ParmW No256Pages
      ;
      LocalW ModuleHandle
cBegin
      mov   ax,seg VramBase
      mov   ds,ax

      assumes ds,Data
;
;/* Calculate Total No Of Bytes Required For Screen Map Area
;
      mov   eax,ScrnHeight             ; Load Screen Height As Double
      mov   ScreenHeight,ax            ; Save it as a Word!
      mov   eax,ScrnWidth              ; Load The Screen Width (As A Double)
      mov   ScreenWidth,ax             ; Save it as a Word
      mul   ScrnHeight                 ; Calculate Total No Of Pixels
      shr   eax,3                      ; Div By 8 (No Bytes @ 1 Bit per Pix)
      mov   ecx,eax                    ; Save For Later Area/Blit Calcs
      mul   NoBitsPerPixel             ; And Then Scale With Actual BpP
                                       ; EAX Contains Total No Of Screen Bytes
;
;/*   Calculate and Save The Brush Cache BASE
;
      mov   ebx,eax                    ; Load The Prev Result
      add   ebx,VramBase               ; Add In The Base
      mov   VramBrushBase,ebx          ; Save The Brush Cache Base
;
;/*   Calculate And Save The System Font Cache OFFSET
;
      mov   ebx,eax                    ; Load Prev Result
      add   ebx,64                     ; Brush Cache Allowed 64 Bytes
      mov   VramCacheOffset,ebx        ; Save The Font Cache Offset
;
;/*   Calculate The Brush Window Id
;
      shr   eax,16                     ; Get High Order Word
      mov   VramBrushWindow,al         ; And Save First Byte
;
;/*   Calculate The AreaFill / BitBlit Space Requirements
;
      cmp   ecx,(64*1024)              ; SAVED ecx > 'Bitblit Requirements' ?
      ja    AreaBltOK                  ;
      mov   ecx,(64*1024)              ; No, Then Give It The Min
AreaBltOK:
      xor   ebx,ebx                    ; Clear Ebx
      mov   bx,No256Pages              ; Load No Of 256K Pages
      imul  ebx,(256*1024)             ; Convert To Bytes
      mov   VramSize,ebx               ; Save Total Vram size
;
      mov   eax,ebx                    ; Load Total Vram Space
      sub   eax,ecx                    ; Step Back For Area/Blt Space
      mov   VramAreaFillOffset,eax     ; Save As Area Fill Offset
;
      sub   ebx,(64*1024)              ; Now Step Back By 64K
      mov   eax,ebx                    ; Move To another reg
      shr   ebx,16                     ; Divide By 64K
      mov   VramBufferWindow,bl        ; Save The Window Identifier
      add   eax,VramBase               ; Convert To Base Type Number
      mov   VramBufferBase,eax         ; And Save The Result
;
;/* Now We have some code to cope with Bits/pixel differences
;
      mov   eax,NoBitsPerPixel         ; Load Bits Per Pixel
      mov   BitsPixel,al               ; Save Byte For Others
      cmp   al,4                       ; Is It Four Bits
      je    FourBits                   ; Then Perform Specialize Ops
;
;/* Otherwise Its Eight Bits Per Pixel
;
      mov   CardBitsPixel,3
      mov   WriteEnable,0FFH
      mov   PaletteColors,256           ; <20<
      mov   SystemPaletteColors,256     ; <20<
      cmp   FixedPalette,false          ; <20<
      je    EightBits                   ; <20<
      push  ds                          ; <20<
      pop   es                          ; <20<
      mov   di,DataOFFSET Palette       ; <20<



; <20< This is a fixed palette case: generate something to put in the palette
; <20< GT  28/3/90


Public FixedPaletteLoad
FixedPaletteLoad:

      cmp   ColourMonitor, true         ; <P055< If colour monitor
      je    EightBitsColour             ; <P055< load colour palette
      mov   al, 0h                      ; <P055< Else
EightBitsMono:                          ; <P055< load mono palette
      stosb                             ; <P055< RGB the same
      stosb                             ; <P055< until loaded into hardware
      stosb                             ; <P055< where R and B are zeroed
      add   al,01h                      ; <P055< next value
      jnc   EightBitsMono               ; <P055<
      jmp   AndTheRest                  ; <P055<
                                        ; <P055<
EightBitsColour:                        ; <P055<

;************************* WINDOWS 3.0 *****************************************
IF WIN3

          ; <20< Start by clearing the entire palette
        mov     cx, (256*3)/4           ; <20< Clear the entire palette to black
        xor     eax, eax                ; <20<
        rep     stosd                   ; <20<
        mov     di, DataOFFSET Palette  ; <20< Move back to start of palette


          ; <20< Copy the system colours as they would appear normally
          ; <20< This makes sure things look reasonably normal
          ; <20< under normal windows front of screen
        mov   si, DataOFFSET SystemColors ; <20< Get start of system colours
        mov   cx,(3*10)                 ; <20< Load bottom 10 colours
        rep   movsb                     ; <20<
        add   di,(3*236)                ; <20<
        mov   cx,(3*10)                 ; <20< Load top 10 colours
        rep   movsb                     ; <20<


        mov   di,DataOFFSET Palette     ; <20< Point to space between the blocks
        add   di,(3*10)                 ; <20<


          ; <P032< Load some dark greys into the palette
          ; <P032< NB. Don't coincide with the system greys...
        mov     cx, 10                  ; <P032<                                                                                         mov     cx, 10
        mov     ax, 0C0Ch               ; <P032<
NextDarkGrey:                           ; <P032<
        stosw                           ; <P032<
        stosb                           ; <P032<
        add     ax, 0C0Ch               ; <P032< Move onto the next grey
        loop    NextDarkGrey            ; <P032<



          ; <20< It would be nice to place EVERY combination of RGB into the
          ; <20< palette, but there isn't room. Instead, select a set of
          ; <20< intensity values of R G and B for which we WILL provide
          ; <20< every possible combination: with room for 236 entries
          ; <20< this allows us to use 6 levels:
          ; <20< 0h
          ; <20< 33h
          ; <20< 66h
          ; <20< 99h
          ; <20< CCh
          ; <20< FFh
          ; <20< Repeat every possible combination of these for R G and B...
          ; <20< BUT don't allow white to occur in the palette, and
          ; <20< don't repeat any of the system colours


        mov     ah, 0                   ; <20< ah = R ed component


RedLoop:
        mov     bh, 0                   ; <20< bh = G reen component
        cmp     ah, 0FFh                ; <P032< Don't allow maximum intensity
        jne     RedSet                  ; <P032< to avoid clashing with system
        mov     ah, 0FEh                ; <P032< colours
RedSet:                                 ; <P032<


GreenLoop:
        mov     ch, 0                   ; <20< ch = B lue component
        cmp     bh, 0FFh                ; <P032< Don't allow maximum intensity
        jne     GreenSet                ; <P032< to avoid clashing with system
        mov     bh, 0FEh                ; <P032< colours
GreenSet:                               ; <P032<


BlueLoop:
        cmp     ch, 0FFh                ; <P032< Don't allow maximum intensity
        jne     BlueSet                 ; <P032< to avoid clashing with system
        mov     ch, 0FEh                ; <P032< colours
BlueSet:                                ; <P032<


        mov     es:[di], ah             ; <20< Store current combination
        mov     es:[di+1], bh           ; <20<
        mov     es:[di+2], ch           ; <20<

        add     di, 3                   ; <20< Move to next destination

        add     ch, 33h                 ; <20< Add blue & continue if we there
        jnc     BlueLoop                ; <20< are more levels of blue left

        add     bh, 33h                 ; <20< Move onto the next Green
        jnc     GreenLoop               ; <20< and run through all blues again

        add     ah, 33h                 ; <20< Move onto the next Red
        jnc     RedLoop                 ; <20< and run through all Blues
                                        ; <20< and Greens again
CombinationsFinished:



          ; <P032< Fill in the remaining space with greys opposite
          ; <P032< to the dark greys loaded earlier
        mov     cx, 10                  ; <P032<
        mov     ax, 0F3F3h              ; <P032<
NextLightGrey:                          ; <P032<
        stosw                           ; <P032<
        stosb                           ; <P032<
        sub     ax, 0C0Ch               ; <P032< Move onto the next grey
        loop    NextLightGrey           ; <P032<

      jmp   AndTheRest                  ; <20<


;************************* WINDOWS 2.1 *****************************************
ELSE

          ; <P032< an 8514 palette load - with some logical order to it
          ; <P032< NB. No concept of system colours under Windows 2.1
          ; <P032<   cx = R ed index
          ; <P032<   bx = G reen index
          ; <P032<   ah = B lue component

        xor     eax, eax                ; <P032< Start with BLACK
        mov     ebx, eax
        mov     ecx, eax

ColourLoop:
        mov     al, cs:ColourSteps[ecx]  ; <P032< Get Red component
        stosb                            ; <P032< Store Red                                                                        stosb
        mov     al, cs:ColourSteps[ebx]  ; <P032< Get Green component
        stosb                           ; <P032< Store Green
        mov     es:[di], ah             ; <P032< Store Blue
        inc     di


        add     ah, 55h                 ; <P032< Add blue & continue if we there
        jnc     ColourLoop              ; <P032< are more levels of blue left
        xor     ah, ah                  ; <P032< Reset blue component


        inc     bl                      ; <P032< Loop through 8 Green levels
        cmp     bl, 07h                 ; <P032<
        jbe     ColourLoop              ; <P032<
        xor     bl, bl                  ; <P032< Reset green component


        inc     cl                      ; <P032< Loop through 8 Red levels
        cmp     cl, 07h                 ; <P032<
        jbe     ColourLoop              ; <P032<
        jmp     AndTheRest              ; <P032< Palette is now loaded fully


  ; <P032< This table indicates the steps which Red & Green must go through
  ; <P032< ie. we can't generate these algorithmically!
ColourSteps     db      0h,  33h,  57h,  77h,  9Bh,  0BBh,  0DFh,  0FFh

ENDIF

EightBits:
      mov   SystemPaletteColors,20      ; <20<
      push  ds                          ; <20<
      pop   es                          ; <20<
      mov   di,DataOFFSET Palette       ; <20<
      mov   si,DataOFFSET SystemColors  ; <20<
      mov   cx,(3*10)                   ; <20<
      rep   movsb                       ; <20<
      add   di,(3*236)                  ; <20<
      mov   cx,(3*10)                   ; <20<
      rep   movsb                       ; <20<
      mov   di,DataOFFSET PhysicalIndexTable
      mov   cx,10                       ; <20<
      mov   al,0                        ; <20<
EightBitsPhys:                          ; <20<
      stosb                             ; <20<
      inc   al                          ; <20<
      dec   cx                          ; <20<
      jnz   EightBitsPhys               ; <20<
      mov   cx,10                       ; <20<
      add   al,236                      ; <20<
      jnc   EightBitsPhys               ; <20<
      jmp   AndTheRest                  ; <20<
;
FourBits:
;/* Its Four Per Pixel
      mov   CardBitsPixel,2
      mov   WriteEnable,0FH
      mov   PaletteColors,16            ; <20<
      mov   SystemPaletteColors,16      ; <20<
      push  ds                          ; <20<
      pop   es                          ; <20<
      mov   di,DataOFFSET Palette       ; <20<

      cmp   ColourMonitor, true         ; <P055< If colour monitor
      je    FourBitsColour              ; <P055< load colour palette
      mov   al, 0h                      ; <P055< Else
FourBitsMono:                           ; <P055< load mono palette
      stosb                             ; <P055< RGB the same
      stosb                             ; <P055< until loaded into hardware
      stosb                             ; <P055< where R and B are zeroed
      add   al,11h                      ; <P055< next value
      jnc   FourBitsMono                ; <P055<
      jmp   FourBitsPhysStart           ; <P055<
                                        ; <P055<
Public FourBitsColour
FourBitsColour:                         ; <P055<
      mov   si,DataOFFSET SystemColors  ; <20<

      mov   cx,(3*8)                    ; <20<
      rep   movsb                       ; <20<
      add   si,(3*4)                    ; <20<
      mov   cx,(3*8)                    ; <20<
      rep   movsb                       ; <20<

FourBitsPhysStart:                      ; <P055<

      mov   di,DataOFFSET PhysicalIndexTable
      mov   al,0                        ; <20<
FourBitsPhys:                           ; <20<
      stosb                             ; <20<
      inc   al                          ; <20<
      cmp   al,16                       ; <20<
      jne   FourBitsPhys                ; <20<

public AndTheRest
AndTheRest:
cEnd
      assumes ds,nothing

sEnd
end
