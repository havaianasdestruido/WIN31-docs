;
; Program DECnet-DOS, Module dn.inc - 	Interrupt interface to DECnet 
;   	    	    	    	    	network process
;
;  Copyright (C) 1990 All Rights Reserved, by
;  Digital Equipment Corporation, Maynard, Mass.
; 
;  This software is furnished under a license and may be used and copied
;  only  in  accordance  with  the  terms  of such  license and with the
;  inclusion of the above copyright notice. This software or  any  other
;  copies thereof may not be provided or otherwise made available to any
;  other person. No title to and ownership of  the  software  is  hereby
;  transferred.
; 
;  The information in this software is subject to change without  notice
;  and  should  not be  construed  as  a commitment by Digital Equipment
;  Corporation.
; 
;  Digital assumes no responsibility for the use or  reliability  of its
;  software on equipment which is not supplied by Digital.
; 
;
; Networks & Communications Software Engineering
;
;


;******************************************************************************
; Temporary values for DECnet under WINDOWS v3.0
;******************************************************************************

VDNET_DEVICE_ID EQU     538*32         ; temp value

VDNET_INIT_ORDER EQU    054000000h     ; same as NETBIOS




;******************************************************************************
; DECnet int 6e function codes
;******************************************************************************
PRU_ATTACH	EQU	0	; attach protocol to up
PRU_DETACH	EQU	1	; detach protocol from up
PRU_BIND	EQU	2	; bind socket to address
PRU_LISTEN	EQU	3	; listen for connection
PRU_CONNECT	EQU	4	; establish connection to peer
PRU_ACCEPT	EQU	5	; accept connection from peer
PRU_DISCONNECT	EQU	6	; disconnect from peer
PRU_SHUTDOWN	EQU	7	; won't send any more data
PRU_RCVD	EQU	8	; have taken data; more room now
PRU_SEND	EQU	9	; send this data
PRU_ABORT	EQU	10	; abort (fast DISCONNECT, DETATCH)
PRU_CONTROL	EQU	11	; control operations on protocol
PRU_SENSE	EQU	12	; return status into m
PRU_RCVOOB	EQU	13	; retrieve out of band data
PRU_SENDOOB	EQU	14	; send out of band data
PRU_SOCKADDR	EQU	15	; fetch socket's address
PRU_PEERADDR	EQU	16	; fetch peer's address
PRU_CONNECT2	EQU	17	; connect two sockets

PRU_PROTORCV	EQU	18	; receive from below
PRU_PROTOSEND	EQU	19	; send to below

PRU_CANCEL	EQU     20	; Cancel previous function request
PRU_LOCALINFO	EQU     22	; Local node information
PRU_SELECT	EQU     23	; Select I/O descriptors
PRU_SIOCTL	EQU     24	; Socket I/O control
PRU_SETSOCKOPT	EQU     25	; Set socket option
PRU_GETSOCKOPT	EQU     26	; Get socket option
PRU_KERNELKNOW	EQU     27	; Get kernel knowledge
PRU_READLOG	EQU     28	; read event log
PRU_WRITELOG	EQU     29	; write event log
PRU_NMH 	EQU     30	; network management request

;******************************************************************************
; DECnet IOCB flags
;******************************************************************************

MSG_OOB 	EQU	0001h	; process out-of-band data	     
MSG_PEEK	EQU	0002h	; peek at incoming message	     
MSG_DONTROUTE	EQU	0004h	; send without using routing tables 
MSG_ASYNC	EQU	0008h	; perform function asynchronously   
MSG_CALLBACK	EQU	0010h	; perform callback		     
MSG_NEOM	EQU	0020h   ; don't do to End of Message	     
MSG_NBOM	EQU	0040h	; don't set Beginning of Message    
MSG_NIOCB       EQU	0080h   ; new IOCB format                   
MSG_USRBUF      EQU	0100h   ; use user buffer for data          
MSG_USRWAIT     EQU	0200h   ; don't spin in DNP                 


;******************************************************************************
; Error Codes (errno)
;******************************************************************************

