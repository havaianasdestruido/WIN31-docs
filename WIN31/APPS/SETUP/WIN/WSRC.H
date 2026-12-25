/***************************************************************************

MODULE: wsrc.h -- various ID's and defines.


   Copyright (C) Microsoft, 1990

HISTORY:

   Modified by:      Date:       Comment:
   toddla            03/09/89    Created


***************************************************************************/

/* Dialog template ID values. */

#define DLG_ABOUT                5000
#define DLG_OPTIONS              5001
#define DLG_ADD_REMOVE           5002 // New for 3.1 Partial install cookie
#define DLG_EXPRESS_PRINTER      5003
#define DLG_INSERTDISK           5004
#define DLG_CONFIGSYS            5005
#define DLG_COPYERROR            5006
#define DLG_MAINTAIN             5007
#define DLG_CHANGESET            5008
#define DLG_SYSEDIT              5009
#define DLG_SELECTAPPS           5010
#define DLG_APPSEARCH            5011

#define DLG_EXITREBOOTRESTART    5012
#define DLG_EXITRESTART          5013
#define DLG_EXITREBOOT           5014
#define DLG_EXITMAINT            5015
#define DLG_EXITONLY             5016
#define DLG_EXITONLYNET          5017
#define DLG_EXITRESTARTNET       5018

#define DLG_SYSBACKEDIT          5019 
#define DLG_GETOEMPATH           5020 // New for 3.1 OEM install from windows.
#define DLG_GETOEMDRV            5021 // New for 3.1 OEM install from windows.
#define DLG_CONFLICT             5022 // New for 3.1 OEM install from windows.
#define DLG_USER_INFO            5023 // New for 3.1 User Verification
#define DLG_USR_INF_VERIFY       5024 // New for 3.1 User Verification
#define DLG_COPY_WARN            5025 // New for 3.1 User Verification
#define DLG_USER_NAME            5026 // New for 3.1 User Verification
#define DLG_USR_NAME_VERIFY      5027 // New for 3.1 User Verification
#define DLG_SETUP_APPS_OPTS      5028
#define DLG_SPECIFY_APP_NAME     5029
#define DLG_APP_CONFLICT         5030
#define DLG_APP_S_OPTIMIZE       5031
#define DLG_APP_M_OPTIMIZE       5032
#define DLG_PROGRESS_GENERIC     5033
#define DLG_PRINTERS             5034 // New for 3.1 Partial install cookie
#define DLG_VERCONFLICT          5035 // New for 3.1 Version conflict dialog
#define DLG_CONFIRM              5036 // New for 3.1 Partial install cookie.
#define DLG_FORCEDALTWRITE       5037                                  
#define DLG_TUTOR                5038 // New for 3.1 Tutorial run
#define DLG_DUPLICATE_PIFS       5039
#define DLG_CUSTOMIZE            5040 // New for 3.1 Partial install cookie
#define DLG_EXPRESSINSERTDISK    5041
#define DLG_ADD_REMOVE_MAINT     5042
#define DLG_STATUS_PRINTER       5043
#define DLG_STATUS_COPY          5044
#define DLG_SWINST               5045 // swampfile instructions

/*                                  
 *  Dialog control ID's             
 */
#define ID_NULL         -1  
#define WM_MYSETFOCUS   3999

/* STATIC TEXT FIELD ID's */

#define ID_STATUS0            4000
#define ID_STATUS1            (ID_STATUS0 + 1)
#define ID_STATUS2            (ID_STATUS0 + 2)
#define ID_STATUS3            (ID_STATUS0 + 3)
#define ID_STATUS4            (ID_STATUS0 + 4)
#define ID_STATUS5            (ID_STATUS0 + 5)           

#define ID_REQUIRED_KB        4010
#define ID_AVAILABLE_KB       4011
#define ID_WARN               4012
#define ID_CUR_PRINTER        4013
#define ID_CUSTOMIZE_MSG      4014
#define ID_FILENAME           4016
#define ID_DO_INSTALL         4017
#define ID_NOT_INSTALL        4018
#define ID_U_NUMSELECTED      4019
#define ID_U_SELECTEDKB       4020
#define ID_I_NUMSELECTED      4021
#define ID_I_SELECTEDKB       4022
#define ID_REQUIRED_KB_VIEW   4023
#define ID_CURR_USED_KB       4024


/* BUTTON ID's */

