        title   lmemcpy.asm

;***************************************************************
;*
;*  PSCRIPT.DRV
;*
;*  void FAR PASCAL lmemcpy(lpbDst, lpbSrc, cb);
;*
;****************************************************************

?WIN = 1

.xlist
include cmacros.inc
.list

createSeg _%SEGNAME, %SEGNAME, WORD, PUBLIC, CODE

sBegin  %SEGNAME

assumes CS,%SEGNAME
assumes DS,DATA

cProc   lmemcpy,<PUBLIC,FAR>,<di,si,ds>
        parmD   lpDest
        parmD   lpSrc
        parmW   cnt
cBegin
        les     di,lpDest
        lds     si,lpSrc
        mov     cx,cnt
        cld
        repne   movsb
cEnd

cProc   lmemset,<PUBLIC,FAR>,<di,si>
        parmD   lpDest
        parmW   val
        parmW   cnt
cBegin
        les     di,lpDest
        mov     ax,val
        mov     cx,cnt
        cld
        repne   stosb
cEnd

sEnd    CODE

end



