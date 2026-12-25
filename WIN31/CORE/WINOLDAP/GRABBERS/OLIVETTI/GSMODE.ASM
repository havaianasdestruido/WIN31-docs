
                page    ,132
                %out    Get/SetMode
                name    GSMODE
                title   Copyright (c) Hewlett-Packard Co. 1985-1987


_TEXT           segment byte    public  'CODE'
                assume  cs:_TEXT


                .xlist
                include abs0.inc
                include ic.inc
                include dc.inc
                include olivetti.inc
                include grabber.inc
                .list

                extrn   IC:byte
                extrn   DC:byte

                extrn   InHiLow:near
                extrn   OutHiLow:near
                extrn   GetModeDev:near
                extrn   SetModeDev:near

                public  GetMode
                public  SetMode


FALSE           =       0
TRUE            =       1

;
;       DISCLAIMER
;
;       Get/SetMode for the CGAHERC branch is untuned.  Currently, these
;       routines, and their corresponding device-specific counterparts
;       (Get/SetModeDev) are heavily table-driven.  While it is very clear
;       these tables contain enormous amounts of redundant data, they remain
;       for now because it is much easier to debug tables than a whole
;       fistfull of twisted conditional logic.  Also beware that, due to its
;       'green' state, much of the documentation (or lack thereof) in this
;       branch of the grabber source tree is not up to the usual standards.
;


IT              label   byte
                ifdef   CGA
IT0             InfoContext     <DI_CGA,ST_TEXT,2400,1800,40,25,16,32,320,200,080,1,1,0,0,0B8000000h,00800h>
IT1             InfoContext     <DI_CGA,ST_TEXT,2400,1800,40,25,16,32,320,200,080,1,1,0,0,0B8000000h,00800h>
IT2             InfoContext     <DI_CGA,ST_TEXT,2400,1800,80,25,32,32,640,200,160,1,1,0,0,0B8000000h,01000h>
IT3             InfoContext     <DI_CGA,ST_TEXT,2400,1800,80,25,32,32,640,200,160,1,1,0,0,0B8000000h,01000h>
IT4             InfoContext     <DI_CGA,ST_GRPH,2400,1800,40,25,16,32,320,200,080,2,1,1,1,0B8000000h,04000h>
IT5             InfoContext     <DI_CGA,ST_GRPH,2400,1800,40,25,16,32,320,200,080,2,1,1,1,0B8000000h,04000h>
IT6             InfoContext     <DI_CGA,ST_GRPH,2400,1800,80,25,32,32,640,200,080,1,1,1,1,0B8000000h,04000h>
                endif


                ifdef   HERCULES
IT0             InfoContext     <DI_HERCULES,ST_TEXT,2250,1450,80,25,32,32,640,200,160,1,1,0,0,0B0000000h,01000h>
IT1             InfoContext     <DI_HERCULES,ST_GRPH,2250,1450,80,25,28,18,720,348,090,1,1,2,3,0B0000000h,08000h>
IT2             InfoContext     <DI_HERCULES,ST_GRPH,2250,1450,80,25,28,18,720,348,090,1,1,2,3,0B8000000h,08000h>
                endif


                ifdef   MULTIMODE
IT0             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,40,25,16,32,320,200,080,1,1,0,0,0B8000000h,00800h>
IT1             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,40,25,16,32,320,200,080,1,1,0,0,0B8000000h,00800h>
IT2             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,80,25,32,32,640,200,160,1,1,0,0,0B8000000h,01000h>
IT3             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,80,25,32,32,640,200,160,1,1,0,0,0B8000000h,01000h>
IT4             InfoContext     <DI_MULTIMODE,ST_GRPH,2100,1640,40,25,16,32,320,200,080,2,1,1,1,0B8000000h,04000h>
IT5             InfoContext     <DI_MULTIMODE,ST_GRPH,2100,1640,40,25,16,32,320,200,080,2,1,1,1,0B8000000h,04000h>
IT6             InfoContext     <DI_MULTIMODE,ST_GRPH,2100,1640,80,25,32,32,640,200,080,1,1,1,1,0B8000000h,04000h>
IT7             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,80,25,32,32,640,200,160,1,1,0,0,0B0000000h,01000h>

IT8             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,80,27,32,35,640,200,160,1,1,0,0,0B8000000h,010E0h>
IT9             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,80,27,32,35,640,200,160,1,1,0,0,0B8000000h,010E0h>
ITA             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,40,27,16,35,320,200,080,1,1,0,0,0B8000000h,00870h>
ITB             InfoContext     <DI_MULTIMODE,ST_TEXT,2100,1640,40,27,16,35,320,200,080,1,1,0,0,0B8000000h,00870h>

ITC             InfoContext     <DI_MULTIMODE,ST_GRPH,2100,1640,80,25,32,32,640,400,080,1,1,2,3,0B8000000h,08000h>
ITD             InfoContext     <DI_MULTIMODE,ST_GRPH,2100,1640,80,25,32,32,640,400,080,1,1,2,3,0B8000000h,08000h>
ITE             InfoContext     <DI_MULTIMODE,ST_GRPH,2100,1640,40,25,16,32,320,400,080,2,1,2,3,0B8000000h,08000h>
ITF             InfoContext     <DI_MULTIMODE,ST_GRPH,2100,1640,40,25,16,32,320,400,080,2,1,2,3,0B8000000h,08000h>
                endif

                ifdef   OLIVETTI
