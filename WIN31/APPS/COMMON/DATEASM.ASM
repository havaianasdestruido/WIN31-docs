title       GetDosDate, GetDosTime

.xlist
include cmacros.inc
.list

createSeg   _DATEOUT,DATEOUT,byte,public,CODE

sBegin  DATEOUT
assumes cs,DATEOUT
assumes ds,DATA
;===================================================================
;
; void GetDosTime(pdt)
; DOSTIME *pdt;
;
cProc   GetDosTime <PUBLIC, FAR>,<di,si>
ParmW   pdt
cBegin
        mov     ah,2ch          ; get time
        int     21h
        mov     bx,pdt
        mov     [bx+0],dx       ; stuff hundredths and seconds
        mov     [bx+2],cx       ; stuff minutes and hours
cEnd

;===================================================================
;
; void GetDosDate(pdd)
; DOSDATE *pdd;
;
cProc   GetDosDate <PUBLIC, FAR>,<di,si>
ParmW   pdd
cBegin
        mov     ah,2ah          ; get date
        int     21h
        mov     bx,pdd
        mov     [bx+0],al       ; store day of week
        mov     [bx+1],dx       ; store day and month
        mov     [bx+3],cx       ; store year
cEnd

sEnd    DATEOUT

END
