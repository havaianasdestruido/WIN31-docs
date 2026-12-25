page 55,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: XData
;
; Entry Points: None
;
; Publics: None
;
; Externals: Too many to list here
;
; Local Routines: None
;
; Assumptions:
;
; Programmer: M. Coleman
;
; Version: 1.02
;
; Date: 12 March 1990
;
; Change Activity:
;   1.01    12/3/90  PRH Changed palette include to 'xpalette.dat',
;                        our own palette definition.
;   1.02    3/4/90   PRH Added global variable to indicate >64K font
;                        support.
;   <03<    4/4/90   GT  Indicate if mouse turned on or off
;   <04<    5/4/90   GT  Indicate if current monitor is colour
;   <05<    10/4/90  RJN Indicate if colour preferred in win.ini
;   <D16>   23/4/90  PRH Added new fields for font identification
;   <D18>   29/5/90  GT  Change to latest MSoft 8514 & VGA palette
;   <MWC<   18/6/90  MWC Critical Section Flag Added
;   <P146<  16/7/90  PRH Copyright notice added
;   <wet01> 91-06-04 WET Added all monochrome operation flag
;   <MOH<   15/06/91 MOH LowResPreferred Flag Added
;   <KJE01> 07/08/91 KJE Palette Save/Restore Buffer added
;   <KJE02> 09/16/91 KJE Changed sysntax of choosing Low/High Res.
;   <MOH02> 10/21/91 MOH Changed system color to match 8514/A.
;   <D008   11/26/91 MOH Determine when secondary font changes.
;   <KJE05> 12/06/91 KJE Added preference loading of XGA resources.
;   <D017>  2/5/92 Improve check for system font
;
;******************************************************************************

include cmacros.inc
include xequ.inc
include xgdidefs.inc

public  Rop2TranslateTable
public  WaitFlag
public  IoRegBase
public  MemRegBaseAddr
public  VramBase
public  VramBrushBase
public  VramBrushWindow
public  VramCacheOffset
public  VramAreaFillOffset
public  VramBufferWindow
public  VramBufferBase
public  VramSize
public  VramWindow
public  ScreenWidth
public  ScreenHeight
public  TempSelector
public  FullScreenClip
public  DisplayModeSave
public  WriteEnable
public  BitsPixel
public  CardBitsPixel
public  SystemPaletteColors
public  PaletteColors
public  FixedPalette
public  ColourPreferred              ; <05<
public  ResPreferred                 ; MOH <KJE02>
public  ResourcesPreferred           ; MOH <KJE05>
public  ColourMonitor
public  AssumeIndex
public  ScissorEnable
public  BrushCopy
public  NewDrawMode
public  PenCopy
public  Palette
public  SystemColors
public  PhysicalIndexTable
public  PaletteFlags
public  TranslateTable
public  ITranslateTable
public  PalSaveBuf                      ; <KJE01>
public  SystemColorTranslateTable
public  SecondaryFontStart
public  SecondaryFontEnd
public  SystemFontTable
public  SecondaryFontTable
public  SystemFontHeight
public  SystemFontPoints                ;<D16>
public  SystemFontWidth                 ;<D16>
public  SystemFontCached
public  SecondaryFontName
public  SecondaryFontNameLen
public  SecondaryFontHeight
public  SecondaryFontHdr                      ;<D008
public  SystemFontHdr                         ;<D017
public  SecondaryFontPoints             ;<D16>
public  SecondaryFontWidth              ;<D16>
public  CurHotX
public  CurHotY
public  CurHeight
public  CursorX
public  CursorY
public  CursorState
public  CursorTurnedOn                  ; <03<
public  SavedHSpritePreset
public  SavedVSpritePreset
public  BlitMap
public  ShiftMaskTable
public  SrceXOffset
public  SrceYOffset
public  DestXOffset
public  DestYOffset

public  PixelAddress
public  EwayMode
public  VgaState
public  Win31HServOk
public  KbdByte

