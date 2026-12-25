page 60,132
TITLE  PROJECT: EXPRESSWAY
SUBTTL HandleBrush Routines

;/***************************************************************************
;/* Module Name:        Brush.asm
;/*
;/* Description:
;/*
;/* Entry Points:
;/* Publics:            HandleBrushFar
;/*                     HandleBrush
;/*
;/* Externals:          NONE
;/*
;/* Local Routines:     NONE
;/*
;/* Programmer:         Roger Campbell
;/*
;/* Date:               07-Feb-90
;/*
;/* Change Activity:
;/*     Local   Date            Author          Amendments
;/*     01      13-Feb-90       Roger           Handle compression etc for
;/*                                             8 or 4-bit to Mono bitmap.
;/*     02      20-Feb-90       Roger           swapped fore and back
;/*                                             colours in brush struc
;/*     03      26-Feb-90       GT              Allow access to data segment
;/*                                             for BitsPixel
;/*     04      26-Feb-90       GT              Deal with 4bpp case properly!
;/*     05      05-Mar-90       GT              Use WriteEnable mask
;/*     06      10-Mar-90       MJC             ScissorEnable now a DWORD
;/*     07      20-Mar-90       RJN             Mono Brush dither code
;/*     P079    29-Jun-90       RJN             Hollow brush fix
;/*     P154    24-Jul-90       RJN             Hollow brush fix - for NOT mix
;/*     P162    27-Nov-90       GT              One last fix for hollow brushes
;/*
;/***************************************************************************
.286

; include files
.xlist
include         cmacros.inc
include         xgdidefs.inc
include         xequ.inc
include         xdata.inc
include         xmac.inc

.list
externNP        Dither                  ; in dither.asm

public          HandleBrushFar

subttl          Code Area
page +
sBegin          Code

assumes         cs,Code
assumes         ds,Data
page
;/*----------------------------------------------------------------------------
;/* Routine Name:       HandleBrushFar
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Implements a far call entry point for HandleBrush
;/*
;/* Variables:          NONE
;/*
;/* Stack Variables:
;/*     lpPBrush        dword ptr       brush stucture
;/*     lpDrawMode      dword ptr       draw mode stucture
;/*     DstMap          byte            destination map A or B ( 1 or 2 )
;/*     DstxOrg         word            x coord of the rectangle origin
;/*     DstyOrg         word            y coord of the rectangle origin
;/*     xExt            word            width of the rectangle
;/*     yExt            word            height of the rectangle
;/*     sMix            byte            the required mix
;/*     sDestBitsPixel  byte            the destination bitmap type
;/*
;/* Assumptions:
;/* Entry:
;/*      <register>     <description>
;/*         DS  =       our data seg
;/*
;/*----------------------------------------------------------------------------
HandleBrushFar  proc    far
.386
        pop     bx                      ; even up the stack frame for call
        pop     cx
        call    HandleBrush
        push    cx
        push    bx
        retf
HandleBrushFar  endp

;****************************************

DispatchTable   label word
        dw      SolidBrush              ; (0) handle solid brush
        dw      HollowBrush             ; (1) handle hollow brush (ROP only)
        dw      MonoPatterned           ; (2) handle monochrome patterned brush
        dw      Hatched                 ; (3) handle hatched brush
        dw      ColourPatterned         ; (4) colour patterned or dithered brush


page
;/*----------------------------------------------------------------------------
;/* Routine Name:       HandleBrush
;/*
;/* Routine Type:
;/*  ?
;/* Purpose:            Using one of the five brush styles requested in lpPBrush
;/*                     the rectangle is drawn starting at DstxOrg, DstyOrg.
;/*                     The width is defined by xExt and the height by yExt.
;/*                     Note that a mono pattern takes the colour from the
;/*                     lpDrawMode structure not the lpPBrush as for all the
;/*                     rest. Rotation is performed, where necessary by the
;/*                     hardware, by using bnPatX and bnPatY from lpPBrush,
;/*                     these are set up by RealizeObject.
;/*
;/* Variables:
;/*     IoRegBase       word            base of I/O window
;/*     MemRegBaseAddr  word            base of memory register window
;/*     VramBase        dword           base of Screen Vram in Expressway memory
;/*     VramBrushBase   dword           base of Brush Vram in Expressway memory
;/*     VramBrushWindow byte            window in PC memory for Vram
;/*
;/* Stack Variables:
;/*     lpPBrush        dword ptr       brush stucture
;/*     lpDrawMode      dword ptr       draw mode stucture
;/*     DstMap          byte            destination map A or B ( 1 or 2 )
;/*     DstxOrg         word            x coord of the rectangle origin
;/*     DstyOrg         word            y coord of the rectangle origin
;/*     xExt            word            width of the rectangle
;/*     yExt            word            height of the rectangle
;/*     sMix            byte            the required mix
;/*     sDestBitsPixel  byte            the destination bitmap type
;/*
;/* Assumptions:
;/* Entry:
;/*      <register>     <description>
;/*         DS  =       our data seg
;/*
;/*
;/*----------------------------------------------------------------------------

cProc           HandleBrush,<NEAR,PUBLIC>,<bx,cx>

        parmD   lpPBrush                ; pointer to brush structure
        parmD   lpDrawMode              ; pointer to drawmode structure
        parmB   DstMap
        parmW   DstxOrg                 ;
        parmW   DstyOrg                 ;
        parmW   xExt                    ;
        parmW   yExt
        parmB   sMix
        parmB   sDestBitsPixel          ; <01>

        localD  l_pixel_op              ; copy of pixel operation
;----------------------------------------------------------------------------
cBegin
        cld
        mov     cl,sMix                 ; save the mix for later
        MemRegBase                      ; macro to init gs:bx
        waitshort                       ; wait for chip if busy
        cmp     cl,0FFh                 ; If Mix function is 'leave alone'
        je      short FunctionSet       ; then skip the set function
        memregwrite     mix.background,cl       ; background mix
        memregwrite     mix.foreground,cl       ; foreground mix
FunctionSet:

        mov     al,VramBrushWindow
        ioregwrite      pc_vram_indx,al ; 1st page of off screen vram


;******************************************************************************
; Check to see what type of brush we have.  The supported styles
; are:
;               0 -- A solid brush
;               1 -- A hollow brush
;               2 -- A monochrome patterned brush
;               3 -- A hatched brush.
;               4 -- A colour patterned or dithered brush
;
; Note: A hollow brush will only be passed to us if we are to perform a
; NOT of the destination. Thus, the colour of the brush doesn't matter, since
; the NOT function doesn't pay any attention to it.
;******************************************************************************

        les     di,lpPBrush             ; get the brush data structure in ES:DI

        xor     ah, ah
        mov     al, es:[di].bnStyle     ; the style parameter as above
        shl     al, 1                   ; table has word entries
        mov     si,ax
        jmp     cs:[si].DispatchTable   ; go and deal with the style.

;----------------------------------------------------------------------------
SolidBrush:                                     ; Style = 0
HollowBrush:                                    ; Style = 1
;----------------------------------------------------------------------------
        cmp     cl,0Ah                  ; <P154< If mix REALLY is a NOT op
        je      short SetFunction       ; <P154< then skip the colour setup


          ; <P162< NB. Check 8514/a BOARDBLT.ASM.
          ; <P162< Spec on hollow brushes NOW reads that they SHOULD be
          ; <P162< handled when they use a NOT, BLACKNESS or WHITENESS mix

        cmp     al,2                    ; <P079< If brush is hollow (style*2)
        jne     ContinueWithBrush       ; <P162< THEN check mix further
                                        ; <P162<
        cmp     cl, 00h                 ; <P162< Continue if BLACKNESS mix
        je      short SetFunction       ; <P162<
        cmp     cl, 0Fh                 ; <P162< Continue if WHITENESS mix
        je      short SetFunction       ; <P162<
                                        ; <P162<
        jmp     exit                    ; <P162<


ContinueWithBrush:                      ; <P162<
        mov     al,es:[di].bnFgColour   ; get the colour index.
        and     al, ds:WriteEnable      ; <05< Mask off bad data

        cmp     sDestBitsPixel,1        ; <07< If not mono destination
        jne     SetPixel                ; <07< jump to solid brush code
        mov     ah, 0ffh                ; <07<
        and     ah, ds:WriteEnable      ; <07<
        cmp     al, ah                  ; <07< If white
        je      SetPixel                ; <07< jump to solid brush code
        cmp     al, 0                   ; <07< If black
        je      SetPixel                ; <07< jump to solid brush code
        jmp     DitheredBrush           ; <07< Else, go and do mono dither

SetPixel:
        xor     ah,ah
        memregwrite     fg_colour,ax    ; set fg to col index.
SetFunction:

;******************************************************************************
; blit  : Background source = Background        (00)
;         Foreground source = foreground        (00)
;         Step              = Pxblt             (1000)
;         Source            = xxxx              (0000)
;         Destination       = Map A or B        (0000) OR'ed with DstMap
;         Pattern           = foregnd fixed     (1000)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
        mov     dword ptr l_pixel_op,008008000h ; setup to do solid blit
        jmp     DoIt

;----------------------------------------------------------------------------
Hatched:                                ; Style = 3
;----------------------------------------------------------------------------
        mov     al,es:[di].bnBgColour   ; get the background colour
        memregwrite     fg_colour,ax
        mov     al,es:[di].bnFgColour   ; get the foreground colour
        memregwrite     bg_colour,ax
        jmp     short MonoCommon

;----------------------------------------------------------------------------
MonoPatterned:                          ; Style = 2
;----------------------------------------------------------------------------
                                        ;  set fore & back colours

        les     si,lpDrawMode           ; get the DrawMode into DS:SI
        mov     al,es:[si+4]            ; get background colour
        memregwrite     fg_colour,ax    ; hardware expands 1's to its fg reg
        mov     al,es:[si+8]            ; get foreground colour
        memregwrite     bg_colour,ax    ; hardware expands 0's to its bg reg

;---------------------------------------
MonoCommon:                             ; Common code for Hatched and Mono

; set up map 'C', as the pattern map . Must be 1 bit/pixel

        memregwrite     pi_map_index,mapc       ; set pixel map C
        mov     eax,dword ptr VramBrushBase     ;
        memregwrite     pi_map_base_ptr,eax
        memregwrite     pi_map_width,BRUSHSIZE  ; pix map x dim
        memregwrite     pi_map_height,BRUSHSIZE ; pix map y dim
        memregwrite     pi_map_format, one_bit_per_pixel
        mov             al,one_bit_per_pixel + motorola
        ioregwrite      mem_access_mode,al
;
; copy pattern to map 'C'.      set up  ds:si => bnBrushData
;                                       es:di => map 'C'

        mov     ax,vramwindow           ; segment of window
        mov     es,ax                   ; load the vram window seg
        mov     eax,VramBrushBase
        mov     di,ax                   ; offset in the Vram window
        push    ds
        lds     si,lpPBrush             ; get brush structure
        push    ds
        push    si
        add     si,bnBrushData          ; brush source data
        mov     cx,2                    ; 8 bytes to transfer
rep     movsd                           ; copy the brush to off-screen Vram

; need to set the start pixel within a brush cell since the pattern may
; not start a unary number of cells from the origin. This affects the
; pattern map.

        pop     si                      ; si = lpPBrush structure
        pop     es                      ; es = lpPBrush data seg
        pop     ds                      ; ds = our data seg
        cmp     sDestBitsPixel, 1       ; <01> if we're writing to a mono bitmap
        je      PatternedBlit           ; then it's a source map not patterned
                                        ; map.
;******************************************************************************
; blit  : Background source = Background        (00)
;         Foreground source = Foreground        (00)
;         Step              = Pxblt             (1000)
;         Source            = xxxx              (0000)
;         Destination       = Map A or B        (0000) OR'ed with DstMap
;         Pattern           = Map C             (0011)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = xx                (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
        mov     dword ptr l_pixel_op,008003000h ; setup for mono blit

        mov     ax, DstxOrg
        sub     ax,word ptr es:[si].bnPatX      ; get the pattern origin X
        and     ax,07h                          ; find the mod of 8
        memregwrite     patt_map.xcoord,ax      ; pattern map start
        mov     ax, DstyOrg
        sub     ax,word ptr es:[si].bnPatY      ; get the pattern origin
        and     ax,07h                          ; find the mod of 8
        memregwrite     patt_map.ycoord,ax


        jmp     DoIt

;----------------------------------------------------------------------------
ColourPatterned:                                ; Style = 4
DitheredBrush:
;----------------------------------------------------------------------------


; set up map 'C', the source map = colour information

        memregwrite     pi_map_index,mapc       ; set pixel map C
        mov             eax,dword ptr VramBrushBase
        memregwrite     pi_map_base_ptr,eax
        memregwrite     pi_map_width,BRUSHSIZE  ; pix map x dim
        memregwrite     pi_map_height,BRUSHSIZE ; pix map y dim
        mov             cl,sDestBitsPixel
        bsf             ax,cx                   ; convert 1,2,4,8,16
        memregwrite     pi_map_format, al       ; into  0,1,2,3,4 card format
        or              al, motorola
        ioregwrite      mem_access_mode,al
;
; copy brush data to map 'C'
;
        mov     dl,es:[di].bnBgColour   ; <07< Prepare to check if dithered

        mov     ax,VramWindow           ; address of window to expressway
        mov     es,ax                   ; load the vram window seg
        mov     eax,VramBrushBase
        mov     di,ax                   ; offset in the Vram window
        push    ds                      ; <03< Get access to data segment
        pop     fs                      ; <03< before it disappears!
        push    ds
        lds     si,lpPBrush             ; get brush structure
        push    ds
        push    si

        cmp     sDestBitsPixel, 1       ; <07< Check if mono destination
        jne     short NotMono           ; <07< jump if not
        cmp     dl,0ffh                 ; <07< or coloured patterned
        je      Compression             ; <07< jump if colored patterned

        xor     si,si                   ; <07<
        push    bx                      ; <07< save for hardware access
        call    Dither                  ; <07< call mono dither code
        pop     bx                      ; <07< restore for hardware acces
        jmp     MonoDone                ; <07< jump to do blit

Compression:
        push    bx                      ; save, as memreg macros use it.
        add     si, bnBrushData         ; brush source data
        push    ds                      ; save
        push    di
        lds     di, lpDrawMode
        mov     dl, [di+4]              ; get current background colour.
        and     dl, fs:WriteEnable      ; <04< Entire byte reflects colour
        pop     di                      ; restore
        pop     ds
        mov     bl, 8                   ; there will be 8 output bytes
        cmp     fs:BitsPixel, 8         ; <03< is it 8 bit compression ?
        jne     short Do4To1
Do8To1: mov     cx, 8                   ; of 8 bits.
        xor     ah, ah                  ; clear output btye
Do8Loop:
        lodsb                           ; get the input pixel.
        shl     ah, 1                   ; shift the output pixel.
        cmp     al, dl                  ; is input the background colour ?
        sete    al                      ; if so set the output pixel.
        or      ah, al                  ; combine with previous pixels.
        dec     cx
        jne     Do8Loop                 ; form complete byte.
        mov     al, ah                  ; get byte ready for save.
        stosb                           ; save it in VRAM window.
        dec     bl                      ; dec byte count.
        jne     short Do8To1            ; done all bytes ?
        pop     bx
        jmp     short MonoDone          ; <07< O.K. we're done.

Do4To1: mov     cx, 4                   ; effectively = bits pixel
        xor     ah, ah                  ; clear output byte
Do4Loop:
        lodsb                           ; get two pixels.
        mov     dh, al                  ; save a pixel for later.
        shr     al, 4                   ; shift pixel into low nibble.
        shl     ah, 1                   ; shift the output pixel.
        cmp     al, dl                  ; is input the background colour ?
        sete    al                      ; if so set the output pixel.
        or      ah, al                  ; combine with previous pixels.
        mov     al, dh                  ; get back the tasty morsel.
        and     al, 0fh                 ; deal with second pixel.
        shl     ah, 1                   ; shift the output pixel.
        cmp     al, dl                  ; is input the background colour ?
        sete    al                      ; if so set the output pixel.
        or      ah, al                  ; combine with previous pixels.
        dec     cx
        jne     Do4Loop                 ; do whole byte.
        mov     al, ah                  ; get the output byte.
        stosb                           ; store in VRAM brush.
        dec     bl                      ;
        jne     Do4To1                  ; 8 output bytes done ?
        pop     bx
        jmp     short MonoDone          ; <07< we're done.

NotMono:
        mov     cx,16                   ; 64 bytes to transfer
        add     si, bnBrushData         ; brush source data
rep     movsd                           ; copy the source to off-screen Vram

; need to set the start pixel within a brush cell since the pattern may
; not start a unary number of cells from the origin. This affects the
; the source map.

MonoDone:                               ; <07<
        pop     si
        pop     es                      ; get lpPBrush seg in es
        pop     ds                      ; resore our ds


PatternedBlit:
;******************************************************************************
; blit  : Background source = Background        (00)
;         Foreground source = Source Pixel      (10)
;         Step              = Pxblt             (1000)
;         Source            = Map C             (0011)
;         Destination       = Map A or B        (0000) OR'ed with DstMap
;         Pattern           = xxxx              (1000)
;         Reserved                              (0000)
;         Mask map          = disabled          (00)
;         Drawing mode      = all pixels        (00)
;         Reserved                              (0)
;         Oct               = 0                 (000)
;******************************************************************************
        mov     dword ptr l_pixel_op,028308000h ; setup for colour blit

        mov     ax, DstxOrg
        sub     ax,word ptr es:[si].bnPatX      ; get the pattern origin X
        and     ax,07h                          ; find the mod of 8
        memregwrite     src_map.xcoord,ax       ; source map start
        mov     ax, DstyOrg
        sub     ax,word ptr es:[si].bnPatY      ; get the pattern origin
        and     ax,07h                          ; find the mod of 8
        memregwrite     src_map.ycoord,ax


;----------------------------------------------------------------------------
DoIt:
        mov     ax,xExt                         ; set width
        dec     ax
        memregwrite     dim1,ax
        mov     ax,yExt                         ; rectangle height
        dec     ax
        memregwrite     dim2,ax
        mov     ax,DstxOrg                      ; set top left pixel x
        memregwrite     dest_map.xcoord,ax
        mov     ax,DstyOrg                      ; & y
        memregwrite     dest_map.ycoord,ax
        movzx   eax,DstMap                      ; set the dest map to A or B
        shl     eax,16                          ; shift to the right position
;        or      al,ScissorEnable                ; pass on enable bit if set
        or      eax, ScissorEnable              ;<06> pass on enable bit if set
        or      eax,dword ptr l_pixel_op        ; get the saved pixel operation
        memregwrite     pixel_op,eax            ; now do the blit


exit:
cEnd

sEnd            Code

End

;*****************************************************************************
