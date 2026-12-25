	page	,132

;	little program to track int21, dd calls and int13

mux_number	=	0c500h		; our int2f mux number


TEFTI	equ	230h

;	output ports

T_CLR	equ	TEFTI+0
T_GO	equ	TEFTI+1
T_HALT	equ	TEFTI+2
T_SNAP	equ	TEFTI+3

SEL_DIV	equ	TEFTI+12

;	input ports

T_RDHI	equ	TEFTI+1
T_RDLO	equ	TEFTI+0

	.xlist
	include	devsym.inc
	include	msequ.inc
	.list


PUBLIC	real_dd_headers
PUBLIC	real_cache_units
PUBLIC	driver_hooks

PUBLIC	our_strat
PUBLIC	our_int

code_i13_in	=	0
code_i13_out	=	1
code_dd_in	=	2
code_dd_out	=	3
code_i21_in	=	4
code_i21_out	=	5
code_bambi	=	6


event		struc
rectype	db	?
level	db	?
regax	dw	?
regbx	dw	?
regcx	dw	?
regdx	dw	?
reges	dw	?
time	dd	?		; time stamp
event		ends

zseg	segment para public 'code'
	assume	cs:zseg

extrn	hook_device_drivers:near
extrn	print_dec_dword:near
extrn	i21_names:near

	org	100h

main_entry:
	jmp	transient

	nop

save_it	label	dword
save_it_off dw	offset far_save
save_it_seg dw	0

;	First we'll have the basic hooks for DDs, Int13 & Int21.
;	  In subsequent hook installs, only this first section
;	  will remain resident and the initial installation will
;	  be relied on to service the Int2f and event logging
;	  interfaces.

xbuf	event	<>		; build our event buffers here

;	enable_flag is initially zero so we don't start logging
;	  stuff on top of our own code.

enable_flag	db	0,0		; enabled flag (sometimes word)

;	The following word provides a chain through all of the
;	  installed TRACKER hooks to allow access to the filter
;	  bits on each level.

tracker_chain	dw	-1

filter_bits	db	0fh
special_filter	db	0ffh	; ignore i21s with nothing nested

savi21		equ	1
savdd		equ	2
savi13		equ	4

	align	2

zero		dw	0

real_dd_headers		dd	26 	dup(?)
real_cache_units 	db	26	dup(-1)

driver_hooks		db size sysdev * 26 dup ('$')

user_reqblk	dd	0

;	our strategy entry point

our_strat:
	mov	cs:word ptr user_reqblk,bx
	mov	cs:word ptr user_reqblk+2,es
	retf

our_int:

	test	filter_bits,savdd
	jz	no_save_dd

;	put a dd entry stamp into log

	les	bx,user_reqblk
	mov	si,offset xbuf
	mov	cs:[si.rectype],code_dd_in
	mov	ah,es:byte ptr [bx].start_h	; get bits 16-23 of sector
	mov	al,es:[bx].reqfunc
	mov	cs:[si.regax],ax
	mov	ax,es:[bx].start_l		; get bits 0-15 of sector
	mov	cs:[si.regdx],ax
	mov	ax,es:[bx].count
	mov	ah,es:[bx].unit			; ah=unit, al=count
	mov	cs:[si.regcx],ax		; save count in regcx
	mov	ax,es:word ptr [bx].trans
	mov	cs:[si.regbx],ax		; save transfer in reges:regbx
	mov	ax,es:word ptr [bx].trans+2
	mov	cs:[si.reges],ax
	push	ds
	push	cs
	pop	ds
	call	save_it
	pop	ds


no_save_dd:
	mov	al,byte ptr es:[bx].requnit 
	cbw
	mov	si,ax			; index information for drive

	mov	al,byte ptr cs:real_cache_units[si]
	and	al,3fh			; get rid of flag bits on unit number
	mov	es:byte ptr [bx].requnit,al	; store mapped drive unit

	shl	si,1			; index word field
	shl	si,1			; snag dword field
	mov	ax,word ptr cs:real_dd_headers[si+2]
	mov	si,word ptr cs:real_dd_headers[si]	
	mov	ds,ax

	mov	ax,word ptr [si].SDEVSTRAT ; get strategy entry
	push	cs			; simulate far call
	call	call_dsax		; call it
	mov	ax,word ptr [si].SDEVINT ; get interrupt entry
	push	cs			; simulate far call
	call	call_dsax

