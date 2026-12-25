;
; I N C L U D E S
;

	include	versnums.inc		; Actual version numbers
	include	version.inc		; Version macros and conditional
					; assembly flags.
	include	optimize.inc		; Optimizations

;
; E Q U A T E S
;

MDCPattern	equ	'TH'		; Pattern used when checking if
					; mouse driver already installed
SENS_SCALAR	EQU	256		; All values in the array SenTable
					; have been multiplied by SENS_SCALAR

if	Intl AND NOT IBM
MaxLanguage	EQU	8		; Max # of supported languages
					; NOTE:  International language code
					; #9 is reserved for Korean Hangeul
					; #10 is reserved for Japanese
endif	; Intl AND NOT IBM

if	sysdrv
DD_INIT		EQU	0		; Command code for INIT function
B$DONE		EQU	0000000100000000B
;B$BUSY		EQU	0000001000000000B
B$ERROR		EQU	1000000000000000B
B$UnknownUnit	EQU	1
B$DNR		EQU	2
B$UnknownCommand EQU	3
B$GeneralFailure EQU	0CH
MAX_FUNCTION	EQU	16		; Maximum function number
					; (Output Until Busy function)
endif	; sysdrv

EDGE_STICKYNESS	equ	16		; This is the amount that the cursor
					; must be pulled away from the edge
					; of the virtual screen.  See the 
    					; comment at 'normx' procedure.

CRTPort2	equ	3b0h		; Genius CRT control port #2
MDSModeMask	equ	00000001b	; 1 = MDS mode, 0 = IBM mode

FASTDELAY1	equ	7		; Used with DelayTime1 (7=385msecs)
SLOWDELAY1	equ	19		; Used with DelayTime1 (19=1045msecs)
FASTDELAY2	equ	6		; Used with DelayTime2 (6=330msecs)
SLOWDELAY2	equ	18		; Used with DelayTime2 (18=990msecs)

AXStackPosition	equ	18		; Position of AX on the save stack
					; Warning!!  This value must change
					; if the position of AX changes

if	comdrv
distance	equ	(offset MOUSE:Int33Stub - 5CH)
endif	; comdrv

if2	; Pass 2 of the assembler
.errnz	(AXStackPosition - SIZE stack_vars)
endif	; Pass 2 of the assembler

VMD_Device_ID	equ	0CH		; Used with Win 386 3.0
PCJrMachineCode	equ	0fdh		; Machine byte code for PC Jr
PCATMachineCode	equ	0fch		; Machine byte code for PC AT

screen_segment	equ	0b800h		; Segment of graphics screen
odd_even	equ	2000h		; Bytes separating odd-even scan lines
					; 0 = odd-even scan line contiguous
x_mask		equ	0fff8h		; Default mode mask x (usually ffffh)
y_mask		equ	0fff8h		; Default mode mask y (usually ffffh)

DEFAULT_X_MICKEY_TO_8_PIXEL_RATIO 	equ	8	;X Mickey:Pixel = 1:1
DEFAULT_Y_MICKEY_TO_8_PIXEL_RATIO	equ	16	;Y Mickey:Pixel = 2:1

addrPort_6845	equ	3d4h		; I/O port to 6845 chip
default_thresh	equ	64		; Default speed threshold [mickys/sec]

ifdef	LCD
SMALL		equ	0		; Values for fLCDSolution
MEDIUM		equ	1
LARGE		equ	2

NORMAL		equ	0		; Values for fLCDColor
INVERSE		equ	1
XORCOLOR	equ	2
endif	; LCD

maxcurht	equ	16		; Number of scan lines in cursor
maxcurwd	equ	5		; Width of cursor in bytes
					; (I think maxcurwd should be 3,
					; fix it later)
maxcursize	equ	(maxcurht * maxcurwd) ; Maximum cursor size
maxbufht	equ	20		; Number of scan lines in screen buf
maxbufwd	equ	(maxcurwd + 2)	; Width of screen buffer
					; [values too large will mess up!!!!!]
maxbufsize	equ	(maxbufht * maxbufwd) ; Maximum screen buffer size

NumAltUsr	equ	3		; Max number of alternate user routines

DfltTextAndMask equ	1111111111111111b ; Default text_and_mask
DfltTextXorMask equ	0111011100000000b ; Default text_xor_mask

CardTypeUnknown	equ	0		; Unknown card type flag
CTEga		equ	1		; EGA card
CT3270		equ	2		; 3270 card
CTVHR		equ	3		; VHR card
CTHercules	equ	4		; On a Hercules card

BusIOAddr	equ	23ch		; Bus mouse i/o address
BusMinTicks	equ	20		; Min ticks per second
BusMaxTicks	equ	40		; Max ticks per second

