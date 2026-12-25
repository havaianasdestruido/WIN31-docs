
	page	56,132
	.sfcond
;-----------------------------------------------------------------------------
;
; M I C R O S O F T   M O U S E   D R I V E R
;
; Written by Chris Peters, December 1982
; Joystick code added by Brian Conte, January 1984
; Bus and Serial versions combined by Brian Conte, December 1984
; Chip version added by Steve Shaiman, November 1985
; Joystick & Lightpen deleted by Steve Shaiman, November 1985
; Keyboard shift sensitivity, cmd line switches to set sensitivity
; and function calls 20-28 added by Marc Wilson, May 1986
; General clean up done by Steve Shaiman, October 1986
; International Message System by Steve Shaiman, November 1986
;
; DOS 2.0+		version
; Bus/Serial/Chip	version
;
;-----------------------------------------------------------------------------

;-----------------------------------------------------------------------------
; Revision History:
; 5.01
;	- modified logic in smEga used to detect EGA odd/even modes (f & 10)
;	- modified copy_buffer_to_screen, copy_screen_to_buffer,
;	  copy_cursor_to_screen, copy_buffer_to_cursor, copy_cursor_to_buffer,
;	  and put_cursor_in_buffer to handle 64k EGA graphics modes (f & 10)
;	- added enable_write_maps_0_and_1, enable_write_maps_2_and_3,
;	  enable_all_write_maps, enable_read_maps_0_and_1, and
;	  enable_read_maps_2_and_3 to handle 64k EGA graphics modes (f & 10)
;	- removed old_screen from state block 4 (StartStBlock4)
;	- moved old_screen for mouse.com out of mouse.com's psp
;	- eliminated fInit variable so that call2 will always decrement the
;	  cursor flag
; no!!! - eliminated zeroing the interrupt mask [int_mask] from call0
;	  mouse reinitialization code
;	- changed EgaGrphxSet+7 to EgaGrphxSave+7 in RestoreState
; 5.02
;	- modified version numbers
;	- added code in Serint to cause [button_state] and [int_cond] to not
;	  be updated until after the third data byte is received
;	- added the variables [new_button_state] & [new_int_cond] to 
;	  accomodate [button_state] & [int_cond] update delay
;	- changed MaxIntSize from 140h to 180h to accomodate code size change
;	  of Serint
;	- corrected bug caused by chip mouse board with no irq jumper.	will
;	  now output message that interrupt jumper is missing
;	- aligned install message with VT52 install message
; 5.03
;	- modified version numbers
;	- added jmp short $+2 after all in's & out's for bus & serial mouse IO
;
;	- modified EgaPut & move_cursors subroutines, added CheckCursor
;	  subroutine and fInverseCursor flag to fix bug in cursor output for
;	  EGA graphic cursors in which the same bits in both the screen mask &
;	  cursor mask are set to 1's.
;	- changed bus mouse search code
; 6.00
;	- modified version numbers
;	- sensitivity settings added; function calls, cmd line switches and
;	  data structures.
;	- alternative user procs added; function calls, data structures and
;	  additional button_state bits.
; 6.a1
;	- modified version numbers
;	- added support for EGA mode D
; 6.a2
;	- modified version numbers
;	- clear that USERPROC when mouse reset!
; 6.a3
;	- modified version numbers
;	- New EGAINT10(stay away from clock mode reg. if possible).
;	- Keep UserProc out during MoveCursor.
; 6.b0
;	- modified version numbers
;	- added OFF disable/unload command line switch and messages
;	- removed shift state from [Button_state] returned by function calls
;	- modified InPort IRQ search code to use the 8259 registers instead of
;	- a timing loop
; 6.b1
;	- modified version numbers
; 6.b2
;	- modified version numbers
;	- added code to support function 29 (set CRT page #) & function 30
;	  (get CRT page #)
; 6.b3
;	- modified version numbers
;	- added support for the PCjr
;	- added code to make sure that hold bit is set when it is set in
;	  the InPort interrupt handler
; 6.b4
;	- modified version numbers
;	- modified multiply/divide routine used for raw mickey scaling to
;	  yield the same magnitude results for positive & negative values
;	- removed code to make sure that hold bit is set when it is set in
;	  the InPort interrupt handler
;	- added EOI output to InPort hardware interrupt handler and added a
;	  mouse type check to the general interrupt handler to avoid doing
;	  a second EOI in the case of an InPort
;	- added a check for InPort version # and used the version # to
;	  determine if the InPort is to be used in timer interrupt mode
;	  (version 1.0) or timer interrupt mode (all other versions).  if
;	  the 1.1 version of the chip checks out in data interrupt mode, this
;	  mode will be used for all none version 1.0 chips
;	- added new variable (ChipIntMode) to hold the InPort interrupt mode
;	- modified support for function 29/30 so that the driver would work
;	  the same way it worked previous to 6.b2 if the crt page # is 0
;	  (i.e. in text mode the BIOS crt page start [location 40:4e] is used
;         as the start of the display page instead of 0)
; 6.b5
;	- modified version numbers
;	- added check for bios mode 74h (Toshiba 2100 & 3100) and modified
;	  driver to use AT&T 6300 mode in this case
;	- added check for bios mode 06h on an HP Vectra and modified driver
;	  to use AT&T 6300 mode in this case
;	- moved EGA mode D cursor buffer to 3f40h from 1fd0h
; 6.00
;	- modified version numbers
; 6.01A
;	- modified version numbers
;	- corrected bug in norm_sens and SensTable so that sensitivity values
;	  of 1 & 2 are handled correctly
;	- added code to set external timer enable bit in the InPort test
;	  register if timer select (interrupt rate) is set to 7 and the InPort
;	  chip version isn't 1.0
;	- added the variable ChipVersion to hold the InPort chip version #
;	- deleted all calls to disable and the disable subroutine (calls to
;	  disable were unnecessary and caused glitches on the mouse IRQ line)
;	- modified code in SetMasks to set page_seg_size to 800h when using
;	  a Hercules graphics adapter display mode
;	- modified code in basic to insure that es <- ds if M2% is 0 or
;	  es <- M2% if M2% isn't 0
; 6.01B
;	- modified version numbers
;	- changed maxcurht from 16 to 32
;	- changed maxcurwd from 9 to 5
;	- changed maxbufht from 20 to 32
;	- added lots of comments to cursor drawing routines
; 6.01C
;	- modified version numbers
;	- added more comments to cursor drawing routines
;	- modified move_cursors and move3 for speed & reduced cursor width
;	  (max cursor width changed from 8 bytes to 4 bytes - 6.01B)
;	- added Ericsson support
;	- modified SetMasks to use ROM BIOS data area crt columns & display
;	  mode to determine value for bytes_per_line to support Hercules 90
;	  column text mode
;	- corrected scan line # output for int 10h read lightpen position when
;	  in high resolution modes
;	- updated copyright notice
; 6.01D
;	- modified version numbers
;	- added int 10h function f8h to EGAINT10.INC
;	- added shadowing for set palette & set crt page # to EGAINT10.INC
; 6.00i
;	- modified version numbers
;	- added International Message System
;	- added function 34 which returns the # of the foreign language in use
; 6.00Z
;	- modified version numbers
;	- added register saving and restoring for CX & DX in SetMasks to
;	  correct bug when entered from int_10
;	- "fixed" 8255 bus mouse detection code to protect against a ringing
;	  I/O bus
;	- moved int_10h call to SetMasks to follow actual call to BIOS
;	  instead of preceeding it.  This corrects a dual monitor bug
;	- corrected installation message handling for the case where a .sys
;	  or a pre-6.00z version of the driver was previously installed
; 6.01Z (Ben Hsu)
;	- REMOVE 6.00z move int_10h to SetMasks to follow actual call to BIOS
;	- REMOVE 6.01D Egaint10.inc enhancements
;	- REMOVE 6.00z DisplayMessage for a Pre-6.00z installed
;	- REMOVE new SetMasks routine, restore the 6.00 version SetMasks
;	- Change Function 34 to Function 35 for ITL version, in order to
;	  unload mouse version 6.00
;	- Added a new Function 34 to SetLanguage, to reset the languages value
;	  when mouse.sys is loaded
; 6.01Z (Steve Shaiman)
;	- Modified the 6.00 version of SetMasks for Ericsson support
; 6.02Beta (Ben Hsu)
;	- Modified version numbers
;	- Modified the soft text cursor restoring routine, for restore only
;	  attribute if it is a blank character, otherwise attr + char.
;	- Add the fat waiting loop get_time for the initial and reinitial of
;	  the serial mouse (mouse not found bug)
;	- Correct the Function #26 BX and CX value to max value of 100, in
;	  order to work with the cpanel
;	- Added new Function #36, GetVersion, to get the mouse version number
;	  type and IRQ#
; 6.02a (Ben Hsu)
;	- Modified version numbers
;	- Merged the SetMasks for Ericsson support
; 6.02b (Ben Hsu)
;	- Modified version numbers
;	- Save CX and DX in SetMasks, to work with the MP and Project
; 6.02c (Ben Hsu)
;	- Modified version numbers
;	- Added in the IBM Skyhawk display adapter support, new variable
;	  fSkyhawkcode in card tpyre area
;	- Modified DisplayMessage and ms$init for langugage support in sys
; 6.02d (Ben Hsu)
;	- Modified version numbers
;	- Modified the IBM Skyhawk display adapter support
;	- Modified the mouse OFF code to check the new cpanel activation keys
;	- General clean up the code
; 6.02e (Ben Hsu)
;	- Modified version numbers
;	- REMOVED 6.02Beta get_time and replace by the original code for
;	  runnig word on Skyhawk
;	- Modified the SetMasks for piano test program, reset byte_per_line
;	  to 80 when using graphics mode 6
; 6.02f (Ben Hsu)
;	- Modified version numbers
;	- Used the 1/30/87 version EGAINT10.INC file for Skyhawk support
; 6.02g (Ben Hsu)
;	- Modified version numbers
;	- Used the 2/03/87 version EGAINT10.INC file for Skyhawk support
; 6.02	(Ben Hsu)
;	- Modified version numbers
;	- Added DelayLoop routine for serial mouse patch to use
; IBM	(Steve Shaiman)
;	- added IBM and NotIBM flags
;	- Added IBM mouse support for both IBM and MS Mouse drivers
; 6.02h (Ben Hsu)
;	- Modified version numbers
;	- Changed the JNE to JE in ChipReinit version comparasion with 10h
; 6.02
;	- Modified version numbers
;	- Changed the JE to JNE in Loop6
;	- Took JBE out in test_thres to correct the Word sensitivity
;	- Deleted new_button_stat from variable list and serial mouse hardware
;	  int service to fix the Harvard Presentation button status report
;	- Changed the variable Default_Thresh to 64
;	- Added Intl and NotIntl flags to control international version link
; 6.03
;	- Modified version numbers
;	- Added in call16e routine for restoring the ax & bx regesters, its a
;	  bug in fast highliting in the Word.
; 6.04
;	- Modified version numbers
;	- Modified mouse_com to only go through 8259 mask enable if the new
;	  variable MseEnable is set.  MseEnable is initialized to -1 & is
;	  set to -1 by a call to function 32 (enable mouse driver).  The
;	  critical section (one instruction) in the 8259 mask enable is now
; 6.1aBeta
;	- Modified version numbers
;	- Replaced FSkyhawkcode with CTVga variable
;	- Added CTVHR variable for MDS Genius display, ChkGenius, VHRPut for
;	  detecting the VHR board and Genius 728 x 1008 graphics display
; 6.1a Alpha
;	- Modified version numbers
;	- Deleted the test code for Word running EGA proglem
; 6.1b
;	- Modified version numbers
;	- Eliminated MseEnable used in 6.04, but left CLI/STI pair
;	- Corrected bug in call10 for software text cursor switching from
;	  cursor that modifies character and attribute to a cursor that
;	  modifies only the attribute.
; 6.10.03
;	- Modified version number
;	- Corrected StoreAttr to 0 from -1 in call 0
;	- Changed the IBM mouse driver report rate from 100 down to 60
;	- Changed the start up message to be constant with the IBM driver
; 6.10.04
;	- Modified version number
;	- Corrected incomming X value in call 16 for mode d 320x200
;	- Removed MDS Genius display support
; 6.10.05
;	- Modified version number
;	- Corrected activation key detection to match cpanel from 01Eh to 014h
; 6.10.06
;	- Modified version number
;	- DELETED activation key detection to match cpanel from 01Eh to 014h,
;	  changed back to 01Eh
; 6.10.07
;	- Modified version number
;	- Added fSkyhawkcode variable back in for egaint10 VGA supprt
;	  (word /c bug)
; 6.10.08
;	- Modified version number
;	- Use the new EGAINT10.INC 5/5/87
; 6.10
;       - Modified version number
;       - Replaced serial mouse interrupt handler with one that functions
;         correctly
;       - added first_byte & second_byte variables & deleted new_int_cond
; 6.10z
;	- Modified version number
;	- Moved signed on message from Init part to inside DisplayMessage 
;	  routine
; 6.11.01
;	- Modified version number
;	- Corrected the SVarsStruc structure +6 for type of driver, SYS or COM
;	  +7 for hundredth test version number
;	- Moved button_state to outside of state1
;	- Added IBM GAD display check routine
;	- Added MDS Genius display support back
;	- Modified ChkGenius to detect graphics and text with Word 4.0 at a
;	  arbitrary memory location
;	- Modified SerInt for processing serial mouse datas, wait until all
;	  3 bytes read then start process the data
;	- Modified reg_maxy to 0 at reinit time for CV & DOS Shell problem
; 6.11.02
;	- Modified version number
;	- Replace max_vertical by vertual_y_max in call 1 for saving the user
;	  defined y value, conditional off will then work correctly
; 6.11.03
;	- Modified version number
;	- Fixed MDS VHR display support, wrong screen seg wrap in word 4.0
;	  new cstbV routine to check the FFDB (last data address used)
;	- Use the 7/07 egaint10.inc (V1.70) which agreeded by OS/2 and Apps
; 6.11.04
;	- Modified version number
;	- Added CPU processor checking in CHKGAD routine
; 6.11.05
;	- Modified version number
;	- Use the 8/11 egaint10.inc, fixed WORD bug on trashing VGA
; 6.11.06
;	- Modified version number
;	- Support all the modes (VGA, EGA, CGA) inside the IBM GAD
; 6.12.01
;	- Modified version number
;	- Reset button_state value in call 0
; 6.12.02
;	- Modified version number
;	- Add fEgaSYS variable; if ega.sys is used, disable driver only
;	- In IBM PS/2, disable driver only.
; 6.12.03
;	- Modified version number
;	- In ChkGAD check es=0 for dual Hardcard Plus (MACH20) bug
; 6.12.04
;	- Modified version number
;	- Modify serial mouse detection proc - first try in 55 ms wait loop
;	  after power down, second try a big and fat loop apx. 0.8 sec
; 6.12.05
;	- Modified version number
;	- Move the time loop above the read M instruction
;	- Modify serial mouse detection proc - turn power off loop to 165 ns.
;	- Modify serial mouse initialize proc - turn power off time as serial
;	  detection proc, 165 ns.
; 6.12.06
;	- Modified version number
;	- Fixed the INT10 handler (use DS insteaded of BIOS seg for cmp data)
; 6.13.01
;	- Modified version number
;	- Use 2/29/88 egaint10.inc (fix Compaq 386/20 VGA problem)
;	- command out the Genius INT10 detection code
; 6.13.02
;	- Modified version number
;	- Put the Genius INT10 detection code back in
; 6.13.03
;	- Modified version number
;	- Command out the Genius INT10 detection code
;	- Use 3/1/88 egaint10.inc (fix VGA green screen problem)
; 6.13.04
;	- Modified version number
;	- Use 3/1/88 4:31pm egaint10.inc (fix VGA green screen problem)
; 6.13.05
;	- Modified version number
;	- Use 3/1/88 4:51pm egaint10.inc (fix VGA green screen problem)
; 6.13
;	- Modified version number for release
; 6.14.01
;	- Modified version number for release
;	- Change x_cur_center and y_cur_center initialization value from -1 to
;	  0 (put the graphics cursor inside the screen boundary)
;	- Added CLI and STI in draw_text routine for protection
;	- Fixed function jump table at entry point to JAE insteaded of JA
;	- Fixed function 22 and 23 for repeating STI instructions
; 6.14
;	- Modified version number for release
; 6.14Z
;	- Modified version number for international version release
; 6.15
;	- Use 4/14/88 10:09 egaint10.inc (fix VGA shadow mapping problem)
; 6.16
;	- Use 4/18/88 20:55 egaint10.inc (fix VGA problem)
;	- Added new InPort chip support for chip version above 1.1
; 6.17
;	- Removed InPort chip changes
; 6.18
;	- Added new InPort chip support for mouse chip version 1.2
;	  Converted all InPort chips to use interrupt by data.  This
;	  involves using a double interrupt acknowledge scheme for
;	  version 1.0 and 1.1 which have a hardware bug.
; 6.19
;	- Bug fix in egaint10.inc (now version 1.73) to handle mono
;	  on VGA correctly
;
; 6.20
;	- 6.19 is to 6.17 what 6.20 is to 6.18.  Just add InPort mouse
;	  changes to 6.19 and you get 6.20
;
; 6.21
;	- Need some more delay for InPort hardware fix
;
; 6.22(Z)
;	- Fix function 34, checking input language value before setting it.
;
; 6.23(Z)
;	- Fix serial mouse timing loop for SMA, SSMA and UMA.
;
; 6.24.01
;	- Save and Restore EGA latches on savestate and restorestate
;
; 6.24.02 (Marc Pawliger)
;	- Fix latch code to work correctly.  Stores the latches 1 byte
;	  past the end of visible screen memory + mouse buffers
; 	  THIS ASSUMES 2 SCREEN BUFFERS AND 2 CURSOR BUFFERS, PLUS STATUS DATA
; 	  IT STORES THE LATCH DATA IMMEDIATELY FOLLOWING THIS
;
;	- Split up mouse.asm into component parts:
;
;		- cursor.inc:	display and bitmap manipulation
;
;		- funtion.inc:	all the int functions
;
;		- init.inc:	all the mouse inits, quad init
;
;		- init2.inc:	command line parsing, mouse type check
;
;		- isr.inc:	the actual isr
;
; 6.24.03 (Tom Hensel)
; 6.24.04 (Tom Hensel)
;
;	- Fix serial mouse problems
;
; 6.24.05 (Marc Pawliger)
;	- Last latch fix.  Store latches at A000:7FFF if mode is < 11H.  This
;	  works for all ega modes, including the 64K ones.  Store at A000:FFFF
;	  if mode >= 11H, since the VGA will be using A000:7FFF as part of
;	  visible memory.  A000:FFFF doesn't exist for an EGA board with less
;	  than 256K of memory, hence the two locations.  latch_loc holds the
;	  value of the offset into A000.  It is updated as appropriate in
;	  SetMasks, which gets called every time the video mode changes.
;
; 6.24.06 (Marc Pawliger)
;	- File changes:
;		-isr2.inc:	bus mouse and other hdw init routines.
;
;		-init.inc put into function.inc where it belongs
;
;		-init2.inc -> init.inc
;
;	- cosmetic changes and commenting of code.
;
; 6.24	  (Marc Pawliger)
;	- Comment out EGA/CGA latch code.  Leave in fixed serial code.
;	  Add back line in SetMasks: mov [videoMode],bl
;	  Release as version 6.24
;
;
; 6.25.01 (Marc Pawliger)
;	- Released to word group. Contained EGA fix and serial fix, but also
;	  had a bug from removal of a line from SetMasks.  Bug showed up
;	  in word4 on a 64K EGA setup.
;
; 6.25.02 (Marc Pawliger)
;	- Released to word group for testing.  EGA and serial fixes included.
;	  Include 'beta' in the banner to preclude early release.
;
; 6.25.03 (Marc Pawliger)
;	- Remove 'beta'. Actually uncomment EGA code.
;
; 6.25.04 (Marc Pawliger)
;	- Fix port number in cursor.inc to be correct per tomhe's fix
;	  in ega.sys
;
; 6.25.05 (Tom Hensel)
;	- EGA latch code in save state affecting actual cursor update
;
; 6.25.06 (Tom Hensel)
;	- Put EGA state setup after EGA latch code in SaveState
;
; 6.25.07 (Tom Hensel)
;	- Register save state in VGAPut in wrong order.  This didn't actually
;	  cause a bug because both BP and ES are restore later.  The register
;	  saving in this routine can get removed in the future.
;
;	  Use EGA and VGA latch locations 1 less than EGA.SYS to avoid
;	  any possible conflicts.
;
;	  Use a different latch location for each video mode and put
;	  latch locations before cursor save location.
;
; 6.25.08 (Tom Hensel)
;	- Reserve 8 bytes just beyond visible video memory on EGA/VGA
;	  for future use
;
; 6.25.09 (Tom Hensel)
;	- More work on defining non visible memory on EGA/VGA
;
; 6.25.10 (Tom Hensel)
;	- Don't include fOldValid in save/restore functions
;
; 6.25.11 (Tom Hensel)
;	- Clear fOldValid in restore function in case restore is done
;	  with mouse cursor on
;
; 6.25.12 (Nathan Williams)
;	- Fixed bug in switch parameter passing when driver already installed.
;	  (Tom Hensel)
;	- Major cleanup of code for speed, code size, and maintainability
;
; 6.25.13 (Tom Hensel)
;	- Handle abort exit for sys driver more efficienctly (DOS dependent)
;
; 6.25.14 (Tom Hensel)
;	- Major cleanup of egaint10.inc.  Added VGA color select option
;
; 6.25.15 (Tom Hensel)
;	- Fixed SVars offset problem (bug in major releases only)
;	- Cleanup BASIC interface
;	- Added functions 37, 38
;
; 6.25.16 (Tom Hensel)
;	- Bogus release to Word 5 with functions 37, 38, 39
;
; 6.25.17 (Tom Hensel)
;	- Fix fEgaSys bug
;	- Fix bug in FindAltUsrVect
;	- Remove functions 37, 38, 39.  Release to Word 5 testing
;
; 6.25.18 (Tom Hensel)
;	- Temporary test version for functions 37, 38, 39
;
; 6.25.19 (Tom Hensel)
;	- Fix bug in BASIC interface
;
; 6.30.01 (Tom Hensel)
;	- Added functions 37, 38, and 39
;	- Added extension to function 36 in DX
;	- Fixed divide bugs when virtual coordinates went negative
;	- Hide text cursor when it goes off of visible screen
;	  (except for hardware cursor)
;
; 6.30.02 (Tom Hensel)
;	- Function 4 should use fCursorLock when calling move_cursor
;	- Function 16 should use fCursorLock when calling RestoreVideoScreen
;	- Genius max_vertical and max_horizontal off by 1
;	- Handle critical sections better.  X and Y variable combinations
;	  need to lock out interrupts if our interrupt handler can change
;	  them.  Variables changed and used only in move_cursor are
;	  exempt since move_cursor itself is locked out.
;	- Added fConditionalOff flag
;
; 6.30.03 (Tom Hensel)
;	- Better method of setting max_vertical for EGA
;	- Slide functions 37 on down by 3 (37 -> 40, 38 -> 41, ...)
;
; 7.01.06 (Dean Ballard)
;	- /m switch (mask override) forces text cursor to use default
;	  cursor mask values.  Prevents laptop disappearing cursor.
;	- /n# switch (narcotic cursor) slows down both text and graphics
;	  cursors by updating no sooner than every # clock tics.  Allows
;	  slow laptops to display each cursor location.
;
;-----------------------------------------------------------------------------

;-----------------------------------------------------------------------------
;
; Notes:
; - The two 64k EGA graphics modes (f & 10) require very special handling.
;   These modes are handled as if they are normal graphics modes, except that
;   all cursor manipulation routines treat them as if they consist of two
;   video display RAM memory planes.  These modes use secondary cursor and
;   screen area buffers for each plane.  The buffers are currently located in
;   normal RAM.  To make the driver smaller it should be possible to move the
;   buffers into video RAM, keeping data for each plane in the same plane.
;-----------------------------------------------------------------------------

;
; I N C L U D E S
;

	include	equates.inc
	include macros.inc
	include structs.inc
	     
	include entry.inc
	include mousevar.inc
	include local.inc
	include cursor.inc
	include	setmasks.inc
	include video7.inc

if	VMMouse
	include	isr.inc
endif	; VMMouse

ifdef	V820
	include function.inc
endif	; V820

ifdef	Arabic
	include	aramouse.inc
endif	; Arabic

code	segment	byte public 'CODE'

;
; P U B L I C S
;

	public	int_10, int_2f
	public	StartOfCode
	public	OffsetAfterInt10Chain, OffsetAfterInt2FChain
	public	int_33_entry
	public	HandleBasic

ifdef	LCD
	public	int_08_entry
endif	; LCD

if	VMMouse
	public	OffsetWin2F
endif	; VMMouse


;
; C O D E
;

StartOfCode	equ	$

	include	int33.inc

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

int_10_Proc	proc	far

;
; LIGHT PEN EMULATION
;

go_lpen:
	cmp	[fLpen_on],false	; Light pen emulation on?
	je	go_int_10		; No - skip
	mov	ax,[x_cursor]		; Get the pixel column
	cmp	[fShiftXMode],FALSE	; EGA or VGA 320x200 (modes 0dh or 13h)?
	je	@F			; No - skip
	sar	ax,1			; Divide by 2

@@:
	mov	dx,ax			; Get copy of pixel column
	mov	bx,offset MOUSE:videoMode
	cmp	byte ptr MOUSE:[bx],Mode2 ; CGA 40x20 (mode 0 or 1)?
	jb	@F			 ; Yes - skip
	cmp	byte ptr MOUSE:[bx],Mode4 ; CGA 320x200 mono (mode 4)?
	je	@F			 ; Yes - skip
	cmp	byte ptr MOUSE:[bx],Mode5 ; CGA 320x200 color (mode 5)?
	jne	gl1b			 ; No - skip

@@:
	sar	dx,1			; Pixel horizontal = virtual x / 2

gl1b:
	mov	bx,dx

;
; Since we are passing the column in DL, we are limited to a value of 127.
; Any mode which allows over 127 text columns, ie a 132xN mode, will produce
; a run-time error.  The following code will check for that possibility, and
; simply return 127 in DL for all columns beyond that point.
;

	cmp	ax,03ffh		; Will the divide produce an overflow?
	jbe	NoOverflow		; No Problem
	mov	dl,07fh			; Yes, force 127 columns
	jmp	short Forced127

NoOverflow:
	idiv	[charx]			; Divide by size of cell
	mov	dl,al

Forced127:
	mov	ax,[y_cursor]		; Get raster line
	sti				; Don't leave them off too long
					; (x_cursor/y_cursor critical section
					; now finished)
	mov	ch,al			; CH <- scan line in low resolution
	cmp	[max_vertical],200	; Check for high resolution modes
	jbe	@F			; Branch if not high resolution mode
	mov	cx,ax			; CX <- scan line in high resolution

@@:
	idiv	[chary] 		; Scanline/chary = text row
	mov	dh,al
	mov	ah,[button_state]	; Get button states
	and	ah,3			; AH <- left & right buttons
	cmp	ah,3			; Both buttons down?
	je	@F			; Branch if both buttons down
	mov	ah,2

@@:
	dec	ah			; AH <- 1 if both buttons down,
	dec	ah			; AH <- 0 if both buttons up
	mov	ah_reg[bp],ah
	mov	bx_reg[bp],bx
	mov	ch_reg[bp],ch
	mov	dx_reg[bp],dx
	retf

Check_lpen:
	assume	ds:nothing
	cmp	ah,4			; Light pen call?
	je	go_lpen			; Yes - skip
	cmp	ah,11h			; Character generator routine call?
	jne	go_int_10		; No - skip
	cmp	al,30h			; Get information call?
	jne	HandleSetMode		; No - skip

go_int_10:
	mov	byte ptr [bp-2],1	; Flag control must not be returned
	retf				; Return and chain down

;-----------------------------------------------------------------------------
;
; Entry from an int 10h
;
;-----------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

int_10:
	cmp	[fUltraVision],false	; Are we on Personic's UltraVision?
	je	@F			; No - skip
	call	CheckColumns		; Check for how many columns
	jc	HandleSetMode		; Skip if > 80 columns

@@:
	or	ah,ah			; Is it set mode command?
	jnz	Check_lpen 		; No - skip
	cmp	[fDisableINT10],ah	; Are functions 40,41 active?
	jne	go_int_10		; Yes - skip

HandleSetMode:

	push	bp
	push	ax			; Save display mode
	mov	al,2			; Turn cursor off
	call	mouse_com		; Turn off the cursor
	mov	[fCursor],-1		; Cursor always just off in new mode
	pop	ax			; Restore display mode to ax
	pop	bp
	mov	byte ptr [bp-2],2	; Flag control must be returned
	mov	word ptr [bp-9],ax	; Save video mode

OffsetAfterInt10Chain	equ	$ + 1	; Used for patching

	mov	ax,offset MOUSE:AfterInt10Chain
	mov	[bp-5],ax
	retf				; Return and chain down
					;   Re-enter at Int_10_Secondary
AfterInt10Chain:
	mov	bx,ds			; Save Data segment
	xor	ax,ax			; DS = Segment 0
	mov	ds,ax			; Two instructions needed
	assume	ds:abs0
	mov	al,[crt_mode]		; Get video mode
	and	al,01111111b		; Clear "clear regen" bit
	mov	ds,bx			; Restore Data Segment
	assume	ds:MOUSE
	push	ax			; Save video mode
	mov	di,offset mouse:fVGACode
	cmp	al,7			; Switching to mono mode?
	je	@F			;  Yes - skip

	mov	si,offset mouse:fVGACodeSave
	mov	al,mouse:[di]		; If actual = saved don't restore again
	cmp	al,mouse:[si]
	je	SetDispMode

	mov	al,mouse:[si]		; Restore fVGACode, fVideo7, fSprite
	mov	mouse:[di],al
	mov	al,[fSpriteSave]
	mov	[fSprite],al
	mov	al,[fVideo7Save]
	mov	[fVideo7],al
	jmp	short SetDispMode

@@:
	xor	al,al
	cmp	[fMonoPresent],al	; If not fMonoPresent then done
	je	SetDispMode
	mov	mouse:[di],al		; Clear fVGACode, fVideo7, fSprite
	mov	[fSprite],al
	mov	[fVideo7],al

SetDispMode:
	pop	ax			; Restore video mode
	cmp	[fVideo7],ah		; VIDEO7?
	je	NotV7Mode		; No! Keep going
	call	SetV7DisplayMode	; Yes! Do V7 specific bios call
	jmp	short int_10a

NotV7Mode:
	mov	di,offset mouse:videoMode
	cmp	[fUltraVision],ah	; Are we on Personic's UltraVision?
	je	@F			; No - skip
	push	ax			; Save current video mode
	mov	ax,[bp-9]		; Get AX value passed in
	call	CheckColumns		; Check for how many columns
	pop	ax			; Restore current video mode
	jc	HandleSetMasks2		; Skip if > 80 columns

@@:
	cmp	byte ptr [bp-8],11h	; Character generator routine call?
	je	HandleSetMasks2		; Yes - skip
	cmp	al,mouse:[di]		; Mode changed?
	je	int_10a			; No - skip

HandleSetMasks2:
	mov	mouse:[di],al		; New video mode number

HandleSetMasks3:
	call	SetMasks		; Set mode dependent variables
	assume	es:nothing

int_10a:
	xor	al,al			; We're doing a SaveState
	call	SaveRestoreState	; Save state of hardware regs
	mov	si,ds			; ES = MOUSE for move_cursors
	mov	es,si
	assume	es:MOUSE
	mov	si,offset MOUSE:cursor_save	; Set default cursor shape

ifdef	LCD
	call	reset_LCD
endif	; LCD

	call	move_cursors
	mov	al,1			; We're doing a RestoreState
	call	SaveRestoreState	; Restore state of hardware regs
	retf

int_10_Proc	endp


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

int_2f		proc	far

ifdef	V820
	cmp	ah,53h			; Power Management Broadcast?
	jne	@F

;	At this point we have a Normal or Critical Resume notification,
;	so we will reset our hardware.

	push	ax			; AX must be saved for 2F chaining
	mov	ax,47			; Do Hardware reset
	int	33h
	pop	ax
	jmp	short Chain_To_Next_2F	; Done - Tell next guy along chain

@@:
endif	; V820

	cmp	al,05h
	je	Do_Startup_Instance_Stuff
	cmp	al,07h
	jne	Chain_To_Next_2F
	cmp	bx,VMD_Device_ID
	jne	Chain_To_Next_2F

if	VMMouse
	jcxz	@F			; Jif CX = 0
	cmp	cx,1
	jne	Chain_To_Next_2F	; Chain on down if CX != 1
	dec	cx
	mov	ax_reg[bp],cx		; Indicate extended DOS mouse support present

OffsetWin2F	equ	$ + 1	; Used for patching

	mov	cx,offset MOUSE:Win2F	; Return pointer to Win2F in DS:SI
	mov	si_reg[bp],cx
	mov	cx,cs
	mov	ds_reg[bp],cx
	retf

@@:
	inc	cx
	mov	cx_reg[bp],cx
	retf

else	; NOT VMMouse
	or	cx,cx
	jne	Chain_To_Next_2F
	inc	cx
	mov	cx_reg[bp],cx
	retf
endif	; NOT VMMouse

Chain_To_Next_2F:
	mov	byte ptr [bp-2],1	; Flag don't return control here
	retf				; Return to Stub for jmp [int_2f_vector]

Do_Startup_Instance_Stuff:
	mov	byte ptr [bp-2],2	; Flag return control

OffsetAfterInt2FChain	equ	$ + 1	; Used for patching

	mov	ax,offset MOUSE:AfterInt2fChain
	mov	[bp-4],ax
	retf

AfterInt2fChain:
	mov	word ptr MOUSE:[Win386_Startup_Info].SIS_Next_Dev_Ptr[0],bx
	mov	word ptr MOUSE:[Win386_Startup_Info].SIS_Next_Dev_Ptr[2],es
	mov	bx,ds
	mov	es,bx
	assume	es:mouse
	mov	bx,offset MOUSE:Win386_Startup_Info
	mov	bx_reg[bp],bx
	mov	es_reg[bp],es
	retf

int_2f		endp


ifdef	LCD

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

int_08_entry	proc	far

	cmp	[fLCDGrow],false	; Is cursor changing sizes?
	je	@F			;  No - done
	cmp	[LCDTimerCount],0	; Has timer timed out before now?
	je	@F			;  Yes - done
	dec	[LCDTimerCount]		; Decrement timer
	jnz	@F			; Jif no time out
	call	call2
	mov	ax,ds
	mov	es,ax
	assume	es:MOUSE
	mov	byte ptr [curwd],3	; Save cursor width and height
	mov	byte ptr [curht],maxcurht
	mov	[cursize],3*maxcurht	; Save cursor size
	mov	[fLCDSolution],SMALL
	mov	si,offset MOUSE:SmallCursor
	call	move_cursors		; Move cursor masks
	call	call1

@@:
	retf

int_08_entry	endp

endif	; LCD

;-----------------------------------------------------------------------------
;
; mouse_com
;
; Entry for mouse function calls (Interrupt 33h).
;   See chapter 8 of mouse book.
;
; Entry:  ax : function number
;	  bx : M1
;	  cx : M2
;	  dx : M3
;
; Exit:   ax : M1
;	  bx : M2
;	  cx : M3
;	  dx : M4
;
; Alters: Nothing except those registers noted in the mouse book.
;
;-----------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

mouse_com	proc	near

ifdef	HISTORICAL
	cmp	[HistFuncIndex],2048	; Mouse function call list full?
	jae	@F			; Jif full
	push	bx			; Save BX
	mov	bx,offset MOUSE:HistFuncCalls	; Get address of table
	add	bx,[HistFuncIndex]	; Point to available entry
	mov	MOUSE:[bx],al		; Save function call
	inc	[HistFuncIndex]		; Point to next avail entry
	pop	bx			; Recover BX

@@:
endif	; HISTORICAL

	cmp	al,Max_Func		; Is it a valid function?
	jae	CheckSecret		; No - skip

ifdef	Arabic
;	sti				; re-enable interrupts

	; ----- check for ARAMOUSE specific function calls
	cmp	ah,ARAMOUSE_API		; specific arabic mouse function call ?
	jnz	ARA10			; No, jump over
	call	specific_int33		; Yes, process function call (sub-function in AL)
	jmp	short ARA90		; and get-out...

	; ----- validate function call number.
ARA10:
	cmp	al,46			; Is it ChangeLoadedParameters?
	jnz	@F			; No, skip
	mov	di,ax			; Yes, save sub-function in di
	xor	ah,ah			; Clear sub-function

@@:
	cbw				; Expand byte command to word
	shl	ax,1			; Convert words to bytes
	mov	[JmpTableOffset],ax	; Save the offset into the jump table

	cmp	[ArabicON],FALSE	; Arabic installed?
	je	ARA20			; ... no, call original INT 33 routine

	; ----- save && prepare used registers.
	push	bx			; Save environment
	mov	bx,ax			; Need BX to index
	mov	ax,[bx][input33]	; AX = Offset of function code
	pop	bx			; Restore environment

	; ----- call the INPUT function parser
	call	ax			; call the "arabic input" parser
	jc	ARA70			; jump over call to OLD one if carry is set !

	; ----- call the child INT33 ISR...
ARA20:
	push	bx			; Save environment
	mov	bx,[JmpTableOffset]	; Need BX to index
	mov	ax,[bx][com_jmp]	; AX = Offset of function code
	pop	bx			; Restore environment
	call	ax			; Go perform the mouse command
	assume	ds:nothing, es:nothing
	cmp	[ArabicON],FALSE	; Arabic installed?
	je	ARA90			; ... no, done

	; ----- call the OUTPUT function parser
ARA70:
	push	bx			; Save environment
	mov	bx,[JmpTableOffset]	; Need BX to index
	mov	ax,[bx][output33]	; AX = Offset of function code
	pop	bx			; Restore environment
	call	ax			; call the "arabic output" parser

ARA90:
	ret
else	; NOT Arabic

	cmp	al,46			; Is it ChangeLoadedParameters?
	jnz	@F			; No, skip
	mov	di,ax			; Yes, save sub-function in di
	xor	ah,ah			; Clear sub-function

@@:
	push	bx			; Save environment
	cbw				; Expand byte command to word
	shl	ax,1			; Convert words to bytes
	mov	bx,ax			; Need BX to index
	mov	ax,[bx][com_jmp]	; AX = Offset of function code
	pop	bx			; Restore environment
	call	ax			; Go perform the mouse command
	assume	ds:nothing, es:nothing
	ret
endif	; NOT Arabic

CheckSecret:
	assume	ds:MOUSE, es:nothing

	cmp	al,"M"			; Is it secret "M" call?
	jne	@F			; No - skip
	mov	di,ds			; ES = Our data segment
	mov	es,di			; Two instructions needed
	assume	es:MOUSE
	mov	di,offset MOUSE:secret_message1 ; ES:DI -> Secret message
	ret				; No need to check for "m"

@@:
	assume	es:nothing
	cmp	al,"m"			; Is it secret "m" call?
	jne	@F			; No - skip
	mov	di,ds			; ES = Our data segment
	mov	es,di			; Two instructions needed
	assume	es:MOUSE
	mov	di,offset MOUSE:MouseStateVars ; ES:DI -> Secret structure

@@:
	assume	es:nothing
	ret

mouse_com	endp

if	VMMouse

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

Win2F:
	cld
	push	cs
	pop	ds
	assume	ds:MOUSE		; DS = MOUSE segment
	dec	ax			; Set mouse position?
	jnz	WinDisable		;  No - try disable
  ;
  ; At this point, BX = X, CX = Y, DX = current button state
  ; si = released buttons mask...
  ;
	mov	[fVMCursorOn],al	; disable cursor drawing...
	mov	[virtual_x],bx
	mov	[virtual_y],cx
	mov	[RawXCount],bx
	mov	[RawYCount],cx
	sub	bx,[x_cursor]		; BX = delta x movement
	sub	cx,[y_cursor]		; CX = delta y movement
	add	[x_cursor],bx
	add	[y_cursor],cx
	call	PixToMickeys
	mov	ax,si			; int_cond in al
	or	al,1			; always moved...
	mov	[int_cond],al		; save
	call	SetButtonState
	mov	MOUSE:[button_state],dl	; set button state and jump...
	clc
	jmp	MOUSE:Skip_Ack_8259	; jump to it?

WinDisable:

	dec	ax			; Disable cursor drawing?
	jnz	WinEnable		;  No - try enable
	mov	[fVMCursorOn],al	; Windows says cursor off
	cmp	[fCursor],al		; Cursor on?
	jne	WinDone			; No - skip
	call	SkipVMRestoreScreen	; Restore the screen
	jmp	short WinDone

WinEnable:
	dec	ax			; Enable cursor drawing?
	jnz	WinDone			;  No - done
	cmp	[fVMCursorOn],FALSE	; Is cursor off?
	jne	WinDone			;  No - done
	mov	[fVMCursorOn],TRUE	; Windows says cursor on
	cmp	[fCursor],al		; Is cursor already on in APP?
	jne	WinDone			;  No - skip
	inc	[fCursorLock]		; Prevent interrupt handler from
					; calling us.  We don't want screen
					; contention problems.
	call	move_cursor		; Display the cursor
	dec	[fCursorLock]		; Now ok for interrupt handler calls

WinDone:
	iret

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

PixToMickeys	proc	near

	push	dx
	mov	ax,bx
	shr	ax,1
	shr	ax,1
	shr	ax,1
	mul	[XMickeyTo8PixelRatio]
	add	[x_count],ax
	mov	ax,cx
	shr	ax,1
	shr	ax,1
	shr	ax,1
	mul	[YMickeyTo8PixelRatio]
	add	[y_count],ax
	mov	[XMickeyTo8PixelRemainder],0
	mov	[YMickeyTo8PixelRemainder],0
	mov	bx,[x_cursor]
	mov	cx,[y_cursor]
	pop	dx
	ret

PixToMickeys	endp


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetButtonState	proc	near

	mov	[RawButtons],0

ifdef	Arabic
	cmp	[bconactive],FALSE	; A-DOS already active ??
	jz	Irq_no	 		; No, so jump over
	cmp     [ArabicOn],FALSE
	jz      Irq_no
	mov	bx,[spriteX_L]		; Yes, init. SI with the logical X pos.

Irq_no:
endif	; Arabic

	test	al,00000010B
	jz	@F
	inc	[p_button_press]
	mov	[p_p_x],bx
	mov	[p_p_y],cx
	or	[RawButtons],20h

@@:
	test	al,00000100B
	jz	@F
	inc	[p_button_rel]
	mov	[p_r_x],bx
	mov	[p_r_y],cx

@@:
	test	al,00001000B
	jz	@F
	inc	[s_button_press]
	mov	[s_p_x],bx
	mov	[s_p_y],cx
	or	[RawButtons],10h

@@:
	test	al,00010000B
	jz	@F
	inc	[s_button_rel]
	mov	[s_r_x],bx
	mov	[s_r_y],cx

@@:
	ret
	
SetButtonState	endp

endif	; VMMouse

code	ends

	end