;	put a dd exit stamp into log here

	test	filter_bits,savdd
	jz	no_save_dd_exit

	mov	si,offset xbuf
	mov	cs:[si.rectype],code_dd_out
	push	es
	push	bx
	les	bx,user_reqblk
	mov	ax,es:[bx].REQSTAT
	mov	cs:[si.regax],ax
	pop	bx
	pop	es
	push	ds
	push	cs
	pop	ds
	call	save_it
	pop	ds

no_save_dd_exit:
	retf

call_dsax:
	push	ds
	push	ax
	retf



our_i21:
	test	filter_bits,savi21
	jnz	i21_save_regs		; skip to save routine if enabled

goi21:
	db	0eah
i21_thru	dd	0

i21_save_regs:

;	First, see if user is interested in this particular int21 call

	push	bx
	push	es
	mov	bl,ah
	xor	bh,bh
	mov	es,cs:save_it_seg
	cmp	es:byte ptr i21s[bx],0	; should we save this one?
	pop	es
	pop	bx
	jz	goi21			; we're done if not enabled in table

;	Yep.  user wants this one saved.  Better do it.

	push	si
	mov	si,offset xbuf
	mov	cs:[si.rectype],code_i21_in
	mov	cs:[si.regax],ax
	mov	cs:[si.regbx],bx
	mov	cs:[si.regcx],cx
	mov	cs:[si.regdx],dx
	mov	cs:[si.reges],es
	push	ax
	push	ds
	push	cs
	pop	ds
	call	save_it
	pop	ds
	pop	ax
	pop	si

	pushf
	call	i21_thru

	push	si
	push	ax
	mov	si,offset xbuf	; get pointer to this entry
	mov	al,ah			; result code into al
	lahf				; and flags into ah
	mov	cs:[si.rectype],code_i21_out
	mov	cs:[si.regax],ax	; save in ending record

	push	ds
	push	cs			; point ds:si to new record
	pop	ds
	call	save_it
	pop	ds			; restore ds
	pop	ax
	pop	si

	retf	2

our_i13:
	test	filter_bits,savi13
	jnz	go_save_regs

goi13:
	db	0eah
i13_thru	dd	0

go_save_regs:
	push	si
	mov	si,offset xbuf
	mov	cs:[si.rectype],code_i13_in
	mov	cs:[si.regax],ax
	mov	cs:[si.regbx],bx
	mov	cs:[si.regcx],cx
	mov	cs:[si.regdx],dx
	mov	cs:[si.reges],es
	push	ax
	push	ds
	push	cs
	pop	ds
	call	save_it
	pop	ds
	pop	ax
	pop	si

	pushf
	call	i13_thru

	push	si
	push	ax
	mov	si,offset xbuf	; get pointer to this entry
	mov	al,ah			; result code into al
	lahf				; and flags into ah
	mov	cs:[si.rectype],code_i13_out
	mov	cs:[si.regax],ax	; save in ending record

	push	ds
	push	cs			; point ds:si to new record
	pop	ds
	call	save_it
	pop	ds			; restore ds
	pop	ax
	pop	si

	retf	2

end_smallest_installation:

;	This marks the end of the hooks section which can be
;	  installed multiple times.  After this comes the int2f
;	  stuff, which includes buffer management.

buf_front	dw	offset buffer
buf_back	dw	offset buffer
last_entry	dw	0ffffh

global_hook_level	db	0	; master hook level

;	We need a routine to snag Microsecond-Time from the
;	  running TEFTI board.


;	read time into ax:bx, trash dx, leave timer running