public ScreenBitmapSaved
public SaveScreenBufferBase

public CharTableDelta

public Driver_Focused

public AllMonoOp                        ; <wet01>

sBegin  Data
;******************************************************************************
;<P146<  Copyright Notice in object code:-

Copyright    db  "(C) Copyright IBM Corp. 1990"

;******************************************************************************


Win31HServOk dw 0              ; Flag To Indicate Availabilty Of Win Int 31
EwayMode     dw native_mode
VgaState     dw 05003H         ; Vga Mode 3 , 80 chars per line !
KbdByte      db 0              ; For saving the keyboard state from Bios

Rop2TranslateTable      label   byte
                        db      00h
                        db      08h
                        db      04h
                        db      0ch
                        db      02h
                        db      0ah
                        db      06h
                        db      0eh
                        db      01h
                        db      09h
                        db      05h
                        db      0dh
                        db      03h
                        db      0bh
                        db      07h
                        db      0fh

WaitFlag                db      0
IoRegBase               dw      ?
MemRegBaseAddr          dd      ?

VramBase                dd      ?               ;Absolute address of VRAM start
VramBrushBase           dd      ?               ;Base of brush cache in VRAM
VramBrushWindow         db      ?               ;
VramCacheOffset         dd      ?               ;
VramAreaFillOffset      dd      ?               ;
VramBufferWindow        db      ?               ;
VramBufferBase          dd      ?               ;
VramSize                dd      ?               ;
VramWindow              dw      0A000h          ;

ScreenWidth             dw      1024
ScreenHeight            dw      768

TempSelector            dw      0
FullScreenClip          dw      0,0,1024,1024
DisplayModeSave         db      ?
WriteEnable             db      0ffh
BitsPixel               db      ?
CardBitsPixel           db      ?
SystemPaletteColors     dw      ?
PaletteColors           dw      ?
FixedPalette            db      false
ColourPreferred         db      false           ; <05< Set in user wants colors
ResPreferred            db      RES_1024x768x16 ; <KJE> Set default to High Res.

ResourcesPreferred      db      HI_RESOLUTION_RESOURCES
                                                ; <KJE05>Set default to High Res.

ColourMonitor           db      false           ; <04< Set if monitor is colour
AssumeIndex             db      false
ScissorEnable           dd      0

BrushCopy               db      (Size NewBrush) dup(?)
NewDrawMode             db      (Size DRAWMODE) dup (?)
PenCopy                 dw      ?

;****************** Palette *****************

Palette         label   byte
        db      768     dup(0)

SystemColors    label   byte

        db      0,    0,    0               ; 0
        db      080h, 0,    0               ; 1 <D18>  New windows 3.0 defn
        db      0,    080h, 0               ; 2 <D18>  New windows 3.0 defn
        db      080h, 080h, 0               ; 3 <D18>  New windows 3.0 defn
        db      0,    0,    080h            ; 4 <D18>  New windows 3.0 defn
        db      080h, 0,    080h            ; 5 <D18>  New windows 3.0 defn
        db      0,    080h, 080h            ; 6 <D18>  New windows 3.0 defn
        db      0c0h, 0c0h, 0c0h            ; 7  Light Grey
;------------------------------------------------------------------------------
; We can INSERT some extra system colors if there are 8 bits per pixel.
;------------------------------------------------------------------------------
        db      0c0h, 0dch, 0c0h            ; Money Green
        db      0a4h, 0c8h, 0f0h            ; cool blue MOH02
        db      0ffh, 0fbh, 0f0h            ; off white
        db      0a0h, 0a0h, 0a4h            ; med grey
        db      080h, 080h, 080h            ; 8  Dark Grey
        db      0ffh, 0,    0               ; 9
        db      0,    0ffh, 0               ; A
        db      0ffh, 0ffh, 0               ; B
        db      0,    0,    0ffh            ; C
        db      0ffh, 0,    0ffh            ; D
        db      0,    0ffh, 0ffh            ; E
        db      0ffh, 0ffh, 0ffh            ; F

