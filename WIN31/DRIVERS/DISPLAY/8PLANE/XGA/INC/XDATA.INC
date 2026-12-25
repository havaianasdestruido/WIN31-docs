page 55,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: XData.inc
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
;   1.01    12/03/90  PRH Removed ColorFlagTable
;   1.02    03/04/90  PRH Added CharTableDelta for >64K font support
;   <03<    04/04/90  GT  Turn mouse off UNTIL enabled by set cursor
;   <D16<   23/04/90  PRH Added new fields for font identification
;   <MWC<   18/06/90  MWC Critical Section Flag Added
;   <wet01> 91-06-04  WET Added all monochrome operation flag
;   <MOH<   15/06/91  MOH Low Flag Added
;   <KJE01> 08/12/91  KJE Fix for palette/sprite corruption on screen switch.
;   <KJE02> 09/16/91  KJE Changed syntax of XGA resolution setting.
;   <KJE05> 12/06/91  KJE Added preference loading of XGA resources.
;   <D017>  2/5/92 Improve check for system font
;
;******************************************************************************

sBegin          Data



externB Rop2TranslateTable
externB WaitFlag
externW IoRegBase
externD MemRegBaseAddr
externD VramBase
externD VramBrushBase
externB VramBrushWindow
externD VramCacheOffset
externD VramAreaFillOffset
externB VramBufferWindow
externD VramBufferBase
externD VramSize
externW VramWindow
externW ScreenWidth
externW ScreenHeight
externW TempSelector
externW FullScreenClip
externB DisplayModeSave
externB WriteEnable
externB BitsPixel
externB CardBitsPixel
externW SystemPaletteColors
externW PaletteColors
externB FixedPalette
externB ColourPreferred
externB ResPreferred             ; MOH <KJE02>
externB ResourcesPreferred       ; <KJE05>
externB ColourMonitor
externB AssumeIndex
externD ScissorEnable
externB BrushCopy
externB NewDrawMode
externB PenCopy
externB PaletteFlags
externB TranslateTable
externB ITranslateTable
externB PalSaveBuf                      ;<KJE01>
externB SystemColorTranslateTable
externD SecondaryFontStart
externD SecondaryFontEnd
externD SystemFontTable
externD SecondaryFontTable
externW SystemFontHeight
externW SystemFontPoints                ;<D16>
externW SystemFontWidth                 ;<D16>
externB SystemFontCached
externB SecondaryFontName
externW SecondaryFontNameLen
externW SecondaryFontHeight
externW SecondaryFontHdr                ;<D008
externW SystemFontHdr                   ;<D017
externW SecondaryFontPoints             ;<D16>
externW SecondaryFontWidth              ;<D16>
externW CurHotX
externW CurHotY
externB CurHeight
externW CursorX
externW CursorY
externB CursorState
externB CursorTurnedOn                  ; <03<
externW SavedHSpritePreset
externW SavedVSpritePreset
externW BlitMap
externW ShiftMaskTable
externD SrceXOffset
externD SrceYOffset
externD DestXOffset
externD DestYOffset
externB Palette
externB SystemColors
externB PhysicalIndexTable

externD PixelAddress
externW EwayMode
externW VgaState
externW Win31HServOk
externB KbdByte


externB ScreenBitmapSaved
externD SaveScreenBufferBase

externW CharTableDelta

externW Driver_Focused                  ; <MWC<

externW AllMonoOp                       ; <wet01>

sEnd            Data