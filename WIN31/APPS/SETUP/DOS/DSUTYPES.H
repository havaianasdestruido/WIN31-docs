/****************************************************************************

 DSUTYPES.H - contains typedefs used by DOS portion of setup for WIN 3.1

 Paul Kennedy
 Copyright (C) Microsoft, 1990, 1991
 October 1990

 Modification History:

 10/19/90 PK -- Massive code cleanup
 4/2/91   MC -- Add .inf item to structures to allow multiple .inf handling.
 06/18/91 VS -- Add flags field to SYSINF structures to handle upgrading
 09/11/91 CC -- Network setup changes

****************************************************************************/

typedef struct
{
   int           Machine;
   int           Display;
   int           Keybrd;
   int           Mouse;
   int	        Net;
   unsigned long NetVer;
   int           Country;
   int           HardDisk;
} IDTYPE, *PID;

typedef struct {
   char           szProf[MAX_PROF_LINE_LEN + 1]; /* to allow for override */
   unsigned char  bOverride;
} HOPROF, *PHOPROF;

typedef struct {
   HOPROF   Machine;
   HOPROF   Display;
   HOPROF   Mouse;
   HOPROF   Network;
   char     szKbdProf[MAX_PROF_LINE_LEN];
   char     szLangProf[MAX_PROF_LINE_LEN];
   char     szKbdLProf[MAX_PROF_LINE_LEN];
   char     szCoexistingWin3Dir[MAXPATHLEN + MAX_FILE_SPEC];
   char     szDestDir[MAXPATHLEN + MAX_FILE_SPEC];
   char     szWinmaticAif[MAXPATHLEN + MAX_FILE_SPEC];
   unsigned uFlags;
} HOS, *PHOS;

/****************************************************************************

  We need to design data structures to handle four basic types of
  information.

  .inf file information
  Profile strings.
  Filenames and logical disk info.
  File description strings.

  As setup arrives at information needed to setup windows for any particular
  machine, it saves this information into these structures. These structures
  must also contain static data needed to edit system.ini (ie profile
  strings.) It's important to note that not every windows file has
  associated with it a profile string and description string.

  These first four structure types are the underlying structures with which
  the Display, Mouse, Network, and Keyboard type structures are built.

*****************************************************************************/

typedef char SECTIONNAME[MAX_SECT_NAME_LEN];

typedef char FILESPEC[MAX_FILE_SPEC];
typedef FILESPEC *FILELIST;

typedef struct {
   char  szFile[MAX_FILE_SPEC];
   char  *szProf;
	unsigned uFlags;
   char  szDesc[MAX_DESC_LEN];
   char  *szDProf;
} WINSYSFILE_DESC_PROF_INF, *PWINSYSFILE_DESC_PROF_INF;

typedef struct {
   char  szFile[MAX_FILE_SPEC];
   char  *szProf;
	unsigned uFlags;
} WINSYSFILE_PROF_INF, *PWINSYSFILE_PROF_INF;

typedef struct {
   char  szFile[MAX_VDD_LEN];
   char  *szProf;
	unsigned uFlags;
} WINVDDFILE_PROF_INF, *PWINVDDFILE_PROF_INF;

/** Now, lets begin defining the specifis data structures setup needs. **/

/*********** This is what the MouseType structure looks like. ***********

Mouse.Inffile
     .Drv.file
         .prof
         .desc
         .dprof
     .Vdd.file
         .prof
     .OptionalModSection

**************************************************************************/

typedef struct {
   OHANDLE                  ohInfFile;
   WINSYSFILE_DESC_PROF_INF Drv;
   WINVDDFILE_PROF_INF      Vdd;
   SECTIONNAME              szOptModSect;
	unsigned                 uFlags;
} MOUSETYPE, *PMOUSETYPE;

/********* This is what the KeyboardType structure looks like. ***********

Keyboard.Inffile
        .Dll.file
            .prof
            .desc
        .Typesubtype
        .Typeprof
        .Subtypeprof
        .Drvdesc
        .Descprof

***************************************************************************/

typedef struct {
   OHANDLE                   ohInfFile;
   WINSYSFILE_DESC_PROF_INF  Dll;
   FILESPEC                  szTypesubtype;
   char                     *szTypeprof;
   char                     *szSubtypeprof;
   char                      szDrvdesc[MAX_DESC_LEN];
   char                     *szDescprof;
	unsigned                  uFlags;
} KEYBOARDTYPE, *PKEYBOARDTYPE;

/********** This is what the NetworkType structure looks like ************

Network.Inffile
       .Drv.file
           .prof
           .desc
       .dprof
       .Vdd.file
           .prof
       .rgOptFiles
	    .where
	    .Filename
       .Wininisect
       .Sysinisect

*************************************************************************/

#ifdef WINBALL
#define MAX_NET_FILES 32
#else
#define MAX_NET_FILES 16
#endif

typedef struct {
   int			     where;
   FILESPEC		     szFile;
   } NETFILE;

typedef struct {
   SECTIONNAME		     szVersionSection;
   OHANDLE                   ohInfFile;
   WINSYSFILE_DESC_PROF_INF  Drv;
   WINVDDFILE_PROF_INF	     Vdd;
   SECTIONNAME               szWininisect;
   SECTIONNAME               szSysinisect;
   unsigned		     uFlags;
   NETFILE		     rgOptFiles[MAX_NET_FILES];
} NETWORKTYPE, *PNETWORKTYPE;

