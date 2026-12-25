
                page    ,132
                %out    OliGrab
                name    OLIGRAB
                title   Copyright (c) Olivetti Corp, 1989


;
; HISTORY
;       1.01    091587  jhc     Fixed SetModeDev to keep video off to prevent
;                               screen 'bounce'.
;       3.0     080389  msu     Adapted Olivetti 640x400 mode to Windows 3.0


_TEXT           segment byte    public  'CODE'
                assume  cs:_TEXT


NO_STDGRABENTRY =       1

                .xlist
                include dc.inc
                include ic.inc
                include olivetti.inc
                include oem.inc
                include abs0.inc
                include grabber.inc
                .list

                extrn   InHiLow:near
                extrn   OutHiLow:near
                extrn   OemBeep:near
                extrn   MODETABLELEN:abs        ; 080389, msu
                extrn   ModeTable:byte          ; 080389, msu

                public  MAX_VISTEXT
                public  MAX_VISGRPH
                public  MAX_TOTTEXT
                public  MAX_TOTGRPH
                public  MAX_CDSIZE

                public  DC
                public  IC

                public  GrabTextSize
                public  GrabGrphSize
                public  SaveTextSize
                public  SaveGrphSize
                public  PhysColorTable

                public  InitScreen
                public  DevInit
                public  GetModeDev
                public  SetModeDev
ifdef  OLIVETTI
                public  DebInvertbits
                public  DebGetBits
                public  GetModeIndex
                public  fDEB
                public  DebRepMove
endif


;
; Define equates
;

FALSE           =       0
TRUE            =       1

MAX_GBTEXTSIZE  =       gbWidth
MAX_GBGRPHSIZE  =       gbBits

MAX_CDSIZE0     =       (SIZE DeviceContext) + (SIZE InfoContext)
MAX_CDSIZE1     =       (SIZE VideoBiosData)
MAX_CDSIZE2     =       (SIZE HpBiosData)
ifdef   OLIVETTI
MAX_CDSIZE      =       MAX_CDSIZE0 + MAX_CDSIZE1
else
MAX_CDSIZE      =       MAX_CDSIZE0 + MAX_CDSIZE1 + MAX_CDSIZE2
endif

MAX_VISTEXT     =       80*25 + 02*25 + 2
ifdef   OLIVETTI
MAX_VISGRPH     =       32*1024         ; for olivetti
else
MAX_VISGRPH     =       16*1024
endif
MAX_TOTTEXT     =       04*1024
ifdef   OLIVETTI
MAX_TOTGRPH     =       32*1024
else
MAX_TOTGRPH     =       16*1024
endif

AddrLow         dw      0800,0800,1500,1500,3000,3000,3000,0
AddrHi          dw      1500,1500,3000,3000,5000,5000,5000,0

Map1            dw      1500,3000,5000
Map2            dw      0001,0003,0004
MapLen          =       ($ - Map2)/2


DTX             label   byte
DT0             DeviceContext   <0,0,0,00607h,02Ch,0,030h,0,0>
DT1             DeviceContext   <1,0,0,00607h,028h,0,030h,0,0>
DT2             DeviceContext   <2,0,0,00607h,02Dh,0,030h,0,0>
DT3             DeviceContext   <3,0,0,00607h,029h,0,030h,0,0>
DT4             DeviceContext   <4,0,0,0A080h,02Ah,0,030h,0,0>
DT5             DeviceContext   <5,0,0,0A080h,02Eh,0,030h,0,0>
DT6             DeviceContext   <6,0,0,0A080h,02Eh,0,03Fh,0,0>


;
; Allocate data structures
;
DC              DeviceContext   <>
IC              InfoContext     <>

ifdef   OLIVETTI
fDEB            db      0
DebFileName     db      'DEBDRIVE',0
else
fPGA            db      FALSE
endif

GrabTextSize    dw      MAX_GBTEXTSIZE + MAX_VISTEXT
GrabGrphSize    dw      MAX_GBGRPHSIZE + MAX_VISGRPH
SaveTextSize    dw      MAX_CDSIZE + MAX_TOTTEXT
SaveGrphSize    dw      MAX_CDSIZE + MAX_TOTGRPH


