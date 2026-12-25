#define  EMM386_VER  0x42C    /* EMM386 Version 4.44 */

/* flags for _lseek */
#define  SEEK_CUR 1
#define  SEEK_END 2
#define  SEEK_SET 0

#define NORMAL_5BH     0x00        // create normal file for int 21h/5bh call.
#define ACCESS_DENIED  -2

#define MAXPATHLEN            129  // path length max + Null Byte
#define MAXFILESPECLEN        82   // drive: + path length max + filename + Null Byte
#define MAXCMDLINELEN         128  // Maximum length of DOS command line
#define FILEMAX               14   // 8.3 + NULL byte
#define MAX_INF_LINE_LEN      150  // Maximum length of any .inf line
#define MAX_SYS_INF_LEN       16   // ##: + 8.3 + NULL
#define MAX_PROF_LINE_LEN     25   // Mamimum length of any profile string
#define MAX_ASPECT_STR_LEN    20   // Max length of aspect ratio string
#define MAX_VDD_LEN           75   // multiple vdd names, vdd,vdd,vdd ect.
#define MAX_SECT_NAME_LEN     20   // Max length of a section Name.
#define MAX_FILE_SPEC         15   // 8.3 + X: + NULL.
#define MAX_DESC_LEN          50   // Maximum length of a description string
#define MAX_LANG_LEN          4    // SLanguage: 3 chars + NULL
#define MAX_NET_FIELDS        5    // Max # of fields in networks line ( vxd=.,etc )

#define COPY_WARN_LENGTH      55   // Length of copyright warning strings

#define ES                    ""   // Empty string.

#define OEM_DEFAULT_PATH      "A:\\"

#define WIN386VER              "win386"         
#define KEYBOARD_DRV_SECT      "keyboard.drivers"
#define MACHINE_SECT           "machine"
//#define SYSTEM_SECT            "system"
//#define DISPLAY_SECT           "display"
//#define KEYTYPE_SECT           "keyboard.types"
//#define KEYBOARD_TABLES_SECT   "keyboard.tables"
//#define KEYB_SECT_INI          "keyboard"
//#define SYSTEM_SECT_INI        "386enh"
//#define BOOT_DESC_INI          "boot.description"
//#define CODEPAGE_SECT          "codepages"
//#define USER_FONTS_SECT        "fonts"
#define MOUSE_SECT             "pointing.device"
#define DOS_MOUSE_SECT         "dos.mouse.drivers"
#define SYSFONT_SECT           "sysfonts"
#define OEMFONT_SECT           "oemfonts"
#define FIXEDFON_SECT          "fixedfonts"
#define DISK_SECT              "disks"
#define OEMDISK_SECT           "oemdisks"
#define USER_SECT              "user"
#define LANGUAGE_SECT          "language"
#define NETWORK_SECT           "network"
#define EXCLUSIONS_SECT        "exclusions"
#define EBIOS_SECT             "ebios"
#define COLOR_SCH_SECT         "color schemes"
#define PATTERNS_SECT          "Patterns"

#define VERSION_PROF           "version"
#define USER_EXE               "user.exe"
#define UNKNOWN_USER           "Unknown User"
#define UNKNOWN_CORP           "Unknown Company"
#define WINDOWS_SECT           "windows"
#define BOOTLOG_SECT           "boot"
#define VGA_WOA_SECTION        "vga.3gr"
#define SPOOLER                "spooler"
#define OLD_DRIVERS_LINE       "olddrivers"
#define DRIVERS_LINE           "drivers"
#define WIN_COM                "win.com"
#define WIN_CNF                "win.cnf"
#define QMAX_PROF              "qmax"
#define WINMATIC_AIF           "winmatic.shh"
#define WIN_DIR                "windir"
#define SYS_INFO               "sysinfo.showsysinfo"
#define DEV_MACHINE            "configuration.machine"
#define DEV_DISPLAY            "configuration.display"
#define DEV_MOUSE              "configuration.mouse"
#define DEV_NETWORK            "configuration.network"
#define DEV_KEYBOARD           "configuration.keyboard"
#define DEV_LANGUAGE           "configuration.language"
#define DEV_LAYOUT             "configuration.kblayout"
#define AI_END_CONFIG          "endinstall.configfiles"
#define AI_END_DIALOG          "endinstall.endopt"

#define TRANSLATE_SECTION      "translate"

