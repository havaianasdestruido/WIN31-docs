; Module-Header
; Module Name: SAMPLE.ASM
;
; Routines:
;
; BOOL API TestProc(HDC hDC, short x)
;
;*************************End*Module*Header****************************/

        .xlist
        include cmacros.inc

createSeg _TEST,nres,byte,public,CODE
sBegin  code
assumes cs,code

        ExternFP OtherProc
        PUBLIC  DataTable
        public  EntryLabel

;*************************Begin*Proc*Header****************************\
; BOOL API TestProc(HDC hDC, short x)
;
; Draws the test thing.
;
; Arguments:  hDC  - device context
;             x    - coordinate
;
; Returns: status - TRUE if drawn
;
; Error Returns: FALSE on failure
;
; Side Effects: draws on screen
;
; Registers preserved: si, di
;
; Registers destroyed: ax, bx, cx, dx
;
; Calls: OtherProc
;
;*************************End*Proc*Header*******************************/

cProc   TestProc,<FAR,PUBLIC,LOADDS>,<si,di>
        parmW   hDC
        parmW   x

        localW  status

cBegin
        mov     status,0
        push    cx
        call    OtherProc
        pop     cx
        jmp     short Leave_it
Leave_it:
        mov     ax,status
cEnd

TestPlain PROC NEAR
        push    bp
        mov     bp,sp
        mov     ax,1
        pop     bp
        ret     2
TestPlain ENDP

DataTable LABEL WORD
        dw      1,2,3

EntryLabel:
        xor     ax,ax
        ret

TESTMACRO macro reg,value
        mov     reg,value
        endm

enables macro
        pushf
        sti
        endm

sEnd    code
        end
