;
; T A B L E S
;

ParseStringsOffset	EQU	0
MouseTypesOffset	EQU	2
LanguageTypesOffset	EQU	4
MemoryTypesOffset	EQU	6
TrueFalseTypesOffset	EQU	8
AccelKeyWordsOffset	EQU	10

ifdef	LCD
LCDKeyWordsOffset	EQU	12
PointerSizesOffset	EQU	14
PointerColorsOffset	EQU	16
endif	; LCD


LanguageTypes	db	7,  "English"
		db	6,  "French"
		db	5,  "Dutch"
		db	6,  "German"
		db	7,  "Swedish"
		db	7,  "Finnish"
		db	7,  "Spanish"
		db	10, "Portuguese"
		db	7,  "Italian"
		db	0


; English Ini Message Table

IniMsgTable	dw	offset	MOUSE:ParseStrings	; Main parse strings
		dw	offset	MOUSE:MouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:MemoryTypes	; Locations in Memory
		dw	offset	MOUSE:TrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:AccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:LCDKeyWords	; LCD parameters
		dw	offset	MOUSE:PointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:PointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD

IniTableSize	EQU	($ - IniMsgTable)

; French Ini Message Table

FIniMsgTable	dw	offset	MOUSE:FParseStrings	; Main parse strings
		dw	offset	MOUSE:FMouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:FMemoryTypes	; Locations in Memory
		dw	offset	MOUSE:FTrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:FAccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:FLCDKeyWords	; LCD parameters
		dw	offset	MOUSE:FPointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:FPointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD

; Dutch Ini Message Table

NlIniMsgTable	dw	offset	MOUSE:NlParseStrings	; Main parse strings
		dw	offset	MOUSE:NlMouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:NlMemoryTypes	; Locations in Memory
		dw	offset	MOUSE:NlTrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:NlAccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:NlLCDKeyWords	; LCD parameters
		dw	offset	MOUSE:NlPointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:NlPointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD

; German Ini Message Table

DIniMsgTable	dw	offset	MOUSE:DParseStrings	; Main parse strings
		dw	offset	MOUSE:DMouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:DMemoryTypes	; Locations in Memory
		dw	offset	MOUSE:DTrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:DAccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:DLCDKeyWords	; LCD parameters
		dw	offset	MOUSE:DPointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:DPointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD

; Swedish Ini Message Table

SIniMsgTable	dw	offset	MOUSE:SParseStrings	; Main parse strings
		dw	offset	MOUSE:SMouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:SMemoryTypes	; Locations in Memory
		dw	offset	MOUSE:STrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:SAccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:SLCDKeyWords	; LCD parameters
		dw	offset	MOUSE:SPointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:SPointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD

; Finnish Ini Message Table

SFIniMsgTable	dw	offset	MOUSE:SFParseStrings	; Main parse strings
		dw	offset	MOUSE:SFMouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:SFMemoryTypes	; Locations in Memory
		dw	offset	MOUSE:SFTrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:SFAccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:SFLCDKeyWords	; LCD parameters
		dw	offset	MOUSE:SFPointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:SFPointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD

; Spanish Ini Message Table

EIniMsgTable	dw	offset	MOUSE:EParseStrings	; Main parse strings
		dw	offset	MOUSE:EMouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:EMemoryTypes	; Locations in Memory
		dw	offset	MOUSE:ETrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:EAccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:ELCDKeyWords	; LCD parameters
		dw	offset	MOUSE:EPointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:EPointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD

; Portugeese Ini Message Table

PIniMsgTable	dw	offset	MOUSE:PParseStrings	; Main parse strings
		dw	offset	MOUSE:PMouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:PMemoryTypes	; Locations in Memory
		dw	offset	MOUSE:PTrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:PAccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:PLCDKeyWords	; LCD parameters
		dw	offset	MOUSE:PPointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:PPointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD

; Italian Ini Message Table