PhysColorTable  label   word
                db      071h
                db      017h
                db      018h
                db      079h
                db      06Fh
                db      00Fh
                db      070h
                db      00Fh
                db      01Fh
SIZE_COLORTABLE = $ - PhysColorTable

ifdef   OLIVETTI
MonoTable       label   byte
                db      070h    ; LC_SELECTED
                db      017h    ; LC_UNSELECTED
                db      012h    ; LC_GRAYED             ; grayed strings
                db      073h    ; LC_SELECTGRAY
                db      06Fh
                db      00Fh
                db      070h
                db      00Fh
                db      019h
endif


;
; InitScreen - Initialize screen to a known mode for the oldap
;
; ENTRY
;       ds      =  cs
; EXIT
;       none
; USES
;       none
;
InitScreen      proc    far
                push    ax
                mov     ax,00003h
                int     010h
                pop     ax
                ret
InitScreen      endp



;
; DevInit - perform device-specific initializations
;
; ENTRY
;       ds      =  cs
; EXIT
;       none
; USES
;       flags
;
DevInit         proc    near
                assume  ds:_TEXT
ifdef   OLIVETTI
                push    ax
                push    bx
                push    cx
                push    dx

                push    es
                mov     ax,0c000h
                mov     es,ax
                cmp     word ptr es:[001eh],'BI'        ; IBM up here?
                pop     es
                jne     NoEGA

                mov     dx,03dah
                in      al,dx           ; check monitor port
                test    al,00010000b
                jnz     patchtable
                jmp     diX             ; exit

NoEGA:
                mov     ch,00000011b    ; test value
                mov     al,1            ; targets DEB mode control reg
                mov     dx,VID_IO_ADDRESS
                out     dx,al
                mov     al,0            ; set DEB mode control register bit 6 to 0
                mov     dx,DEB_MODE_CONTROL
                out     dx,al
                mov     dx,INPUT_STATUS ; get IND status register into AL
                in      al,dx
                test    al,EXPANSION_1
                jnz     nodeb

                mov     ax,3d00h        ; open handle, read mode
                mov     dx,offset DebFileName
                int     21h             ; try to open
                jc      nodriver
                push    ax              ; save handle
                mov     bx,ax           ; now get device IOCTL data word
                mov     ax,4400h        ; IOCTL read
                int     21h             ; DX contains IOCTL word
                pop     bx              ; get handle back
                mov     ah,3eh          ; close function
                int     21h
                test    dl,80h          ; bit 7 of data word is 1 if this is device
                jz      nodriver
                dec     [fDEB]          ; got hardware and driver

nodriver:
                mov     al,ENHANID
                mov     dx,DEB_MODE_CONTROL
                out     dx,al
                mov     dx,INPUT_STATUS
                in      al,dx           ; read the value
                mov     cl,4
                shr     al,cl
                mov     ah,al           ; save al
                and     al,ch
                cmp     al,2
                je      diX             ; found color
                mov     cl,2
                shr     ah,cl
                and     ah,ch
                cmp     ah,2
                je      diX
                jmp short patchtable

nodeb:
                mov     dx,03dah
                in      al,dx
                mov     cl,4
                shr     al,cl
                and     al,ch
                cmp     al,2
                je      diX

patchtable:
                pushf
                push    si
                push    di
                push    es
                push    ds
                pop     es
                lea     si,MonoTable
                lea     di,PhysColorTable
                cld
                mov     cx,SIZE_COLORTABLE
                rep movsb
                pop     es
                pop     di
                pop     si
                popf
diX:
                pop     dx
                pop     cx
                pop     bx
                pop     ax
                ret
else
                push    ax
                push    es

                mov     ax,0C600h
                mov     es,ax
                mov     al,es:[0030Bh]
                mov     ah,es:[0070Bh]
                dec     al
                jz      diFoundPga
                dec     ah
                jnz     diNoPga
diFoundPga:
                mov     [fPGA],TRUE
diNoPga:
                pop     es
                pop     ax
                ret
endif
DevInit         endp


                subttl  GetmodeDev
                page


