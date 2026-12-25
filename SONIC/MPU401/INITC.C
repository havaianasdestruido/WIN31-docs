/****************************************************************************
 *
 *   initc.c
 *
 *   Copyright (c) 1991 Microsoft Corporation.  All Rights Reserved.
 *
 ***************************************************************************/

#include <windows.h>
#include <mmsystem.h>
#define NOSTR
#include "mpu401.h"


/*****************************************************************************

    internal function prototypes

 ****************************************************************************/ 

static WORD NEAR PASCAL GetProfileHex(LPSTR szApp, LPSTR szEntry, WORD wDef);


/*****************************************************************************

    public data

 ****************************************************************************/ 

HANDLE  ghModule;               // our module handle


#ifdef DEBUG
WORD    wDebugLevel;            // debug level
#endif


/*****************************************************************************

    strings

 ****************************************************************************/ 

#define BCODE _based(_segname("_CODE"))
#define BDATA _based(_segname("_DATA"))

// non-localized strings
char BCODE          gszPortKey[]    = "port";
char BCODE          gszIntKey[]     = "int";
char BCODE          gszDriverName[] = "mpu401.drv";
char BCODE          gszIniFile[]    = "system.ini";
static char BCODE   gszPersistence[]= "midiinpersistence";
static char BCODE   gszNULL[]       = "";

#ifdef DEBUG
  static char BCODE gszMPU401[]     = "mpu401";
  static char BCODE gszMMDebug[]    = "mmdebug";
#endif


/***************************************************************************
 * @doc INTERNAL
 *
 * @api WORD | GetProfileHex | Get a profile hex value.
 *
 * @parm LPSTR | szAppName | The app name.
 *
 * @parm LPSTR | szEntry | The entry name.
 *
 * @parm WORD | wDefault | The default value.
 *
 * @rdesc Returns the profile value or the default if none is present.
 ***************************************************************************/
static WORD NEAR PASCAL GetProfileHex(LPSTR szApp, LPSTR szEntry, WORD wDef)
{
BYTE  buf[20];
WORD  n;
BYTE  b;
int   i;

    n = GetPrivateProfileString(szApp, szEntry, gszNULL, buf, sizeof(buf), gszIniFile);
    if (n < 1) return wDef;

    for (n=0,i=0; b=buf[i]; i++) {
        if (b > 'Z') b -= 'a' - 'A';
        b -= '0';
        if (b > 9) b -= 7;
        if (b > 15)
            break;
        n = n * 16 + b;
    }
    return n;
}

/***************************************************************************
 * @doc INTERNAL
 *
 * @api WORD | ConfigGetPortBase |
 *
 * @rdesc Returns the port base from SYSTEM.INI
 ***************************************************************************/
WORD NEAR PASCAL ConfigGetPortBase( void )
{
    WORD    wPort;

    // read gszIniFile and get the board configuration information.

    wPort = GetProfileHex(gszDriverName, gszPortKey, -1 );
    switch ( wPort )
    {
        case 0x300:
        case 0x320:
        case 0x330:
        case 0x332:
        case 0x334:
        case 0x336:
            break;

        default:
            wPort = -1;
            D1("driver PORT not configured");
    }

    return ( wPort );
}


/***************************************************************************
 * @doc INTERNAL
 *
 * @api WORD | ConfigGetIRQ |
 *
 * @rdesc Returns the IRQ ('int') from SYSTEM.INI
 ***************************************************************************/
BYTE NEAR PASCAL ConfigGetIRQ( void )
{
    BYTE    bInt;

    bInt = (BYTE)GetPrivateProfileInt(gszDriverName, gszIntKey, -1, gszIniFile);

    switch ( bInt )
    {
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
            break;

        case 2:
            bInt = 9;
            break;

        default:
            bInt = -1;
            D1("driver INT not configured");
            break;
    }

    return ( bInt );
}


static WORD NEAR PASCAL GetWindowsVersionCorrectly()
{
    WORD w;

    w = LOWORD( GetVersion() );

    return (w << 8) | (w >> 8);
}

void FAR PASCAL HardErrorMsgBox( WORD wStringId )
{
    char    szPname[MAXPNAMELEN];
    char    szErrorBuffer[MAX_ERR_STRING]; // buffer for error messages

    //  Starting with Windows 3.1, it is ok to bring up a _hard system modal_
    //  message box during LibInit.  In Windows 3.0, this will not work!
    if ( GetWindowsVersionCorrectly() >= 0x30A )
    {
        LoadString(ghModule, IDS_MPU401PRODUCT, szPname, MAXPNAMELEN);
        LoadString(ghModule, wStringId, szErrorBuffer, sizeof(szErrorBuffer));
        MessageBox(NULL, szErrorBuffer, szPname, MB_OK|MB_SYSTEMMODAL|MB_ICONHAND);
    }
}


/****************************************************************************
 * @doc INTERNAL
 *
 * @api int | LibMain | Library initialization code.
 *
 * @parm HANDLE | hModule | Our module handle.
 *
 * @parm WORD | wHeapSize | The heap size from the .def file.
 *
 * @parm LPSTR | lpCmdLine | The command line.
 *
 * @rdesc Returns 1 if the initialization was successful and 0 otherwise.
 ***************************************************************************/
int NEAR PASCAL LibMain(HANDLE hModule, WORD wHeapSize, LPSTR lpCmdLine)
{
    WORD    wMidiInPersistence;
    WORD    wPort;
    BYTE    bInt;

    D1("LibMain");

#ifdef DEBUG
    // get debug level - default is 0
    wDebugLevel = GetProfileInt(gszMMDebug, gszMPU401, 0);
#endif

    // save our module handle
    ghModule = hModule;

    // read system.ini and get the board configuration information.
    wPort = ConfigGetPortBase();
    bInt = ConfigGetIRQ();

    // verify port and IRQ
    if ( InitVerifyConfiguration(wPort, bInt) )
    {
        D1("hardware is not properly configured!");
//      HardErrorMsgBox( IDS_ERRBADPORT );
    }

    else
    {
        wMidiInPersistence = GetPrivateProfileInt(gszDriverName, gszPersistence,
                                    DEF_MIDIINPERSISTENCE, gszIniFile);

        // set the configuration
        InitSetConfiguration( wPort, bInt, wMidiInPersistence );
    }

    // always succeed load! (if config error, we will not Enable...).
    return ( 1 );
}
