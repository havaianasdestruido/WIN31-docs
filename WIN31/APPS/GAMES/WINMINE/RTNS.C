/**********/
/* mine.c */
/**********/

#define  _WINDOWS
#include <windows.h>

#include "res.h"
#include "main.h"
#include "rtns.h"
#include "util.h"
#include "grafix.h"
#include "sound.h"
#include "pref.h"


/*** Global/Local Variables ***/


PREF	Preferences;

int	xBoxMac;			/* Current width of field        */
int	yBoxMac;			/* Current height of field       */

int	dxWindow;		/* current width of window */
int	dyWindow;

int iGameType;	 	/* Type of game */
int iButtonCur = iButtonHappy;

int	cBombStart;		/* Count of bombs in field       */
int	cBombLeft;		/* Count of bomb locations left  */
int	cBoxVisit;		/* Count of boxes visited        */
int	cBoxVisitMac;	/* count of boxes need to visit */

int	cSec;				/* Count of seconds remaining    */


BOOL  fTimer = fFalse;

int 	xCur = -1;	/* Current position of down box */
int 	yCur = -1;

char rgBlk[cBlkMax];


#define iStepMax 100

int rgStepX[iStepMax];
int rgStepY[iStepMax];

int iStepMac;



/*** Global/External Variables ***/

extern BOOL fBlock;


extern int fStatus;




/****** F  C H E C K  W I N ******/

/* Return TRUE if player won the game */

#if 0

BOOL fCheckWin(void)
{
	if (cBombLeft)
		return (fFalse);
	else
		return ((cBoxVisit + cBombStart) == (xBoxMac*yBoxMac));

}

#else

#define fCheckWin()	(cBoxVisit == cBoxVisitMac)

#endif



/****** C H A N G E  B L K ******/

void ChangeBlk(int x, int y, int iBlk)
{

	SetBlk(x,y, iBlk);

	DisplayBlk(x,y);
}


/****** C L E A R  F I E L D ******/

void ClearField(void)
{
	REGISTER i;

	for (i = cBlkMax; i-- != 0; )			/* zero all of data */
		rgBlk[i] = (char) iBlkBlankUp;

	for (i = xBoxMac+2; i-- != 0; )	/* initialize border */
		{
		SetBorder(i,0);
		SetBorder(i,yBoxMac+1);
		}
	for (i = yBoxMac+2; i-- != 0;)
		{
		SetBorder(0,i);
		SetBorder(xBoxMac+1,i);
		}
}



/******* C O U N T  B O M B S *******/

/* Count the bombs surrounding the point */

int CountBombs(int xCenter, int yCenter)
{
	REGISTER int	x;
	REGISTER int	y;
	int	cBombs = 0;

	for(y = yCenter-1; y <= yCenter+1; y++)
		for(x = xCenter-1; x <= xCenter+1; x++)
			if(fISBOMB(x,y))
				cBombs++;

	return(cBombs);
}


/****** S H O W  B O M B S ******/

/* Display hidden bombs and wrong bomb guesses */

void ShowBombs(int iBlk)
{
	REGISTER int	x;
	REGISTER int	y;

	for(y = 1; y <= yBoxMac; y++)
		{
		for(x = 1; x <= xBoxMac; x++)
			{
			if (!fVISIT(x,y))
				{
				if (fISBOMB(x,y))
					{
					if (!fGUESSBOMB(x,y) )
						SetBlk(x,y, iBlk);
					}
				else if (fGUESSBOMB(x,y))
					SetBlk(x,y, iBlkWrong);
				}
			}
		}

	DisplayGrid();
}



/****** G A M E  O V E R ******/

void GameOver(BOOL fWinLose)
{
	fTimer = fFalse;
	DisplayButton(iButtonCur = fWinLose ? iButtonWin : iButtonLose);
	PlayTune(fWinLose ? TUNE_WINGAME : TUNE_LOSEGAME);
	ShowBombs(fWinLose ? iBlkBombUp : iBlkBombDn);
	if (fWinLose && (cBombLeft != 0))
		UpdateBombCount(-cBombLeft);
	SetStatusDemo;

	if (fWinLose && (Preferences.iGameType != iGameOther)
		&& (cSec < Preferences.rgTime[Preferences.iGameType]))
		{
		Preferences.rgTime[Preferences.iGameType] = cSec;
		DoEnterName();
		DoDisplayBest();
		}
}


/****** D O  T I M E R ******/

void DoTimer(void)
{
	if (fTimer && (cSec < 999))
		{
		cSec++;
		DisplayTime();
		PlayTune(TUNE_TICK);
		}
}



/****** S T E P  X Y ******/