#define INTL_SECT              "intl"
#define S_LANG                 "sLanguage"

#define BLOCK_DEVICES          "block_devices"
#define COMPATIBILITY          "compatibility"
#define DEADLY                 "incompTSR1"
#define DANGEROUS              "incompTSR2"
#define CSCALE                 "continuousscaling"

#define LIM_SECT               "lim"
#define CACHE_SECT             "diskcache"
#define VDISK_SECT             "ramdrive"

#define USADLL                 "usadll"       /* dll profile string for usa */
#define DEFKEYDLL              "defkeydll"    /* data sectio profile string */
#define CHDISK(n)              (char)((n) < 10 ? '0' + (char)(n) : 'A' + (char)((n) - 10))

#define YES                    "yes"
#define FILES                  "FILES"
#define BUFFERS                "BUFFERS"
#define NUM_FILES              "=30"
#define SHELL                  "SHELL"
#define EMM_SWITCH             " /E"
#define REM                    "REM  "
#define SMARTDRVSYS            "SMARTDRV.SYS"
#define BAMBI                  "SMARTDRV.EXE"
#define SAFEDISK               "SMARTDRV.EXE"
#define WINLOD                 "WINDOWS.LOD"
#define RAMDRIVE               "RAMDRIVE.SYS"
#define MOUSE_SYS              "MOUSE.SYS"
#define EGASYS                 "EGA.SYS"
#define LIMDRIVER              "EMM386.EXE"
#define OLDLIMDRIVER           "EMM386.SYS"
#define AUTOEXEC_BAT           "AUTOEXEC.BAT"
#define AUTOEXEC_OLD           "AUTOEXEC.OLD"
#define AUTOEXEC_WIN           "AUTOEXEC.WIN"
#define CONFIG_SYS             "CONFIG.SYS"  /* Name of config.sys file */
#define CONFIG_OLD             "CONFIG.OLD"  /* Name of config.bak file */
#define CONFIG_WIN             "CONFIG.WIN"

#define OEMINFFILE             "oemsetup.inf"
#define DISPLAY_INF_PROF       "displayinf"

/* This is a list of *.inf files which we will not load as OEM .inf files */
#define EXCLUDE_INF_FILES      "setup.inf,control.inf,apps.inf"

#define SETUPEXE               "setup.exe"
#define BOOT_SECT_INI          "boot"
#define NONWINAPP_SECT         "NonWindowsApp"
#define ENVSIZE_SWITCH         "CommandEnvSize"
#define MMSYSTEM_DLL           "mmsystem.dll"
#define STATE_PROF             "SetupState"
#define SYSTEMSRC              "system.src"
#define PROCESSOR              "data.product"   /* used to retrieve processor =    */
#define WIN386VER              "win386"         /* means were setting up win386    */

/* These are the module names that can be found in the LIBRARY entry of
   all mouse and display drivers. */

//#define MOUSE_LIB                   "mouse"
//#define DISPLAY_LIB                 "display"

// returned from fnBuildWinCom();
#define WRITE_FAIL               1
#define CREATE_FAIL              2
#define ERROR_ALLOC              3
#define ERROR_OPEN               4

#define DO_PATH                   0x0001      // bit def's to specify work
#define DO_TEMP                   0x0002      // needed to autoexec.bat file.
#define DO_MOUSE                  0x0004      // mouse driver install
#define DO_SMARTDRV               0x0008      // SmartDrv install

#define CM_HIMEM               0x0001
#define CM_EGASYS              0x0002
#define CM_EMM386              0x0004

#define UBF_ERROR_OK           0 
#define UBF_ERROR_READONLY    -1
#define UBF_ERROR_UNKNOWN     -2

#define GUN_FAILURE           -1
#define GUN_RENAMED            0
#define GUN_SAME               1

#define MBDM_INWINDIR      1
#define MBDM_READONLY      2
#define MBDM_UPDATE        3
#define MBDM_NEW_IN_ROOT   4

#define DO_CONFIG          TRUE
#define DO_AUTOEXEC        FALSE

#define UPDATE_ORIGINAL    TRUE
#define WRITE_ALTERNATE    FALSE

#define DO_SILENT          TRUE
#define DO_NORMAL          FALSE

#define LOADSZRES(id)      wsLoadSz(id, NULL, 0)