read_time:
	mov	dx,T_HALT
	out	dx,al		; halt timer 0
	mov	dx,T_SNAP	; latch timer 0
	out	dx,al
	add	dx,8		; latch timer 2
	out	dx,al
	mov	dx,T_RDHI	; read counter 0
	in	al,dx		; get high byte
	mov	bh,al
	dec	dx		; point to low counter
	in	al,dx
	mov	bl,al
	mov	dx,T_RDHI+4	; read counter 2
	in	al,dx		; get high byte
	mov	ah,al
	dec	dx		; point to low counter
	in	al,dx

	mov	dx,T_GO		; restart timer 0
	out	dx,al
	ret

our_i2f:
	cmp	ax,mux_number
	jz	our_mux
i2f_resume:
	db	0eah			; jmpf
i2f_thru dd	0

our_mux:
;
;	mux_number + 0 ---- return ax=0, es:[bx] -> entry point
;
	xor	ax,ax			; return ax=0
	push	cs			; and es -> our data area
	pop	es
	mov	bx,offset far_save
	iret


;	Put a time stamp into the record before we log it.
;	  This routine must NOT trash flags!!!!

far_save:
	pushf
	cmp	enable_flag,0		; should we be saving?
	jz	no_saving_at_all

	cli				; hard reentrancy protection
	test	special_filter,1	; should we filter simple i21s?
	jz	no_special_filtering

;	Now, if our current entry is an int21 exit, and the previous
;	  entry was an int21 entry with the same level code, we'll
;	  discard both of them.

	cmp	last_entry,0ffffh	; is last_entry valid?
	jz	no_special_filtering

;	This is not super clean logic.  In particular, if we, for
;	  some unknown reason, got two consecutive code_i21_outs,
;	  they would both get eaten.

	push	ax
	push	di
	mov	di,last_entry
	cmp	ds:[si].rectype,code_i21_out
	jnz	not_simple_i21_nest
	cmp	cs:[di].rectype,code_i21_in
	jnz	not_simple_i21_nest
	mov	al,ds:[si].level
	cmp	al,cs:[di].level
	jnz	not_simple_i21_nest
	mov	cs:buf_back,di		; truncate last entry
not_simple_i21_nest:
	pop	di
	pop	ax

	jz	no_saving_at_all	; done if we truncated old & new

no_special_filtering:
	push	ax
	push	bx
	push	dx
	call	read_time
	mov	ds:word ptr [si.time],bx	; save time low
	mov	ds:word ptr [si.time+2],ax	; save time high
	pop	dx
	pop	bx
	pop	ax

;	save the record of an int13 call into big buffer.
;	  enter:  ds:si -> new record.

	push	di
	push	cx
	mov	di,buf_back
	add	di,size event
	jnc	no_overflow	; skip if there was room for another
	mov	di,offset buffer ; wrap back to front
no_overflow:

	cmp	di,buf_front	; will this make front==back?
	jnz	go_save_ok	;  no need to delete entry if not

	add	buf_front,size event ; delete oldest entry
	jnc	go_save_ok	; brif no need to wrap
	mov	buf_front,offset buffer
go_save_ok:
	xchg	di,buf_back	; replace buf_back, get old one

	mov	cx,size event
	cld
	push	es
	push	cs
	pop	es		; point to buffer segment
	mov	cs:last_entry,di	; save location of last entry
	rep	movsb
	pop	es
	pop	cx
	pop	di


no_saving_at_all:
	popf
	retf

 org not 15 and(offset $ + 10fh - offset main_entry)	; get to even paragraph

buffer:

transient:
	push	cs
	pop	ds			; point ds: to our psp
	assume	ds:zseg
	mov	si,81h			; point to command tail

scan_loop:
	call	scanblks		; scan past blanks
	cmp	al,13
	jz	exit

	cmp	al,'/'
	jz	got_switch
	jmp	syntax_error		; must have '/'

got_switch:
	call	scanblks
	call	ucase			; force upper (US only)
	cmp	al,'E'			; enable buffer?
	jz	enable_it
	cmp	al,'D'			; disable buffer?
	jz	disable_it
	cmp	al,'I'			; install?
	jz	install_it

	jmp	not_install_it

