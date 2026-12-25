data	segment word public 'DATA'

;
; external data from sprite2.asm
;

	extrn	StartStBlock7:byte, RealCursorWidth:word
	extrn	OffScreenAddr:word, SetupAddr:word, SetupData:word
	extrn	SetupModeExit:byte
	extrn	SpriteDataStart:near, SpriteDataSize:abs

data	ends

code	segment byte public 'CODE'

;
; external procedures from sprite2.asm
;

	extrn	BuildSpriteCursor:proc, _GrCurReset:proc, LoadSpriteCursor:proc
	extrn	SetHorizontalSpriteLimits:proc, SetVerticalSpriteLimits:proc
	extrn	Sprite_call4:proc, SpriteCall9:near, KeepSprite:byte
	extrn	SpriteRestoreScreen:near, CalcSpriteMovement:near
	extrn	Sprite_move_cursor:proc, GetModeDependentInfo:proc
	extrn	_GrOpenExtRegs:proc, _GrCurLoadPat:proc

code	ends
