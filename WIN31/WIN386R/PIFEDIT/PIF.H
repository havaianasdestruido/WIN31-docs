#include "windows.h"
#include "pifhelp.h"

extern char hextobyte(LPSTR);

/* EQUATES for special virtual key values that are used a lot */
#define ALTLPARAM    (DWORD)((DWORD)(MapVirtualKey(VK_MENU,0)) << 16L)
#define CTRLLPARAM   (DWORD)((DWORD)(MapVirtualKey(VK_CONTROL,0)) << 16L)
#define SHIFTLPARAM  (DWORD)((DWORD)(MapVirtualKey(VK_SHIFT,0)) << 16L)

/* Special private messages for PIFEDIT */
#define WM_PRIVGETSIZE		WM_USER+20
#define WM_PRIVCLOSEOK		WM_USER+21
#define WM_PRIVCLOSECANCEL	WM_USER+22

/* Max Length of all of the status bar texts, INCLUDING THE NUL */
#define PIFSTATUSLEN		90
/* The number of the status bar items, determines size of resource */
#define NUMSTATUSITEMS		82

/* This is the structure of all of the entries in the status bar resource */
typedef struct {
    int ItemID;
    unsigned char StText[PIFSTATUSLEN];
    } PIFSTATUSITEM;

#define STATRESOURCE		1000
#define STATRESOURCETYPE	 259

/* There is no control for these, IDI_GENSTAT is for the default status text */
#define IDI_GENSTAT		1001
/* IDI_CLOSE is for when IDCANCEL appears as CLOSE */
#define IDI_CANCLOSE		1002

/* Status paint helper structure */
typedef struct {
    int 	dyBorder;		    /* System Border Width/Height	*/
    int 	dyBorderx2;		    /* System Border Width/Height * 2	*/
    int 	dyBorderx3;		    /* System Border Width/Height * 3	*/
    int 	dyStatus;		    /* Status Bar height		*/
    int 	Fntheight;		    /* Height of the font		*/
    HFONT	hFontStatus;		    /* Font used in status bar */
    PIFSTATUSITEM StatusText[NUMSTATUSITEMS];
    } PIFSTATUSPAINT;

/* String table equates */
#define errTitle		0
#define errNoPIFfnf		1
#define errNoPIFpnf		2
#define errNoCreate		3
#define errMmMaxMin386		4
#define errHiLow		5
#define errNoFileHnds		6
#define warSave 		7
#define errNoAcc		8
#define EINSMEMORY		9
#define errNOEND		10
#define EINVALIDFILE		11
#define errDiskFull		12
#define IABOUT			13
#define errBadExt		14
#define errBadProgram		15
#define IS386			16
#define IS286			17
#define PIFCAPTIONADV		18
#define PIFCAPTION		19
#define errNoOpen		20
#define PIFBADFIL		21
#define PIFOLDFIL		22
#define WARNCLOSE		23
#define NONE			24
#define BADHK			25
#define WININISECT		26
#define WININIADV		27
#define WININION		28
#define MENUMNEMONIC1		29
#define MENUMNEMONIC2		30
#define MENUMNEMONIC3		31
#define KEYSEPCHAR		32
#define errBadNumberP		33
#define errBadNumberMR		34
#define errBadNumberMD		35
#define errBadNumberXEMSR	36
#define errBadNumberXEMSD	37
#define NOMODE386		38
#define NOMODE286		39
#define NOTITLE 		40
#define PIFCANCELSTRNG		41
#define PIFDONESTRNG		42
#define errXMSMaxMin386 	44
#define errXMSMaxMin286 	45
#define errEMMMaxMin386 	46
/*
 * #define PIFOLDFIL2		   47
 * #define errEMMMaxMin286	   48
 */
#define errWrongExt		49
#define errSharing		50
#define errCrtRO		51
#define errFlTypePIF		52
#define errFlTypeAll		53

/* DIALOG IDs for DialogBox dialogs */
#define DTOPEN			10
#define DTSAVE			11
#define DTABOUT 		12

