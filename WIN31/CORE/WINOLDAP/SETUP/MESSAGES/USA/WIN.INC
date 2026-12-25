;****************************************************************************
;
; Translatable text for win.asm
;
;****************************************************************************

Msg_Need386      db 'Cannot run in 386 enhanced mode;',10,13
                 db 'enter WIN to run in standard mode.',10,13,'$'

Msg_Need286or386 db 'Your computer cannot run Windows in either standard or 386',10,13
                 db 'enhanced mode.',10,13,'$'

msg_nofiles	 db 'Cannot find files needed to run in either standard or 386',10,13
		 db 'enhanced mode;',10,13
                 db 'check to ensure the path is correct or reinstall Windows.',10,13,'$'

msg_nowin386     db 'Cannot find WIN386.EXE needed to run in 386 enhanced mode;',10,13
                 db 'check to ensure the path is correct or reinstall Windows.',10,13,'$'

msg_nodosx       db 'Cannot find DOSX.EXE needed to run in standard mode;',10,13
                 db 'check to ensure the path is correct or reinstall Windows.',10,13,'$'

msg_wrong_himem  db 'Invalid HIMEM.SYS;',10,13
                 db 'install HIMEM.SYS from your Windows Setup disks.',10,13,'$'

msg_no_himem     db 'Missing HIMEM.SYS;',10,13
                 db 'Make sure that the file is in your Windows directory and that its',10,13
		 db 'location is correctly specified in your CONFIG.SYS file.',10,13,'$'

bad_dos_ver      db 'Must have MS-DOS version 3.10 or greater',10,13,'$'

msg_lowmem       db 'Insufficient conventional memory to run Windows;',10,13
                 db 'reconfigure your system to increase available memory and try again.',10,13,'$'

msg_low_handles  db 'Insufficient file handles available',10,13
                 db 'increase files= statement in config.sys to 30 or greater',10,13,'$'

IFDEF ROM
msg_no_ROM	 db 'Cannot find Windows in ROM.',10,13,'$'
msg_no_real_supp db 'Unable to run Windows from ROM in standard mode.',10,13,'$'
ENDIF

