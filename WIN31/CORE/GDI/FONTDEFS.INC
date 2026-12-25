;	fontdefs.inc

; Define the number of rows to add when we grow the physical font table and
; physical font instance table.
PFT_GROW_SIZE	equ	2
PFI_GROW_SIZE	equ	5
RT_GROW_SIZE	equ	1

SMART_FONT_VERSION  equ		0200h
FONT_MAN_VERSION    equ		0100h

;DEVICE_FONT	equ	(0FFFFh/(SIZE PFont))	; Realized by the device.
;MAX_PFT_INDEX	equ	(DEVICE_FONT-2)
;BAD_PFT_INDEX	equ	(DEVICE_FONT-1) 	; Map_Font failed.
ENGINE_FONT	equ	53ah
DEVICE_FONT	equ	539h
BAD_PFT_INDEX	equ	538h
MAX_PFT_INDEX	equ	537h

low_RT_FONTDIR	equ	07h
hi_RT_FONTDIR	equ	0h

low_RT_FONT	equ	08h
hi_RT_FONT	equ	0h

; The error code we pass to FatalExit when we die.
FONTFATALEXITCODE	equ	-2

; stock object index for the system font
SYSTEM_FONT	equ	13


;!!!!!!!!!!!!!!!!!!!!!
;!! things we might want to add to this structure:
;!! 	HorzScale and VertScale for synthesized fonts
;!!	Simulations that we need to do to this font
;!!		- this actually belongs in the instance table?
;!!!!!!!!!!!!!!!!!!!!!

PFont  struc							    
    ResHandle	    dw	?	; resource module handle
    ResIndex	    dw	?	; resource file index byte
    PF_Handle	    dw	?	; font as formatted for STRBLT
    PID_Handle	    dw	?	; handle to the Process Id
    AboveLineCopy   dw	?	;
    DC_Use_Count    dw	?	; count of DC's with this font selected
    Use_Count	    dw	?	; PFI's using this font
    DN_Index	    dw	?	; device name atom
    FN_Index	    dw	?	; face name atom
    pfType	    dw	?	; font type (i.e. raster, vector)
    Points	    dw	?	; point size
    VertRes	    dw	?	; vertical digitization
    HorizRes	    dw	?	; horizontal digitization
    Ascent	    dw	?	; baseline offset from top
    InternalLeading dw	?	; Internal leading included in font
    ExternalLeading dw	?	; Prefered extra space between lines
    Italic	    db	?	; flag for italic
    Underline	    db	?	; flag for underlining
    StrikeOut	    db	?	; flag for strikeout
    Weight	    dw	?	; weight of font
    CharSet	    db	?	; character set
    PixWidth	    dw	?	; font bitmap width
    PixHeight	    dw	?	; font bitmap height
    PitchAndFamily  db	?	; fixed or variable pitch and family
    AvgWidth	    dw	?	; average character width
    MaxWidth	    dw	?	; maximum character width
    FirstChar	    db	?	; first valid character
    LastChar	    db	?	; last valid character
    DefaultChar     db	?	; displayed for invalid chars
    BreakChar	    db	?	; defines wordbreaks
    Bufferoonie     db	?	; word align this puppy!

