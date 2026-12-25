/***************************************************************
 *
 * API for data management ( general lists of objects )
 *
 * Defines and prototypes
 *
 * Created by VS , Microsoft, 1991
 *
 **************************************************************
 */

/*-------- TYPE DECLARATIONS SECTION -------------*/

typedef unsigned char BYTE;

#ifndef PRIVATE
#define PRIVATE static 
#endif

#ifndef PUBLIC
#define PUBLIC  
#endif

#ifndef FILESPEC
typedef char FILESPEC[MAX_FILE_SPEC];
#endif

typedef int INDEX;

typedef int LHANDLE;             /* Handle to general list           */       
typedef int OHANDLE;             /* Handle to one object in list     */

typedef int (FAR *LPFN) (LPSTR,LPSTR);

typedef struct              /* Locator to list                  */
{
  LPSTR  FirstObject;            /* Far ptr to first object of list  */
  INDEX CurrentNumberObjects;    /* number of active objects in list */
  int   ObjectSize;              /* Size in bytes of one object      */
  INDEX MaxObjects;              /* Total # of places in list        */
  WORD  ListType;                /* Type of the list (strings, files)*/

} GL_TYPE_TAG;

typedef struct              /* One object in list */
{
   BYTE bMark;                   /* Active or empty object           */
   BYTE bBuffer;                 /* Buffer with object's content     */
} GL_OBJECT_TAG;


/*********************************/
/* Some special nodes structures */
/*********************************/

typedef struct              /* Node for file list  */
{
   FILESPEC szSourceFileName;  /* File name on source disks     */
   FILESPEC szDestFileName;    /* File name after installing ???*/
   OHANDLE  ohSourcePath;      /* DOS Path for source           */
   OHANDLE  ohDestPath;        /* DOS Path for destination      */
   OHANDLE  ohInfFile;         /* .inf file associated with     */
   WORD     wFlags;            /* Flags for use in setup code   */
   WORD     wFileGroup;        /* Group ( display , font, etc.) */
   OHANDLE  ohDescription;     /* Description if exist          */
   LPSTR    lpUserPtr;         /* Pointer to use in callback    */
   DWORD    dwUserInfo;        /* Info  for use in callback     */
 
 } FILE_NODE_TAG;

typedef FILE_NODE_TAG FAR *LPFILE_NODE;

typedef struct              /* Node for .inf files list */
{
   FILESPEC szInfFileName;     /* Physical name of the file     */
   OHANDLE  ohSourcePath;      /* Physical path where we took it*/
   WORD     wFlags;            /* Flags describing .inf file    */
   PINF     pinfLocation;      /* Where it is located if loaded */

}  INF_NODE_TAG;

typedef INF_NODE_TAG FAR *LPINF_NODE;


/*--------- CONSTANTS DEFINITIONS ---------------*/

#define GL_DEFAULT_INITIAL_SIZE  100  /* memory allocation values       */
#define GL_DEFAULT_GRANULARITY   25

#define GL_MAX_LISTS             10

#define GL_UNUSED_LIST           0    /* Types of lists we dealing with */
#define GL_GENERIC               255
#define GL_STRINGS               1
#define GL_FILES                 2
#define GL_INFS                  3

                                      /* Object marks                   */
#define GL_OBJECT_FREE           0
#define GL_OBJECT_USED           1


#define GL_TOO_MANY_LISTS        1   /* Error flag values               */
#define GL_NO_MEMORY             2
#define GL_BAD_HANDLE            3
#define GL_LAST_HANDLE           4

  /* Defines for inherited lists (files list, inf list etc. */

#define GLF_REMAP_FILE           0x0001  /* File needs remapping       */
#define GLF_COPY_SUCCESS         0x0002  /* Copied successfully        */
#define GLF_COPY_FAIL            0x0004  /* Copy failed for this file  */
#define GLF_CHECK_EXISTANCE      0x0008  /* Don't copy if exists       */
#define GLF_USE_INF_PATH         0x0010  /* if path not set - use .inf path */
#define GLF_SET_READ_ONLY        0x0020  /* Set read only if installed */

