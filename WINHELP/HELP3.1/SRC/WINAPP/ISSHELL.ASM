;From toddla Thu Jun 28 18:29:40 1990
;To: robertbu
;Subject: Re: Running in a shell
;Date: Thu Jun 28 18:28:28 1990


;|
;| Is there a way to determine if an application is running in a Windows
;| 3.0 shell?  Thanks.
;|
;| == Rob ==
;|

        mov     ax,1600h
        int     2fh
        test    al,7fh
        jz      not_running_under_win386
        ;
        ; al contains the following:
        ;
        ;   01h     Win386 2.x
        ;   FFh     Win386 2.x
        ;   al = major version, ah = minor

;    -Todd
