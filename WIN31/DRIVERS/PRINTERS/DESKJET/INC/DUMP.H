/**[f******************************************************************
 * dump.h - 
 *
 * Copyright (C) 1988,1989 Aldus Corporation, Microsoft Corporation.
 * All rights reserved.  Company confidential.
 *
 **f]*****************************************************************/

int FAR PASCAL dump(LPDEVICE);
int FAR PASCAL lp_ff(LPDEVICE);
int FAR PASCAL lp_enbl(void);
int FAR PASCAL lp_disable(void);
int FAR PASCAL lp_DeviceData(LPDEVICE,LPSTR,int);
int FAR PASCAL lp_Reset(LPDEVICE);