enable_it:
	mov	al,0ffh
	jmp	short enable_disable

disable_it:
	xor	al,al
enable_disable:
	call	get_resident
	jz	enable_disable_01
	jmp	err_exit

enable_disable_01:

	mov	es:enable_flag,al

	mov	dx,offset msg_enabled
	or	al,al
	jnz	msg_and_continue

	mov	dx,offset msg_disabled
msg_and_continue:
	call	msgout
	jmp	scan_loop

terminate_ax	dw	4c00h		; normal termination
terminate_dx	dw	0		;  TSR termination paramater

exit_with_message:
	call	msgout
exit:
	mov	ax,terminate_ax
	mov	dx,terminate_dx
	int	21h


install_it:

	cli

;	release environment

	mov	es,cs:word ptr [2ch]
	mov	ah,49h		; release block
	int	21h

	call	get_resident		; see if we're installed
	jnz	do_first_time_install
	mov	save_it_off,bx
	mov	save_it_seg,es		; save entry point to log routine

	inc	es:global_hook_level
	mov	al,es:global_hook_level	; record our hook level
	mov	xbuf.level,al		; stick into all of our records

;	Now chain us onto the end of the chains

	mov	ax,es			; get ax == first installation

walk_chain_loop:
	mov	es,ax
	mov	ax,es:tracker_chain
	cmp	ax,-1			; are we at end of chain?
	jnz	walk_chain_loop

	mov	es:tracker_chain,cs	; stick us on the chain

	mov	dx,offset msg_short_install
	mov	ax,offset end_smallest_installation - 1
	jmp	short short_install_complete

;	First time installation.  We'd better install the int2f hook
;	  and storage buffer.

do_first_time_install:
	mov	save_it_seg,cs		; set up our save entry
	mov	es,zero
	mov	ax,offset our_i2f
	xchg	ax,es:[2fh*4]
	mov	word ptr i2f_thru,ax
	mov	ax,cs
	xchg	ax,es:[2fh*4+2]
	mov	word ptr i2f_thru+2,ax

	call	tefti_init
	mov	dx,offset msg_installed
	mov	ax,0ffffh		; keep a full 64K

short_install_complete:
	push	ax			; save end of retained memory
	push	dx			; save completion message

;	Now it is safe to install our hooks, we know our save_it routine
;	  is in place.

	mov	es,zero			; address interrupt vectors

	mov	ax,offset our_i13
	xchg	ax,es:[13h*4]
	mov	word ptr i13_thru,ax
	mov	ax,cs
	xchg	ax,es:[13h*4+2]
	mov	word ptr i13_thru+2,ax

	mov	ax,offset our_i21
	xchg	ax,es:[21h*4]
	mov	word ptr i21_thru,ax
	mov	ax,cs
	xchg	ax,es:[21h*4+2]
	mov	word ptr i21_thru+2,ax

	call	hook_device_drivers

	pop	dx			; restore message address
	call	msgout
	pop	dx
	mov	cl,4
	shr	dx,cl			; get full paragraphs to retain
	inc	dx			;  and add 1 for truncated partial
	mov	enable_flag,0ffh	; in case we're the first install,
;					;  go ahead and enable buffering
;					;  now that our init code is safely
;					;  up out of the way.


	mov	terminate_dx,dx
	mov	terminate_ax,3100h
	jmp	scan_loop		; back to scan loop
	mov	ax,3100h
	int	21h			; terminate, stay resident


not_install_it:
	cmp	al,'S'			; show buffer?
	jnz	not_show_it

	call	get_resident
	jnz	err_exit1		; error if not found

	push	es:word ptr enable_flag	; save enabled flag
	mov	es:enable_flag,0 	; make sure we don't have
;					;  our redirected output changing
;					;  our pointers
	push	si
	call	show_buffers
	pop	si

	pop	es:word ptr enable_flag
	jmp	scan_loop

err_exit1:
	jmp	err_exit