MaxInPort	equ	2		; Only two InPort ports available

MouseStatusReg	equ	0		; Internal mouse status register address
Data1Reg	equ	1		; Internal data1 register address
Data2Reg	equ	2		; Internal data2 register address
ModeReg 	equ	7		; Internal mode register address
TestRegEnb	equ	40h		; Enable test register
ChipReset	equ	80h		; Reset bit value in address
					; pointer register
ChipCode	equ	0deh		; Chip type code in identification
					; register
MSXMode 	equ	40h		; MSX mode in mode register bits 7 & 6
Hold		equ	20h		; Hold is bit 5 of mode register
TimerIntEnable	equ	10h		; Timer interrupt enable is bit 4 of
					; mode reg
DataIntEnable	equ	08h		; Data interrupt enable is bit 3 of
					; mode reg
ChipIntMode	equ	DataIntEnable	; Chip interrupt is by data
Hz30		equ	01h		; Timer select value for 30Hz in
					; mode register
Hz0INTR0	equ	00000b		; Timer select value for 0Hz no
					; interrupts
Hz0INTR1	equ	00110b		; Timer select value for 0Hz forced
					; interrupt
					; bits 2-0
ChipIOHigh	equ	23ch		; Highest possible chip I/O port base
					; address
ChipIOLow	equ	230h		; Lowest possible chip I/O port base
					; address

;
;	PC specific equates
;