IIniMsgTable	dw	offset	MOUSE:IParseStrings	; Main parse strings
		dw	offset	MOUSE:IMouseTypes	; Types of Mice
		dw	offset	MOUSE:LanguageTypes	; Supported Languages
		dw	offset	MOUSE:IMemoryTypes	; Locations in Memory
		dw	offset	MOUSE:ITrueFalseTypes	; TRUE/FALSE, ON/OFF, YES/NO
		dw	offset	MOUSE:IAccelKeyWords	; Acceleration parameters

ifdef	LCD
		dw	offset	MOUSE:ILCDKeyWords	; LCD parameters
		dw	offset	MOUSE:IPointerSizes	; SMALL/MEDIUM/LARGE
		dw	offset	MOUSE:IPointerColors	; NORMAL/REVERSE/TRANSPARENT
endif	; LCD


;
; P A R S E    S T R I N G S
;

; English Parse Strings


ParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

MouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

MemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

TrueFalseTypes	db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

AccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
LCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

PointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

PointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD


; French Parse Strings

FParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

FMouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

FMemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

FTrueFalseTypes	db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

FAccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
FLCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

FPointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

FPointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD


; Dutch Parse Strings

NlParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

NlMouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

NlMemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

NlTrueFalseTypes db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

NlAccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
NlLCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

NlPointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

NlPointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD


; German Parse Strings

DParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

DMouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

DMemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

DTrueFalseTypes	db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

DAccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
DLCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

DPointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

DPointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD


; Swedish Parse Strings

SParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

SMouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

SMemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

STrueFalseTypes	db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

SAccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
SLCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

SPointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

SPointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD


; Finnish Parse Strings

SFParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

SFMouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

SFMemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

SFTrueFalseTypes db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

SFAccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
SFLCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

SFPointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

SFPointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD


; Spanish Parse Strings

EParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

EMouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

EMemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

ETrueFalseTypes	db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

EAccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
ELCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

EPointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

EPointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD


; Portugeese Parse Strings

PParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

PMouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

PMemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

PTrueFalseTypes	db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

PAccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
PLCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

PPointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

PPointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD


; Italian Parse Strings

IParseStrings	db	9,  "MouseType"
		db	8,  "Language"		; Can't be localized
		db	21, "HorizontalSensitivity"
		db	19, "VerticalSensitivity"
		db	15, "DoubleThreshold"
		db	25, "ActiveAccelerationProfile"
		db	13, "InterruptRate"
		db	18, "CursorDisplayDelay"
		db	6,  "Memory"
		db	21, "HardwareCursorSupport"
		db	18, "ForceDefaultCursor"
		db	13, "RotationAngle"
		db	13, "PrimaryButton"
		db	15, "SecondaryButton"
		db	9,  "ClickLock"
		db	22, "[AccelerationProfile1]"
		db	22, "[AccelerationProfile2]"
		db	22, "[AccelerationProfile3]"
		db	22, "[AccelerationProfile4]"

ifdef	LCD
		db	12, "[DOSPointer]"
		db	16, "[WindowsPointer]"
endif	; LCD

		db	11, "PhoenixBIOS"
		db	0

IMouseTypes	db	3, "Bus"
		db	6, "Serial"
		db	6, "Inport"
		db	3, "PS2"
		db	3, "MSX"
		db	0

IMemoryTypes	db	6, "LowMem"
		db	5, "HiMem"
		db	3, "EMM"
		db	0

ITrueFalseTypes	db	5, "False"
		db	4, "True"
		db	3, "Off"
		db	2, "On"
		db	2, "No"
		db	3, "Yes"
		db	0

IAccelKeyWords	db	5, "Label"
		db	8, "Movement"
		db	6, "Factor"
		db	0

ifdef	LCD
ILCDKeyWords	db	11, "PointerSize"
		db	12, "PointerColor"
		db	6,  "Growth"
		db	9,  "Threshold"
		db	5,  "Delay"
		db	0

IPointerSizes	db	5, "Small"
		db	6, "Medium"
		db	5, "Large"
		db	0

IPointerColors	db	6, "Normal"
		db	7, "Reverse"
		db	11, "Transparent"
		db	0
endif	; LCD