#define GLI_LOADED               0x0001  /* .inf file is loaded        */
#define GLI_NOUNLOAD             0x0002  /* can not be unloaded        */
#define GLI_MAIN                 0x0004  /* major .inf file (setup.inf)*/

#define GI_PURGE_LIST            0x01    /* Purge file list , i.e delete*/ 
                                         /* each installed file         */    
#define GI_CALLBACK_VER          0x02    /* Call back in version conflic*/

#define GI_NOFILES               0x01



/*-------- MACROS DEFINITIONS --------------------*/

#define IND2HAND(i) (i+1)            /* Convert index in array to handle */
#define HAND2IND(h) (h>0?h-1:0)      /* convert handle to index in array */


/*------ EXPORT SECTION            ---------------*/

extern int giGLErrorFlag;            /* Exported variable which consists */
                                     /* of error code of last failure    */


extern LHANDLE glhPathList;          /* Global list of path objects                 */
extern LHANDLE glhFileList;          /* Global list of files which we are installing*/
extern LHANDLE glhInfList;           /* Global list of processed .inf files         */


extern OHANDLE gohDiskPath ;         /* Handle of Windows setup disks path          */
extern OHANDLE gohStartPath ;        /* Handle of Windows start setup path          */
extern OHANDLE gohSetupInf ;         /* Handle of setup.inf unloadable file         */
extern OHANDLE gohSetupPath;
extern OHANDLE gohSetupSystemPath ;


                                      
int GLInitialize(void);               /* Start work with API              */
int GLUnInitialize(void);             /* Finish work with API             */



/* Create/Destroy new list                */

LHANDLE GLCreateList(int uMaxObjects, int uObjectSize, WORD wType);
BOOL     GLDestroyList(LHANDLE lhList);



/* Manipulation with object - list member */

OHANDLE  GLAddObject(LHANDLE lhList, LPSTR lpObject);
BOOL     GLDeleteObject(LHANDLE lhList, OHANDLE ohObject);



/* Object extraction and locating         */

BOOL     GLGetObject(LHANDLE lhList, OHANDLE ohObject, LPSTR lpBuffer);
BOOL     GLUpdateObject(LHANDLE lhList, OHANDLE ohObject, LPSTR lpBuffer);
//int      GLEnumerateList(LHANDLE lhList, LPFN lpfnCallback);
OHANDLE  GLGetNextObject(LHANDLE lhList, OHANDLE ohObject);


/* List manipulation ( sorting etc. )     */

int      GLCountList(LHANDLE lhList);
int      GLSortList(LHANDLE lhList, LPFN lpfnCallBack);


/* Inherited general lists                 */

WORD InstallFileList(LHANDLE lhFileList,
                     LHANDLE lhPathList,  
                     OHANDLE ohDefaultSrcPath,
                     OHANDLE ohDefaultDestPath,
                     FPFNCOPY fpfnCopy,
                     WORD     wInstallFlags);


OHANDLE SetDefaultInfObject(OHANDLE);       /* Change default .inf file */
OHANDLE GetDefaultInfObject(void);          /* returns default .inf file*/
LHANDLE InitializeInfList(OHANDLE);         /* Create list of .inf files*/
BOOL    UnInitializeInfList(void);
LHANDLE GetInfListHandle(void);
int     AddAllOEMToList(OHANDLE);
BOOL    AddOEMToList(char *, OHANDLE, PINF);

LHANDLE InitializePathList(void);
LHANDLE GetPathListHandle(void);
WORD FAR PASCAL fnBuildWinCom(LPSTR szLgo, LPSTR szRle, LPSTR szSrcPath, LPSTR szWinComName);

/*
 * !!!! Following are dummy prototypes to access our inherited
 * objects list. If necessary we 'll replace them by real functions.
 */

#define OBJECT2PATH(oh,ptr) GLGetObject(glhPathList,oh,ptr)
#define PATH2OBJECT(oh,ptr) GLUpdateObject(glhPathList,oh,ptr)

#define OBJECT2INF(oh,ptr) GLGetObject(glhInfList,oh,ptr)
#define INF2OBJECT(oh,ptr) GLUpdateObject(glhInfList,oh,ptr)