ifdef DBCS_VERT
    Vertical	    db	?	; vertical font flag (KenjiK '90-08-29)
endif

PFont ends 							    


PFInst	    struc							    
    PDeviceObjCount dd	     ?	    ; PDevice object count.		    
    WndExtX	    dw	     ?	    ;					    
    WndExtY	    dw	     ?	    ;					    
    VprtExtX	    dw	     ?	    ;					    
    VprtExtY	    dw	     ?	    ;					    
    LogFontObjCount dd	     ?	    ; LogFont object count.		    
    ProcID_Handle   dw	     ?	    ; Process Id of the owner		    
    PFont_Handle    dw	     ?	    ; physical font			    
    FTrans_Handle   dw	     ?	    ; font xform			    
    PFont_Index     dw	     ?	    ; index in PFont_Table		    
    LogDev_Handle   dw	     ?	    ; if device font, handle to LDevice
    PhysDev_Handle  dw	     ?	    ; if device font, handle to PDevice
PFInst ends								    


FontRes    struc							    
    rtResHandle     dw	     ?	     ; resource module handle		    
    rtUse_Count     dw	     ?	     ; PFT's using this resource            
    rtAdd_Count     dw	     ?	     ; How many times it's been added.      
    rtFirst	    dw	     ?	     ; PFT index of first and last	    
    rtLast	    dw	     ?	     ; entry for fonts from this resource.  
    rtFlags	    dw	     ?	     ; flags
FontRes ends								    

RT_RASTER	equ	1
RT_ENGINE	equ	2


FontHeader	struc
    fhrVersion		dw  0 	  ; Version = 0100h for now		    
    fhrSize		dd  0 	  ; Device classification		    
    fhrCopyright	db  60 dup (?)  ; Horizontal size in millimeters	    
FontHeader	ends

FFH	struc								    
    fhVersion		dw  0 	  ; Version = 0100h for now		    
    fhSize		dd  0 	  ; Device classification		    
    fhCopyright		db  60 dup (?)  ; Horizontal size in millimeters	    
    fhType		dw	?					    
    fhPoints		dw	?					    
    fhVertRes		dw	?					    
    fhHorizRes		dw	?					    
    fhAscent		dw	?					    
    fhInternalLeading	dw	?					    
    fhExternalLeading	dw	?					    
    fhItalic		db	?					    
    fhUnderline 	db	?					    
    fhStrikeOut 	db	?					    
    fhWeight		dw	?					    
    fhCharSet		db	?					    
    fhPixWidth		dw	?					    
    fhPixHeight 	dw	?					    
    fhPitchAndFamily	db	?					    
    fhAvgWidth		dw	?					    
    fhMaxWidth		dw	?					    
    fhFirstChar 	db	?					    
    fhLastChar		db	?					    
    fhDefaultChar	db	?					    
    fhBreakChar 	db	?					    
    fhWidthBytes	dw	?					    
    fhDevice		dd	?					    
    fhFace		dd	?					    
    fhBitsPointer	dd	?					    
FFH ends								    

; the way font headers sit in a font resource

ResFFH	struc
    rfhResIndex		dw	0	; resource index of font
    rfhHeader		db	(SIZE  FFH) DUP (?)			    
ResFFH	ends

									    
FFHEADER struc								    
    ffhHeader		db	(SIZE  FFH) DUP (?)			    
    ffhBitsOffset	dd	?					    
    ffhCharOffset	db	0   ; Area for storing the char offsets     
FFHEADER ends								    


FontStruct      struc
fsVersion               dw      0
fsSize                  dd      0
fsCopyright             db      60 dup (0)
fsType                  dw      0       ; Type field for the font
fsPoints                dw      0       ; Point size of font
fsVertRes               dw      0       ; Vertical digitization
fsHorizRes              dw      0       ; Horizontal digitization
fsAscent                dw      0       ; Baseline offset from char cell top
fsInternalLeading       dw      0       ; Internal leading included in font
fsExternalLeading       dw      0       ; Prefered extra space between lines
fsItalic                db      0       ; Flag specifying if italic
fsUnderline             db      0       ; Flag specifying if underlined
fsStrikeOut             db      0       ; Flag specifying if struck out
fsWeight                dw      0       ; Weight of font
fsCharSet               db      0       ; Character set of font
fsPixWidth              dw      0       ; Width field for the font
fsPixHeight             dw      0       ; Height field for the font
fsPitchAndFamily        db      0       ; Flag specifying pitch and family
fsAvgWidth              dw      0       ; Average character width
fsMaxWidth              dw      0       ; Maximum character width
fsFirstChar             db      0       ; First character in the font
fsLastChar              db      0       ; Last character in the font
fsDefaultChar           db      0       ; Default character for out of range
fsBreakChar             db      0       ; Character to define wordbreaks
fsWidthBytes            dw      0       ; Number of bytes in each row
fsDevice                dd      0       ; Offset to device name
fsFace                  dd      0       ; Offset to face name
fsBitsPointer           dd      0       ; Bits pointer
fsBitsOffset            dd      0       ; Offset to the begining of the bitmap
fsDBfiller              db      0       ; Word alignment for the offset table

fsFlags         dd      0       ; Bit flags
fsAspace        dw      0       ; Global A space, if any
fsBspace        dw      0       ; Global B space, if any
fsCspace        dw      0       ; Global C space, if any
fsColorPointer  dd      0       ; offset to color table, if any
fsReserved      dd      4 DUP(0)

fsCharOffset            db      0       ; Area for storing the character offsets
FontStruct      ends

FSF_FIXED               equ     0001h   ; font is fixed pitch
FSF_PROPORTIONAL        equ     0002h   ; font is proportional pitch
FSF_ABCFIXED            equ     0004h   ; font is an ABC fixed font
FSF_ABCPROTIONAL        equ     0008h   ; font is an ABC proportional font
FSF_1COLOR              equ     0010h   ; font is one color
FSF_16COLOR             equ     0020h   ; font is 16 color
FSF_256COLOR            equ     0040h   ; font is 256 color
FSF_RGBCOLOR            equ     0080h   ; font is RGB color

ifdef DBCS_VERT 	; KenjiK : 90-08-29
VERT_SYMBOL		equ	'@'	; vertical font symbol
endif