not_show_it:
	cmp	al,'R'			; reset buffer?
	jnz	not_reset_it

	call	get_resident
	jnz	err_exit2

	mov	es:buf_front,offset buffer
	mov	es:buf_back,offset buffer
	mov	es:last_entry,0ffffh	; invalidate last_entry

	mov	dx,offset msg_reset
	jmp	msg_and_continue




not_reset_it:
	cmp	al,'K'			; set keep info?
	jz	keeper
	cmp	al,'X'
	jz	keeper
	jmp	syntax_error

;	The K and X commands are parsed exactly the same, except that
;	  they either Keep or Exclude saved events.

keeper:
	push	ax			; save 'K' or 'X'
	call	scanblks		; get next character
	sub	al,'0'			; must be decimal digit
	cmp	al,9
	mov	dx,offset msg_invalid_level
	ja	err_exit2		; error out with junk on stack

	or	al,al			; is it an int21 range specifier?
	jz	specify_i21_range	; skip if so

;	now we must find the proper level

	push	ax			; save the level we want
	call	get_resident
	pop	cx			; get count into cl
	jnz	err_exit2

;	locate appropriate installation

keeper_1:
	dec	cl			; have we found our level?
	jz	got_our_level
	mov	ax,es:tracker_chain
	mov	dx,offset msg_invalid_level
	cmp	ax,-1			; have we found end of chain?
	jz	err_exit2		; 'fraid so, error!
	mov	es,ax			; else keep looping through
	jmp	keeper_1

;	Now, es points to the level of installation we're modifying

got_our_level:
	call	scanhex			; parse hex value into ah
	pop	bx			; get the 'X' or 'K'

	cmp	bl,'K'			; keep?
	jz	or_it			; brif so

	not	ah
	and	es:filter_bits,ah	; 'X', then
	jmp	scan_loop

or_it:
	or	es:filter_bits,ah
	jmp	scan_loop

err_exit2:
	jmp	short err_exit	; bridge gap for short branch

;	We had an /X0 or a /K0, which means user wants to specify int21
;	  range to keep or exclude.  The 'K' or 'X' is on stack.

specify_i21_range:
	call	scanblks	; get next character
	call	ucase		; BUG FIX:  allow little 'x', too.
	cmp	al,'X'		; special file filter?
	jnz	ordinary_int21_filter

	pop	ax		; get 'X' or 'K'
	cmp	al,'K'
	mov	al,0		; 0 for 'K'
	jz	got_new_special_filter
	dec	al		; 0ffh for 'X'
got_new_special_filter:
	mov	special_filter,al ; save the new special_filter value
	jmp	scan_loop


ordinary_int21_filter:
	dec	si		; backup over last scanned character
	call	scanhex		; get a hex value into ah

	cmp	al,'-'		; what was delimiter?
	mov	al,ah		; else no range specified, just do one value
	jnz	got_i21_range	; done scanning then

	inc	si		; bypass the '-'
	push	ax
	call	scanhex
	pop	bx
	mov	al,bl		; get first value back into al

got_i21_range:
	sub	ah,al		; get number to do
	mov	dx,offset msg_illegal_range
	jc	err_exit	; range was backwards

	call	get_resident
	jnz	err_exit

	mov	cl,ah		; get count into cx
	xor	ch,ch
	inc	cx

	xor	ah,ah
	add	ax,offset i21s
	mov	di,ax
	cld

	pop	ax		; get 'X' or 'K'
	cmp	al,'K'
	mov	al,0		; 0 for 'X'
	jnz	go_ahead_and_fill
	inc	al		; use 1 for 'K'
go_ahead_and_fill:
	rep	stosb
	jmp	scan_loop

syntax_error:
	mov	dx,offset msg_help
err_exit:
	mov	byte ptr terminate_ax,1	; set exit code to 1
	jmp	exit_with_message	; and exit with message

;	get resident part, reset zero and dx -> not installed if not installed
;	  else es: -> resident part, bx = offset of log routine