EPERM	EQU	1		; Not owner
ENOENT	EQU	2		; No such file or directory
ESRCH	EQU	3		; No such process
EINTR	EQU	4		; Interrupted system call
EIO	EQU	5		; I/O error
ENXIO	EQU	6		; No such device or address
E2BIG	EQU	7		; Arg list too long
ENOEXEC	EQU	8		; Exec format error
EBADF	EQU	9		; Bad file number
ECHILD	EQU	10		; No children
EAGAIN	EQU	11		; No more processes
ENOMEM	EQU	12		; Not enough core
EACCES	EQU	13		; Permission denied
EFAULT	EQU	14		; Bad address
ENOTBLK	EQU	15		; Block device required
EBUSY	EQU	16		; Mount device busy
EEXIST	EQU	17		; File exists
EXDEV	EQU	18		; Cross-device link
ENODEV	EQU	19		; No such device
ENOTDIR	EQU	20		; Not a director
EISDIR	EQU	21		; Is a directory
EINVAL	EQU	22		; Invalid argument
ENFILE	EQU	23		; File table overflow
EMFILE	EQU	24		; Too many open files
ENOTTY	EQU	25		; Not a typewriter
ETXTBSY	EQU	26		; Text file busy
EFBIG	EQU	27		; File too large
ENOSPC	EQU	28		; No space left on device
ESPIPE	EQU	29		; Illegal seek
EROFS	EQU	30		; Read-only file system
EMLINK	EQU	31		; Too many links
EPIPE	EQU	32		; Broken pipe

; math software
EDOM	EQU	33		; Argument too large
ERANGE	EQU	34		; Result too large

; non-blocking and interrupt i/o

EWOULDBLOCK	EQU	35	; Operation would block
EINPROGRESS	EQU	36	; Operation now in progress
EALREADY	EQU	37	; Operation already in progress

; ipc/network software

;    argument errors
ENOTSOCK	EQU	38	; Socket operation on non-socket
EDESTADDRREQ	EQU	39	; Destination address required
EMSGSIZE	EQU	40	; Message too long
EPROTOTYPE	EQU	41	; Protocol wrong type for socket
ENOPROTOOPT	EQU	42	; Protocol not available
EPROTONOSUPPORT	EQU	43	; Protocol not supported
ESOCKTNOSUPPORT	EQU	44	; Socket type not supported
EOPNOTSUPP	EQU	45	; Operation not supported on socket
EPFNOSUPPORT	EQU	46	; Protocol family not supported
EAFNOSUPPORT	EQU	47	; Address family not supported by protocol family
EADDRINUSE	EQU	48	; Address already in use
EADDRNOTAVAIL	EQU	49	; Can't assign requested address

;    operational errors
ENETDOWN	EQU     50	; Network is down
ENETUNREACH	EQU     51	; Network is unreachable
ENETRESET	EQU     52	; Network dropped connection on reset
ECONNABORTED	EQU     53	; Software caused connection abort
ECONNRESET	EQU     54	; Connection reset by peer
ENOBUFS	        EQU 	55	; No buffer space available
EISCONN	        EQU 	56	; Socket is already connected
ENOTCONN	EQU     57	; Socket is not connected
ESHUTDOWN	EQU     58	; Can't send after socket shutdown
ETOOMANYREFS	EQU     59	; Too many references: can't splice
ETIMEDOUT	EQU     60	; Connection timed out
ECONNREFUSED	EQU     61	; Connection refused
ELOOP	        EQU 	62	; Too many levels of symbolic links
ENAMETOOLONG	EQU     63	; File name too long
EHOSTDOWN	EQU     64	; Host is down
EHOSTUNREACH	EQU     65	; No route to host
ENOTEMPTY	EQU     66	; Directory not empty
EPROCLIM	EQU     67	; Too many processes
EUSERS	        EQU 	68	; Too many users
EDQUOT  	EQU 	69	; Disc quota exceeded

;******************************************************************************
; Link Status
;******************************************************************************

LL_INACTIVE		EQU 0		; logical link inactive
LL_CONNECTING		EQU 1		; logical link connecting
LL_RUNNING		EQU 2		; logical link running
LL_DISCONNECTING	EQU 3		; logical link disconnecting

SOCK_STREAM	EQU 1		; stream socket
SOCK_DGRAM	EQU 2		; datagram socket
SOCK_RAW	EQU 3		; raw-protocol interface
SOCK_RDM	EQU 4		; reliably-delivered message
SOCK_SEQPACKET	EQU 5		; sequenced packet stream

;
;  Option flags per-socket.
;

SO_DEBUG	EQU 01h		; turn on debugging info recording
SO_ACCEPTCONN	EQU 02h		; socket has had listen()
SO_REUSEADDR	EQU 04h		; allow local address reuse
SO_KEEPALIVE	EQU 08h		; keep connections alive
SO_DONTROUTE	EQU 10h		; just use interface addresses
					; 0x20 was SO_NEWFDONCONN
