	.Xlist
;******************************************************************************
;
;   Name:	Timer.Inc	8254 Interval Timer Equate File
;
;   Group:	Include 	Windows Driver Include Files
;
;   Revision:	1.00
;
;   Date:	Febuary 11, 1991
;
;   Author:	Randy W. Spurlock
;
;******************************************************************************
;
;  Module Functional Description
;
;	This module contains the equates for the 8254 programmable timer
;	used by IBM compatible systems.
;
;******************************************************************************
;
;  Changes:
;
;    DATE     REVISION				DESCRIPTION
;  --------   --------	-------------------------------------------------------
;  02/11/91	1.0	Original				Randy Spurlock
;
;******************************************************************************
FREQ_MSW	Equ	0012h			; Master frequency MSW value
FREQ_LSW	Equ	3428h			; Master frequency LSW value
	Page
;******************************************************************************
;
;	Timer Load/Read Counter 0 Register Definition			40h
;
;	---------------------------------
;	| 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
;	---------------------------------
;	  |   |   |   |   |   |   |   |
;	  -----------------------------
;			|
;			----------------------> Counter 0 Load/Read Data
;
;******************************************************************************
LOAD_COUNT_0	Equ	40h			; Load counter 0 register
READ_COUNT_0	Equ	40h			; Read counter 0 register
READ_STATUS_0	Equ	40h			; Read counter 0 status
SYSTEM_CLOCK	equ	40h			; System clock is counter 0
	Page
;******************************************************************************
;
;	Timer Load/Read Counter 1 Register Definition			41h
;
;	---------------------------------
;	| 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
;	---------------------------------
;	  |   |   |   |   |   |   |   |
;	  -----------------------------
;			|
;			----------------------> Counter 1 Load/Read Data
;
;******************************************************************************
LOAD_COUNT_1	Equ	41h			; Load counter 1 register
READ_COUNT_1	Equ	41h			; Read counter 1 register
READ_STATUS_1	Equ	41h			; Read counter 1 status
DMA_REFRESH	equ	41h			; DMA refresh is counter 1
	Page
;******************************************************************************
;
;	Timer Load/Read Counter 2 Register Definition			42h
;
;	---------------------------------
;	| 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
;	---------------------------------
;	  |   |   |   |   |   |   |   |
;	  -----------------------------
;			|
;			----------------------> Counter 2 Load/Read Data
;
;******************************************************************************
LOAD_COUNT_2	Equ	42h			; Load counter 2 register
READ_COUNT_2	Equ	42h			; Read counter 2 register
READ_STATUS_2	Equ	42h			; Read counter 2 status
SPEAKER 	equ	42h			; Speaker tone is counter 2
	Page
;******************************************************************************
;
;	Timer Control/Disable Register Definition			43h
;
;	---------------------------------
;	| 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
;	---------------------------------
;	  |   |   |   |   |   |   |   |
;	  -----   -----   ---------   |
;	    |	    |	      |       --------> Binary Coded Decimal Counter
;	    |	    |	      ----------------> Counter Mode
;	    |	    --------------------------> Counter Operation
;	    ----------------------------------> Counter Selection
;
;******************************************************************************
TIMER_CONTROL	Equ	43h			; Timer control word register
TIMER_DISABLE	Equ	43h			; Timer disable register
TIMER_CTRL	Record	SC:2,RL:2,CNTM:3,TM:1
SELECT_0	Equ	0 Shl SC		; Select counter 0
SELECT_1	Equ	1 Shl SC		; Select counter 1
SELECT_2	Equ	2 Shl SC		; Select counter 2
NULL_COUNT	Equ	1 Shl SC		; Null count value
COUNT_LATCH	Equ	0 Shl RL		; Counter latching operation
RL_LSB		Equ	1 Shl RL		; Read/load counter LSB only
RL_MSB		Equ	2 Shl RL		; Read/load counter MSB only
RL_LSB_MSB	Equ	3 Shl RL		; Read/load counter LSB then MSB
MODE_0		Equ	0 Shl CNTM		; Mode 0 - Interrupt on count
MODE_1		Equ	1 Shl CNTM		; Mode 1 - One shot
MODE_2		Equ	2 Shl CNTM		; Mode 2 - Rate generator
MODE_3		Equ	3 Shl CNTM		; Mode 3 - Square wave
MODE_4		Equ	4 Shl CNTM		; Mode 4 - Software strobe
MODE_5		Equ	5 Shl CNTM		; Mode 5 - Hardware strobe
BINARY		Equ	0 Shl TM		; Binary counter
BCD		Equ	1 Shl TM		; Binary coded decimal counter
INTERRUPT_COUNT Equ	MODE_0			; Interrupt on terminal count
ONE_SHOT	Equ	MODE_1			; Programmable one shot
RATE_GENERATOR	Equ	MODE_2			; Rate generator
SQUARE_WAVE	Equ	MODE_3			; Square wave rate generator
SOFTWARE_STROBE Equ	MODE_4			; Software triggered strobe
HARDWARE_STROBE Equ	MODE_5			; Hardware triggered strobe
	Page
;******************************************************************************
;
;	Timer Read Back Register Definition				43h
;
;	---------------------------------
;	| 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
;	---------------------------------
;	  |   |   |   |   |   |   |   |
;	  -----   |   |   |   |   |   --------> Reserved
;	    |	  |   |   |   |   ------------> Select Counter 0
;	    |	  |   |   |   ----------------> Select Counter 1
;	    |	  |   |   --------------------> Select Counter 2
;	    |	  |   ------------------------> Latch Count of Counters
;	    |	  ----------------------------> Latch Status of Counter
;	    ----------------------------------> Read Back Command (11)
;
;******************************************************************************
READ_BACK	Equ	43h			; Timer control word register
READBACK	Record	RB:2,LS:1,LC:1,SC2:1,SC1:1,SC0:1,RBRES:1
RB_COMMAND	Equ	3 Shl RB		; Read back command
LATCH_STATUS	Equ	1 Shl LS		; Latch counter status in LSB
LATCH_COUNT	Equ	1 Shl LC		; Latch counter count in LSB
SEL_2		Equ	1 Shl SC2		; Select counter 2
SEL_1		Equ	1 Shl SC1		; Select counter 1
SEL_0		Equ	0			; Select counter 0
	.List