void StepXY(int x, int y)
{
	int cBombs;
	int iBlk = (y<<5) + x;
	BLK blk = rgBlk[iBlk];

	if ( (blk & MaskVisit) ||
		  ((blk &= MaskData) == iBlkMax) ||
		  (blk == iBlkBombUp) )
		return;

	cBoxVisit++;
	rgBlk[iBlk] = (char) (MaskVisit | (cBombs = CountBombs(x,y)));

	DisplayBlk(x,y);

	if (cBombs != 0)
		return;

	rgStepX[iStepMac] = x;
	rgStepY[iStepMac] = y;

	if (++iStepMac == iStepMax)
		iStepMac = 0;
}


/****** S T E P  B O X ******/

void StepBox(int x, int y)
{
	int iStepCur = 0;

	iStepMac = 1;

	StepXY(x,y);

	if (++iStepCur != iStepMac)

		while (iStepCur != iStepMac)
			{
			x = rgStepX[iStepCur];
			y = rgStepY[iStepCur];

			StepXY(x-1, --y);
			StepXY(x,   y);
			StepXY(x+1, y);

			StepXY(x-1, ++y);
			StepXY(x+1, y);

			StepXY(x-1, ++y);
			StepXY(x,   y);
			StepXY(x+1, y);

			if (++iStepCur == iStepMax)
				iStepCur = 0;
			}

}


/****** S T E P  S Q U A R E ******/

/* Step on a single square */

void StepSquare(int x, int y)
{
	if (fISBOMB(x,y))
		{
		if (cBoxVisit == 0)
			{
			int xT, yT;
			for (yT = 1; yT < yBoxMac; yT++)
				for (xT = 1; xT < xBoxMac; xT++)
					if (!fISBOMB(xT,yT))
						{
						IBLK(x,y) = (char) iBlkBlankUp;	/* Move bomb out of way */
						SetBomb(xT, yT);
						StepBox(x,y);
						return;
						}
			}
		else
			{
			ChangeBlk(x, y, MaskVisit | iBlkExplode);
			GameOver(fLose);
			}
		}
	else
		{
		StepBox(x,y);

		if (fCheckWin())
			GameOver(fWin);
		}
}


/******* C O U N T  M A R K S *******/

/* Count the bomb marks surrounding the point */

int CountMarks(int xCenter, int yCenter)
{
	REGISTER int	x;
	REGISTER int	y;
	int	cBombs = 0;

	for(y = yCenter-1; y <= yCenter+1; y++)
		for(x = xCenter-1; x <= xCenter+1; x++)
			if (fGUESSBOMB(x,y))
				cBombs++;

	return(cBombs);
}



/****** S T E P  B L O C K ******/

/* Step in a block around a single square */

void StepBlock(int xCenter, int yCenter)
{
	REGISTER int	x;
	REGISTER int	y;
	BOOL fGameOver = fFalse;

	if (  (!fVISIT(xCenter,yCenter))
/*			|| fGUESSBOMB(xCenter,yCenter) */
			|| (iBLK(xCenter,yCenter) != CountMarks(xCenter,yCenter)) )
				{
				/* not a safe thing to do */
				TrackMouse(-2, -2);	/* pop up the blocks */
				return;
				}

	for(y=yCenter-1; y<=yCenter+1; y++)
		for(x=xCenter-1; x<=xCenter+1; x++)
			{
			if (!fGUESSBOMB(x,y) && fISBOMB(x,y))
				{
				fGameOver = fTrue;
				ChangeBlk(x, y, MaskVisit | iBlkExplode);
				}
			else
				StepBox(x,y);
			}

	if (fGameOver)
		GameOver(fLose);
	else if (fCheckWin())
		GameOver(fWin);
}


/****** S T A R T  G A M E *******/

void StartGame(void)
{
	BOOL fAdjust;
	int	x;
	int	y;

	fTimer = fFalse;
	
	fAdjust = (Preferences.Width != xBoxMac || Preferences.Height != yBoxMac)
		? (fResize | fDisplay) : fDisplay;

	xBoxMac = Preferences.Width;
	yBoxMac = Preferences.Height;

	ClearField();
	iButtonCur = iButtonHappy;

	cBombStart = Preferences.Mines;

	do
		{
		do
			{
			x = Rnd(xBoxMac) + 1;
			y = Rnd(yBoxMac) + 1;
			}
		while ( fISBOMB(x,y) );

		SetBomb(x,y);
		}
	while(--cBombStart);

	cSec   = 0;
	cBombLeft = cBombStart = Preferences.Mines;
	cBoxVisit = 0;
	cBoxVisitMac = (xBoxMac * yBoxMac) - cBombLeft;
	SetStatusPlay;

	UpdateBombCount(0);

	AdjustWindow(fAdjust);
}


#define fValidStep(x,y)  (! (fVISIT(x,y) || fGUESSBOMB(x,y)) ) 



