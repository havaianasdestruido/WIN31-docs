
                page    ,132
                %out    Save/RestScreen
                name    SRSCR
                title   Copyright (c) Hewlett-Packard Co. 1985-1987


;
; HISTORY
;       1.01    091587  jhc     Fixed RestoreScreen to restore video signal
;                               only after a time delay in order to prevent
;                               screen 'bounce'.  Also removed an unused
;                               error handler.
;       3.0     080389  msu     Adapted Olivetti 640x400 mode for Windows 3.0


_TEXT           segment byte    public  'CODE'
                assume  cs:_TEXT


NO_STDGRABENTRY =       1

                .xlist
                include dc.inc
                include ic.inc
                include olivetti.inc            ; 080389, msu
                include abs0.inc
                include oem.inc
                include grabber.inc
                include fileio.inc              ; 080389, msu
                .list

                extrn   MAX_TOTGRPH:abs
                extrn   MAX_CDSIZE:abs
                extrn   MakeTempFile:near       ; 080389, msu

                extrn   DC:byte
                extrn   IC:byte
ifdef  OLIVETTI
                extrn   fDEB:byte
else   ; HP
                extrn   fVectra:byte
                extrn   GetHpVideoSeg:near
endif
                extrn   SaveTextSize:word
                extrn   SaveGrphSize:word

                extrn   OemBeep:near
                extrn   GetMode:near
                extrn   SetMode:near

                public  SaveScreen
                public  RestoreScreen


FALSE           =       0
TRUE            =       1
LUT_TABLE_SIZE  =       257                     ; 080389, msu

                subttl  SaveScreen


;
; SaveScreen - save the current display context
;
; ENTRY
;       ax       =  size in bytes of screen save area
;       ds       =  cs
;       es:di    -> screen save area
; EXIT
;       nc       =  screen was successfully saved
;       cy       =  unable to save screen
; USES
;       all except bp
;
SaveScreen      proc    far
                assume  ds:_TEXT

                call    Getmode
                mov     [DC.dcfSwitchGmt],FALSE
                cmp     ax,[SaveTextSize]
                je      ssChkAlloc
                mov     [DC.dcfSwitchGmt],TRUE
ssChkAlloc:
                mov     dx,MAX_CDSIZE
                add     dx,[IC.icScrLen]
;;--------------------------------------------------------------------
                test    [IC.icScrType],ST_LARGE ; 080389, msu
                jz      ssChkAlloc1             ;
                cmp     [fDEB],0                ;
                je      ssErr                   ;
                cmp     [DC.dcScrMode],43h      ;
                ja      ssErr                   ;
                cmp     [DC.dcScrMode],41h      ;
                jb      ssErr                   ;
                sub     dx,[IC.icScrLen]        ;
                add     dx,LUT_TABLE_SIZE       ;
ssChkAlloc1:                                    ;
                cmp     ax,dx                   ;
;;              jae     ssSaveDcIc              ;
                jae     ssSaveScr               ;
                jmp     ssErr                   ;
ssSaveScr:                                      ;
                test    [IC.icScrType],ST_LARGE ;
                jz      ssSaveDcIc              ;
                call    SaveScreenFile          ;
                jc      ssErr                   ; 080389, msu
;;--------------------------------------------------------------------
ssSaveDcIc:
                cld
                mov     si,offset DC
                mov     cx,(SIZE DeviceContext + SIZE InfoContext)/2
                if      (SIZE DeviceContext + SIZE InfoContext) AND 1
                movsb
                endif
                rep     movsw
ssSaveBiosData:
                xor     ax,ax
                mov     ds,ax
                assume  ds:Abs0

                mov     si,offset CrtMode
                mov     cx,(SIZE VideoBiosData)/2
                if      (SIZE VideoBiosData) AND 1
                movsb
                endif
                rep     movsw

ifndef  OLIVETTI
                cmp     cs:[fVectra],TRUE
                jne     ssSaveScreen0

                call    GetHpVideoSeg
                mov     ds,ax
                assume  ds:nothing
                xor     si,si
                mov     cx,(SIZE HpBiosData)/2
                if      (SIZE HpBiosData) AND 1
                movsb
                endif
                rep     movsw
endif
ssSaveScreen0:
                mov     cx,cs:[IC.icScrLen]
                lds     si,cs:[IC.iclpScr]
                cmp     cs:[DC.dcfSwitchGmt],TRUE
                jne     ssSaveScreen1

                xor     si,si
                mov     cx,MAX_TOTGRPH
;;--------------------------------------------------------------------
                test    cs:[IC.icScrType],ST_LARGE      ; 080389, msu
                jz      ssSaveScreen1                   ;
                lds     si,cs:[DC.dclpLut]              ;
                mov     cx,LUT_TABLE_SIZE               ;
                mov     ax,ds                           ;
                or      ax,si                           ;
                jz      ssX                             ; 080389, msu
ssSaveScreen1:
;;--------------------------------------------------------------------
                shr     cx,1
                rep     movsw
                rcl     cx,1
                rep     movsb
ssX:
                clc
                ret
ssErr:
                call    OemBeep
                stc
                ret
SaveScreen      endp


                subttl  RestoreScreen
                page


;
; RestoreScreen - restore the previously saved display context
;
; ENTRY
;       ax       =  size in bytes of screen save area
;       ds       =  cs
;       es:di    -> screen save area
; EXIT
;       nc       =  screen was successfully restored
;       cy       =  unable to restore screen
; USES
;       all except bp
;
RestoreScreen   proc    far
                assume  ds:nothing
                cld
                mov     ax,es                   ;xchg ds, es
                mov     bx,ds
                mov     es,bx                   ;now es = cs
                mov     ds,ax                   ;now ds = es on entry
                mov     si,di