;
; GetModeDev -
;
; ENTRY
;       ds      =  cs
;
; EXIT
;
; USES
;       all
;
GetModeDev      proc    near
                assume  ds:_TEXT
ifdef   OLIVETTI
; get current mode
                push    ax
                push    bx
                push    cx
                push    dx
                push    di
                push    es

                mov     ah,0fh
                xor     bx,bx
                xor     di,di
                mov     es,bx
                int     10h
                mov     [DC.dcScrMode],al
                mov     [DC.dcActivePage],bh
                mov     [DC.dcDebModeOvrlay],bl
                mov     word ptr [DC.dclpLut],di
                mov     word ptr [DC.dclpLut+2],es

                xor     bx,bx
                mov     es,bx

                mov     bx,es:[CrtStart]
                mov     [DC.dcScrStart],bx

                call    GetModeIndex
                mov     [DC.dcITIndex],al

                mov     al,es:[CrtModeSet]
                mov     [DC.dcModeCtl],al

                mov     al,es:[CrtPalette]
                mov     [DC.dcColorSelect],al
gmdGetCurPos:
                mov     ah,3
                mov     bh,[DC.dcActivePage]
                int     10h
                mov     [DC.dcCursorPosn],dx
                mov     [DC.dcCursorMode],cx

                pop     es
                pop     di
                pop     dx
                pop     cx
                pop     bx
                pop     ax
                ret
else
                push    es
                xor     ax,ax
                mov     es,ax

                cmp     [fPGA],TRUE
                je      gmdNotRogue

                call    AddrLatch

                xor     bh,bh
                mov     bl,es:[CrtMode]
                shl     bx,1
                cmp     ax,[AddrLow][bx]
                jna     gmdRogueMap
                cmp     ax,[AddrHi][bx]
                jb      gmdNotRogue
gmdRogueMap:
                xor     bx,bx
                mov     cx,maplen
gmdNext:
                cmp     [map1][bx],ax
                ja      gmdGotIt
                inc     bx
                inc     bx
                loop    gmdNext

                call    OemBeep
                loop    $
                call    OemBeep
                mov     bl,4
gmdGotIt:
                mov     si,offset DTX
                mov     di,offset DC
                mov     ax,[map2][bx]
                mov     cx,(SIZE DC)
                mul     cl
                add     si,ax

                mov     ax,cs
                mov     es,ax
                shr     cx,1
                if      (SIZE DC) AND 1
                movsb
                endif
                rep     movsw
                jmp     short   gmdGetCurPos
gmdNotRogue:
                mov     al,es:[CrtMode]
                mov     [DC.dcScrMode],al

                mov     ax,es:[CrtStart]
                mov     [DC.dcScrStart],ax

                mov     ax,es:[CursorMode]
                mov     ds:[DC.dcCursorMode],ax

                mov     al,es:[CrtModeSet]
                mov     [DC.dcModeCtl],al

                mov     al,es:[CrtPalette]
                mov     ds:[DC.dcColorSelect],al
gmdGetCurPos:
                mov     al,C_CRSR_LOC_HGH
                mov     dx,CRTC_ADDR
                call    InHiLow
                mov     [DC.dcCursorPosn],ax

                pop     es
                ret
endif
GetModeDev      endp


                subttl  SetModeDev
                page


;
; SetModeDev -
;
; ENTRY
;       none
; EXIT
;       none
; USES
;       ax, bx, cx, dx, flags
;
SetModeDev      proc    near
                assume  ds:_TEXT
                xor     ah,ah
                mov     al,[DC.dcScrMode]
                int     010h

                mov     al,[DC.dcModeCtl]
                and     al,NOT MC_ENABLE_DSP
                mov     dx,MODE_CONTROL
                out     dx,al

                mov     al,[DC.dcColorSelect]
                mov     dl,COLOR_SELECT AND 0FFh
                out     dx,al
                ret
SetModeDev      endp



                subttl  AddrLatch
                page


;
; AddrLatch -
;
; ENTRY
;       none
; EXIT
;       ax      =  regen length
; USES
;       ax, dx, flags
;
AddrLatch       proc    near
                mov     dx,LPEN_CLEAR
                out     dx,al
                mov     dl,INPUT_STATUS AND 0FFh
