;******************************************************************************
;
; NAME: DMQSEQU.INC
;
; DESCRIPTION: General include file that defines the data equates.
;
; CHANGE HISTORY:
;
;    10/17/91 <KJE> - Creation
;
;******************************************************************************

;******************************************************************************
; Constant Definition Area
;******************************************************************************
DMQS_ENV_STRING         EQU   'DMQSPATH'
DMQS_DEF_PATH           EQU   '\XGA$DMQS\'
DOS_ENV_SEG_OFFSET      EQU   2Ch
NO_MONITOR_ATTACHED     EQU   0FFFFh
MAX_SYSTEM_SLOTS        EQU   9
MCF_FILENAME_PREFIX     EQU   'MON'
MCF_FILENAME_EXTENSION  EQU   'DGS'
FILENAME_EXT_DIVIDER    EQU   '.'
PATH_DIVIDER_CHAR       EQU   '\'
CR                      EQU   13
LF                      EQU   10
TRUE                    EQU   1
FALSE                   EQU   0
DMQS_LEVEL_FACTOR       EQU   1000
DMQS_COLOR_FACTOR       EQU   100
DMQS_VRAM_FACTOR        EQU   10
DMQS_RES_FACTOR         EQU   1
DMQS_BASE_HOR_RES       EQU   640
DMQS_BASE_VERT_RES      EQU   480
DMQS_BASE_WIDTH         EQU   187
DMQS_BASE_HEIGHT        EQU   250
COLOR_CRT               EQU   01h
COLOR_LCD               EQU   03h
MM_TO_INCH_FACTOR       EQU   24
EXPRESSWAY_3_ID         EQU   3h
XGA_EXT_GRAPHICS_MODE   EQU   4
DMQS_INDEXED_REG        EQU   01h
XGA_INDEX_REGISTER      EQU   0Ah
LOGICAL_PEL_HIGH        EQU   120
LOGICAL_PEL_LOW         EQU   96