SO_USELOOPBACK	EQU 40h		; bypass hardware when possible
SO_LINGER	EQU 80h		; linger on close if data present
SO_DONTLINGER	EQU 0FF7Fh	; don't linger on close if data

SO_RCVUSRBUF    EQU 0100h          ; select ready on partial msg

;
;  Address families.
;

AF_DECnet	EQU 1
AF_NSP		EQU AF_DECnet
AF_NMH		EQU 2
AF_DLX		EQU 3
AF_ROU		EQU 4           ; internal
AF_DCP		EQU 5
AF_SES		EQU 6

AF_MAX		EQU 6

; 
; Protocol types.
;

PF_RAW		EQU 1		; DLX data
PF_MOP		EQU 2		; DLX MOP data

PF_MAX		EQU 2

;
; Level number for (get/set)sockopt() to apply to socket itself.
;

SOL_SOCKET	EQU 0FFFFh              ; options for socket level

;
; Maximum queue length specifiable by listen.
;

SOMAXCONN	EQU 5


;******************************************************************************
; DECnet NSP level socket options (setsockopt/getsockopt)
;******************************************************************************

DSO_CONDATA	EQU 1			; set/get connect data  
DSO_DISDATA	EQU 2			; set/get disconnect data  
DSO_CONACCESS	EQU 3			; set/get connect access data  
DSO_ACCEPTMODE	EQU 4			; set/get accept mode  
DSO_CONACCEPT	EQU 5			; accept deferred connection  
DSO_CONREJECT	EQU 6			; reject deferred connection  
DSO_LINKINFO	EQU 7			; set/get link information  
DSO_STREAM	EQU 8			; set socket type to stream  
DSO_SEQPACKET	EQU 9			; set socket type to sequenced packet  
DSO_LINKHOLD    EQU 10                  ; set link holding timer  
DSO_FLOWCTRL    EQU 11                  ; set flow control  

DSO_MAX         EQU 11                  ; highest option defined  


;******************************************************************************
; DECnet set/get DSO_ACCEPTMODE values (bit mask)   
;******************************************************************************

ACC_IMMED	EQU 0			; accept immediately  
ACC_DEFER	EQU 1			; defer acceptance  
ACC_REUSE       EQU 2                   ; reuse listen socket  
ACC_LISTEN      EQU 3                   ; Don't reuse listen socket  

;******************************************************************************
; DECnet SIOCTL codes
;******************************************************************************
FIONREAD	EQU 1	; Get number of bytes to read
FIONBIO		EQU 2	; Toggle socket blocking/nonblocking i/o
FIONASYNC	EQU 3	; Set socket to asynch - not implemented
FIORENUM	EQU 4	; change a socket's assigned number




;******************************************************************************
;      Return Codes
;******************************************************************************
DN_SUCCESS      EQU 0
DN_ERROR        EQU -1
DN_PENDING      EQU -2
;******************************************************************************
;                  S T R U C T U R E    D E F I N I T I O N S
;******************************************************************************
; IOCB substructure definitions:
;
;  NADDR_STRUC
;

NADDR_STRUC STRUC
    a_len   DW  ?
    a_addr  DW  ?
NADDR_STRUC ENDS

;  SOCKADDR_STRUC
;  
SOCKADDR_STRUC STRUC
    sdn_family      DW ?
    sdn_flags       DB ?
    sdn_objnum      DB ?
    sdn_objnamel    DW ?
    sdn_objname     DB 16 DUP (?)
    sdn_add         DD ?
SOCKADDR_STRUC  ENDS

; LINKINFO_STRUC
;
LINKINFO_STRUC  STRUC
    idn_segsize     DW  ?
    idn_linkstate   DB  ?
LINKINFO_STRUC  ENDS

; OPTDATA_STRUC
;
OPTDATA_STRUC   STRUC
    opt_status      DW  ?
    opt_optl        DW  ?
    opt_data        DB 16 DUP (?)
OPTDATA_STRUC   ENDS

; ACCESSDATA_STRUC
;
ACCESSDATA_STRUC    STRUC
    acc_accl        DW  ?
    acc_acc         DB 40 DUP (?)
    acc_passl       DW  ?
    acc_pass        DB 40 DUP (?)
    acc_userl       DW  ?
    acc_user        DB 40 DUP (?)
ACCESSDATA_STRUC    ENDS