vert1:
                in      al,dx
                test    al,IS_V_RETRACE
                jz      vert1
vert2:
                in      al,dx
                test    al,IS_V_RETRACE
                jnz     vert2
vert3:
                in      al,dx
                test    al,IS_H_RETRACE
                jnz     vert3

                cli
                mov     dl,LPEN_SET AND 0FFh
                out     dx,al
                sti

                mov     dl,CRTC_ADDR AND 0FFh
                mov     al,C_LGHT_PEN_HGH
                call    InHiLow
                xchg    al,ah
                push    ax

                mov     dl,LPEN_CLEAR AND 0FFh
                out     dx,al
                mov     dl,INPUT_STATUS AND 0FFh
vert9:
                in      al,dx
                test    al,IS_V_RETRACE
                jz      vert9

                cli
                mov     dl,LPEN_SET AND 0FFh
                out     dx,al
                sti

                mov     dl,CRTC_ADDR AND 0FFh
                mov     al,C_LGHT_PEN_HGH
                call    InHiLow
                xchg    al,ah
                pop     dx                              ;recover 1st addr
                sub     ax,dx                           ;get difference

                mov     dx,LPEN_CLEAR
                out     dx,al
                ret
AddrLatch       endp

ifdef   OLIVETTI
;
; GetModeIndex
;
; ENTRY
;       al = screen mode
; EXIT
;       al = table index
; USES
;       ax
;

GetModeIndex    proc    near
                assume ds:_TEXT
                pushf
                push    cx
                push    di
                push    es

                push    ds
                pop     es
                mov     cx,MODETABLELEN
                lea     di,ModeTable
                add     di,cx
                std
                repne   scasb
                mov     al,cl
                jne     gotmatch
                inc     al
gotmatch:
                pop     es
                pop     di
                pop     cx
                popf
                ret
GetModeIndex    endp

;
; DebInvertBits
;
; ENTRY
;       none
; EXIT
;       none
; USES
;       flags
;

DebInvertBits   proc    near
        assume  ds:_TEXT
        push    ax
        push    cx
        push    si
        push    ds
        push    es
        mov     cx,[IC.icScrLen]
        lds     si,[IC.iclpScr]
        assume ds:nothing
        mov     ax,ds
        add     ax,2*800h
        mov     es,ax
        shr     cx,1
        shr     cx,1
ig0:
        call    negateBits
        inc     si
        inc     si
        call    negateBits
        inc     si
        inc     si
        loop    ig0

        pop     es
        pop     ds
        pop     si
        pop     cx
        pop     ax
        ret
DebInvertBits   endp

negateBits      proc    near
        assume ds:nothing
        not     word ptr ds:[si]
        not     word ptr ds:[si+8000h]
        not     word ptr es:[si]
        not     word ptr es:[si+8000h]
        ret
negateBits      endp

DebRepMove      proc    near
        assume  ds:nothing
RepMoveLoop:
        Call    DebGetBits
        stosw
        loop    RepMoveLoop
        ret
DebRepMove      endp

; entry ds:si -> word to be loaded.
; exit  ds:si -> to next word
;       and munged word in ax

DebGetBits      proc    near
        assume  ds:nothing
        push    bx                      ; modifying these registers
        push    cx
        push    ds

        mov     cx,0ffffh               ; set mask
        mov     ax,ds:[si]              ; get first plane word
        xor     ax,cx                   ; mask it
        mov     bx,ds:[si+8000h]        ; get second plane word
        xor     bx,cx                   ; mask it
        or      ax,bx                   ; munge it
        mov     bx,ds                   ; change segment
        add     bx,2*800h
        mov     ds,bx
        mov     bx,ds:[si+8000h]        ; get 4th plane word
        xor     bx,cx                   ; mask it
        or      ax,bx                   ; munge it
        mov     bx,ax                   ; save it
        lodsw                           ; get the third plane
        xor     ax,cx                   ; mask it
        or      ax,bx                   ; munge in the saved stuff
        not     ax                      ; invert it

        pop     ds
        pop     cx
        pop     bx
        ret
DebGetBits      endp
endif

_TEXT           ends
                end