/* Option flag defines for ModifyConfigSys. */
#define MCS_NO_ACTION           -1
#define MCS_ADD_DEVICE           1
#define MCS_ADD_DEVICE_FIRST     2
#define MCS_REPLACE_DEVICE       3

/* Option flag defines for ConfigFindRemove. */
#define CFR_FIND                 1
#define CFR_REMOVE               2
#define CFR_REMOVE_LAST_FIND     3
#define CFR_FIND_SHELL           4
#define CFR_FIND_INSTALL         5
#define CFR_FIND_STACKS          6


/* These defines are used for type of setup process       */
#define QUICK          1
#define FULL           2
#define AUTO           3

/* Automated Install Flag Bit defintions */
#define  DAIF_AUTO_INSTALL     0x0001       // In DOS part we use unsigned 
#define  DAIF_WINDIR_SPECIFIED 0x0002       // type for flag ==> values 
#define  DAIF_DISPLAY_SYSINFO  0x0004       // will be shorter
#define  DAIF_OS_CHECK         0x0020
#define  DAIF_OS_MESSAGE       0x0008

#define  AIF_AUTO_INSTALL     0x00000001    // These are values for Win part
                                            // where we use DWORD as type
#define  AIF_SETUP_APPS       0x00000004    // for flag.
#define  AIF_SETUP_APPS_AUTO  0x00000008
#define  AIF_PRINTERS         0x00000010
#define  AIF_ACCESSORIES      0x00000020
#define  AIF_READMES          0x00000040
#define  AIF_GAMES            0x00000080
#define  AIF_SCREEN_SAVERS    0x00000100
#define  AIF_BITMAPS          0x00000200
#define  AIF_USER_INFO        0x00000400
#define  AIF_REBOOT           0x00000800
#define  AIF_RESTART          0x00001000
#define  AIF_EXIT_TO_DOS      0x00002000
#define  AIF_MODIFY_CONFIG    0x00004000
#define  AIF_SAVE_CONFIG      0x00008000
#define  AIF_EXEC_TUTORIAL    0x00010000


/****************************************************************************

 defines to do with User Verification

****************************************************************************/

#define IS_ORIGINAL_INI    0
#define MISSING_INI_FILE   1
#define CORRUPT_INI_FILE   2
#define PREV_USE_INI_FILE  3
#define INI_FAILURE_EXIT   4
#define CONSCIENTIOUS_EXIT 5
#define NORMAL_EXIT        6
#define NOT_FLOPPY_INSTALL 7

// these are bit masks
#define ADD_USER_NAME      0x01
#define ADD_ORG_NAME       0x02

#define MAX_NAME_LENGTH    (30 + 1) // NULL termination
#define NAME_LENGTH        (MAX_NAME_LENGTH - 1)

//
// name is encrypted 6 bits at a time
//        + 2 characters for date + 2 characters for checksum
// there are two names to encode and the date is split so there are
// actually 4 characters for the date (split between 2 lines)
//
#define INI_STRING_LENGTH  (NAME_LENGTH + NAME_LENGTH/3 + 4)

//
// length of setup.ini file is two lines terminated by CR/LF
//
#define SETUP_INI_LENGTH   ((INI_STRING_LENGTH + 2) * 2)


/****************************************************************************

 Field numbers for [disks] section of setup.inf  

****************************************************************************/

#define     DISKS_DESC_FLD    2
#define     DISKS_LABEL_FLD   3


/* These are used as the only argument to the fnCreateFileBuffer function
   call. They denote which buffer and file is to be created. */

#define CONFIG              0x1
#define AUTOEXEC            0x2

#define REMOTE              0x3      /* Return value from DosIsRemote */

/* Used in the fnCopyBuf call to specify the copying of the remainder on
   the from buffer. */

#define CNT_Z        0x1A

/* Used as an argument in function call fnCheckDevice(); */

#define NO_REMOVE        FALSE
#define YES_REMOVE       TRUE

/* Used to mark added lines ( not replaced ) */

#define ADDED_LINE_SIGN  '^'

/* Used to tell fnTweekMouse that we have found a mouse line but did
   not need to update it. */
#define DONT_SET_BUFMOD  '^'

#define REMAINDER           0xffff  // Used to copy remainder of buffer.

/* Macros */
#define MAX(x,y) ((x)<(y)?(y):(x))
#define MIN(x,y) ((x)>(y)?(y):(x))