get_resident:
	push	ax
	mov	ax,mux_number
	int	2fh
	or	ax,ax
	pop	ax
	mov	dx,offset msg_not_in
	ret

;	scan a hex constant off of the commandline at si, return
;	  value in ah, delimiter in al, si still pointint to delim

scanhex:
	xor	ah,ah			; init accumulator
scanh1:
	call	scanblks		; get next digit for filter level
	call	ucase
	cmp	al,'0'
	jb	scanhex_done
	cmp	al,'9'
	jbe	scanhex_gotdig

	cmp	al,'A'
	jb	scanhex_done
	cmp	al,'F'
	jbe	scanhex_got_a_to_f

scanhex_done:
	dec	si			; point back to character
	ret

scanhex_got_a_to_f:
	sub	al,'A'-'9'-1
scanhex_gotdig:
	sub	al,'0'
	add	ah,ah
	add	ah,ah
	add	ah,ah
	add	ah,ah
	add	ah,al
	jmp	scanh1


scanblks:
	lodsb				; get next char at ds:[si]
	cmp	al,' '
	jz	scanblks		; ignore spaces
	ret

;	simple case mapping function

ucase:
	cmp	al,'a'
	jb	ucase_1
	cmp	al,'z'
	ja	ucase_1
	and	al,0dfh
ucase_1:
show_buf_ret:
	ret

byte_three	db	3

show_buffers:
	mov	si,es:buf_front	; point to front of list
show_buf1:
	cmp	si,es:buf_back	; are we at end?
	jz	show_buf_ret		;  done if so

	mov	ax,es:word ptr [si.time]
	and	ax,es:word ptr [si.time.2]	; see if 0ffffffffh
	inc	ax				;  which means no TEFTI
	jz	no_show_time

	mov	bx,es:word ptr [si.time]	; get low time
	mov	dx,es:word ptr [si.time.2]	; get high time
	call	print_dec_dword

	call	space

no_show_time:


	call	display_entry

	mov	al,13		; do crlf
	call	cofa
	mov	al,10
	call	cofa
	add	si,size event
	jnc	show_buf1
	mov	si,offset buffer
	jmp	show_buf1

display_entry:
	mov	al,es:byte ptr [si.rectype]	; what kind of entry is it?
	cmp	al,code_i13_in			; entering Int13?
	jnz	not_dis_i13_in
	jmp	display_i13_in
not_dis_i13_in:
	cmp	al,code_i13_out			; exiting Int13?
	jnz	not_dis_i13_out
	jmp	display_i13_out
not_dis_i13_out:
	cmp	al,code_dd_in
	jz	display_dd_in
	cmp	al,code_dd_out
	jz	display_dd_out

	cmp	al,code_i21_in
	jz	display_i21_in
	cmp	al,code_i21_out
	jz	display_i21_out

	cmp	al,code_bambi
	jz	display_bambi

	mov	dx,offset msg_ill_rectype
	jmp	msgout

display_bambi:
	mov	dx,offset msg_bambi
	call	msgout
	mov	al,es:byte ptr [si.regax]	; get function number
	mov	di,offset bambi_names
	jmp	display_name_from_table

display_dd_in:
	mov	al,1
	call	do_indent
	mov	dx,offset msg_dd_in
	call	msgout
	mov	al,es:byte ptr [si.regax]	; get function number
	mov	di,offset dd_names
	call	display_name_from_table

	call	space
	mov	al,es:byte ptr [si.regcx]	; get count
	call	hexbyte

	call	display_reges_regbx		; display transfer addr.

	mov	dx,offset msg_drv
	call	msgout

	mov	al,es:byte ptr [si.regcx.1]	; get drive
	call	hexbyte

	mov	dx,offset msg_sector
	call	msgout

	mov	al,es:byte ptr [si.regax.1]
	call	hexbyte
	mov	ax,es:[si.regdx]
	jmp	hexword				; display 24 bit secnum


display_dd_out:
	mov	al,1
	call	do_indent
	mov	dx,offset msg_dd_out
	jmp	i13_out_common