rsRestDcIc:
                mov     di,offset DC
                mov     cx,(SIZE DeviceContext + SIZE InfoContext)/2
                if      (SIZE DeviceContext + SIZE InfoContext) AND 1
                movsb
                endif
                rep     movsw

;;-------------------------------------------------------------------
                xor     ah,ah
                mov     al,cs:[DC.dcScrMode]
                mov     bl,cs:[DC.dcDebModeOvrlay]
                int     10h

                cmp     cs:[fDEB],0
                je      rsNoScreenOff1
                mov     ax,0044h
                int     10h
rsNoScreenOff1:

                test    cs:[IC.icScrType],ST_LARGE
                jz      restoreFromMem
                Call    RestScreenFile
                jc      rsErr

                mov     ax,word ptr cs:[DC.dclpLut]
                or      ax,word ptr cs:[DC.dclpLut+2]
                jz      SetTheMode
                mov     ah,0bh
                mov     al,1
                xor     bx,bx
                push    ds
                pop     es
                int     10h
restoreFromMem:
SetTheMode:
;;-------------------------------------------------------------------
                call    SetMode
;;-------------------------------------------------------------------
                cmp     cs:[fDeb],0
                je      rsRestBiosData
                mov     ax,0044h
                int     10h
;;-------------------------------------------------------------------
rsRestBiosData:
                xor     ax,ax
                mov     es,ax
                assume  es:Abs0

                mov     di,offset CrtMode
                mov     cx,(SIZE VideoBiosData)/2
                if      (SIZE VideoBiosData) AND 1
                movsb
                endif
                rep     movsw
ifndef OLIVETTI
                cmp     cs:[fVectra],TRUE
                jne     rsRestScreen0

                call    GetHpVideoSeg
                mov     es,ax
                assume  es:nothing
                xor     di,di
                mov     cx,(SIZE HpBiosData)/2
                if      (SIZE HpBiosData) AND 1
                movsb
                endif
                rep     movsw
endif
rsRestScreen0:
                mov     cx,cs:[IC.icScrLen]
                les     di,cs:[IC.iclpScr]
                cmp     cs:[DC.dcfSwitchGmt],TRUE
                jne     rsRestScreen1

                xor     di,di
                mov     cx,MAX_TOTGRPH
rsRestScreen1:
                cld                             ; 080389, msu
                shr     cx,1
                rep     movsw
                rcl     cx,1
                rep     movsb

                loop    $                       ;let screen settle before
                loop    $                       ;final mode set (video on)

                mov     al,cs:[DC.dcModeCtl]
                and     al,NOT MC_ENABLE_BLINK  ;kill blinking/turn on video
                mov     dx,MODE_CONTROL
                out     dx,al

                clc
                ret
;;-------------------------------------------------------------------
rsErr:
                call    OemBeep
                stc
                ret
;;-------------------------------------------------------------------
RestoreScreen   endp


;;-------------------------------------------------------------------
RestScreenFile  proc    near
        assume ds:nothing
        push    ax
        push    bx
        push    cx
        push    dx
        push    si
        push    ds

        mov     ax,cs
        mov     ds,ax
        assume  ds:_TEXT
        mov     al,FAC_READWRITE
        mov     dx,offset DC.dcSwapPath
        OpenFile
        jc      rsfX
        push    dx
        mov     bx,ax   ;save handle

        mov     cl,4
        mov     si,[IC.icScrLen]
        push    ds
        lds     dx,[IC.iclpScr]
        assume ds:nothing
rsfPlaneLoop:
        push    cx
        mov     cx,si
        ReadFile
        pop     cx
        dec     cl
        jz      rsfReadDone
        mov     ax,ds
        add     ax,800h
        mov     ds,ax
        jmp short rsfPlaneLoop

rsfReadDone:
        pop     ds
        assume ds:_TEXT
        CloseFile
        pop     dx
        RemoveFile
        clc
rsfX:
        pop     ds
        pop     si
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        ret
RestScreenFile  endp

SaveScreenFile  proc    near
        assume  ds:_TEXT
        push    ax
        push    bx
        push    cx
        push    dx
        push    si
        push    di
        push    ds

        mov     si,[DC.dcFileNum]
        mov     dx,offset DC.dcSwapPath
        call    MakeTempFile
        jc      ssfX

        mov     cl,4
        mov     di,[IC.icScrLen]
        push    ds
        lds     dx,[IC.iclpScr]
        assume ds:nothing
ssfPlaneloop:
        push    cx
        mov     cx,di
        WriteFile
        pop     cx
        jc      ssfErr1
        cmp     ax,di
        jne     ssfErr1

        dec     cl
        jz      ssfPlanesDone
        mov     ax,ds
        add     ax,800h
        mov     ds,ax
        jmp short ssfPlaneLoop

ssfPlanesDone:
        pop     ds
        CloseFile
        jmp short ssfX

ssfErr1:
        pop     ds
        CloseFile
        mov     dx, offset DC.dcSwapPath
        RemoveFile

        stc
ssfX:
        pop     ds
        pop     di
        pop     si
        pop     dx
        pop     cx
        pop     bx
        pop     ax
        ret
SaveScreenFile  endp
;;-------------------------------------------------------------------

_TEXT           ends
                end