AckPort1	equ	020h		; 8259 acknowledge port (irq's 0-7)
AckPort2	equ	0a0h		; 8259 acknowledge port (irq's 8-15)
MaskPort1	equ	021h		; 8259 mask port (irq's 0-7)
MaskPort2	equ	0a1h		; 8259 mask port (irq's 8-15)
eoi		equ	20h		; 8259 end of interrupt

IntRequestRegSlct	equ	0ah	; 8259 interrupt request register sel
InServiceRegSlct	equ	0bh	; 8259 in service register select value

;
;	EGA/VGA equates
;

EgaSaveRecursionLimit equ 3		; How many recursion levels allowed
					; for SaveState/RestoreState

EgaDefMode	equ	00000001b	; Default mode reg
EgaOEMode	equ	00010000b	; Odd even mode reg
EgaDefMisc	equ	00000101b	; Default misc reg
EgaOEMisc	equ	00000111b	; Odd even misc reg

EGA_TEXT_SEG	EQU	0B000H		; Text seg location in EGA/VGA mode 0-6
EGA_TEXT_SEG2	EQU	0B800H		; Text seg location in EGA/VGA mode 7
EGA_GRAF_SEG	EQU	0A000H		; Graphics seg in EGA/VGA mode DH-13H

if1	; Code is dependent on these constants ending with 00H
.errnz	(EGA_TEXT_SEG AND 0FFH)
.errnz	(EGA_TEXT_SEG2 AND 0FFH)
.errnz	(EGA_GRAF_SEG AND 0FFH)
endif	; Pass 1 of the assembler

EGA_BASE	equ	300h		; EGA base address

ReadRegNum		EQU	0F0H	; Function numbers for shadow reg functions
WriteRegNum		EQU	0F1H
ReadRegisterRange	EQU	0F2H
WriteRegisterRange	EQU	0F3H
InquireDriverNum	EQU	0FAH

;
; Equates from egaint10
;

MajorEGAInt10Version	EQU	1	; Major revision (decimal)
MinorEGAInt10Version	EQU	82	; Minor rev (decimal 1/100ths)

AttCtrlAddrReg		EQU	3C0H	; Attribute Control Address Register
MiscOutputRegW		EQU	3C2H	; Miscellaneous Output Register (Write)
SequencerReg		EQU	3C4H	; Sequencer Address Register
FeatureCtrlRegR		EQU	3CAH	; Feature Control Register (Read)
Graphics2PositionReg	EQU	3CAH	; Graphics 2 Position Register
MiscOutputRegR		EQU	3CCH	; Miscellaneous Output Register (Read)
Graphics1PositionReg	EQU	3CCH	; Graphics 1 Position Register
GraphicsCtrlAddrReg	EQU	3CEH	; Graphics Control Address Register
CRTCtrlColor		EQU	3D4H	; CRT Controller Register
FeatureCtrlRegW		EQU	3DAH	; Feature Control Register (Write)
PaletteAddressSource	EQU	00100000b

NumPtrData		EQU	4	; # of External Registers
NumCRTCRegs		EQU	19H	; # of CRT Controller Registers
NumSeqRegs		EQU	5H	; # of Sequencer Registers
NumGraphicsRegs		EQU	9H	; # of Graphics Controller Regs

SequencerClMReg		EQU	1
GraphicsMiscReg		EQU	6	; Miscellaneous reg offset in gc
NumAttrRegs		EQU	15H	; # of Attribute Controller Regs
EGAShadowStart		EQU	0F0H	; First EGA Shadow Routine Number
EGAShadowEnd		EQU	0FAH	; Last EGA Shadow Routine Number

;
; Non visible EGA/VGA memory layout
;
; Basic Interpreter gets first two bytes for current use (reserved space)
; Basic Interpreter gets next two bytes for future use (reserved space)
; EGA.SYS latch save area byte (reserved space)
; Mouse latch save area byte (reserved space)
; Remaining reserved space
; Cursor save area
; Buffer for screen under the cursor
;

EGAVideoReservedSize EQU 16

NonVisibleStartOff_D EQU (320 / 8) * 200
NonVisibleStartOff_E EQU (640 / 8) * 200
NonVisibleStartOff_F_10 EQU (640 / 8) * 350
NonVisibleStartOff_11 EQU (640 / 8) * 480
NonVisibleStartOff_12 EQU (640 / 8) * 480
NonVisibleStartOff_13 EQU (320 / 8) * 200 * 8	; * 8 because of 256 colors

EGALatchOff_D	EQU	NonVisibleStartOff_D + 4
EGALatchOff_E	EQU	NonVisibleStartOff_E + 4
EGALatchOff_F_10 EQU	NonVisibleStartOff_F_10 + 4
EGALatchOff_11	EQU	NonVisibleStartOff_11 + 4
EGALatchOff_12	EQU	NonVisibleStartOff_12 + 4
EGALatchOff_13	EQU	NonVisibleStartOff_13 + 4

MouseLatchOff_D	EQU	EGALatchOff_D + 1
MouseLatchOff_E	EQU	EGALatchOff_E + 1
MouseLatchOff_F_10 EQU	EGALatchOff_F_10 + 1
MouseLatchOff_11 EQU	EGALatchOff_11 + 1
MouseLatchOff_12 EQU	EGALatchOff_12 + 1
MouseLatchOff_13 EQU	EGALatchOff_13 + 1

CursorSaveOff_D	EQU	NonVisibleStartOff_D + EGAVideoReservedSize
CursorSaveOff_E	EQU	NonVisibleStartOff_E + EGAVideoReservedSize
CursorSaveOff_F_10 EQU	NonVisibleStartOff_F_10 + EGAVideoReservedSize
CursorSaveOff_11 EQU	NonVisibleStartOff_11 + EGAVideoReservedSize
CursorSaveOff_12 EQU	NonVisibleStartOff_12 + EGAVideoReservedSize
CursorSaveOff_13 EQU	NonVisibleStartOff_13 + EGAVideoReservedSize

;
; All of the following offset additions should be maxcursize except mode 13
;	which should be ?.  Fix this later.
;

ifdef	LCD
BufferSaveOff_D	EQU	CursorSaveOff_D + maxcursize
BufferSaveOff_E	EQU	CursorSaveOff_E + maxcursize
BufferSaveOff_F_10 EQU	CursorSaveOff_F_10 + maxcursize
BufferSaveOff_11 EQU	CursorSaveOff_11 + maxcursize
BufferSaveOff_12 EQU	CursorSaveOff_12 + maxcursize
BufferSaveOff_13 EQU	CursorSaveOff_13 + 180h
else	; NOT LCD
BufferSaveOff_D	EQU	CursorSaveOff_D + 90H
BufferSaveOff_E	EQU	CursorSaveOff_E + 90H
BufferSaveOff_F_10 EQU	CursorSaveOff_F_10 + 0A0H
BufferSaveOff_11 EQU	CursorSaveOff_11 + 90H
BufferSaveOff_12 EQU	CursorSaveOff_12 + 90H
BufferSaveOff_13 EQU	CursorSaveOff_13 + 180H
endif	; NOT LCD

;
;	Sequencer Registers Used
;

SEQ_ADDR	equ	0C4h		; Sequencer addr register
SEQ_DATA	equ	0C5h		; Sequencer data register

SEQ_MAP_MASK	equ	02h		; Write Plane Enable Mask
MM_C0		equ	00000001b	; C0 plane enable
MM_C1		equ	00000010b	; C1 plane enable
MM_C2		equ	00000100b	; C2 plane enable
MM_C3		equ	00001000b	; C3 plane enable
MM_ALL		equ	00001111b	; All planes

;
;	Graphics Controller Registers Used
;

GRAF_CONT	equ	0CEh		; Port for graphics controller
GRAF_ADDR	equ	0CEh		; Controller addr register
;GRAF_SET_RESET	equ	00h		; Set/Reset Plane Color
GRAF_ENAB_SR	equ	01h		; Set/Reset Enable
GRAF_COL_COMP	equ	02h		; Color Compare Register
GRAF_DATA_ROT	equ	03h		; Data Rotate Register

;DR_ROT_CNT	equ	00000111b	; Data Rotate Count
DR_SET		equ	00000000b	; Data Unmodified
DR_AND		equ	00001000b	; Data ANDed with latches
DR_OR		equ	00010000b	; Data ORed with latches
DR_XOR		equ	00011000b	; Data XORed with latches

GRAF_READ_MAP	equ	04h		; Read Map Select Register
;RM_C0		equ	00000000b	; Read C0 plane
RM_C1		equ	00000001b	; Read C1 plane
RM_C2		equ	00000010b	; Read C2 plane
RM_C3		equ	00000011b	; Read C3 plane

GRAF_MODE_REG	equ	05h		; Mode Register
;M_PROC_WRITE	equ	00000000b	; Write processor data rotated
M_LATCH_WRITE	equ	00000001b	; Write latched data
M_COLOR_WRITE	equ	00000010b	; Write processor data as color
M_AND_WRITE	equ	00000011b	; Write (procdata AND bitmask)
;M_DATA_READ	equ	00000000b	; Read selected plane
M_COLOR_READ	equ	00001000b	; Read color compare

GRAF_BIT_MASK	equ	08h		; Bit mask register

MR_SET		equ	01h		; Writethrough mode

tics_per_sec	equ	35		; Packets per second, close enough
chip1_tics_per_sec equ	35		; Packets per second for speed 1
chip2_tics_per_sec equ	50		; Packets per second for speed 2
chip3_tics_per_sec equ	100		; Packets per second for speed 3
chip4_tics_per_sec equ	200		; Packets per second for speed 4
defval		equ	10000010b	; 1200 baud, no par, 1 stop, 7 bit

MouseTypeNone	equ	0		; No Mouse
MouseTypeBus	equ	1		; Bus Mouse
MouseTypeSer	equ	2		; Serial Mouse
MouseTypeChip	equ	3		; Chip Mouse
MouseTypeIBM	equ	4		; IBM Mouse

if	HP
MouseTypeHP	equ	5		; HP Mouse
endif	; HP

if	AMSTRAD
MouseTypeAmstrad equ	6		; Amstrad Mouse
endif	; AMSTRAD

ifdef	V820
FirstMouseType		equ	0000000000000001b

FindInport1Mouse	equ	0000000000000001b
FindInport2Mouse	equ	0000000000000010b
FindInport3Mouse	equ	0000000000000100b
FindInport4Mouse	equ	0000000000001000b
FindBusMouse		equ	0000000000010000b
FindPS2Mouse		equ	0000000000100000b
FindSerial1Mouse	equ	0000000001000000b
FindSerial2Mouse	equ	0000000010000000b
FindSerial3Mouse	equ	0000000100000000b
FindSerial4Mouse	equ	0000001000000000b

LastMouseType		equ	0000001000000000b

FindAllMice		equ	1000001111111111b
FindOnlyOneMouse	equ	1000000000000000b
endif	; V820

;
; Bit definitions for function 36 extended call (function 37)
;

ComSysBit	EQU	10000000B	; 0 = .COM, 1 = .SYS
OldNewDriver	EQU	01000000B	; 0 = Old style, 1 = Segmented driver
TextGraphicsBit	EQU	00100000B	; 0 = Text, 1 = Graphics
TextTypeBit	EQU	00010000B	; 0 = Software cursor, 1 = Hardware

;
; Definitions for warning and error exit codes
;

if	comdrv
SuccessfulInstall	EQU	0
WarningAlreadyInstalled	EQU	1
WarningEnabled		EQU	2
WarningDisabled		EQU	3
WarningReserved1	EQU	4
WarningReserved2	EQU	5
WarningReserved3	EQU	6
WarningReserved4	EQU	7
WarningReserved5	EQU	8
WarningGeneral		EQU	9
ErrorChangePort		EQU	10
ErrorBadParameter	EQU	11
ErrorCantUnload		EQU	12
ErrorMenuNoDsbl		EQU	13
ErrorCntlNoDsbl		EQU	14
ErrorInternalError	EQU	15
ErrorNotFound		EQU	16
ErrorIntrptMiss		EQU	17
ErrorIntrptMult		EQU	18
ErrorReserved1		EQU	19
ErrorReserved2		EQU	20
ErrorReserved3		EQU	21
ErrorReserved4		EQU	22
ErrorReserved5		EQU	23
ErrorReserved6		EQU	24
ErrorGeneral		EQU	25
endif	; comdrv

;
; Defined video mode numbers for functions 40 and 41
;

Mode0		EQU	0		; 40-by-25 16-color alphanumeric,
					; color burst disabled
Mode1		EQU	1		; 40-by-25 16-color alphanumeric,
					; color burst enabled
Mode2		EQU	2		; 80-by-25 16-color alphanumeric,
					; color burst disabled
Mode3		EQU	3		; 80-by-25 16-color alphanumeric,
					; color burst enabled
Mode4		EQU	4		; 320-by-200 4-color graphics,
					; color burst enabled
Mode5		EQU	5		; 320-by-200 4-color graphics,
					; color burst disabled
Mode6		EQU	6		; 640-by-200 2-color graphics,
					; color burst enabled
Mode7		EQU	7		; 80-by-25 monochrome alphanumeric
					; (MDA, Hercules, EGA, and VGA only)
Mode8		EQU	8		; 160-by-200 16-color graphics
					; (PCjr only)
Mode9		EQU	9		; 320-by-200 16-color graphics
					; (PCjr only)
Mode0AH		EQU	0AH		; 640-by-200 4-color graphics
					; (PCjr only)
Mode0BH		EQU	0BH		; Reserved (used by EGA BIOS
					; function 11H)
Mode0CH		EQU	0CH		; Reserved (used by EGA BIOS
					; function 11H)
Mode0DH		EQU	0DH		; 320-by-200 16-color graphics
					; (EGA and VGA only)
Mode0EH		EQU	0EH		; 640-by-200 16-color graphics
					; (EGA and VGA only)
Mode0FH		EQU	0FH		; 640-by-350 monochrome graphics
					; (EGA and VGA only)
Mode10H		EQU	10H		; 640-by-350 16-color-graphics
					; (VGA, EGA with at least 128 KB)
					; 640-by-350 4-color graphics
					; (64 KB EGA)
Mode11H		EQU	11H		; 640-by-480 2-color graphics
					; (MCGA, VGA only)
Mode12H		EQU	12H		; 640-by-480 16-color graphics
					; (VGA only)
Mode13H		EQU	13H		; 320-by-200 256-color graphics
					; (MCGA and VGA only)

SpecialMode0	EQU	20H		; 40-by-25 16-color alphanumeric,
					; color burst disabled
					; (Same as Mode0, but need to
					; distinguish this from end of
					; enumeration return)
HerculesPage0Mode EQU	21H		; 720-by-348 2-color graphics
					; (Hercules card page 0)
HerculesPage1Mode EQU	22H		; 720-by-348 2-color graphics
					; (Hercules card page 1)
GeniusVHRMode	EQU	23H		; 1008-by-728 2-color graphics,
					; (Genius VHR)
VectraMode	EQU	24H		; HP Vectra
IBM8514Mode	EQU	25H		; 1024-by-768 16-color graphics,
					; (IBM 8514 or IBM XGA)
Genius66Mode	EQU	26H		; 66 line text mode for Genius
PC3270Mode	EQU	30H		; PC 3270
OlivettiMode	EQU	40H		; 640-by-400 16-color grey scale
					; graphics, (ATT/Olivetti)
ToshibaMode	EQU	74H		; 640-by-400 16-color grey scale
					; graphics, (Toshiba T2100/T3100)
EricssonMode	EQU	7EH		; Ericsson

Mode18H		EQU	18H		; 132-by-43 mono text (Compaq StarLight)
Mode19H		EQU	19H		; 132-by-25 mono text (Compaq StarLight)
Mode1AH		EQU	1AH		; 132-by-28 mono text (Compaq StarLight)
Mode1BH		EQU	1BH		; 132-by-50 mono text (Compaq StarLight)
Mode1CH		EQU	1CH		; 132-by-60 mono text (Compaq StarLight)
Mode22H		EQU	22H		; 132-by-43 color text (Compaq StarLight)
Mode23H		EQU	23H		; 132-by-25 color text (Compaq StarLight)
Mode24H		EQU	24H		; 132-by-28 color text (Compaq StarLight)
Mode27H		EQU	27H		; 132-by-50 color text (Compaq StarLight)
Mode28H		EQU	28H		; 132-by-60 color text (Compaq StarLight)

Mode40H		EQU	40H		; 80x43 Color Text Mode (8x8 font)
Mode41H		EQU	41H		; 132x25 Color Text Mode (8x14 font)
Mode42H		EQU	42H		; 132x43 Color Text Mode (8x8 font)
Mode43H		EQU	43H		; 80x60 Color Text Mode	(8x8 font)
Mode44H		EQU	44H		; 100x60 Color Text Mode (8x8 font)
Mode45H		EQU	45H		; 132x28 Color Text Mode (8x14 font)
Mode60H		EQU	60H		; 752x410x16 Color Graphics Mode
Mode61H		EQU	61H		; 720x540x16 Color Graphics Mode
Mode62H		EQU	62H		; 800x600x16 Color Graphics Mode

ifdef	V820
Mode63H		EQU	63H		; 1024x768x2 Color Graphics Mode
Mode64H		EQU	64H		; 1024x768x4 Color Graphics Mode
Mode65H		EQU	65H		; 1024x768x16 Color Graphics Mode
Mode66H		EQU	66H		; 640x400x256 Color Graphics Mode
Mode67H		EQU	67H		; 640x480x256 Color Graphics Mode
Mode68H		EQU	68H		; 720x540x256 Color Graphics Mode
Mode69H		EQU	69H		; 800x600x256 Color Graphics Mode
Mode6AH		EQU	6AH		; 1024x768x256 Color Graphics Mode
else	; NOT V820
Mode66H		EQU	66H		; 640x400x256 Color Graphics Mode
Mode67H		EQU	67H		; 640x480x256 Color Graphics Mode
endif	; NOT V820

					; 82C452 extended video modes
Mode60H		EQU	60H		; 132x25 Text Mode
Mode61H		EQU	61H		; 132x50 Text Mode
Mode6EH		EQU	6EH		; 720x540x16 color Graphics Mode
Mode6FH		EQU	6FH		; 768x576x16 color Graphics Mode
Mode70H		EQU	70H		; 800x600x16 color Graphics Mode
Mode71H		EQU	71H		; 960x720x16 color Graphics Mode
Mode72H		EQU	72H		; 1024x768x16 color Graphics Mode
Mode78H		EQU	78H		; 640x400x256 color Graphics Mode
Mode79H		EQU	79H		; 640x480x256 color Graphics Mode
Mode7AH		EQU	7AH		; 720x540x256 color Graphics Mode
Mode7BH		EQU	7BH		; 768x576x256 color Graphics Mode
;Mode7CH	EQU	7CH		; 800x600x256 color Graphics Mode

;
; Some Equates needed for 82c452 VGA
;

;------------------------------------------------------------------------
;	82C452 VGA equates
;------------------------------------------------------------------------

PCVGA_SETUP	equ	46E8H		; VGA Setup Port for PC/AT
MCVGA_SETUP	equ	0094H		; VGA Setup Port for Microchannel
ENABLE_EXT_REGS	equ	0103H		; Enable Extended Register Port
CHIPS_ID_REG	equ	0104H		; CHIPS VGA Id Register Port
CHIPS_VGA_ID	equ	0A5H		; CHIPS VGA Id Bit Pattern

EXTR_ADDR	equ	0D6H		; Extended Registers Address Port
EXTR_DATA	equ	(EXTR_ADDR + 1)	; Extended Registers Data Port

MCRTC_ADDR	equ	0B4H		; Mono CRT Controller Address Port
MCRTC_DATA	equ	(MCRTC_ADDR + 1); Mono CRT Controller Data Port

CCRTC_ADDR	equ	0D4H		; Color CRT Controller Address Port
CCRTC_DATA	equ	(CCRTC_ADDR + 1); Color CRT Controller Data Port

ATTR_ADDR	equ	0C0H		; Attribute Controller Address Port
ATTR_DATA	equ	(ATTR_ADDR + 1)	; Attribute Controller Data Port

MISC_OUT_R	equ	0CCH		; Miscellaneous Output Register
					; Read Port
MISC_OUT_W	equ	0C2H		; Miscellaneous Output Register
					; Write Port

MINPST1_ADDR	equ	0BAH		; Mono Input Status Port 1 Address
CINPST1_ADDR	equ	0DAH		; Mono Input Status Port 1 Address

;
;----------------- Sprite Registers -------------------------------------
;

SPRT_SADDR_HIGH	equ	30H		; Start Address High Register
SPRT_SADDR_LOW	equ	31H		; Start Address Low Register
SPRT_END_ADDR	equ	32H		; End Address Register
SPRT_XPOS_HIGH	equ	33H		; Position X High Register
SPRT_XPOS_LOW	equ	34H		; Position X Low Register
SPRT_YPOS_HIGH	equ	35H		; Position Y High Register
SPRT_YPOS_LOW	equ	36H		; Position Y Low Register
SPRT_MODE_CNTL	equ	37H		; Mode Control Register
SPRT_COLOR_MASK	equ	38H		; Color Mask Register
SPRT_COLOR_0	equ	39H		; Color 0 Register
SPRT_COLOR_1	equ	3AH		; Color 1 Register

;
;-------------------- default values in sprite registers
;

DEF_LENGTH	equ	32		; cursor height is 32 pixels
DEF_COLOR_MASK	equ	0FFH		; color mask to enable all bits in
					; the color
DEF_COLOR_0	equ	0		; XOR mask color is black
DEF_COLOR_1	equ	3FH		; AND mask color is white
VIDEO_MEM_OFFSET equ	(0ff40h / 4)	; Offset of sprite data in
					; offscreen video memory.
					; With value (0ff40 / 4) Sprite data
					; will be loaded in last 64
					; bytes of 64K Planar (256K) Page
SPAGE_VIDEO_MEM_OFFSET equ	07fd0h 	; Offset of sprite data in
					; offscreen video memory of second
					; video page / 4.
					; With value (1ff40 / 4) Sprite data
					; will be loaded in last 64
					; bytes of second 64K Planar(256K) Page

;
; Ballistic equates
;

ACCEL_SCALAR	EQU	16		; All values in AccelTable have been
					; multiplied by this amount
MAX_COUNTS	EQU	32		; Maximum number of counts for a curve
NUM_CURVES	EQU	 4		; Number of curves supported

MAX_NAME_LEN	EQU	16		; Length of an acceleration curve name
; Code is dependent on MAX_NAME_LEN being 16 in length
.errnz	(MAX_NAME_LEN - 16)

		; Ballistic Table Sizes
SIZE_AccelTable	EQU	NUM_CURVES * MAX_COUNTS
SIZE_CountTable	EQU	NUM_CURVES * MAX_COUNTS
SIZE_NamesTable	EQU	NUM_CURVES * MAX_NAME_LEN
SIZE_CurveCounts EQU	NUM_CURVES

DEFAULT_CURVE	EQU	1		; Default active curve number
COUNT_DIVISOR	EQU	SENS_SCALAR * ACCEL_SCALAR

if	HP
T_KC_BUTTON	equ	09h		; Indicates button data
D_REL_X		equ	28h		; Offset of X data in describe record
D_REL_Y		equ	2ah		; Offset of Y data in describe record
D_SIZE_X	equ	20h		; Offset of maximum abs x of device
D_SIZE_Y	equ	22h		; Offset of maximum abs y of device
D_PROMPTS	equ	17h		; Offset of number of buttons
else	; NOT HP
number_buttons	equ	2		; 2 always for non HP
endif	; NOT HP

ifndef	V820
;  Expanded Memory Function Numbers
EMM_GetStatus		EQU	40h	; Is memory manager present?
EMM_GetPageSegment	EQU	41h	; Get page frame segment address
EMM_GetFreePageCount	EQU	42h	; Get # free pages and total pages
EMM_AllocPage		EQU	43h	; Allocate pages
EMM_MapPage		EQU	44h	; Map pages to active memory
EMM_DeallocPage		EQU	45h	; Deallocate pages
EMM_GetVersion		EQU	46h	; Get version number of memory manager
EMM_SavePageMap		EQU	47h	; Save current memory map
EMM_RestorePageMap	EQU	48h	; Restore last memory map

MAXMOUSEPAGES		EQU	2	; Number of pages to alloc for mouse

endif	; NOT V820

if	AMSTRAD
;
; mouse X and Y coordinate registers
; ----------------------------------
;
mouseXregister	equ	078h		; X register
mouseYregister	equ	07Ah		; Y register

bit15		equ	08000h
bit14		equ	04000h
bit13		equ	02000h
bit12		equ	01000h
bit11		equ	00800h
bit10		equ	00400h
bit9		equ	00200h
bit8		equ	00100h
bit7		equ	80h
bit6		equ	40h
bit5		equ	20h
bit4		equ	10h
bit3		equ	08h
bit2		equ	04h
bit1		equ	02h
bit0		equ	01h

M_DX		equ	mouseXregister ;mouse delta x 
M_DY		equ	mouseYregister ;mouse delta y

;
; Mouse interupt condition bit mask definition
;
					; Bit No. User interupt condition
MASK_MOVE	equ	00000001B	; 0 	  mouse movement
MASK1_DOWN	equ	00000010B	; 1	  button 1 pressed
MASK1_UP	equ	00000100B	; 2	  button 1 released
MASK2_DOWN	equ	00001000B	; 3 	  button 2 pressed
MASK2_UP	equ	00010000B	; 4	  button 2 released
					; 5-15	  not used
MASK1		equ	mask1_up + mask1_down
MASK2		equ	mask2_up + mask2_down
;
; mouse button scan codes as supplied by the ROS
;
BUT1DOWN	equ	000H
BUT1UP		equ	080H
BUT2DOWN	equ	001H
BUT2UP		equ	081H

endif	; AMSTRAD

ifdef	Arabic
;
; Some useful equates
;
null            equ     0
on              equ     1
off             equ     0
arabic_lang     equ     1
latin_lang      equ     0

TICKS_COUNT     equ     1
ARAMOUSE_API    equ     0a0h
ActiveBiDiApi   equ     05
DeActiveBiDiApi equ     06

ifdef   Hebrew
  ARAMOUSE_VER    equ     0102h        ; revision "1.2" for hebrew mouse driver
  ADOS_VER        equ     0102h        ; revision "1.2" for hebrew MS-DOS
else	; NOT Hebrew
  ARAMOUSE_VER    equ     0102h        ; revision "1.2" for arabic mouse driver
  ADOS_VER        equ     0102h        ; revision "1.2" for arabic MS-DOS
endif	; NOT Hebrew

;
; Parameters passing in "C" type
;
narg1           equ     4            ; near argument #1 (after near call)
narg2           equ     narg1+2      ; near argument #2 (after near call)
narg3           equ     narg1+4      ; near argument #3 (after near call)
narg4           equ     narg1+6      ; near argument #4 (after near call)

farg1           equ     6            ; far argument #1 (after far call)
farg2           equ     farg1+2      ; far argument #2 (after far call)
farg3           equ     farg1+4      ; far argument #3 (after far call)
farg4           equ     farg1+6      ; far argument #4 (after far call)

;
; AdosState bits assignments...
;
FUNNYMODE       equ     (1 shl 0)       ; Unsupported mode active
DISABLED        equ     (1 shl 1)       ; Manually disactivated
API_LOCKED      equ     (1 shl 2)       ; Locked by the Application Program Interface

;
; Event mask "bits assignments..."
;
EVENT_NONE      equ     0               ; No event at all...
EVENT_ENTRY     equ     1               ; event on ENTRY only...
EVENT_EXIT      equ     2               ; event on EXIT only...
EVENT_BOTH      equ     3               ; event on ENTRY and EXIT

;
; Event list ID
;
ID_CLOCKTICK            equ     0       ; clock tick (INT08) event
ID_PAGE_UPDATE          equ     1       ; physical page update event
ID_ROWMASK_UPDATE       equ     2       ; "row mask" (fields, column headings,...) update event
ID_DIRECTION_UPDATE     equ     3       ; screen direction update event

;
; bios data area registers
;
bios_seg        equ     40h
;bios_6845       equ     63h
;bios_time       equ     6ch
;bios_shift      equ     17h
;crt_cols        equ     4ah
;crt_mode        equ     49h
;crt_start       equ     4eh
;equip_flag      equ     10h
;crt_len         equ     4ch

;
; list of video card supported by "mouse driver"
;
;CTColor         equ     0
;CTMono          equ     1
;CTHercules      equ     2
;CTATT           equ     3
;CTEga           equ     4
;CT3270          equ     5
;CTVga           equ     6
;CTVHR           equ     7
;CTGAD           equ     8
endif	; Arabic

;
; S E G M E N T S
;

abs0	segment at 0

	org	400h + 17h

kb_flag		db	?		; Current keyboard status

	org	400h + 49h

crt_mode	DB	?		; Current CRT mode

	org	400h + 4ah

crt_cols	dw	?		; Number of columns on screen

	org	400h + 4ch

crt_len		dw	?		; Number of bytes in regen buffer

	org	400h + 4eh

crt_start	dw	?		; Starting address in regen buffer

	org	400h + 56h

MDSVHR		dw	?		; An arbitrary location picked by
					; benh & tomhe ONLY for detecting
					; MDS Genius modes, used in
					; Word 4.0 & Mouse 6.11.

	org	400h + 63h

addr_6845	DW	?		; Base address for active display card

	org	400h + 6ch

timer_low	dw	?		; Low word of timer count

	org	400h + 84h

rows		db	?		; rows on the active screen (less 1)

	org	400h + 85h

points		dw	?		; bytes per character

abs0	ends

;-----------------------------------------------------------------------------
; Here we set up a segment in vram.  This is for use by save and restore state
; so that they can use latch_loc as an offset into egamem to save the hardware
; latches.
;-----------------------------------------------------------------------------

egamem	segment at EGA_GRAF_SEG

egamem	ends

screen	segment at 0b800h

screen	ends

segROM	segment at 0f000h		; ROM segment

;if	HP
;
;	org	0f8h
;
;HPSigLocation	dw	?
;
;endif	; HP

	org	0fffeh

MachineByte	db	?		; PC Model Number

segROM	ends


MOUSE	group	entry, data, code

entry	segment byte public 'ENTRY'
entry	ends

data	segment word public 'DATA'
data	ends

code	segment byte public 'CODE'
code	ends
