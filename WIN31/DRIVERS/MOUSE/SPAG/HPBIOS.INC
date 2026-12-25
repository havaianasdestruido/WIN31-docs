if	HP

code	segment byte public 'CODE'

;
; externals from hpbios.asm
;

	extrn	HP_mse_search:proc, map_HP_mse_parent:proc, HPexBios:proc
	extrn	Patch:byte

code	ends

endif	; HP