/* Return values for SAVE dialog */
#define SAVERETRY		1
#define SAVEDONE		2
#define SAVEERROR		3

/* IDs of special controls in Save As, Open, etc dialogs */
#define ID_PATH 		10
#define ID_EDIT 		11
#define ID_LISTBOX		12
#define ID_LISTBOXDIR		13
#define IDSCROLL		16
#define IDTEXTBOX		17

#define PATHMAX 		128

/* LISTBOX type equates */
#define ATTRDIRLIST		0xC010		/* dirs and drives only */
#define ATTRFILELIST		0x0000		/* normal files */
#define ATTRDIRFILE		0x4010		/* normal files */


#define ID_PIFICON		1

#define ID_PIFMENU		1

/* Dialog templates for main and advanced window dialogs */
#define ID_PIF286TEMPLATE	1
#define ID_PIF386TEMPLATE	2
#define ID_PIF386ADVTEMPLT	3

/*
 * Structure and equates of PIF files
 */

#define PIFEDITMAXPIF		1024	 /* maximum PIF file size we support */
#define PIFEDITMAXPIFL		1024L

#define PIFNAMESIZE		30
#define PIFSTARTLOCSIZE 	63
#define PIFDEFPATHSIZE		64
#define PIFPARAMSSIZE		64
#define PIFSHPROGSIZE		64
#define PIFSHDATASIZE		64

#define PIFEXTSIGSIZE		16

#define PIFSIZE 		367 /* two bytes less, this is used for checksum */

typedef struct {
    char unknown;
    char id;
    char name[PIFNAMESIZE];
    unsigned maxmem;
    unsigned minmem;
    char startfile[PIFSTARTLOCSIZE];
    char MSflags;
    char reserved;
    char defpath[PIFDEFPATHSIZE];
    char params[PIFPARAMSSIZE];
    char screen;
    char cPages;
    unsigned char lowVector;
    unsigned char highVector;
    char rows;
    char cols;
    char rowoff;
    char coloff;
    unsigned sysmem;
    char shprog[PIFSHPROGSIZE];
    char shdata[PIFSHDATASIZE];
    unsigned char behavior;
    unsigned char sysflags;
    } PIFOLD286STR;

typedef struct {
    char extsig[PIFEXTSIGSIZE];
    unsigned extnxthdrfloff;
    unsigned extfileoffset;
    unsigned extsizebytes;
    } PIFEXTHEADER;

#define LASTHEADERPTR		0xFFFF
#define STDHDRSIG		"MICROSOFT PIFEX"

#define W386HDRSIG		"WINDOWS 386 3.0"
#define W286HDRSIG30		"WINDOWS 286 3.0"
/*
 *#define W286HDRSIG31		  "WINDOWS 286 3.1"
 */

typedef struct {
    char unknown;
    char id;
    char name[PIFNAMESIZE];
    unsigned maxmem;
    unsigned minmem;
    char startfile[PIFSTARTLOCSIZE];
    char MSflags;
    char reserved;
    char defpath[PIFDEFPATHSIZE];
    char params[PIFPARAMSSIZE];
    char screen;
    char cPages;
    unsigned char lowVector;
    unsigned char highVector;
    char rows;
    char cols;
    char rowoff;
    char coloff;
    unsigned sysmem;
    char shprog[PIFSHPROGSIZE];
    char shdata[PIFSHDATASIZE];
    unsigned char behavior;
    unsigned char sysflags;
    PIFEXTHEADER stdpifext;
    } PIFNEWSTRUCT;

/*
 * Windows/386 PIF file extension
 *
 */
typedef struct {
    unsigned	  maxmem;
    unsigned	  minmem;
    unsigned	  PfFPriority;
    unsigned	  PfBPriority;
    unsigned	  PfMaxEMMK;
    unsigned	  PfMinEMMK;
    unsigned	  PfMaxXmsK;
    unsigned	  PfMinXmsK;
    unsigned	  long PfW386Flags;
    unsigned	  long PfW386Flags2;
    unsigned	  PfHotKeyScan;
    unsigned	  PfHotKeyShVal;
    unsigned	  PfHotKeyShMsk;
    unsigned char PfHotKeyVal;
    unsigned char PfHotKeyPad[9];
    char params[PIFPARAMSSIZE];
    } PIF386EXT;

