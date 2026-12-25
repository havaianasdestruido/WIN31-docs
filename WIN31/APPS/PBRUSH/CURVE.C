/****************************Module*Header******************************\
* Copyright (c) 1987 - 1991  Microsoft Corporation                      *
\***********************************************************************/
/********************************************************
*							*
*	file:	Curve.c 				*
*	system: PC Paintbrush for MS-Windows		*
*	descr:	Bezier curve generator			*
*	date:	02/09/87 @ 16:00			*
*							*
********************************************************/

#define NODRAWFRAME      
#define NOKEYSTATES      
#define NOATOM
#define NOGDICAPMASKS
#define NOSOUND	   
#define NOCOMM	   
#define NOKANJI	   
#define NOPROFILER	     
#define NOWH		/* SetWindowsHook and WH_* */
#define NOSCROLL
#define NOICONS
#include <windows.h>
#include "pbrush.h"

#define MAXCVPTS 4


Curve(HDC dc, POINT *curvePt, unsigned numPts)
{
  register int i, segs;
  BOOL bFinal;
  int count = MAXCVPTS;

  /* are we drawing the actual box or just the outline? */
  bFinal = (GetROP2(dc) == R2_COPYPEN);

  segs = max(5,(abs(curvePt[0].x - curvePt[1].x) + abs(curvePt[0].y -
	 curvePt[1].y) + abs(curvePt[1].x - curvePt[2].x) + abs(curvePt[1].y -
	 curvePt[2].y)) / 20);

   curvePt[count++] = curvePt[0];


   if(numPts == 3)
      for(i=1; i<segs; ++i, ++count) {
           curvePt[count].x = (int)(((long)curvePt[0].x*(segs-i)*(segs-i)
                     + 2*(long)curvePt[1].x*(segs-i)*i
                     + (long)curvePt[2].x*i*i)/((long)segs*segs));

           curvePt[count].y = (int)(((long)curvePt[0].y*(segs-i)*(segs-i)
                     + 2*(long)curvePt[1].y*(segs-i)*i
                     + (long)curvePt[2].y*i*i)/((long)segs*segs));
      }
   else if(numPts == 4)
      for(i=1; i<segs; ++i, ++count) {
           curvePt[count].x = (int)(((long)curvePt[0].x*(segs-i)*(segs-i)*(segs-i)
                     + 3*(long)curvePt[1].x*(segs-i)*(segs-i)*i
                     + 3*(long)curvePt[2].x*(segs-i)*i*i
                     + (long)curvePt[3].x*i*i*i)/((long)segs*segs*segs));

           curvePt[count].y = (int)(((long)curvePt[0].y*(segs-i)*(segs-i)*(segs-i)
                     + 3*(long)curvePt[1].y*(segs-i)*(segs-i)*i
                     + 3*(long)curvePt[2].y*(segs-i)*i*i
                     + (long)curvePt[3].y*i*i*i)/((long)segs*segs*segs));
      }
   else
      return(FALSE);

  curvePt[count] = curvePt[numPts-1];
  if (bFinal)
     PBPolyline(dc, curvePt+MAXCVPTS, segs+1);
  else
     Polyline(dc, curvePt+MAXCVPTS, segs+1);

  return(TRUE);
}