SystemLength    equ     $-DataOFFSET SystemColors

PhysicalIndexTable  label   byte
        db      SystemLength dup(?)


PaletteFlags            db      NOMEMSTRBLT
TranslateTable          db      256 dup(?)
ITranslateTable         db      256 dup(?)

SystemColorTranslateTable   label byte
   db  0,    0,    0
   db  7fh,  0,    0
   db  0,    7fh,  0
   db  7fh,  7fh,  0
   db  0,    0,    7fh
   db  7fh,  0,    7fh
   db  0,    7fh,  7fh
   db  7fh,  7fh,  7fh
   db  3fh,  3fh,  3fh
   db  0ffh, 0,    0
   db  0,    0ffh, 0
   db  0ffh, 0ffh, 0
   db  0,    0,    0ffh
   db  0ffh, 0,    0ffh
   db  0,    0ffh, 0ffh
   db  0ffh, 0ffh, 0ffh

PalSaveBuf              db     1024 dup (0)      ; <KJE01>

;****************** Text *****************
SecondaryFontStart      dd      ?
SecondaryFontEnd        dd      ?

SystemFontTable         dd      256 dup (?)
SecondaryFontTable      dd      256 dup (?)

SystemFontHeight        dw      ?
SystemFontPoints        dw      ?             ;<D16> new field
SystemFontWidth         dw      ?             ;<D16> new field
SystemFontCached        db      0             ;<D16> moved to improve alignment

SecondaryFontName       db      0
                        db      32 dup (?)    ;<D16>max facename length = 32

SecondaryFontNameLen    dw      1
SecondaryFontHeight     dw      0             ;
SecondaryFontPoints     dw      0             ;<D16>new field
SecondaryFontWidth      dw      0             ;<D16>new field

SecondaryFontHdr        db      32 dup(0)     ;<D008
SystemFontHdr           dw      16 dup(0)     ;<D017



;****************** Sprite ***************

CurHotX                 dw      0
CurHotY                 dw      0
CurHeight               db      32
CursorX                 dw      100
CursorY                 dw      100
CursorState             db      0
CursorTurnedOn          db      FALSE   ; <03< The sprite is initially OFF

SavedHSpritePreset      dw      032h    ; init, incase draw called before
SavedVSpritePreset      dw      035h    ; setup. Unlikely but to be sure.


;***************** Bitblt **************

BlitMap         db      mapa    ; Map containing non-buffered data
                db      mapb    ; Map containing buffered data

      ; Indicate shifts/masks used to align/round to bytes at various bpp
                                ; Mask =  Shift=
ShiftMaskTable  dw 0703h        ; 0111b       3
                dw 0101h        ;   01b       1
                dw 0000h        ;    0b       0


SrceXOffset     dd      0       ; X offset of source in buffered & nonbuffered
SrceYOffset     dd      0       ; Y
DestXOffset     dd      0       ; X offset of dest in buffered & nonbuffered
DestYOffset     dd      0       ; Y

;****** 4/8 Bit Function Pointers *******
PixelAddress    dd      0


;****** SaveSreenBitmap *****************
ScreenBitmapSaved       db      FALSE   ; Indicate no data saved in buffer
SaveScreenBufferBase    dd      0       ; Absolute address of buffer area

;********** >64K Font Support Flag *******
CharTableDelta          dw      0       ;0 = no support. 18 = >64K font support.
                                        ;word wide so it can be added to SI/DI

;***********Critical Section Flag*********************
Driver_Focused          dw      1       ; <MWC<
;*****************************************************

;***********All monochrome operation flag (see XBITBLT.ASM, ChkAllMono()****
AllMonoOp               dw      0       ; <wet01>
;*****************************************************

sEnd    Data

End