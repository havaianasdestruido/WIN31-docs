data	segment word public 'DATA'

;
; external data video7.asm
;

	extrn	StartStBlock8:byte, fGraphFlag:byte
	extrn	video7_and_mask:byte, video7_xor_mask:byte
	extrn	v7_old_screen:byte, v7_old_screen_2:byte
	extrn	v7_screen_buffer:byte, v7_screen_buffer_2:byte
	extrn	cur_mode:word, Video7DataStart:near, Video7DataSize:abs

data	ends

code	segment byte public 'CODE'

;
; externals procedures video7.asm
;

	extrn	Video7SetTextCursor:proc, Erasev7hw:proc
	extrn	LoadV7GraphicsCursor:proc, SetV7DisplayMode:proc
	extrn	DrawV7Cursor:proc, draw_cursor:proc
	extrn	V7RestoreScreen:proc, SetV7PageSegSize:proc
	extrn	SetV7DefaultParameters:proc

code	ends