display_i21_in:
	xor	al,al		; indentation
	call	do_indent
	mov	dx,offset msg_i21_in
	call	msgout
	mov	al,es:byte ptr [si.regax+1]	; get function number
	mov	di,offset i21_names
	jmp	display_name_from_table

display_i21_out:
	xor	al,al
	call	do_indent
	mov	dx,offset msg_i21_out
	jmp	short i13_out_common


display_i13_out:
	mov	al,2
	call	do_indent
	mov	dx,offset msg_i13_out
i13_out_common:
	call	msgout

	mov	ax,es:[si.regax]	; get result code
	jmp	hexword

display_i13_in:
	mov	al,2
	call	do_indent
	mov	dx,offset msg_i13_in
	call	msgout

	mov	al,es:byte ptr [si.regax+1]	; get function number
	mov	di,offset i13_names
	call	display_name_from_table

	mov	al,es:byte ptr [si.regax]	; get count
	call	hexbyte

	call	display_reges_regbx	; display transfer address

	mov	dx,offset msg_drv
	call	msgout

	mov	al,es:byte ptr [si.regdx]
	call	hexbyte

	mov	dx,offset msg_cyl
	call	msgout

	mov	ax,es:[si.regcx]
	rol	al,1			; normalize cylinder
	rol	al,1
	xchg	ah,al
	and	ax,03ffh
	call	hexword

	mov	dx,offset msg_head
	call	msgout

	mov	al,es:byte ptr [si.regdx+1]
	call	hexbyte

	mov	dx,offset msg_sector
	call	msgout

	mov	al,es:byte ptr [si.regcx]
	and	al,3fh
	jmp	hexbyte

;	call with al=0 for int21, al=1 for dd, al=2 for int13

do_indent:
	inc	al
	mov	ah,es:global_hook_level		; get nesting level
	inc	ah
	mul	ah				; get main indent for rectype
	sub	al,es:byte ptr [si.level]
	mov	cx,ax
	jz	no_spacein

show_buf_1a:
	push	cx
	call	space
	pop	cx
	loop	show_buf_1a

no_spacein:
	ret

msgout:
	mov	ah,9
	int	21h
	ret

;	Display name of a function from a table, al=fun, cs:di -> table
;	  table has a byte giving the number of entries (otherwise just
;	  dump al in hex).  Each table entry is '$' terminated.

display_name_from_table:
	cmp	al,cs:[di]		; do we have a string for it?
	jae	hexbyte			;  just display hex if not

	push	es			; save es
	push	cs
	pop	es			; point es to cs
	inc	di
	mov	cx,0ffffh
	or	al,al				; function zero?
	jz	got_name_string
	mov	ah,al				; get name number
	mov	al,'$'				; '$' terminators
name_scan_lup:
	repnz	scasb				; find a terminator
	dec	ah
	jnz	name_scan_lup			; and loop
got_name_string:
	pop	es
	mov	dx,di
	jmp	msgout

;	display segmented address in reges:regbx

display_reges_regbx:
	mov	dx,offset msg_trans
	call	msgout
	mov	ax,es:[si.reges]
	call	hexword
	mov	al,':'
	call	cofa
	mov	ax,es:[si.regbx]

;	display word in ax in hex

hexword:
	push	ax
	mov	al,ah
	call	hexbyte
	pop	ax
hexbyte:
	push	ax
	shr	al,1
	shr	al,1
	shr	al,1
	shr	al,1
	call	hexnib
	pop	ax
hexnib:
	and	al,0fh
	add	al,90h
	daa
	adc	al,3ah
	daa
cofa:
	mov	dl,al
	mov	ah,2
	int	21h
	ret

space:
	mov	al,' '
	jmp	cofa

;	routine to set up TEFTI timers 0 & 2 to give a 32-bit
;	  running Microsecond timing reference.