#define ISEOF(c)     ((c) == '\0' || (c) == CNT_Z)
#define ISSEP(c)     ((c) == '='  || (c) == ',')
#define ISWHITE(c)   ((c) == ' '  || (c) == '\t' || (c) == '\n' || (c) == '\r')
#define ISFILL(c)    ((c) == ' '  || (c) == '\t')
#define ISEOL(c)     ((c) == '\n' || (c) == '\r' || (c) == '\0' || (c) == CNT_Z)
#define ISCRLF(c)    ((c) == '\n' || (c) == '\r')
#define ISNOISE(c)   ((c) == '"')
#define ISDIGIT(c)   ((c) >= '0' && (c) <= '9')
#define ISHEX(c)     (ISDIGIT(c) || ((UPCASE(c) >= 'A') && (UPCASE(c) <= 'F')))
#define ISCHAR(c)    (((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z'))
#define ISSWITCH(c)  ((c) == '/' || (c) == '-')
#define SLASH(c)     ((c) == '/' || (c) == '\\')
#define DEVICESEP(c) ((c) == '/' || (c) == ',' || (c) == '=' || (c) == ' ' || (c) == '\t' || (c) == ';')
#define UPCASE(c)    ((c) >= 'a' && (c) <= 'z' ? (c) & 0xdf : (c))
#define HEXVAL(c)    (ISDIGIT(c) ? (c) - '0' : UPCASE(c) - 'A' + 10)

#define IS_DRIVE_FIRST(szName) ((szName[1] == ':') && !IsDBCSLeadByte(*szName) && szName[0] )

#define CHSEPSTR           "\\"
#define SPACE              ' '
#define EQUAL              '='
#define LF                 0x0A
#define CR                 0x0D
#define NULLCHAR           '\0'

#define COPY_ERROR         0x0001
#define COPY_STATUS        0x0002
#define COPY_INSERTDISK    0x0003
#define COPY_QUERYCOPY     0x0004
#define COPY_START         0x0005
#define COPY_END           0x0006
#define COPY_EXISTS        0x0007
#define COPY_NEXT_FILE     0x0008

#define FC_FILE              0x0000
#define FC_LIST              0x0001
#define FC_SECTION           0x0002
#define FC_LSTPTR            0x0004
#define FC_QUALIFIED         0x0008
#define FC_DEST_QUALIFIED    0x0010
#define FC_LISTTYPE          0x0020
#define FC_CALLBACK_WITH_VER 0x0040

#define FC_ABORT    0
#define FC_IGNORE   1
#define FC_RETRY    2

#define ATTR_READONLY   0x0001
#define ATTR_HIDDEN     0x0002
#define ATTR_SYSTEM     0x0004
#define ATTR_VOLUME     0x0008
#define ATTR_DIR        0x0010
#define ATTR_ARCHIVE    0x0020
#define ATTR_FILES      (ATTR_READONLY+ATTR_SYSTEM)
#define ATTR_ALL_FILES  (ATTR_READONLY+ATTR_SYSTEM+ATTR_HIDDEN)
#define ATTR_ALL        (ATTR_READONLY+ATTR_DIR+ATTR_HIDDEN+ATTR_SYSTEM)

#define GEI_MODNAME         0x01
#define GEI_DESCRIPTION     0x02
#define GEI_FLAGS           0x03
#define GEI_EXEHDR          0x04
#define GEI_FAPI            0x05

/* DOS ERROR CODES */

