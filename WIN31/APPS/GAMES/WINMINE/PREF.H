/**********/
/* pref.h */
/**********/

#define cchNameMax 32

typedef struct
{
	int   iGameType;
	int   Mines;
	int   Height;
	int   Width;
	int   xWindow;
	int   yWindow;
	int   fSound;
	BOOL  fMark;
	BOOL  fTick;
	BOOL  fMenu;
	BOOL  fColor;
	int   rgTime[3];
	int   szBegin[cchNameMax];
	int   szInter[cchNameMax];
	int   szExpert[cchNameMax];
} PREF;



void ReadPreferences(void);
void WritePreferences(void);