#define ID_OK           1 /* These are equal to the defines in windows.h */
#define ID_CANCEL       2 /* These are equal to the defines in windows.h */
#define ID_ABORT        3 /* These are equal to the defines in windows.h */
#define ID_RETRY        4 /* These are equal to the defines in windows.h */
#define ID_IGNORE       5 /* These are equal to the defines in windows.h */
#define ID_YES          6 /* These are equal to the defines in windows.h */
#define ID_NO           7 /* These are equal to the defines in windows.h */

#define ID_HELP               4100
#define ID_EXIT               4101
#define ID_YES_ALL            4102
#define ID_CREATE_PIF         4103
#define ID_REPLACE_PIF        4104
#define ID_BROWSE             4105
#define ID_TEXT               4106
#define ID_ADD                4107
#define ID_ADD_ALL            4108
#define ID_REMOVE             4109
#define ID_SWIN               4110
#define ID_SDOS               4111
#define ID_REBOOT             4112
#define ID_STATUS_ICON        4113

/* CHECKBOX ID's */

#define ID_README_OPT         4200
#define ID_APPS_OPT           4201
#define ID_PRINTERS_OPT       4202
#define ID_CUSTOMIZE_OPT      4203


/* RADIO BUTTON ID's */

#define ID_SEARCH             4300
#define ID_SPECIFY            4301
#define ID_MODIFY             4302
#define ID_REVIEW             4303
#define ID_NOMODIFY           4304
                            
                            
/* EDIT FIELD ID's */       
                            
#define ID_EDIT               4400
#define ID_EDIT1              4401
#define ID_EDIT2              4402
#define ID_VERNEW             4403
#define ID_DESCNEW            4404
#define ID_PRODUCERNEW        4405
#define ID_VEROLD             4406
#define ID_DESCOLD            4407
#define ID_PRODUCEROLD        4408
#define ID_ERRORREASON        4409


/* LISTBOX ID's */

#define ID_LB_DISKS           4500
#define ID_LB_FOUND           4501
#define ID_LB_USE             4502
#define ID_LB_OEM             4503
#define ID_LB_PRINTERS        4504
#define ID_LB_PORTS           4505
#define ID_LB_UNINSTALLED     4506
#define ID_LB_INSTALLED       4507
#define ID_LB_UNINSTALL_VIEW  4508
#define ID_LB_INSTALLED_VIEW  4509
#define ID_APPLIST            4510
                             
                             
/* COMBO BOX ID's */         
                             
#define ID_PMGROUP            4600

/* Icon ID's */

#define IDI_SETUP             4700
                             
/*                           
 *  ID's for Partial Install Dialog Controls
 */
#define ID_README             200
#define ID_ACCESSORIES        201
#define ID_GAMES              202
#define ID_SAVERS             203
#define ID_WALLPAPER          204
#define ID_VIRTUAL_MEM        205

/* Constants for accessing size parameters in partial install DLG. */
#define SIZE_PARAM            6
#define CUSTOM_PARAM          12

#define ID_README_KB          (ID_README      + SIZE_PARAM)
#define ID_ACCESSORIES_KB     (ID_ACCESSORIES + SIZE_PARAM)
#define ID_GAMES_KB           (ID_GAMES       + SIZE_PARAM)
#define ID_SAVERS_KB          (ID_SAVERS      + SIZE_PARAM)
#define ID_WALLPAPER_KB       (ID_WALLPAPER   + SIZE_PARAM)
#define ID_VIRTUAL_MEM_KB     (ID_VIRTUAL_MEM + SIZE_PARAM)

#define ID_CUSTOM_README      (ID_README      + CUSTOM_PARAM)
#define ID_CUSTOM_ACCESSORIES (ID_ACCESSORIES + CUSTOM_PARAM)
#define ID_CUSTOM_GAMES       (ID_GAMES       + CUSTOM_PARAM)
#define ID_CUSTOM_SAVERS      (ID_SAVERS      + CUSTOM_PARAM)
#define ID_CUSTOM_WALLPAPER   (ID_WALLPAPER   + CUSTOM_PARAM)
#define ID_CUSTOM_VIRTUAL_MEM (ID_VIRTUAL_MEM + CUSTOM_PARAM)

/*
 * Make these ID_'s correspond to different bits in a word.  They are ORed
 * together as bit flags.
 */

#define ID_DISPLAY            0x4001
#define ID_KEYBOARD           0x4002
#define ID_MOUSE              0x4004
#define ID_NETWORK            0x4008
#define ID_LOWBYTE            0x000F

#define ID_BASE               0x4000  // Needs to be the base number of the defines above.

/*
 *  Menu/cursor/icon/accelerators ID's
 */