#define ERROR_OK            0x00
#define ERROR_FILENOTFOUND  0x02    /* File not found */
#define ERROR_PATHNOTFOUND  0x03    /* Path not found */
#define ERROR_NOFILEHANDLES 0x04    /* Too many open files */
#define ERROR_ACCESSDENIED  0x05    /* Access denied */
#define ERROR_INVALIDHANDLE 0x06    /* Handle invalid */
#define ERROR_FCBNUKED      0x07    /* Memory control blocks destroyed */
#define ERROR_NOMEMORY      0x08    /* Insufficient memory */
#define ERROR_FCBINVALID    0x09    /* Memory block address invalid */
#define ERROR_ENVINVALID    0x0A    /* Environment invalid */
#define ERROR_FORMATBAD     0x0B    /* Format invalid */
#define ERROR_ACCESSCODEBAD 0x0C    /* Access code invalid */
#define ERROR_DATAINVALID   0x0D    /* Data invalid */
#define ERROR_UNKNOWNUNIT   0x0E    /* Unknown unit */
#define ERROR_DISKINVALID   0x0F    /* Disk drive invalid */
#define ERROR_RMCHDIR       0x10    /* Attempted to remove current directory */
#define ERROR_NOSAMEDEV     0x11    /* Not same device */
#define ERROR_NOFILES       0x12    /* No more files */
#define ERROR_13            0x13    /* Write-protected disk */
#define ERROR_14            0x14    /* Unknown unit */
#define ERROR_DRIVE_NOT_RDY 0x15    /* Drive not ready */
#define ERROR_16            0x16    /* Unknown command */
#define ERROR_17            0x17    /* Data error (CRC) */
#define ERROR_18            0x18    /* Bad request-structure length */
#define ERROR_19            0x19    /* Seek error */
#define ERROR_1A            0x1A    /* Unknown media type */
#define ERROR_1B            0x1B    /* Sector not found */
#define ERROR_WRITE         0x1D    /* Write fault */
#define ERROR_1C            0x1C    /* Printer out of paper */
#define ERROR_READ          0x1E    /* Read fault */
#define ERROR_1F            0x1F    /* General failure */
#define ERROR_SHARE         0x20    /* Sharing violation */
#define ERROR_21            0x21    /* File-lock violation */
#define ERROR_22            0x22    /* Disk change invalid */
#define ERROR_23            0x23    /* FCB unavailable */
#define ERROR_24            0x24    /* Sharing buffer exceeded */
#define ERROR_32            0x32    /* Unsupported network request */
#define ERROR_33            0x33    /* Remote machine not listening */
#define ERROR_34            0x34    /* Duplicate name on network */
#define ERROR_35            0x35    /* Network name not found */
#define ERROR_NETWORK_BUSY  0x36    /* Network busy */
#define ERROR_37            0x37    /* Device no longer exists on network */
#define ERROR_38            0x38    /* NetBIOS command limit exceeded */
#define ERROR_39            0x39    /* Error in network adapter hardware */
#define ERROR_3A            0x3A    /* Incorrect response from network */
#define ERROR_3B            0x3B    /* Unexpected network error */
#define ERROR_3C            0x3C    /* Remote adapter incompatible */
#define ERROR_3D            0x3D    /* Print queue full */
#define ERROR_3E            0x3E    /* Not enough room for print file */
#define ERROR_3F            0x3F    /* Print file was deleted */
#define ERROR_40            0x40    /* Network name deleted */
#define ERROR_41            0x41    /* Network access denied */
#define ERROR_42            0x42    /* Incorrect network device type */
#define ERROR_43            0x43    /* Network name not found */
#define ERROR_44            0x44    /* Network name limit exceeded */
#define ERROR_45            0x45    /* NetBIOS session limit exceeded */
#define ERROR_46            0x46    /* Temporary pause */
#define ERROR_47            0x47    /* Network request not accepted */
#define ERROR_48            0x48    /* Print or disk redirection paused */
#define ERROR_50            0x50    /* File already exists */
#define ERROR_51            0x51    /* Reserved */
#define ERROR_52            0x52    /* Cannot make directory */
#define ERROR_CRIT_FAILED   0x53    /* Fail on Int 24H (critical error) */
#define ERROR_54            0x54    /* Too many redirections */
#define ERROR_55            0x55    /* Duplicate redirection */
#define ERROR_56            0x56    /* Invalid password */
#define ERROR_57            0x57    /* Invalid parameter */
#define ERROR_58            0x58    /* Net write fault */


/* Following are error codes which reflects specific errors ( non-DOS )
 * but because they are used in copy callback error handling.
 */

#define ERROR_OUTOFSPACE    0xd0    /* Out of disk space during VerInstall */
#define ERROR_FILEINUSE     0xd1    /* File is in use by Windows           */
#define ERROR_WRITEPROT     0xd2    /* File is read-only                   */
#define ERROR_BUFTOOSMALL   0xd3    /* Buffer is not enough to expand ???  */
#define ERROR_UNKNOWN       0xd4    /* Unknown version mismatch            */
#define ERROR_LZSTARTFAILED 0xd5    /* Couldn't allocate global file
                                     * copy/expansion buffers. */
#define ERROR_CANTREADFILE  0xd6    /* File is unreadable ( damaged )      */
