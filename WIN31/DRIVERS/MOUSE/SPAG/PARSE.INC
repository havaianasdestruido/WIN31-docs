code	segment byte public 'CODE'

;
; E X T E R N A L S  from parse.asm  FLAGS NEED TO BE SET HERE!!!
;

ife	IBM
	extrn	set_mask_over:near, set_PS2_port:near, set_int_rate:near
	extrn	SetSwitch:near, ParseInteger:proc, set_narc:near
	extrn	PS_BadSwitch:near, set_bus_port:near, set_ser_port:near
	extrn	set_dbl_sped:near, set_curve:near
	extrn	set_lang_num:near, set_sen_horz:near, set_sen_vert:near
	extrn	set_orient:near, set_InPort:near, set_narc:near
	extrn	set_sensitiv:near, scan_switch:proc, Parse0to100Num:proc
	extrn	set_nar_swt:near
	extrn	set_no_sprite_video7:near
	extrn	set_drag_key:near

ifndef	V820
	extrn	set_msx_flag:near
endif	; NOT V820

if	Intl
	extrn	ParseLang:proc, plGet:proc
else	; NOT Intl
	extrn	set_lang_num:near
endif	; NOT Intl

ifdef	V820
	extrn	PS_NotSupported:near
else	; NOT V820
	extrn	set_EMM:near
	extrn	set_HiMem:near
endif	; NOT V820

endif	; NOT IBM

code	ends