; LOCALINFO_STRUC
LOCALINFO_STRUC     STRUC
    lcl_version         DB 3 DUP (?)
    lcl_nodename        DB 7 DUP (?)
    lcl_nodeaddr        DW  ?
    lcl_segsize         DW  ?
    lcl_sockets         DB  ?
    lcl_decnet_device   DB  ?
    lcl_decnet_path     DD  ?
LOCALINFO_STRUC     ENDS

; SELECT_STRUC 
;
SELECT_STRUC        STRUC
    sel_nfds        DW  ?
    sel_read        DD  ?
    sel_write       DD  ?
    sel_except      DD  ?
    sel_seconds     DW  ?
SELECT_STRUC        ENDS

; SELECT2_STRUC
;
SELECT2_STRUC       STRUC
    sel2_nfds       DW  ?
    sel2_reads      DB 8 DUP (?)
    sel2_write      DB 8 DUP (?)
    sel2_except     DB 8 DUP (?)
    sel2_seconds    DW  ?
SELECT2_STRUC       ENDS

; ATTACH_STRUC
;
ATTACH_STRUC        STRUC
    att_socket      DW  ?
    att_domain      DW  ?
    att_type        DW  ?
    att_protocol    DW  ?
    att_srp         DW  ?
    att_supreq      DW  ?
ATTACH_STRUC        ENDS

; LISTEN_STRUC
;
LISTEN_STRUC        STRUC
    lsn_backlog     DW  ?
LISTEN_STRUC        ENDS

; SIOCTL_STRUC
SIOCTL_STRUC        STRUC
    sio_s           DW  ?
    sio_request     DW  ?
    sio_argp        DD  ?       ; pointer to arg list
SIOCTL_STRUC        ENDS

; SOCKOPT_STRUC
;
SOCKOPT_STRUC       STRUC
    sop_level       DW  ?
    sop_optname     DW  ?
    sop_optval      DD  ?       ; pointer to value
    sop_optlen      DW  ?       ; length
SOCKOPT_STRUC       ENDS

; BUFFER_STRUC
;
BUFFER_STRUC        STRUC
    io_buffer       DD  ?       ; pointer to buffer
    io_buflen       DW  ?
BUFFER_STRUC        ENDS

; The following structure is for network management.
; nmh_val is a pointer sometimes, and a value other times.
; currently, if it is a value, the high-order word is always zero.
; if that changes, decnet.asm will have to change, and so will VDNET.
; They will then have to special-case any functions that take long values.

; NMH_STRUC
NMH_STRUC           STRUC
    nmh_func        DW  ?
    nmh_entity      DW  ?
    nmh_param       DW  ?
    nmh_val         DD  ?       ; *SOMETIMES* this is a pointer
    nmh_cnt         DW  ?
NMH_STRUC           ENDS


; PTR_STRUC (FAR POINTER)
PTR_STRUC           STRUC
    fp_off          DW  ?
    fp_seg          DW  ?
PTR_STRUC           ENDS


;
; IOCB structure definitions
;
; This data structure is a mirror image of the NIOCB declared 
; in the C header file IOCB.H
;
; DECnet-DOS I/O control block for NIOCB calls to the network process.
; Consists of a header substructure which is
; used in every driver call, and a plist, parameter list union
;
NIOCB_STRUC  STRUC
    io_fcode    DB  ? ;     Function code 
    io_socket   DW  ? ;     Socket handle 
    io_flags    DW  ? ;     Flags 
    io_status   DW  ? ;     Place for return status value  
    io_errno    DW  ? ;     Place for return of errno value 
    io_psize    DW  ? ;     Size of function parameter list 
    io_res      DB  ? ;     Reserved (roundup)           
    io_ciocb    DD  ? ;     callback address  
    io_plist    DB  26 DUP (?) ; Parameter list for I/O
NIOCB_STRUC  ENDS

OLD_IOCB_STRUC  STRUC
    old_fcode    DB  ? ;    Function code 
    old_socket   DW  ? ;    Socket handle 
    old_flags    DW  ? ;    Flags 
    old_status   DW  ? ;    Place for return status value  
    old_errno    DW  ? ;    Place for return of errno value 
    old_psize    DW  ? ;    Size of function parameter list 
    old_plist    DB  26 DUP (?) ; Parameter list for I/O
    old_ciocb    DD  ? ;    callback address
OLD_IOCB_STRUC  ENDS

;******************************************************************************
; end of IOCB structure definitions
;******************************************************************************

IOCB_MIN_SIZE   EQU    16