tefti_init:
	mov	dx,T_HALT
	out	dx,al
	add	dx,4
	out	dx,al
	add	dx,4
	out	dx,al

	mov	dx,T_CLR
	out	dx,al
	add	dx,4
	out	dx,al
	add	dx,4
	out	dx,al

	mov	al,( 2 shl 6 ) 
	mov	dx,SEL_DIV
	out	dx,al

	mov	dx,T_GO+8	; start timer 2
	out	dx,al
	sub	dx,4		; start timer 1
	out	dx,al
	sub	dx,4		; start timer 0
	out	dx,al
	ret


msg_help:
	db	'64K TSR to keep track of cache-related events',13,10
	db	'  /I(nstall)',13,10
	db	'  /R(eset buffer)',13,10
	db	'  /S(how buffer)',13,10
	db	'  /E(nable)',13,10
	db	'  /D(isable)',13,10
	db	'  /K(eep)0<range of i21 fns to keep>',13,10
	db	'  /K(eep)0x    <- enable saving of non-disk int21s',13,10
	db	'  /K(eep)nm <enable saving of type m on level n>',13,10
	db	'  /X(clude)0<range of i21 fns to exclude>',13,10
	db	'  /X(xclude)0x  <- disable saving of non-disk int21s',13,10
	db	'  /X(clude)nm <disable saving of type m on level n>',13,10
	db	13,10
	db	'      n=1 for initial installation, 2 for next, etc.',13,10
	db	'      m=1 for i21 saving, 2 for dd saving, 4 for i13 saving',13,10
	db	'          or any binary combination of the above.',13,10
	db	'$'


msg_installed	db	'Tracking installed and enabled',13,10,'$'
msg_short_install db	'Additional tracking layer installed',13,10,'$'
msg_not_in	db	'tracker not installed$'
msg_enabled	db	'Tracking enabled',13,10,'$'
msg_disabled	db	'Tracking disabled',13,10,'$'
msg_reset	db	'Tracking buffer reset',13,10,'$'

msg_invalid_level	db	'Bad tracker level number specified$'
msg_illegal_range	db	'Invalid Int21 saving range specified$'
msg_ill_rectype	db	'Illegal record$'

msg_i13_in	db	'i13 $'
msg_i13_out	db	'i13 ret=$'
msg_dd_in	db	'dd $'
msg_dd_out	db	'dd ret=$'
msg_i21_in	db	'i21 $'
msg_i21_out	db	'i21 ret=$'
msg_bambi	db	'BAMBI: $'

;	int 13 functions for display

i13_names:
	db	9
	db	'Reset $'
	db	'Status $'
	db	'Rd $'
	db	'Wr $'
	db	'Verify $'
	db	'Format $'
	db	'fn06 $'
	db	'fn07 $'
	db	'GetDrP $'

msg_trans	db	' @$'
msg_drv		db	' d=$'
msg_cyl		db	' c=$'
msg_head	db	' h=$'
msg_sector	db	' s=$'

dd_names:
	db	1ah		; number of names known
	db	'Init$'
	db	'Media Check$'
	db	'Build BPB$'
	db	'IOCTL Read$'
	db	'Read$'
	db	'Nondestructive Read$'
	db	'Input Status$'
	db	'Flush input$'
	db	'Write$'
	db	'Write w/ Verify$'
	db	'Output Status$'
	db	'Flush output$'
	db	'IOCTL Write$'
	db	'Open device$'
	db	'Close device$'	; 0eh
	db	'Removable media$'
	db	'Output Until Busy$'
	db	'11h$'
	db	'12h$'
	db	'Generic IOCTL$'
	db	'14h$'
	db	'15h$'
	db	'16h$'
	db	'Get Logical Device$'
	db	'Set Logical Device$'
	db	'IOCTL Query$'


bambi_names:
	db	4
	db	'make_sure$'
	db	'gonna read$'
	db	'reading done$'
	db	'xms written$'

;	this is the table which says which int21s we're going to bother
;	  saving.

i21s	label	byte
	db	1,1,1,1,1,1,1,1,1,1,1,0,1,1,1,1
	db	1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
	db	1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
	db	1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
	db	1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
	db	1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
	db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
zseg	ends
	end	main_entry