/****** P U S H  B O X ******/

void PushBoxDown(int x, int y)
{
	BLK iBlk = iBLK(x,y);

	if (iBlk == iBlkGuessUp)
		iBlk = iBlkGuessDn;
	else if (iBlk == iBlkBlankUp)
		iBlk = iBlkBlank;

	SetBlk(x,y,iBlk);
}


/****** P O P  B O X  U P ******/

void PopBoxUp(int x, int y)
{
	BLK iBlk = iBLK(x,y);

	if (iBlk == iBlkGuessDn)
		iBlk = iBlkGuessUp;
	else if (iBlk == iBlkBlank)
		iBlk = iBlkBlankUp;

	SetBlk(x,y,iBlk);
}



/****** T R A C K  M O U S E ******/

void TrackMouse(int xNew, int yNew)
{
	if((xNew == xCur) && (yNew == yCur))
		return;

	{
	int xOld = xCur;
	int yOld = yCur;

	xCur = xNew;
	yCur = yNew;

	if (fBlock)
		{
		int x;
		int y;
		BOOL fValidNew = fInRange(xNew, yNew);
		BOOL fValidOld = fInRange(xOld, yOld);

		int yOldMin = max(yOld-1,1);
		int yOldMax = min(yOld+1,yBoxMac);
		int yCurMin = max(yCur-1,1);
		int yCurMax = min(yCur+1,yBoxMac);
		int xOldMin = max(xOld-1,1);
		int xOldMax = min(xOld+1,xBoxMac);
		int xCurMin = max(xCur-1,1);
		int xCurMax = min(xCur+1,xBoxMac);


		if (fValidOld)
			for (y=yOldMin; y<=yOldMax; y++)
				for (x=xOldMin; x<=xOldMax; x++)
					if (!fVISIT(x,y))
						PopBoxUp(x, y);

		if (fValidNew)
			for (y=yCurMin; y<=yCurMax; y++)
				for (x=xCurMin; x<=xCurMax; x++)
					if (!fVISIT(x,y))
						PushBoxDown(x, y);

		if (fValidOld)
			for (y=yOldMin; y<=yOldMax; y++)
				for (x=xOldMin; x<=xOldMax; x++)
					DisplayBlk(x, y);

		if (fValidNew)
			for (y=yCurMin; y<=yCurMax; y++)
				for (x=xCurMin; x<=xCurMax; x++)
					DisplayBlk(x, y);
		}
	else
		{
		if (fInRange(xOld, yOld) && !fVISIT(xOld,yOld) )
			{
			PopBoxUp(xOld, yOld);
			DisplayBlk(xOld, yOld);
			}
		if (fInRange(xNew, yNew) && fValidStep(xNew, yNew))
			{
			PushBoxDown(xCur, yCur);
			DisplayBlk(xCur, yCur);
			}
		}
	}
}





/****** M A K E  G U E S S ******/

void MakeGuess(int x, int y)
{
	BLK	iBlk;

	if(fInRange(x,y))
		{
		if(!fVISIT(x,y))
			{
			if(fGUESSBOMB(x,y))
				{
				if (Preferences.fMark)
					iBlk = iBlkGuessUp;
				else
					iBlk = iBlkBlankUp;
				UpdateBombCount(+1);
				}
			else if(fGUESSMARK(x,y))
				{
				iBlk = iBlkBlankUp;
				}
			else
				{
				iBlk = iBlkBombUp;
				UpdateBombCount(-1);
				}

			ChangeBlk(x,y, iBlk);

			if (fGUESSBOMB(x,y) && fCheckWin())
				GameOver(fWin);
			}
		}
}

/****** D O  B U T T O N  1  U P ******/

void DoButton1Up(void)
{
	if (fInRange(xCur, yCur))
		{

		if ((cBoxVisit == 0) && (cSec == 0))
			{
			PlayTune(TUNE_TICK);
			cSec++;
			DisplayTime();
			fTimer = fTrue;
			}

		if (!fStatusPlay)
			xCur = yCur = -2;

		if (fBlock)
			StepBlock(xCur, yCur);
		else
			if (fValidStep(xCur, yCur))
				StepSquare(xCur, yCur);
		}

	DisplayButton(iButtonCur);
}


/****** P A U S E  G A M E ******/

void PauseGame(void)
{
	KillTune();
	if (fStatusPlay)
		fTimer = fFalse;

	SetStatusPause;
}


/****** R E S U M E  G A M E ******/

void ResumeGame(void)
{
	if (fStatusPlay)
		fTimer = fTrue;

	ClrStatusPause;
}


/****** U P D A T E  B O M B  C O U N T ******/

void UpdateBombCount(int BombAdjust)
{
	cBombLeft += BombAdjust;
	DisplayBombCount();
}