ITNG    InfoContext     <DI_OLIVETTI,ST_GRPH + ST_LARGE,2150,1613,80,25,32,16,640,400,080,1,1,2,3,0A0000000h,08000h>
IT0     InfoContext     <DI_OLIVETTI,ST_TEXT,2150,1613,40,25,16,32,320,200,080,1,1,0,0,0B8000000h,00800h>
IT1     InfoContext     <DI_OLIVETTI,ST_TEXT,2150,1613,40,25,16,32,320,200,080,1,1,0,0,0B8000000h,00800h>
IT2     InfoContext     <DI_OLIVETTI,ST_TEXT,2150,1613,80,25,32,32,640,200,160,1,1,0,0,0B8000000h,01000h>
IT3     InfoContext     <DI_OLIVETTI,ST_TEXT,2150,1613,80,25,32,32,640,200,160,1,1,0,0,0B8000000h,01000h>
IT4     InfoContext     <DI_OLIVETTI,ST_GRPH,2150,1613,40,25,16,32,320,400,080,2,1,2,2,0B8000000h,04000h>
IT5     InfoContext     <DI_OLIVETTI,ST_GRPH,2150,1613,40,25,16,32,320,400,080,2,1,2,2,0B8000000h,04000h>
IT6     InfoContext     <DI_OLIVETTI,ST_GRPH,2150,1613,80,25,32,32,640,400,080,1,1,2,2,0B8000000h,04000h>
IT7     InfoContext     <DI_OLIVETTI,ST_TEXT,2150,1613,80,25,32,32,720,350,160,1,1,0,0,0B0000000h,01000h>
IT40    InfoContext     <DI_OLIVETTI,ST_GRPH,2150,1613,80,25,32,16,640,400,080,1,1,2,3,0B8000000h,08000h>
IT41    InfoContext     <DI_OLIVETTI,ST_GRPH + ST_LARGE + ST_SPECGRAB,2150,1613,80,25,32,16,640,400,080,1,1,2,2,0A0000000h,04000h>
IT42    InfoContext     <DI_OLIVETTI,ST_GRPH + ST_LARGE + ST_SPECGRAB,2150,1613,80,25,32,16,640,400,080,1,1,2,3,0A0000000h,08000h>
IT43    InfoContext     <DI_OLIVETTI,ST_GRPH + ST_LARGE + ST_SPECGRAB,2150,1613,80,50,32,16,640,400,080,1,1,2,3,0A0000000h,08000h>
IT48    InfoContext     <DI_OLIVETTI,ST_GRPH,2150,1613,80,50,32,16,640,400,080,1,1,2,3,0B8000000h,08000h>


ModeTable label byte
        db      0ffh,0,1,2,3,4,5,6,7,40h,41h,42h,43h,48h
MODETABLELEN = $ - ModeTable
public  ModeTable, MODETABLELEN
                endif

                subttl  Getmode
                page


;
; GetMode - get display mode and update DC and IC data structures
;
; ENTRY
;       none
; EXIT
;       none
; USES
;       flags
;
GetMode         proc    near
                cld
                push    ax
                push    bx
                push    cx
                push    dx
                push    si
                push    di
                push    ds
                push    es

                call    GetModeDev

                mov     ax,cs
                mov     ds,ax
                mov     es,ax
                assume  ds:_TEXT

                mov     si,offset IT
                mov     di,offset IC
                mov     al,[DC.dcScrMode]
                mov     cx,(SIZE InfoContext)
                mul     cl
                add     si,ax
                shr     cx,1
                if      (SIZE InfoContext) AND 1
                movsb
                endif
                rep     movsw

                mov     ax,[DC.dcScrStart]
                mov     word ptr [IC.iclpScr],ax

                pop     es
                pop     ds
                pop     di
                pop     si
                pop     dx
                pop     cx
                pop     bx
                pop     ax
                ret
GetMode         endp


                subttl  SetMode
                page


;
; SetMode - set display mode based on DC and IC data structures
;
; ENTRY
;       none
; EXIT
;       none
; USES
;       ax, bx, cx, dx, flags
;
SetMode         proc    near
                push    ax
                push    bx
                push    cx
                push    dx
                push    si
                push    di
                push    ds
                push    es

                mov     ax,cs
                mov     ds,ax
                assume  ds:_TEXT

                call    SetModeDev
ifdef   OLIVETTI
                mov     al,[DC.dcActivePage]
                mov     ah,5
                int     10h

                mov     cx,[DC.dcCursorMode]
                mov     ah,1
                int     10h

                mov     bh,[DC.dcActivePage]
                mov     dx,[DC.dcCursorPosn]
                mov     ah,2
                int     10h

                mov     ax,word ptr [DC.dclpLut]
                or      ax,word ptr [DC.dclpLut+2]
                jnz     setexit

                mov     bl,[DC.dcColorSelect]
                mov     bh,0
                push    bx
                and     bl,00001111b
                mov     ah,11
                mov     al,0
                int     10h
                pop     bx

                cmp     [DC.dcScrMode],4
                ja      setexit
                jb      blinks
                and     bl,00100000b
                mov     cl,5
                shr     bx,cl
                inc     bh
                mov     ah,11
                int     10h
                jmp short setexit

blinks:
                mov     al,[DC.dcModeCtl]
                and     al,00001111b
                mov     dx,03d8h
                out     dx,al
setexit:
endif
                mov     dx,CRTC_ADDR
                mov     al,C_STRT_HGH
                mov     bx,[DC.dcScrStart]
                sar     bx,1
                xchg    bl,bh
                call    OutHiLow

                mov     al,C_CRSR_LOC_HGH
                mov     bx,[DC.dcCursorPosn]
                call    OutHiLow

                mov     al,C_CRSR_START
                mov     bx,[DC.dcCursorMode]
                xchg    bl,bh
                call    OutHiLow

                pop     es
                pop     ds
                pop     di
                pop     si
                pop     dx
                pop     cx
                pop     bx
                pop     ax
                ret
SetMode         endp


_TEXT           ends
                end

