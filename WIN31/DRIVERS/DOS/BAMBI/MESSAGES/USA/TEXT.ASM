;/*
; *                      Microsoft Confidential
; *                      Copyright (C) Microsoft Corporation 1991
; *                      All Rights Reserved.
; */

include bambi.inc


PUBLIC	msg_installed
PUBLIC	msg_version_fail
PUBLIC	msg_XMS_memory_error
PUBLIC	help_text
PUBLIC  statistics1
PUBLIC  statistics2
PUBLIC  statistics3
PUBLIC  statistics4
PUBLIC  statistics5
PUBLIC	drivestring1
PUBLIC  drivestring2
PUBLIC  drivestring3
PUBLIC 	msg_in_dos_box
PUBLIC	msg_cannot_cache
PUBLIC  bufferstring1
PUBLIC  bufferstring2
PUBLIC  bufferstring3
PUBLIC  extrastatus1
PUBLIC  extrastatus2
PUBLIC  extrastatus3
PUBLIC  extrastatus4
PUBLIC  extrastatus5
PUBLIC  msg_too_large
PUBLIC 	msg_dos_access
PUBLIC  msg_dos_access2
PUBLIC	msg_no_himem

zseg    segment public 'CODE'

	assume  cs:zseg
	assume	ds:nothing



msg_installed	db	0dh,0ah,'The memory-resident portion of SMARTDrive is loaded.',0dh,0ah,'$'
msg_in_dos_box  db	0dh,0ah,'You cannot load SMARTDrive when a shell program (such as'
		db	0dh,0ah,'MS-DOS shell) or Windows is running. Quit Windows or the'
		db	0dh,0ah,'shell program, and then load SMARTDrive.',0dh,0ah,'$'

msg_version_fail	db	0dh,0ah,'SMARTDrive requires MS-DOS version 3.1 or later.',0dh,0ah,'$'
msg_XMS_memory_error db 'There is insufficient XMS memory to load SMARTDrive.',0dh,0ah,'$'
msg_no_himem	     db 'SMARTDrive cannot be loaded because the XMS driver, HIMEM.SYS'
		     db	0dh,0ah
		     db	'is not loaded.  Check the CONFIG.SYS file for a device=himem.sys'
		     db	0dh,0ah
		     db	'command line.'
		     db	0dh,0ah,'$'
		
msg_cannot_cache	db 0dh,0ah,'Warning: Unable to use a disk cache on the specified drive',0dh,0ah,'$'
msg_too_large	db	0dh,0ah,'SMARTDrive configuration is too large.',0dh,0ah,'$'
msg_dos_access	db	0dh,0ah,'Non-fatal error detected: error #','$'
msg_dos_access2	db	0dh,0ah,'$'
help_text    	db	0dh,0ah,'Installs and configures the SMARTDrive disk-caching utility.'
		db	0dh,0ah
		db	0dh,0ah,'smartdrv [[/E:elementsize] [/B:buffersize] [drive [+]|[-]] [size] [winsize]]...'
		db	0dh,0ah
		db	0dh,0ah,'drive letter    Specifies the letter of the disk drive to cache.'
		db	0dh,0ah,'                (drive letter alone specifies read caching only)'
		db	0dh,0ah,'+               Enables write-behind caching for the specified drive.'
		db	0dh,0ah,'-               Disables all caching for the specified drive.'
		db	0dh,0ah,'size            Specifies the amount of XMS memory (KB) used by the cache.'
		db	0dh,0ah,'winsize         Specifies the amount of XMS memory (KB) used in Windows.'
		db	0dh,0ah,'/E:element size Specifies the size of the cache elements (in bytes).'
		db	0dh,0ah,'/B:buffer size  Specifies the size of the read buffer.'
		db	0dh,0ah,'/C              Writes all write-behind information to the hard disk.'
		db	0dh,0ah,'/R              Clears the contents of existing cache and restarts SMARTDrive.'
		db	0dh,0ah,'/L              Loads SMARTDrive into low memory.'
		db	0dh,0ah,'/Q              Prevents the display of SMARTDrive information on your screen.'
		db	0dh,0ah,'/S              Displays additional information about the status of SMARTDrive.'
		db	0dh,0ah
		db	0dh,0ah,'$'

statistics1	db	'Microsoft SMARTDrive Disk Cache version '
include version.inc
		db	0dh,0ah,'Copyright 1991,1992 Microsoft Corp.'
		db	0dh,0ah,'$'
statistics2	db	0dh,0ah,'Cache size: $'
statistics3	db	' bytes'
		db	0dh,0ah,'Cache size while running Windows: $'
statistics4	db	' bytes'
		db	0dh,0ah
		db	0dh,0ah,'            Disk Caching Status'
		db	0dh,0ah,'drive   read cache   write cache   buffering'
		db	0dh,0ah,'--------------------------------------------$'
statistics5	db	0dh,0ah
		db	0dh,0ah,'For help, type "Smartdrv /?".'
		db	0dh,0ah,'$'
drivestring1	db	0dh,0ah,'  ?:       yes           yes','$'              
drivestring2	db	0dh,0ah,'  ?:       yes           no ','$'
drivestring3    db	0dh,0ah,'  ?:       no            no ','$'

extrastatus1	db	0dh,0ah
		db	'Room for $'
extrastatus2	db	' elements of $'
extrastatus3	db	' bytes each'
		db	0dh,0ah,'There have been $'
extrastatus4	db	' cache hits'
		db	0dh,0ah,'    and $'
extrastatus5	db	' cache misses'
		db	0dh,0ah,'$'

bufferstring1	db					    '          yes','$'
bufferstring2   db      				    '          no','$'
bufferstring3   db					    '          -','$'

zseg ends

end