/* Bits of PfW386Flags */
#define fEnableClose		0x00000001L
#define fBackground		0x00000002L
#define fExclusive		0x00000004L
#define fFullScreen		0x00000008L
#define fALTTABdis		0x00000020L
#define fALTESCdis		0x00000040L
#define fALTSPACEdis		0x00000080L
#define fALTENTERdis		0x00000100L
#define fALTPRTSCdis		0x00000200L
#define fPRTSCdis		0x00000400L
#define fCTRLESCdis		0x00000800L
#define fPollingDetect		0x00001000L
#define fNoHMA			0x00002000L
#define fHasHotKey		0x00004000L
#define fEMSLocked		0x00008000L
#define fXMSLocked		0x00010000L
#define fINT16Paste		0x00020000L
#define fVMLocked		0x00040000L

/* Bits of PfW386Flags2 */
/*
 *  NOTE THAT THE LOW 16 BITS OF THIS DWORD ARE VDD RELATED!!!!!!!!
 *
 *	You cannot monkey with these bits locations without breaking
 *	all VDDs as well as all old PIF files. SO DON'T MESS WITH THEM.
 *
 */
#define fVidTxtEmulate		0x00000001L
#define fVidNoTrpTxt		0x00000002L
#define fVidNoTrpLRGrfx 	0x00000004L
#define fVidNoTrpHRGrfx 	0x00000008L
#define fVidTextMd		0x00000010L
#define fVidLowRsGrfxMd 	0x00000020L
#define fVidHghRsGrfxMd 	0x00000040L
#define fVidRetainAllo		0x00000080L
/* NOTE THAT ALL OF THE LOW 16 BITS ARE RESERVED FOR VIDEO BITS */


/*
 * Windows/286 PIF file extension
 *
 *
 * Windows 3.00 extension format
 *
 */
typedef struct {
    unsigned	  PfMaxXmsK;
    unsigned	  PfMinXmsK;
    unsigned	  PfW286Flags;
    } PIF286EXT30;

/* Bits of PfW286Flags */
#define fALTTABdis286		0x0001
#define fALTESCdis286		0x0002
#define fALTPRTSCdis286 	0x0004
#define fPRTSCdis286		0x0008
#define fCTRLESCdis286		0x0010
/*
 * Following bit is version >= 3.10 specific
 */
#define fNoSaveVid286		0x0020

#define fCOM3_286		0x4000
#define fCOM4_286		0x8000

/*
 *
 * NEW Windows 3.10 extension format
 *
 *typedef struct {
 *    unsigned	    PfMaxEmsK;
 *    unsigned	    PfMinEmsK;
 *    } PIF286EXT31;
 */

/* behavior and sysflags */
#define SWAPS			0x20
#define SWAPMASK		0x20
#define NOTSWAPMASK		0xdf

#define PARMS			0x40
#define PARMMASK		0x40
#define NOTPARMMASK		0xbf

#define SCR			0xC0
#define SCRMASK 		0xC0
#define NOTSCRMASK		0x3f

#define MASK8087		0x20
#define NOTMASK8087		0xdf
#define KEYMASK 		0x10
#define NOTKEYMASK		0xef

/* Microsoft PIF flags */
#define MEMMASK 		0x01
#define NOTMEMMASK		0xfe

#define GRAPHMASK		0x02
#define TEXTMASK		0xfd

#define PSMASK			0x04
#define NOTPSMASK		0xfb

#define SGMASK			0x08
#define NOTSGMASK		0xf7

#define EXITMASK		0x10
#define NOTEXITMASK		0xef

#define DONTUSE 		0x20

#define COM2MASK		0x40
#define NOTCOM2MASK		0xbf

#define COM1MASK		0x80
#define NOTCOM1MASK		0x7f
