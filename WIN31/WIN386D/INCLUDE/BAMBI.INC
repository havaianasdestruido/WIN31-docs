smart_win_access	struc			;meaning (maintained by)
	accessing_swap_file	db	?	;current access swap file? (windows)
	enhanced_mode_flags	db	?	;current write is lazy? (smartdrv,windows)
	delay_write_drive_unit	db	?	;unit of lazy write (smartdrv)
	max_delayed_write_size	dw	?	;maximum lazy write size (smartdrv)
smart_win_access	ends

THIS_WRITE_IS_LAZY	equ	1
WRITE_IS_PENDING	equ	2
ENHANCED_MODE_WIN	equ	4
