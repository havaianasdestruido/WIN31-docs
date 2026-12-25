#define MCIRBOOK_MAX_DRIVES 8

#define MCICDAERR_NO_TIMERS (MCIERR_CUSTOM_DRIVER_BASE)
#define IDS_PRODUCTNAME 1
#define	IDS_NODRIVES	2
#define	IDS_ONEDRIVE	3
#define	IDS_CONFIGCAPTION	4
#define	IDS_DRIVE	5

extern HINSTANCE hInstance;

typedef struct
{
    HWND hCallback;         /* Handle to window function to call back */
    BOOL bDiscPlayed;       /* TRUE if the disk was played since it
                               was changed */
    WORD wTimeFormat;       // Current time format
    BOOL bActiveTimer;      /* TRUE if waiting to notify */
    DWORD dwPlayTo;         // Last position being played to
    WORD wDeviceID;         /* MCI device ID for this drive */
    BOOL bShareable;        /* If the device was opened shareable */
    int  nUseCount;         /* Incremented each time the device is opened */
} DriveDataType;

extern DWORD FAR PASCAL CD_MCI_Handler (WORD wDeviceID,
                                        UINT message, LPARAM lParam1,
                                        LPARAM lParam2);

