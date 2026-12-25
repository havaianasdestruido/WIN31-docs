/*--------------------------------------------------------------*\
|   frogman.h     Module to Write a FrogMan Config File.         |
|                                                                |
|   History:                                                     |
|   03/09/89 toddla     Created                                  |
|                                                                |
\*--------------------------------------------------------------*/

//
//  Format of a ProgMan Group file.
//
//      magic number                    (LONG)   must equal GRP_MAGIC
//      group header                    (GRPDEF)
//      group name                      (STRING)
//      item1
//      item2
//       ...
//      itemN
//
//  Format of a ITEM
//
//      item header                     (ITEMDEF)
//      icon header
//      icon AND mask
//      icon XOR mask
//      Item Name                       (STRING)
//      Item Command line               (STRING)
//      Name of EXE containing Icon     (STRING)
//
//  Format of a STRING
//
//      Strings are Length prefixed, the length occupies 2 bytes
//
//
//  ProgMan will open ALL groups listed in the [Groups] section of PROGMAN.INI
//
//      [Groups]
//          GROUP1 = GROUP1.GRP
//          GROUP2 = GROUP2.GRP
//

#define ADD         0
#define ADD_ALL     1
#define REMOVE      2
#define REPLACE     3
#define ADD_NEW     4
#define REPLACE_ALL 5

#define GRP_MAGIC   0x43434D50L     // "PMCC"

/* structure of group and items in .GRP files
 */
typedef struct tagGROUPDEF
{
    WORD     nCmdShow;      /* min, max, or normal state       */
    RECT     rcNormal;      /* rectangle of normal window      */
    POINT    ptMin;         /* point of icon                   */
    WORD     wLogPixelsX;   /* screen info for icon extraction */
    WORD     wLogPixelsY;   /*  ...                            */
    WORD     wBitsPixel;    /*  ...                            */
    WORD     wPlanes;       /*  ...                            */
    WORD     cItems;        /* number of items in group        */
} GROUPDEF, FAR *LPGROUPDEF;

typedef struct tagITEMDEF
{
    POINT    pt;            /* location of item icon in group  */
    WORD     iIcon;         /* index of item icon              */
    WORD     cbHeader;      /* size of icon header             */
    WORD     cbANDPlane;    /* size of and part of icon        */
    WORD     cbXORPlane;    /* size of xor part of icon        */
} ITEMDEF, FAR *LPITEMDEF;

BOOL  PUBLIC ddeInit(HANDLE, HANDLE);
BOOL  PUBLIC fmRemoveItem(PSTR);
BOOL  PUBLIC fmOpen(PSTR, BOOL);
BOOL  PUBLIC fmRestore(PSTR);
BOOL  PUBLIC fmMaximize(PSTR);
BOOL  PUBLIC fmMinimize(PSTR);
BOOL  PUBLIC fmActivate(PSTR);
BOOL  PUBLIC fmClose(void);
int   PUBLIC fmAddItem(PSTR, PSTR, PSTR, int);
BOOL  PUBLIC fmGetProgmanGroupNames(void);
void  PUBLIC ddeFinished(void);
