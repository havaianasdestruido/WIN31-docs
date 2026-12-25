code	segment byte public 'CODE'

;
; externals from aramouse.asm
;

ifdef	Arabic
	extrn	update_vars:near, adj_registers:near, update_video:near
	extrn	init_aramouse:near, reset_aramouse:near, specific_int33:near
	extrn	DoLittle:near, inputf04:near, inputf07:near, inputf16:near
	extrn	inputf31:near, inputf32:near, outputf00:near, outputf03:near
	extrn	outputf04:near, outputf10:near, outputf11:near
	extrn	outputf31:near, outputf32:near, outputf33:near

	extrn	ScheduleRoutine1:near, ScheduleRoutine2:near
	extrn	ScheduleRoutine3:near, ScheduleRoutine4:near
endif	; Arabic

code	ends
