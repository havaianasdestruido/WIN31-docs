EPERM		EQU	1		; Not owner 
ENOENT		EQU	2		; No such file or directory 
ESRCH		EQU	3		; No such process 
EINTR		EQU	4		; Interrupted system call 
EIO		EQU	5		; I/O error 
ENXIO		EQU	6		; No such device or address 
E2BIG		EQU	7		; Arg list too long 
ENOEXEC		EQU	8		; Exec format error 
EBADF		EQU	9		; Bad file number 
ECHILD		EQU	10		; No children 
EAGAIN		EQU	11		; No more processes 
ENOMEM		EQU	12		; Not enough core 
EACCES		EQU	13		; Permission denied 
EFAULT		EQU	14		; Bad address 
ENOTBLK		EQU	15		; Block device required 
EBUSY		EQU	16		; Mount device busy 
EEXIST		EQU	17		; File exists 
EXDEV		EQU	18		; Cross-device link 
ENODEV		EQU	19		; No such device 
ENOTDIR		EQU	20		; Not a directory*/
EISDIR		EQU	21		; Is a directory 
EINVAL		EQU	22		; Invalid argument 
ENFILE		EQU	23		; File table overflow 
EMFILE		EQU	24		; Too many open files 
ENOTTY		EQU	25		; Not a typewriter 
ETXTBSY		EQU	26		; Text file busy 
EFBIG		EQU	27		; File too large 
ENOSPC		EQU	28		; No space left on device 
ESPIPE		EQU	29		; Illegal seek 
EROFS		EQU	30		; Read-only file system 
EMLINK		EQU	31		; Too many links 
EPIPE		EQU	32		; Broken pipe 
EDOM		EQU	33		; Argument too large 
ERANGE		EQU	34		; Result too large 
EWOULDBLOCK	EQU	35		; Operation would block 
EINPROGRESS	EQU	36		; Operation now in progress 
EALREADY	EQU	37		; Operation already in progress 
ENOTSOCK	EQU	38		; Socket operation on non-socket 
EDESTADDRREQ	EQU	39		; Destination address required 
EMSGSIZE	EQU	40		; Message too long 
EPROTOTYPE	EQU	41		; Protocol wrong type for socket 
ENOPROTOOPT	EQU	42		; Protocol not available 
EPROTONOSUPPORT	EQU	43		; Protocol not supported 
ESOCKTNOSUPPORT	EQU	44		; Socket type not supported 
EOPNOTSUPP	EQU	45		; Operation not supported on socket 
EPFNOSUPPORT	EQU     46		; Protocol family not supported 
EAFNOSUPPORT	EQU     47		; Address family not supported by protocol family 
EADDRINUSE	EQU     48		; Address already in use 
EADDRNOTAVAIL	EQU     49		; Can't assign requested address 
ENETDOWN	EQU     50		; Network is down 
ENETUNREACH	EQU     51		; Network is unreachable 
ENETRESET	EQU     52		; Network dropped connection on reset 
ECONNABORTED	EQU     53		; Software caused connection abort 
ECONNRESET	EQU     54		; Connection reset by peer 
ENOBUFS	EQU     	55		; No buffer space available 
EISCONN	EQU     	56		; Socket is already connected 
ENOTCONN	EQU     57		; Socket is not connected 
ESHUTDOWN	EQU     58		; Can't send after socket shutdown 
ETOOMANYREFS	EQU     59		; Too many references: can't splice 
ETIMEDOUT	EQU     60		; Connection timed out 
ECONNREFUSED	EQU     61		; Connection refused 
ELOOP	EQU     	62		; Too many levels of symbolic links 
ENAMETOOLONG	EQU     63		; File name too long 
EHOSTDOWN	EQU     64		; Host is down 
EHOSTUNREACH	EQU     65		; No route to host 
ENOTEMPTY	EQU     66		; Directory not empty 
EPROCLIM	EQU     67		; Too many processes 
EUSERS	EQU     	68		; Too many users 
EDQUOT	EQU     	69		; Disc quota exceeded
