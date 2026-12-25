code	segment byte public 'CODE'

;
; externals from local.asm
;

	extrn	ChipReInit:proc, norm_sens:proc, MoveBuf:proc, LookForM:proc
	extrn	FindAltUsrVect:proc, ReallyDisable:proc, ReallyEnable:proc
	extrn	HandleIODelay:near
	extrn	RestoreBallisticDefaults:proc
	extrn	CheckColumns:proc

code	ends
