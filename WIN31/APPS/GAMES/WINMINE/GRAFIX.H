/******************/
/* file: grafix.h */
/******************/

/*** Bitmaps ***/

#define dxBlk 16
#define dyBlk 16

#define dxLed 13
#define dyLed 23

#define dxButton 24
#define dyButton 24

#define dxFudge 2

#define dxLeftSpace 12
#define dxRightSpace 12
#define dyTopSpace 12
#define dyBottomSpace 12

#define dxGridOff dxLeftSpace
#define dyGridOff (dyTopLed+dyLed+16)

#define dxLeftBomb  (dxLeftSpace + 5)
#define dxRightTime (dxRightSpace + 5)
#define dyTopLed    (dyTopSpace + 4)


/*** Macros ***/

#ifdef DEBUG

#define Oops(szMsg) \
	MessageBox(NULL, szMsg, "Oops", MB_OK | MB_ICONHAND)

#else
#define Oops(szMsg)
#endif



/*** Routines ***/

BOOL FInitLocal(void);
void CleanUp(void);

void DrawBlk(HDC, int, int);
void DisplayBlk(int, int);

void DrawButton(HDC, int);
void DisplayButton(int);
void DrawGrid(HDC);
void DisplayGrid(void);
void DrawBombCount(HDC);
void DisplayBombCount(void);
void DrawTime(HDC);
void DisplayTime(void);
void DrawScreen(HDC);
void DisplayScreen(void);

BOOL FLoadBitmaps(void);
void FreeBitmaps(void);