/************ This is what the DisplayType structure look like ************

Display.Inffile
       .Drv.file
           .prof
           .desc
           .dprof
       .Vdd.file
           .prof
       .Grb286.file
              .prof
       .Grb386.file
              .prof
       .Fixfon.file
              .prof
       .Oemfon.file
              .prof
       .Sysfon.file
              .prof
       .WOAfon.file
              .prof
              .desc
              .dprof
       .Oemansibin.file
                  .prof
       .szCodepage
       .Aspectratio     ; Needed in maint mode so we can choose user fonts.
       .OldAppFontsSect
       .Logodata
       .Logocode
       .Egasys
       .Displayprof
       .OptionalModSection

***************************************************************************/

typedef struct {
   OHANDLE                    ohInfFile;
   WINSYSFILE_DESC_PROF_INF   Drv;
   WINSYSFILE_PROF_INF        Vdd;
   WINSYSFILE_PROF_INF        Grb286;
   WINSYSFILE_PROF_INF        Grb386;
   WINSYSFILE_PROF_INF        Fixfon;
   WINSYSFILE_PROF_INF        Oemfon;
   WINSYSFILE_PROF_INF        Sysfon;
   WINSYSFILE_DESC_PROF_INF   WOAfon;
   WINSYSFILE_PROF_INF        Oemansibin;
   char                       szCodepage[MAX_CP_LEN];
   OHANDLE                    ohCPInfFile;
   FILESPEC                   szAspect;
   SECTIONNAME                szOldAppFontsSect;
   FILESPEC                   szLogodata;
   FILESPEC                   szLogocode;
   FILESPEC                   szEgasys;
   SECTIONNAME                szDisplayprofile;
   SECTIONNAME                szOptModSect;
	unsigned                   uFlags;
} DISPLAYTYPE, *PDISPLAYTYPE;

/************ This is what the Machine structure looks like. **********

Machine.Inffile
       .Sysdrv.file
              .prof
              .desc
	      .dprof
       .Keydrv.file
              .prof
       .Comm.file
            .prof
       .Sound.file
             .prof
       .Ebios.file
             .prof
       .szHimemswitch
       .szCookies

***************************************************************************/

typedef struct {
   OHANDLE                   ohInfFile;
   WINSYSFILE_DESC_PROF_INF  Sysdrv;
   WINSYSFILE_PROF_INF       Keydrv;
   WINSYSFILE_PROF_INF       Comm;
   WINSYSFILE_PROF_INF       Sound;
   WINVDDFILE_PROF_INF       Ebios;
   FILESPEC                  szHimemswitch;
   FILESPEC                  szCookies;
	unsigned                  uFlags;
} MACHINETYPE, *PMACHINETYPE;

/************ This is what the hard disk type looks like. **********

   HardDisk

***************************************************************************/

typedef int HDTYPE;

/************ This is what the language DLL structure look like. *********

Language.Inffile
        .langDLL.file
                .prof
                .desc
        .dprof
        .szLang

**************************************************************************/

typedef struct {
   OHANDLE                   ohInfFile;
   WINSYSFILE_DESC_PROF_INF  LangDLL;
   char                      szLang[MAX_LANG_LEN];
   unsigned                  uFlags;
} LANGTYPE, *PLANGTYPE;

/************ This is what the Cookie structure looks like. **********

Cookie.NextCookie
      .szWhichIni[FILEMAX]
      .szIniSect[MAX_SECT_NAME_LEN]
      .szIniEntry[MAX_INF_LINE_LEN]
      .szFile[MAX_SYS_INF_LEN]

***************************************************************************/

typedef struct {
   void       *pNextCookie;
   char        szWhichIni[FILEMAX];
   char        szIniSect[MAX_SECT_NAME_LEN];
   char        szIniEntry[MAX_INF_LINE_LEN];
   char        szFile[MAX_SYS_INF_LEN];
	unsigned    uFlags;
} COOKIETYPE, *PCOOKIETYPE;

/* Lastly, lets combine our Display, Mouse, Network, Machine and Keyboard
   type structures (along with some other data) into one Global data
   structure. */

typedef struct {
   DISPLAYTYPE                Display;
   KEYBOARDTYPE               Keyboard;
   MOUSETYPE                  Mouse;
   NETWORKTYPE                Network;
   MACHINETYPE                Machine;
   LANGTYPE                   Language;
} SYSINFTYPE, *PSYSINFTYPE;

typedef char SBYTE;

typedef struct text {
    SBYTE x;
    SBYTE y;
    LPSTR line;
} far TEXTLINE;

typedef TEXTLINE far *LPTEXTLINE;

typedef TEXTLINE HELPSCREENS[][MAXHELPLINES];

/* This color structure contains elements for all the parts on an
   information or help screen. The function (fnDrawInfoText) requires
   this information as an argument. This facilitates the drawing of either
   help or info screens with the same function. (fnDrawInfoText) */

typedef struct colors {
   BYTE BannerColor;
   BYTE ParsleyColor;
   BYTE TitleColor;
   BYTE StdtextColor;
   BYTE FooterColor;
   BYTE FooterTxtColor;
} COLORGROUP;

typedef struct _sa
   {
   union
      {
      struct
         {
         BYTE caMono;      /* initial B/W COLOR */
         BYTE caColor;     /* initial COLOR */
         } init;
      struct
         {
         BYTE bFiller;
         BYTE caSa;        /* the actual drawing ca */
         } draw;
      BYTE *rgcaFill;      /* special fill mode array */
      } u;
   } SA;                   /* screen attribute */

/* string table object */
typedef struct tagObject
{
   WORD wSize;       // Amount of memory allocated for object.
   LPSTR lpszStart;  // Start of object in far heap.
   WORD wEnd;        // Offset of byte past null terminator of last string
                     // in object.
} OBJECT, *POBJECT;
/* pointer to a net detection function */

typedef unsigned long (*PFNNETDETECT)(void);

typedef  struct 
   { DWORD    dwFlag;
     LPSTR    lpszMessage;
   } VER_ERR_TAG;

