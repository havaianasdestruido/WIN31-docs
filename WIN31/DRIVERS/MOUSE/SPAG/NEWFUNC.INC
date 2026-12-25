code	segment byte public 'CODE'

;
; externals from newfunc.asm
;

	extrn	GetInformation37:proc, GetInformation38:proc
	extrn	GetInformation39:proc, GetInformation42:proc
	extrn	ChangeLoadedParameters:proc, SetMaskOverrideSwitch:proc
	extrn	MouseHardwareReset:proc, GetInformation49:proc
	extrn	GetSupportedFuncs:proc, LoadAccelCurves:proc
	extrn	SetGetActiveCurveNumber:proc, SetAltUserVect:proc
	extrn	GetSwitchSettings:proc, GetMouseIniPath:proc
	extrn	PatchCallIBMHardwareReset:near
	extrn	SpecifyVideoModeNumber:proc, EnumerateVideoModeNumbers:proc
	extrn	SetNarcoticMouseSwitch:proc
	extrn	ReadAccelCurves:proc, SetAccelCurveNames:proc
	extrn	SetGetOrientation:proc
	extrn	CalculateSinCos:proc

ifdef	HISTORICAL
	extrn	GetMouseHistory:proc
endif	; HISTORICAL

ifdef	LCD
	extrn	LCDParameters:proc
endif	; LCD

code	ends
