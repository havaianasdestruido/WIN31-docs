;/*
; *                      Microsoft Confidential
; *                      Copyright (C) Microsoft Corporation 1991
; *                      All Rights Reserved.
; */

PUBLIC signon
PUBLIC signoff
PUBLIC warning1
PUBLIC warning2
PUBLIC Noloadumb

vseg    segment public 'CODE'

	assume  cs:vseg
	assume	ds:nothing


SignOn:  
        db      0Dh,0Ah
        db      'Smartdrv double buffering manager installed.'
        db      0Dh,0Ah,'$'

SignOff:  
        db      0Dh,0Ah
        db      'Smartdrv double buffering manager not installed.'
        db      0Dh,0Ah,'$'
Warning1:
	db	0Dh,0Ah
	db	' ','$'
Warning2:
	db	' ','$'

Noloadumb db	0Dh,0ah,'Double-buffering driver cannot be loaded into a UMB.'
	  db	0DH,0ah,'Do not use the devicehigh command or other load-high'
	  db	0DH,0ah,'utilities to load SMARTDRV.EXE.'
	  db	0dh,0ah,07h,07h,07h,07h,'$'
vseg ends

end
