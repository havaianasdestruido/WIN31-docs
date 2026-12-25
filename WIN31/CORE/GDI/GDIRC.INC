;/*
        if      0
;*/

#define	SIZE_T2FLTCAPTION 60		//size of T2 fault box caption
#define	SIZE_T2FLTMESSAGE 240 		//size of T2 fault box message

#define SP_ERRORGENERAL 100
#define SP_ERROROOP     101
#define SP_ERRORDNS     102
#define SP_ERRORTX      103
#define SP_ERROROUTOFDISK       104
#define SP_ERRT2FLTCAPTION	105
#define SP_ERRT2FLTMESSAGE	106

#define TABLE_CHARXLATETABLE    1000

#define RT_RCDATA       MAKEINTRESOURCE(10)

#ifndef RC_INVOKED

/* function prototypes for resource management */
extern int   (FAR PASCAL *lpfnLoadString)(WORD,WORD,LPSTR,int);
extern int   (FAR PASCAL *lpfnFindResource)(WORD,LPSTR,LPSTR);
extern int   (FAR PASCAL *lpfnLoadResource)(WORD,WORD);
extern LPSTR (FAR PASCAL *lpfnLockResource)(WORD);
extern int   (FAR PASCAL *lpfnUnlockResource)(WORD);
extern int   (FAR PASCAL *lpfnFreeResource)(WORD);

/* resource functions need hInstance... */
extern WORD hGDIModule;

#endif

;/*
        endif

SIZE_T2FLTCAPTION equ 	60 		;size of T2 fault box caption
SIZE_T2FLTMESSAGE equ 	240		;size of T2 fault box message


SP_ERRORGENERAL equ     100
SP_ERROROOP     equ     101
SP_ERRORDNS     equ     102
SP_ERRORTX      equ     103
SP_ERRT2FLTCAPTION equ	105
SP_ERRT2FLTMESSAGE equ	106


TABLE_CHARXLATETABLE    equ     1000

RT_RCDATA       equ     10

ifndef RC_INVOKED

; function prototypes for resource management 
ExternFP lpfnLoadString

; resource functions need hInstance
sBegin data
        ExternW hGDIModule
sEnd data

endif

;*/
