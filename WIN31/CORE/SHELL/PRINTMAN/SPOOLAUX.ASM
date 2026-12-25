        TITLE   SPOOLAUX - assembler support routines for SPOOL

?PLM = 1

.xlist
include cmacros.inc
.list

sBegin	data

globalW __psp,0

sEnd

sBegin  code

assumes cs,code

;
;   memcpy
;
;   assumes nonoverlapping
;
cProc	memcpy, <PUBLIC, FAR>, <SI,DI>

    parmD   lpDst
    parmD   lpSrc
    parmW   cb

cBegin

    lds     si,lpSrc
    les     di,lpDst
    mov     cx,cb
    jcxz    mc_exit
    rep     movsb

mc_exit:
cEnd

;	long far pascal mul(short x,short y)
;	{
;		return (long)x*y;
;	}
;
cProc	multiply, <PUBLIC, FAR>
	parmW x
	parmW y
cBegin
	mov	ax,x
	mov	dx,y
	mul	dx
cEnd

;
;	short far pascal div(long x, short y);
;	{
;		return (short)(x/y);
;	}
;
cProc	divide, <PUBLIC, FAR>
	parmD	x
	parmW	y
cBegin
;	 mov	 ax,word ptr x
;	 mov	 dx,word ptr x+2
;	 mov	 cx,y
;	 jcxz	 div_blech
;	 div	 cx

	sub	dh,dh
	mov	ax, word ptr x[1]
	mov	dl, byte ptr x[3]
	shr	dx,1
	rcr	ax,1
	shr	dx,1
	rcr	ax,1

div_blech:
cEnd

;
;	finds 100*y/x approximately.
;
;	unsigned far pascal lpercent(unsigned long x, unsigned long y)
;	{
;		y *= 100;
;		while (HIWORD(x))
;		    x >>= 1, y >>= 1;
;		if (!x)
;		    return 0;
;		return (short)y/x;
;	}
;
cProc	lpercent, <PUBLIC, FAR>
	parmD	x
	parmD	y
cBegin
	mov	ax,word ptr y[0]
	mov	cx,100
	mul	cx		; dx:ax=100*loword
	mov	bx,ax
	mov	ax,word ptr y[2]
	xchg	dx,cx		; cx <= dx and dx <= 100 (cx:bx <= dx:ax)
	mul	dx		; dx:ax=100*hiword
	mov	dx,ax		; ASSUMES !DX ==> y<(2^32/100)
	add	dx,cx
	mov	ax,bx		; dx:ax = 100*hiword*65536+100*loword
	mov	bx,word ptr x[0]
	mov	cx,word ptr x[2]
lp_shift:
	jcxz	lp_div		; if HIWORD(x)
	shr	cx,1
	rcr	bx,1		; cx:bx >>= 1 (unsigned)
	shr	dx,1
	rcr	ax,1		; dx:ax >>= 1 (unsigned)
	jmp	lp_shift
lp_blech:
	sub	ax,ax		; print out zero if !x
	jmp	lp_exit
lp_div:
	or	bx,bx		; don't want zero denom...
	jz	lp_blech
	div	bx		; ax = dx:ax/bx (ax = (100*y/n)/(x/n)
lp_exit:
cEnd


;
;	long ReadSystemClock()
;
;	Returns system time in dos file time format
;
cProc	ReadSystemClock, <PUBLIC, NEAR>
cBegin
	mov	ah,2ch
	int	21h		; get the system time
	xchg	bx,cx		; put minutes/hours in BX
	mov	cl,9
	shr	dx,cl		; get seconds/2 in DX
	xor	ax,ax
	xchg	ah,bh		; hours*256 > AX, minutes > BX
	mov	cl,5
	shl	bx,cl		; minutes * 32 > BX
	or	dx,bx		; add minutes to time field
	mov	cl,3
	shl	ax,cl		; get hours << 11 in AX
	or	dx,ax		; add hours to time
	push	dx		; save it away
	mov	ah,2ah		; get the system date
	int	21h
	xchg	bx,cx		; year in BX
	sub	bx,1980		; offset
	mov	cl,9
	shl	bx,cl		; get year field
	xor	ax,ax
	xchg	ah,dh		; month*256 in AX, day in DX
	mov	cl,3
	shr	ax,cl		; month << 5 in AX
	or	dx,ax		; add to date field
	or	dx,bx		; add year
	pop	ax		; get time back
cEnd

;
;	long GetUnixTime(long)
;
;	Converts unix style style (seconds since 1970) to
;	DOS file time format
;
cProc	GetUnixTime, <PUBLIC, FAR>

    parmD   unixtime

cBegin

    mov     ax,word ptr unixtime[0]
    mov     dx,word ptr unixtime[2]

;   the number of seconds in a day is 86400, gtr than a word, but Dos
;   file time only contains 2-second intervals, so shr and divide by
;   43200 which does fit (unsigned)

    shr     dx,1
    rcr     ax,1

    mov     cx,43200
    div     cx		; make sure its unsigned
;
;   dx:ax now contains seconds/2:days since jan 1 1970

    mov     cx,1970	; find year by repeated subtraction

gut_yearloop:
    mov     bx,365
    test    cx,11b	; is the year divisible by 4?
    jnz     gut_year10	; note: no check for year%100 case since 2000%400==0
    inc     bx		; another day in leap years
gut_year10:
    cmp     ax,bx
    jb	    gut_gotyear ; within a year... got it.  (UNSIGNED)
    inc     cx
    sub     ax,bx
    jmp     gut_yearloop

gut_gotyear:
    sub     cx,1980	; DOS year bias
    xchg    ch,cl
    sub     cl,cl	; cx = (year-1980)*256, ax = day in year

    sub     bx,365-28	; turn BX into days in Feb

    push    dx
    mov     dx,31	; days in january

    inc     cl		; offset by 1

gut_monthloop:		; find month
    cmp     ax,dx	; dx == days in month being considered
    jb	    gut_gotmonth ; ax < dx => day in current month
    sub     ax,dx
    xchg    dx,bx	; bx contains next month
    inc     cl
    cmp     cl,3
    jnz     not_mar
    mov     bx,30	; next month (april) has 30 days, not 28/29
    jmp     short gut_monthloop
not_mar:
    cmp     cl,8	; damn that solar/lunar bullshit anyway...
    jnz     gut_monthloop
    xchg    dx,bx	; pattern 30/31 reverses at august
    jmp     short gut_monthloop

gut_gotmonth:		; cl contains month
    shl     cl,1
    shl     cl,1
    shl     cl,1
    shl     cl,1	; month index now <<= 4
    shl     cx,1	; gets both
    inc     ax		; days relative to 1 in DOS file time format
    or	    cx,ax	; combine day with month and year

    pop     ax		; get time
    push    cx		; put date away

    xor     dx,dx
    mov     cx,30	; convert 2-second intervals to minutes
    div     cx
    mov     bx,dx	; remainder = 2-second intervals
    xor     dx,dx
    shl     cx,1	;
    div     cx		; ax = hours, dx = minutes
    mov     cl,5
    shl     dx,cl	; set minutes field
    mov     cl,11
    shl     ax,cl	; set hours fields
    or	    ax,bx	; add 2-seconds to time
    or	    ax,dx	; add minutes to time

    pop     dx		; get date back => dx:ax = date:time

cEnd

sEnd

end
