/****************/
/* file: pref.c */
/****************/

#define _WINDOWS
#include <WINDOWS.H>

#include "main.h"
#include "res.h"
#include "rtns.h"
#include "grafix.h"
#include "pref.h"
#include "sound.h"

BOOL fUpdateIni = fFalse;
char szIniFile[] = "winmine.ini";

extern char szDefaultName[];
extern char szClass[];
extern int xBoxMac;
extern int yBoxMac;

extern PREF Preferences;
extern BOOL fEGA;

#define iszPrefGame    0
#define iszPrefMines   1
#define iszPrefHeight  2
#define iszPrefWidth   3
#define iszPrefxWindow 4
#define iszPrefyWindow 5
#define iszPrefSound   6
#define iszPrefMark    7
#define iszPrefMenu    8
#define iszPrefTick    9
#define iszPrefColor   10
#define iszPrefBeginTime   11
#define iszPrefBeginName   12
#define iszPrefInterTime   13
#define iszPrefInterName   14
#define iszPrefExpertTime  15
#define iszPrefExpertName  16

#define iszPrefMax 17

char * rgszPref[iszPrefMax] =
{
"Difficulty",
"Mines"     ,
"Height"    ,
"Width"     ,
"Xpos"      ,
"Ypos"      ,
"Sound"     ,
"Mark"      ,
"Menu"      ,
"Tick"      ,
"Color"     ,
"Time1"     ,
"Name1"     ,
"Time2"     ,
"Name2"     ,
"Time3"     ,
"Name3"
};



/****** PREFERENCES ******/

int ReadInt(int iszPref, int valDefault, int valMin, int valMax)
{
	return max(valMin, min(valMax,
		(int) GetPrivateProfileInt(szClass, rgszPref[iszPref], valDefault, (LPSTR) szIniFile) ) );
}

#define ReadBool(iszPref, valDefault) ReadInt(iszPref, valDefault, 0, 1)


void ReadSz(int iszPref, char far * szRet)
{
	GetPrivateProfileString(szClass, rgszPref[iszPref], szDefaultName, szRet, cchNameMax, (LPSTR) szIniFile);
}


void ReadPreferences(void)
{
  extern BOOL fAllowColor;
	yBoxMac = Preferences.Height = ReadInt(iszPrefHeight, 8, 8, fEGA ? 16 : 25);
	xBoxMac = Preferences.Width  = ReadInt(iszPrefWidth,  8, 8, 30);
	Preferences.iGameType = ReadInt(iszPrefGame,iGameBegin, iGameBegin, iGameExpert+1);
	Preferences.Mines    = ReadInt(iszPrefMines, 10, 10, 999);
	Preferences.xWindow  = ReadInt(iszPrefxWindow, 80, 0, 1024);
	Preferences.yWindow  = ReadInt(iszPrefyWindow, 80, 0, 1024);

	Preferences.fSound = ReadInt(iszPrefSound, 0, 0, fsoundOn);
	Preferences.fMark  = ReadBool(iszPrefMark,  fTrue);
	Preferences.fTick  = ReadBool(iszPrefTick,  fFalse);
	Preferences.fMenu  = ReadInt(iszPrefMenu,  fmenuAlwaysOn, fmenuAlwaysOn, fmenuOn);
	
	Preferences.rgTime[iGameBegin]  = ReadInt(iszPrefBeginTime, 999, 0, 999);
	Preferences.rgTime[iGameInter]  = ReadInt(iszPrefInterTime, 999, 0, 999);
	Preferences.rgTime[iGameExpert] = ReadInt(iszPrefExpertTime, 999, 0, 999);

	ReadSz(iszPrefBeginName,  (LPSTR) Preferences.szBegin);
	ReadSz(iszPrefInterName,  (LPSTR) Preferences.szInter);
	ReadSz(iszPrefExpertName, (LPSTR) Preferences.szExpert);

	if (Preferences.fColor = fAllowColor)
	    Preferences.fColor = ReadBool(iszPrefColor, Preferences.fColor);

	if (FSoundOn())
		Preferences.fSound = FInitTunes();
}
	

void WriteInt(int iszPref, int val)
{
	char szVal[10];

	wsprintf(szVal, "%d", val);

	WritePrivateProfileString(szClass, rgszPref[iszPref], szVal, (LPSTR) szIniFile);
}


void WriteSz(int iszPref, char far * sz)
{
	WritePrivateProfileString(szClass, rgszPref[iszPref], sz, (LPSTR) szIniFile);
}


void WritePreferences(void)
{
	WriteInt(iszPrefGame,   Preferences.iGameType);
	WriteInt(iszPrefHeight, Preferences.Height);
	WriteInt(iszPrefWidth,  Preferences.Width);
	WriteInt(iszPrefMines,  Preferences.Mines);
	WriteInt(iszPrefMark,   Preferences.fMark);
#ifdef WRITE_HIDDEN
	WriteInt(iszPrefMenu,   Preferences.fMenu);
	WriteInt(iszPrefTick,   Preferences.fTick);
#endif
	WriteInt(iszPrefColor,  Preferences.fColor);
	WriteInt(iszPrefxWindow,Preferences.xWindow);
	WriteInt(iszPrefyWindow,Preferences.yWindow);

	WriteInt(iszPrefBeginTime,  Preferences.rgTime[iGameBegin]);
	WriteInt(iszPrefInterTime,  Preferences.rgTime[iGameInter]);
	WriteInt(iszPrefExpertTime, Preferences.rgTime[iGameExpert]);

	WriteSz(iszPrefBeginName,  (LPSTR) Preferences.szBegin);
	WriteSz(iszPrefInterName,  (LPSTR) Preferences.szInter);
	WriteSz(iszPrefExpertName, (LPSTR) Preferences.szExpert);

	if (FSoundSwitchable())
		WriteInt(iszPrefSound,  Preferences.fSound);
}



