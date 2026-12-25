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

cProc   lmemcpy,<PUBLIC,NEAR>,<di,si,ds>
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

sEnd    CODE

end



