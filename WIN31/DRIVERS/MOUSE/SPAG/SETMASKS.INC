code	segment	byte public 'CODE'

;
; externals from setmasks.asm
;

	extrn	SetMasks:proc, OffsetVHRPut:near
	extrn	OffsetNormalMove1:near, OffsetNormalMove2:near
	extrn	OffsetEgaMove1:near, OffsetEgaMove2:near
	extrn	OffsetNormalPut1:near, OffsetNormalPut2:near
	extrn	OffsetEgaPut1:near, OffsetEgaPut2:near
	extrn	OffsetVgaPut:near

code	ends