#define MENU_EXIT             101
#define MENU_ABOUT            103
#define MENU_DEBUG            104
#define MENU_FIRSTTIME        105
#define MENU_TILED            106
#define MENU_WASH             107
#define MENU_SOLID            108
#define MENU_DONTCOPY         109
#define MENU_CHANGE           111
#define MENU_README           112
#define MENU_INSTALL          113
#define MENU_HELPINDEX        114
#define MENU_HELPONHELP       115
#define MENU_386              116
#define MENU_NET              117
#define MENU_ADD_REMOVE       118
                              
/*                            
 *  Menu/cursor/icon/accelerators ID's
 */
#define ID_ICON               201
#define ID_MENU               202
#define ID_LOGO               203
#define ID_TILE               204
#define ID_HELPTEXT           205
#define ID_MAINTAIN           208
                              
/*                            
 *  Custom resource ID's   
 */                           
#define RT_HELPTEXT           4096
                              
/*                            
 *  Class ID's                
 */                           
#define CLS_APP               MAKEINTATOM(1)
#define CLS_DESK              MAKEINTATOM(2)
#define CLS_MYDLGS            "mydlg"
#define CLS_SBUTTON           "sbutton"

/* Miscelaneous defines */

#define BUTTON_DLG_SIZE       24
#define ID_EXITSETUP          8233  // Exit Setup Message

/*
 *  String ID's (These are in groups of 16, as they will be stored by USER)
 */
#define IDS_PIFOPTIMIZE          304
#define IDS_APPNAME              305
#define IDS_PLEASE_INSERT        306
#define IDS_INTERNALERROR        307
#define IDS_SEARCHINGPATH        308
#define IDS_SEARCHINGDISK        309
#define IDS_MAINGRP              310
#define IDS_SEARCHPATH           311
#define IDS_WINDEVICES           312
#define IDS_COPYING              313
#define IDS_CONTINUOUSSCALING    314
#define IDS_WAITCOPY             315
#define IDS_WAITCOPYFONT         316
#define IDS_NOSETUPINF           317
#define IDS_SYSTEM               318
#define IDS_PIFCONFLICT          319

#define IDS_SHELL                320
#define IDS_BOOT                 321
#define IDS_SETUP                322
#define IDS_F1HELP               324
#define IDS_DISKS                325
#define IDS_OEMDISKS             326
#define IDS_PIF                  327
#define IDS_WINCOPY              328
#define IDS_FONTS                329
#define IDS_CONTROLCLS           330
#define IDS_CONTROLEXE           331
#define IDS_PARSLEY              332
#define IDS_APPSEARCH            333
#define IDS_NOTINSTALLED         334
#define IDS_ESCEXIT              335

#define IDS_INSTRUCTIONS         336
#define IDS_HELPFILE             337
#define IDS_APPLICATIONS         338
#define IDS_386DISPLAY           339
#define IDS_386MOUSE             340
#define IDS_386KEYBOARD          341
#define IDS_386SECTION           342
#define IDS_PROGMAN_GROUP        343
#define IDS_OEMDISPLAY           344
#define IDS_OEMMOUSE             345
#define IDS_OEMDISKPROMPT        346
#define IDS_DEFDRIVE             347
#define IDS_AUTO1                349
#define IDS_AUTO2                350
#define IDS_CONFIG1              351

#define IDS_CONFIG2              352
#define IDS_GRABBER286           353
#define IDS_GRABBER386           354
#define IDS_EXITNOTSETUP         355
#define IDS_EXITASKEXIT          356
#define IDS_EXITCAP              357
#define IDS_NOINF                358
#define IDS_MODIFIEDBOTH         359
#define IDS_MODIFIEDAUTO         360
#define IDS_MODIFIEDCONFIG       361
#define IDS_NEEDCHANGEBOTH       362
#define IDS_NEEDCHANGEAUTO       363
#define IDS_NEEDCHANGECONFIG     364
#define IDS_DISPLAY              365
#define IDS_DEVICES              366
#define IDS_OLDWINVER            367

#define IDS_NEWWINVER            368
#define IDS_COMMDLG_ERR_BASE     369
#define IDS_SPARTMENU            370
#define IDS_SPARTEXE             371
#define IDS_HELPNOTFOUND         372
#define IDS_NETWORK              375
#define IDS_NETWORKDRV           376
#define IDS_WIN386               377
#define IDS_NET                  378
#define IDS_NOINFMEM             379
#define IDS_WINCNF               380
#define IDS_386EBIOS             381

