/*----------------------------------------------------------------------------*\
|   WINVER.H - Windows Version program					       |
|                                                                              |
|   History:                                                                   |
|	03/08/89 Toddla     Created					       |
|                                                                              |
\*----------------------------------------------------------------------------*/


#define ID_WINVER 100



#define MaxLenDescription     32
#define MaxLenVersion         128

/* Limit this so that the formatted string does not exceed MaxLenVersion */

#define MaxLenFormat          (MaxLenVersion-MaxLenDescription-8)
#define IDS_StdMode           304
#define IDS_EnhMode           305
#define IDS_VersionF          306
//#define IDS_LgEMSMode       307
//#define IDS_SmEMSMode       308
//#define IDS_RealMode        309
