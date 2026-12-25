; get the time and date more efficiently than cmerge and DOSCALL() do

?PLM=0
include cmacros.inc

time	struc
	hour	 dw  ?
	hour12	 dw  ?
	hour24	 dw  ?
	minute	 dw  ?
	second	 dw  ?
	ampm	 dw  ?
time	ends

date	struc
	day	 dw  ?
	month	 dw  ?
	year	 dw  ?
date	ends

createseg _TEXT,CODESEG,WORD,PUBLIC,CODE

assumes CS,CODESEG
assumes DS,DATA

sBegin	CODESEG

cProc	GetTime, <PUBLIC>
        parmW   pTime               ; pointer to the structure to fill

cBegin
        mov     ax, 2c00h           ; get time
        int     21h
        mov     bx, pTime

	xor	ax,ax
        mov     al,ch
	mov	[bx].hour24, ax
	mov	al,cl
        mov     [bx].minute, ax
        mov     al,dh
        mov     [bx].second, ax
cEnd

cProc	ConvTime, <PUBLIC>
	parmW	pTime		    ; pointer to the structure to convert

cBegin
        mov     bx, pTime

	mov	ax, [bx].hour24
	mov	[bx].ampm, 0		; AM

	cmp	al, 12			; if hour <12
	jl	lt12			; we're ok
	mov	[bx].ampm, 1		; PM
	sub	al,12			; hour >=12, make it 0-11
					; for analog hour display
lt12:
	mov	[bx].hour, ax
	or	al,al			; set z flag
	jne	not0			; jump if hour not = 0
	mov	ax, 12			; else make hour12 = 12
not0:
	mov	[bx].hour12, ax
cEnd


cProc	GetDate, <PUBLIC>
	parmW	pDate		    ; pointer to the structure to fill

cBegin
	mov	ax, 2a00h	    ; get date
        int     21h
	mov	bx, pDate

	mov	[bx].year, cx
	xor	ax,ax
	mov	al,dh
	mov	[bx].month, ax
	mov	al,dl
	mov	[bx].day, ax
cEnd


sEnd	CODESEG

        END
