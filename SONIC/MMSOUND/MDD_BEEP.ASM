?DF = 1                ; don't use default segments
PMODE = 1

.xlist
include cmacros.inc
include sound.inc
.list

externFP MyOpenSound
externFP GetModuleHandle
externFP GetCodeHandle

_TEXT   segment BYTE PUBLIC 'CODE'
_TEXT   ends

createSeg   _BEEP,CODE,BYTE,PUBLIC,CODE

sBegin  CODE
        assumes cs,code

szSound db      "SOUND",0

;-----------------------------------------------------------------------;
; OpenSound
;
;   This portion of OPENSOUND insures there is enough memory to
;   load the rest of the sound driver, if not, it returns an error.
;
; Entry:
;	none
;
; Returns:
;
; Registers Destroyed:
;
; History:
;  Sun 10-Sep-1989 10:29:28  -by-  David N. Weise  [davidw]
;
;-----------------------------------------------------------------------;

	assumes ds,nothing
	assumes es,nothing

cProc   OpenSound,<PUBLIC,FAR>,<si,di>
cBegin
	mov	ax, codeOffset szSound
	cCall	GetModuleHandle,<cs,ax>
	mov	bx,1			; make sure seg #1 is loaded
        cCall   GetCodeHandle,<ax,bx>
        mov     cx,ax
        mov     ax,erOFM
        jcxz    ops1
        push    cs                      ; push return address
        mov     ax,codeOffset ops1
        push    ax

        push    cx
        mov     ax,offset _TEXT:MyOpenSound
        push    ax
	ret				; call MyOpenSound
ops1:
cEnd

sEnd    CODE

        end
