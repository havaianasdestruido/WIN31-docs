code	segment byte public 'CODE'

;
; externals from cursor.asm
;

	extrn	ccts1:proc, NormalMove:proc, NormalPut:proc
	extrn	SaveRestoreState:proc, move_cursor:near
	extrn	move_cursors:proc, normal_y:proc, normal_x:proc
	extrn	normx:proc, normy:proc, normalize:proc, check_region:proc
	extrn	RestoreVideoScreen:proc, VgaPut:proc
	extrn	EgaMove:proc, EgaPut:proc, EgaCodeStart:near
	extrn	PatchCallflip_di:near, PatchCallflip_si:near
	extrn	PatchCallreflip_di:near, PatchCallreflip_si:near

code	ends