#define IDS_ADDAPPLICATION       386
#define IDS_MC_INVALID_PATH      388
#define IDS_MC_FILEREADONLY      389
#define IDS_MC_FILEEXISTS        390
#define IDS_BOOT_UPDATED         391
#define IDS_BOOT_BACKUP          392
#define IDS_BOOT_READONLY        393
#define IDS_BOOT_RENAMED         394
#define IDS_BOOT_NEW             395
#define IDS_MC_COULDNTWRITE      396
#define IDS_MODIFYREMOTE         399

#define IDS_FOUNDAPP             401
#define IDS_BUILDPMG             402
#define IDS_WRITEPIF             403
#define IDS_CONTROLERROR         404
#define IDS_SUBST                405
#define IDS_JOIN                 406
#define IDS_ASSIGN               407
#define IDS_APPEND               408
#define IDS_BAD_DOSUTIL          409
#define IDS_OTHER_DISK           410
#define IDS_INSERT_OEM           411 
#define IDS_CHOOSE_OEM           412
#define IDS_KEYTYPE              413
#define IDS_MOUSE                414
#define IDS_CONFLICT             415

#define IDS_TTFONTS              416 
#define IDS_WAITCOPYTTFONT       417 
#define IDS_NEW_GROUP            418
#define IDS_OLDFONTS             420
#define IDS_NONEOFABOVE          421
#define IDS_NAME_NULL            422
#define IDS_CANTUPGFROMWIN       423
#define IDS_CORRUPT_INF1         424
#define IDS_CORRUPT_INF2         425
#define IDS_ERROR_MUNGING        426
#define IDS_INI_CORRUPT_BASE     427
#define IDS_INI_MISSING_BASE     429
#define IDS_CANT_OPEN_SI_BASE    430
#define IDS_PSS_TAIL             431

#define IDS_LIMWARNING5          432
#define IDS_CANTOPENAPPINF1      433
#define IDS_WRITE_PROTECT        434
#define IDS_CANCELSEARCH         435
#define IDS_CANCELINST           436
#define IDS_NOAPPINF_BASE        437
#define IDS_CANTOPENAPPINF_BASE  438
#define IDS_APPLICATION_INF      439
#define IDS_EXPAND_TAIL          440
#define IDS_NOAPPINF1            441
#define IDS_NOAPPINF_TAIL        442
#define IDS_DONTRECOGNIZEAPP     443
#define IDS_DIDNTFINDAPPS        444
#define IDS_DONTFINDAPPS         445
#define IDS_APPINCOMPLETEPATH    446
#define IDS_APPNOTEXIST          447
                                   
#define IDS_APPSU_NODISK_FT1     448
#define IDS_APPSU_NODISK_FT2     449
#define IDS_APPSU_NODISK_FT3     450
#define IDS_APPSU_NODISK_MM1     451
#define IDS_APPSU_NODISK_MM2     452
#define IDS_APPSU_2MANY_1        453
#define IDS_APPSU_2MANY_2        454
#define IDS_APPSU_NOMEM_FT1      455
#define IDS_APPSU_NOMEM_FT2      456
#define IDS_APPSU_NOMEM_FT3      457
#define IDS_APPSU_NOMEM_FT4      458
#define IDS_APPSU_NOMEM_MM1      459
#define IDS_APPSU_NOMEM_MM2      460
#define IDS_PROGMANFAIL          461
#define IDS_CONTROLSRC           462
#define IDS_CONTROLINI           463

#define IDS_DEFAULT_CAPTION      464
#define IDS_CREATEGROUPFAIL      465
#define IDS_WIN                  466
#define IDS_APPS                 467
#define IDS_GAMES                468
#define IDS_SCRS                 469
#define IDS_BMPS                 470
#define IDS_README               471
#define IDS_SIZE_PROFILE         472
#define IDS_DEPENDENTS           473
#define IDS_OPTIONAL             474
#define IDS_UNKNOWN              479

#define IDS_IN_USE               480
#define IDS_CONFIRM              481
#define IDS_WINMATIC_AIF         482
#define IDS_INVALID_INF_BASE     483
#define IDS_CONTROL_INF          484
#define IDS_NOPRINTER            485
#define IDS_CURRENT_PRINTER      486
#define IDS_INTO_DRIVE           487
#define IDS_DISKSPACE_FREED      488
#define IDS_DISKSPACE_EXTRA      489
#define IDS_PORTS                491
#define IDS_PRINTER_SECT         492
#define IDS_NOPRTINF             493
#define IDS_NOPRTINFMEM          494
#define IDS_PRTPORTS             495

