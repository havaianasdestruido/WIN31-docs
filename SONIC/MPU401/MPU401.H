/****************************************************************************
 *
 *   mpu401.h
 *
 *   Copyright (c) 1991 Microsoft Corporation.  All Rights Reserved.
 *
 ***************************************************************************/

// want lots of symbols in DEBUG .sym file..
#ifdef DEBUG
    #define static
#endif

#define DRIVER_VERSION          0x0101

#define MAX_ERR_STRING          250     // max length of string table errors
#define DEF_MIDIINPERSISTENCE   50
#define DLG_CONFIG              40

/***************************************************************************

    typedefs

 **************************************************************************/

// per allocation structure for midi out port
typedef struct portalloctag {
    HMIDIOUT    hMidi;              // handle for stream
    DWORD       dwCallback;         // callback for stream
    DWORD       dwInstance;         // app's instance variable
    DWORD       dwFlags;            // allocation flags
}PORTALLOC, NEAR *NPPORTALLOC;

typedef struct tMIDIINMSGCLIENT
{
    BYTE        fSysEx;
    BYTE        bStatus;

    BYTE        bBytesLeft;
    BYTE        bBytePos;

    DWORD       dwShortMsg;
    DWORD       dwMsgTime;
    DWORD       dwRefTime;

    DWORD       dwCurData;
    LPMIDIHDR   lpmhQueue;

} MIDIINMSGCLIENT, NEAR *NPMIDIINMSGCLIENT, *PMIDIINMSGCLIENT, FAR *LPMIDIINMSGCLIENT;


/***************************************************************************

    globals

***************************************************************************/

// in initc.c
#ifdef DEBUG
extern WORD         wDebugLevel;    // debug level
#endif
extern HANDLE       ghModule;       // our module handle

// in midifix.c
extern PORTALLOC    gMidiInClient;  // input client information structure

// inita.asm
extern BYTE         gfEnabled;      // has the card been enabled?


/***************************************************************************

    prototypes

***************************************************************************/

// config.c
extern int FAR  PASCAL _loadds ConfigDlgProc(HWND hDlg, WORD msg, WORD wParam, LONG lParam);
extern int FAR PASCAL Config(HWND hWnd, HANDLE hModule);
extern void FAR PASCAL ConfigRemove(void);

// drvproc.c
extern LRESULT FAR PASCAL _loadds DriverProc(DWORD dwDriverID, HDRVR hDriver, UINT uiMessage, LPARAM lParam1, LPARAM lParam2);

// initc.c
extern int NEAR PASCAL LibMain(HANDLE hModule, WORD wHeapSize, LPSTR lpCmdLine);
extern BYTE NEAR PASCAL ConfigGetIRQ(void);
extern WORD NEAR PASCAL ConfigGetPortBase(void);
extern void FAR PASCAL HardErrorMsgBox( WORD wStringId );

// midifix.c
extern void FAR PASCAL midiCallback(NPPORTALLOC pPort, WORD msg, DWORD dw1, DWORD dw2);
extern DWORD FAR PASCAL _loadds modMessage(WORD id, UINT msg, DWORD dwUser, DWORD dwParam1, DWORD dwParam2);

// midiin.c
extern void NEAR PASCAL midSendPartBuffer(void);
extern DWORD FAR PASCAL _loadds midMessage(WORD id, UINT msg, DWORD dwUser, DWORD dwParam1, DWORD dwParam2);

// midiout.c
extern void FAR PASCAL modGetDevCaps(LPBYTE lpCaps, WORD wSize);

// inita.asm
extern WORD FAR PASCAL Enable(void);
extern WORD FAR PASCAL Disable(void);
extern WORD FAR PASCAL InitVerifyConfiguration(WORD wPort, BYTE bInt);
extern WORD NEAR PASCAL InitSetConfiguration(WORD wPort, BYTE bInt, WORD wMidiInPersistence);
extern DWORD FAR PASCAL InitGetConfiguration(void);

// midia.asm
extern void FAR PASCAL CritEnter(void);
extern void FAR PASCAL CritLeave(void);
extern void FAR PASCAL midStart(void);
extern void FAR PASCAL midStop(void);
extern WORD FAR PASCAL modAcquireHardware(void);
extern WORD FAR PASCAL modReleaseHardware(void);
extern WORD FAR PASCAL midAcquireHardware(void);
extern WORD FAR PASCAL midReleaseHardware(void);

// mpu401.asm
extern BOOL NEAR PASCAL modDataWrite(BYTE bDataByte);

/****************************************************************************

       strings

 ***************************************************************************/

#ifndef NOSTR
extern char far gszPortKey[];
extern char far gszIntKey[];
extern char far gszDriverName[];
extern char far gszIniFile[];
#endif // NOSTR


#define IDS_ERRBADPORT      1           // boot time error message
#define IDS_ERRBADCONFIG    2           // config time error message

//
//  Product Description strings.  For this driver, all descriptions are
//  the same..
//
#define IDS_MPU401PRODUCT   16
#define IDS_MPU401MIDIIN    IDS_MPU401PRODUCT
#define IDS_MPU401MIDIOUT   IDS_MPU401PRODUCT


/****************************************************************************

       configuration support

 ***************************************************************************/

#define IDC_FIRSTPORT   300
#define IDC_300         300
#define IDC_320         301
#define IDC_330         302
#define IDC_332         303
#define IDC_334         304
#define IDC_336         305
#define IDC_LASTPORT    305

#define IDC_FIRSTINT    200
#define IDC_3           200
#define IDC_4           201
#define IDC_5           202
#define IDC_6           203
#define IDC_7           204
#define IDC_9           205
#define IDC_LASTINT     205

#define IDC_PORTGRP     402
#define IDC_INTGRP      403

/****************************************************************************

       Debug output

 ***************************************************************************/
#ifdef DEBUG
   #define D1(sz) if (wDebugLevel >= 1) (OutputDebugStr("\r\nMPU401: "),OutputDebugStr(sz))
   #define D2(sz) if (wDebugLevel >= 2) (OutputDebugStr(" "),OutputDebugStr(sz))
   #define D3(sz) if (wDebugLevel >= 3) (OutputDebugStr(" "),OutputDebugStr(sz))
   #define D4(sz) if (wDebugLevel >= 4) (OutputDebugStr(" "),OutputDebugStr(sz))

#else
   #define D1(sz) 0
   #define D2(sz) 0
   #define D3(sz) 0
   #define D4(sz) 0
#endif


/****************************************************************************

       Assert

 ***************************************************************************/
#ifdef DEBUG
    extern void FAR PASCAL AssertBreak( void );
    #define AssertF(exp) \
        if ((exp) == 0)  \
        { \
            D1("AssertF failed (" #exp ")"); \
            AssertBreak(); \
        }

    #define AssertT(exp) \
        if ((exp) != 0)  \
        { \
            D1("AssertT failed (" #exp ")"); \
            AssertBreak(); \
        }
#else
    #define AssertBreak()
    #define AssertF(exp) 
    #define AssertT(exp) 
#endif