#define IDS_USERINFO             496
#define IDS_PARTIAL              497
#define IDS_ACCESSORIES          498
#define IDS_READMES              499
#define IDS_SCREENSAVERS         500
#define IDS_BITMAPS              501
#define IDS_OPTIONS              502
#define IDS_SETUPAPPS            504
#define IDS_AUTOSETUPAPPS        505
#define IDS_TUTORIAL             506
#define IDS_PRINTERS             507
#define IDS_RESTART              508
#define IDS_REBOOT               509
#define IDS_EXIT                 510
#define IDS_SAVE                 511

#define IDS_DONTSAVE             512
#define IDS_LOCAL_DRIVE          513
#define IDS_UNKNOWN_DRIVE        514
#define IDS_NEEDCHANGE           515
#define IDS_HELP_ERROR           516
#define IDS_TRANSLATE_SECTION    517
#define IDS_TRANSLATE_WINDISK    518
#define IDS_VIRTUAL_MEM          519
#define IDS_PIFEXISTS            520
#define IDS_1ST_TIME_BUTTON      522
#define IDS_MAINT_BUTTON         523
#define IDS_COULDNOT_DELETE_PIF  524
#define IDS_COULDNOT_READ_PIF    525
#define IDS_CONFIG_EDIT          526
#define IDS_PRINTER              527

#define IDS_RESTORE_SECT         528

#define IDS_FAILEDSETUP          530
#define IDS_WINCOM               531
#define IDS_BOOTLOG              532
#define IDS_VER_VER              533
#define IDS_VER_LANG             534
#define IDS_VER_CHARNOTDISP      536
#define IDS_VER_TYPE             537
#define IDS_FILE                 547
#define IDS_COPYWOAFONTS         548
#define IDS_VER_UNKNOWN          549
#define IDS_WINCOM_BUILD_ERR	   550

#define IDS_SYSFONTS             551
#define IDS_OEMFONTS             552
#define IDS_FIXEDFONTS           553
#define IDS_SYSFONT_PROF         554
#define IDS_OEMFONT_PROF         555
#define IDS_FIXFONT_PROF         556
#define IDS_STATUS_PRNWAIT       558
#define IDS_STATUS_COPYWAIT      559
#define IDS_MAINT_COPY_ERR1      601
#define IDS_NET_FILE_MISSING     602
#define IDS_INF_OPEN_FAILURE     603
#define IDS_INF_LOAD_FAILURE     604
#define IDS_UPDATESECTION	      605
#define IDS_MAINT_COPY_ERR2      606
#define IDS_PATH_TOO_LONG1       607
#define IDS_LOTSAPRINTERS	      608
#define IDS_PATH_TOO_LONG2       609
#define IDS_USE_DOS_MAINT        610
#define IDS_QMAXERROR		      611
#define IDS_TEMP_WINCOM          612
#define IDS_BOOTNOTGOOD          613
#define IDS_BOOTNOTGOOD2         614
#define IDS_DISPLAYINF           615
#define IDS_NET_FILE_MISSING2    616
#define IDS_ASPECT               617
#define IDS_FONT_RENAME_FAILED1  618
#define IDS_SYMBOL_TTF           619
#define IDS_FONT_RENAME_FAILED2  620
#define IDS_SMALL                621
#define IDS_UPDATE_DEPENDENTS    622
#define IDS_INF_VERSION_SECT     623

// Network warning defines. Each message ID is xxxx+n where xxxx is
// IDS_NETWARNHEAD or IDS_NETWARNTAIL and n is 1-3

#define IDS_NETWARNHEAD           700
#define IDS_NETWARNTAIL           705
#define IDS_NETWARNHEAD1          IDS_NETWARNHEAD+1
#define IDS_NETWARNTAIL1          IDS_NETWARNTAIL+1
#define IDS_NETWARNHEAD2          IDS_NETWARNHEAD+2
#define IDS_NETWARNTAIL2          IDS_NETWARNTAIL+2
#define IDS_NETWARNHEAD3          IDS_NETWARNHEAD+3
#define IDS_NETWARNTAIL3          IDS_NETWARNTAIL+3

#define IDS_HELP                1000
#define IDS_ERROR              20000
#define IDS_SHARE_DENIED       IDS_ERROR + ERROR_FILEINUSE
#define IDS_OUTOFDISK          IDS_ERROR + ERROR_OUTOFSPACE   


/*
 *  Help id's
 */

#define HLP_NULL       -1
#define HLP_ERROR       1
#define HLP_COPYING     2
#define HLP_COPYERROR   3
#define HLP_README      4
#define HLP_SEARCHING   5
#define HLP_BLANK       6
#define HLP_MUNGING     7
#define HLP_PRINT       80
