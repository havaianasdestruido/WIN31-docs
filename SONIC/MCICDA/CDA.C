#include <windows.h>
#include "cda.h"
#include "cdai.h"

static short   wNumDrives;     // Number of CD drives
static short   wUsage;         // global DLL usage count

Info_List   gDriveInfo[MAXDRIVES];

//
//  lpRequestBuf points to a buffer that must be used to send request
//  packets to the CDROM driver
//
static Request_Hdr FAR *lpRequestBuf;

#define lpSeekReq    ((SeekReq_Hdr FAR *)lpRequestBuf)
#define lpPlayReq    ((PlayReq_Hdr FAR *)lpRequestBuf)
#define lpIoCtl      ((Ioctl_Hdr   FAR *)lpRequestBuf)
#define lpIoCtlBuf   ((unsigned char FAR *)lpRequestBuf + sizeof(Ioctl_Hdr))
#define lpTrackInfo  ((TRACK_INFO FAR *)lpIoCtlBuf)
#define lpDiscInfo   ((DISC_INFO  FAR *)lpIoCtlBuf)
#define lpQchan      ((QCHAN_INFO FAR *)lpIoCtlBuf)
#define lpChanInfo   ((CHAN_INFO_BLOCK FAR *)lpIoCtlBuf)
#define lpIoCtlLong  ((unsigned long  FAR *)(lpIoCtlBuf + 1))
#define lpIoCtlWord  ((unsigned short FAR *)(lpIoCtlBuf + 1))
#define lpIoCtlByte  ((unsigned char  FAR *)(lpIoCtlBuf + 1))
#define lpDrives     ((unsigned char  FAR *)lpRequestBuf)

// Maximum number of times to read the Q channel skipping UPC code
#define MAX_Q_CHANNEL_TRIES     50

#ifdef DEBUG
int wDebugLevel;
extern void FAR PASCAL OutputDebugStr(LPSTR szString); // in COMM.ASM
#define DOUT(sz)  (wDebugLevel != 0 ? OutputDebugStr("\r\n"), OutputDebugStr(sz), 0 : 0 )
#define DOUTX(sz) (wDebugLevel != 0 ? OutputDebugStr(sz), 0 : 0 )
#define DBREAK()  DebugBreak()



static char *commands_low[] = {
    "init",
    "media check",
    "build bpb",
    "ioctl input",
    "input",
    "nondestrictive input no wait",
    "input status",
    "input flush",
    "output",
    "output with verify",
    "output status",
    "output flush",
    "ioctl output",
    "device open",
    "device close",
    "removeable media",
    "output until busy"
};

char *commands_high[] = {
    "read long",
    "reserved",
    "read long prefetch",
    "seek",
    "play audio",
    "stop audio",
    "write long",
    "write long verify",
    "resume audio"
};

char *read_commands[] = {
    "return address of device header",
    "location of head",
    "reserved",
    "error statistics",
    "audio channel info",
    "read drive bytes",
    "device status",
    "return sector size",
    "return volume size",
    "media changed",
    "audio device info",
    "audio track info",
    "audio q-channel info",
    "audio sub-channel info",
    "upc code",
    "audio status info",
};

char *write_commands[] = {
    "eject",
    "unknown",
    "reset drive",
    "reset settings",
    "unknown",
    "close tray"
};

char *error_codes[] = {
    "write-protect violation",
    "unknown unit",
    "drive not ready",
    "unknown command",
    "crc error",
    "bad drive request structure length",
    "seek error",
    "unknown media",
    "sector not found",
    "printer out of paper",
    "write fault",
    "read fault",
    "general failure",
    "reserved",
    "reserved",
    "invalid disk change"
};

void redout (DWORD red)
{
    char buf[20];
    wsprintf (buf, "%d:%d:%d:%d", REDTRACK(red), REDMINUTE(red),
                                  REDSECOND(red), REDFRAME(red));
    DOUTX (buf);
}

#else
    #define DOUT(sz)  0
    #define DOUTX(sz) 0
    #define DBREAK()  0
    #define redout(x)
#endif


// return TRUE if there was no error, else FALSE
static int NEAR PASCAL SendDriverRequest(DID did, void FAR *req)
{
    int wResult;

#ifdef DEBUG
    unsigned char cmd = lpIoCtl->ioctl_rqh.rqh_cmd;
    DOUT ("CDA:");
    if (cmd < 16)
        DOUTX (commands_low[cmd]);
    else if (cmd >= 128 && cmd <= 136)
        DOUTX (commands_high[cmd - 128]);
    if (cmd == DEVRDIOCTL)
        if (lpIoCtlBuf[0] <= 16)
        {
            DOUTX (":");
            DOUTX (read_commands[lpIoCtlBuf[0]]);
        }
    if (cmd == DEVWRIOCTL)
        if (lpIoCtlBuf[0] <= 5)
        {
            DOUTX (":");
            DOUTX (write_commands[lpIoCtlBuf[0]]);
        }
    if (cmd == DEVPLAY)
    {
        char buf[20];
        DOUTX (" from ");
        redout (lpPlayReq->pl_start);
        DOUTX (" length ");
        wsprintf (buf, "%ld", lpPlayReq->pl_num);
        DOUTX (buf);
    }
    if (cmd == DEVSEEK)
    {
        DOUTX (" to ");
        redout (lpSeekReq->se_address);
    }
#endif
    wResult = send_req(gDriveInfo[did].io_handle,req);
#ifdef DEBUG
    if (wResult & 0x8000)
    {
        DOUT ("Command failure code=");
        if (wResult > 15)
            DOUTX ("Unknown");
        else
            DOUTX (error_codes[wResult & 0xF]);
    }
#endif
    return !(wResult & 0x8000) ;
}

static int NEAR PASCAL IOCTL(DID did,unsigned char cmd,unsigned char cmdlen,unsigned char RW)
{
    lpIoCtlBuf[0] = cmd;
    lpIoCtl->ioctl_rqh.rqh_len   = sizeof(Ioctl_Hdr);
    lpIoCtl->ioctl_rqh.rqh_unit  = 0; // drv->sub_unit;
    lpIoCtl->ioctl_rqh.rqh_cmd   = RW;
    lpIoCtl->ioctl_rqh.rqh_status= 0;
    lpIoCtl->ioctl_media         = 0;
    lpIoCtl->ioctl_xfer          = lpIoCtlBuf;
    lpIoCtl->ioctl_nbytes        = cmdlen;
    lpIoCtl->ioctl_sector        = 0;
    lpIoCtl->ioctl_volid         = 0;

    return SendDriverRequest(did,lpIoCtl);
}

int FAR PASCAL CDA_version()
{
    return(versionMSCDEX());
}

short FAR PASCAL CDA_traystate(DID did)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);
    /* drive status ioctl*/
    if (!IOCTL(did,6,5,DEVRDIOCTL))
	return(COMMAND_FAILED);
    return (*lpIoCtlLong & 1) == 1 ? TRAY_OPEN : TRAY_CLOSED;
}


short FAR PASCAL CDA_eject(DID did)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);
    return(IOCTL(did,0,1,DEVWRIOCTL));
}

short FAR PASCAL CDA_closetray(DID did)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);
    return(IOCTL(did,5,1,DEVWRIOCTL));
}

short FAR PASCAL CDA_resetdrive(DID did)
{
    if (!validdisk(did))
       return(FALSE);
    return(!IOCTL(did,2,1,DEVWRIOCTL));
}

char FAR * FAR PASCAL CDA_Red2Str(char FAR *sz,redbook red)
{
     sz[0] = (char) (REDMINUTE(red)/(int)10 + '0');
     sz[1] = (char) (REDMINUTE(red)%(int)10 + '0');
     sz[2] = ':';
     sz[3] = (char) (REDSECOND(red)/(int)10 + '0');
     sz[4] = (char) (REDSECOND(red)%(int)10 + '0');
     sz[5] = ':';
     sz[6] = (char) (REDFRAME(red)/(int)10 + '0');
     sz[7] = (char) (REDFRAME(red)%(int)10 + '0');
     sz[8] = 0;
     return(sz);
}

static int NEAR PASCAL readDiskInfo(DID did)
{
    if (!IOCTL(did,IOI_audio_diskinfo,7,DEVRDIOCTL))
        return FALSE;
    gDriveInfo[did].Disc = *lpDiscInfo;
    return TRUE;
}

short FAR PASCAL CDA_disc_ready(DID did)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);

    /* if drive is ejected, the disc is not ready! */
    if (CDA_traystate(did) != TRAY_CLOSED)
       return(FALSE);

    /* volume size ioctl just to get error code */
    return IOCTL(did,8,5,DEVRDIOCTL);
}

short FAR PASCAL CDA_seek_audio(DID did, redbook address)
{
    int f;

    if (!validdisk(did))
       return(INVALID_DRIVE);

    lpSeekReq->se_rqh.rqh_len           = sizeof(SeekReq_Hdr);
    lpSeekReq->se_rqh.rqh_unit          = 0;
    lpSeekReq->se_rqh.rqh_status        = 0;
    lpSeekReq->se_addrmd                = ADDR_RED;
    lpSeekReq->se_address               = address;


    lpPlayReq->pl_rqh.rqh_cmd = DEVSTOP;
    f = SendDriverRequest(did,lpSeekReq);

    if (f)
    {
        lpSeekReq->se_rqh.rqh_cmd = DEVSEEK;
        f = SendDriverRequest (did, lpSeekReq); 
    }

    return f ? COMMAND_SUCCESSFUL : COMMAND_FAILED;
}

short FAR PASCAL  CDA_disc_changed(DID did)
{
    short nState;
    if (!validdisk(did))
        return(INVALID_DRIVE);

    if ((nState = CDA_traystate(did)) == TRAY_OPEN)
        return SAME_DISC;

    if (nState == COMMAND_FAILED)
        return nState;

    if (!IOCTL(did,9,2,DEVRDIOCTL))
        return SAME_DISC;	// No disk in drive
    if (*lpIoCtlByte != 1)
        return NEW_DISC;
    else
        return SAME_DISC;
}

static int NEAR PASCAL init_extensions()
{
    DID  did;
    int  NumDrives;

#ifdef DEBUG
    wDebugLevel = GetProfileInt ("mmdebug", "mcicda", 0);
#endif

    if ((NumDrives = initMSCDEX(lpDrives)) > 0)
    {
        if (versionMSCDEX() < MIN_VERSION)
	    return (BAD_EXTENSIONS_VERSION);

        for(did=0;did<NumDrives;did++)
	{
            gDriveInfo[did].io_handle = lpDrives[did];
	}

        for(did=0;did<NumDrives;did++)
            CDA_disc_changed(did);

        return NumDrives;
    }
    else
    {
        return(NO_EXTENSIONS);
    }
}

/*
 *  init the CDA library, return the number of CD-Drives present
 */
short FAR PASCAL CDA_init_audio(char FAR *szDriver)
{
    DID  did;

    //
    //  if we are inited already, get out fast.
    //
    if (wUsage++ == 0)
    {
        lpRequestBuf = AllocRequestBuf(0);

        if (lpRequestBuf == NULL)
            return wNumDrives = NO_REQUEST_BUFF;

        for(did=0;did<MAXDRIVES;did++)
            gDriveInfo[did].io_handle = -1;

        //
        // try the CDROM Extentions
        //
        if ((wNumDrives = init_extensions()) == 0)
            CDA_terminate_audio();
    }

    return wNumDrives;
}

short FAR PASCAL CDA_terminate_audio()
{
    DID did;

    if (wUsage > 0 && --wUsage == 0)
    {
        FreeRequestBuf();

        for(did=0;did<MAXDRIVES;did++)
            gDriveInfo[did].io_handle = -1;
    }

    return wUsage;
}

unsigned long FAR PASCAL CDA_get_support_info(DID did)
{
    unsigned long retval;

    if (!validdisk(did))
	return(0);

    if (!IOCTL(did,6,5,DEVRDIOCTL))
	return(0);
    retval = 0;

    if ((*lpIoCtlLong & 0x0010) != 0)
        retval |= SUPPORTS_REDBOOKAUDIO;
    if ((*lpIoCtlLong & 0x0100) != 0)
        retval |= SUPPORTS_CHANNELCONTROL;
    if ((*lpIoCtlLong & 0x0400) != 0)
        retval |= DISC_IN_DRIVE;
    return(retval);
}

short FAR PASCAL CDA_drive_status (DID did)
{
    if (!validdisk(did))
	return(INVALID_DRIVE);

    if (!IOCTL(did,15,10,DEVRDIOCTL))
        return(DISC_NOT_READY);

    if ((lpRequestBuf->rqh_status & 512) != 0)
        return(DISC_PLAYING);

    if (*lpIoCtlWord & 1)
        return(DISC_PAUSED);

    if (!CDA_disc_ready(did))
        return(DISC_NOT_READY);

    return(DISC_READY);
}

short FAR PASCAL CDA_num_tracks(DID did)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);
    if (!readDiskInfo(did))
        return 0;
    return (short)gDriveInfo[did].Disc.high;
}

redbook FAR PASCAL CDA_track_start(DID did, short trk)
{
    if ((!validdisk(did)) || ((trk < 1) || (trk > (short)gDriveInfo[did].Disc.high)))
       return (redbook)INVALID_TRACK;

    lpTrackInfo->number = (char)trk;
    lpTrackInfo->start  = INVALID_TRACK;
    if (!IOCTL(did,IOI_audio_trackinfo,7,DEVRDIOCTL))
    {
        return (redbook)INVALID_TRACK;
    }
    else
    {
        return REDTH(lpTrackInfo->start,trk);
    }
}

redbook FAR PASCAL CDA_track_length(DID did, short trk)
{
    redbook tempstart,tempend;

    if ((!validdisk(did)) || ((trk <1) || (trk > (short)gDriveInfo[did].Disc.high)))
       return (redbook)INVALID_TRACK;

    lpTrackInfo->number = (char)trk;
    lpTrackInfo->start  = INVALID_TRACK;
    if (!IOCTL(did,IOI_audio_trackinfo,7,DEVRDIOCTL))
    {
        return (redbook)INVALID_TRACK;
    }
    else
    {
        tempstart = lpTrackInfo->start;

        if ((trk+1) > (gDriveInfo[did].Disc.high - gDriveInfo[did].Disc.low + 1))
        {
            tempend = gDriveInfo[did].Disc.leadout;
        }
        else
        {
             lpTrackInfo->number = (char)(trk+1);
             lpTrackInfo->start  = INVALID_TRACK;
             if (!IOCTL(did,IOI_audio_trackinfo,7,DEVRDIOCTL))
             {
                  return (redbook)INVALID_TRACK;
             }
             else
             {
                tempend = lpTrackInfo->start;
             }
        }
        return(reddiff(tempend,tempstart));
    }
}

redbook FAR PASCAL CDA_disc_length(DID did)
{
    redbook tout,tstart;

    if (!validdisk(did))
        return (redbook)INVALID_TRACK;

    lpTrackInfo->number = 1;
    lpTrackInfo->start  = INVALID_TRACK;
    if (!IOCTL(did,IOI_audio_trackinfo,7,DEVRDIOCTL))
    {
        return (redbook)INVALID_TRACK;
    }
    else
    {
        tout =  gDriveInfo[did].Disc.leadout;
        tstart = lpTrackInfo->start;
#ifdef DEBUG
    DOUT ("CDA_disc_length: leadout =");
    redout (tout);
    DOUT ("CDA_disc_length: start =");
    redout (tstart);
#endif
// Some devices don't like to access the last frame
        return reddiff(reddiff(tout,tstart), 1);
    }
}

redbook FAR PASCAL CDA_remainder_length(DID did, redbook startaddr)
{
    if (!validdisk(did))
        return (redbook)INVALID_TRACK;

    return(reddiff(gDriveInfo[did].Disc.leadout,startaddr));
};

short FAR PASCAL CDA_play_audio(DID did, redbook start, redbook length)
{
        int f;

        if (!validdisk(did))
	   return(INVALID_DRIVE);

	if (length == -1L)
            length = CDA_remainder_length(did,start);

        lpPlayReq->pl_rqh.rqh_len     = sizeof(PlayReq_Hdr);
        lpPlayReq->pl_rqh.rqh_unit    = 0; // gDev_List[did].sub_unit;
        lpPlayReq->pl_rqh.rqh_status  = 0;
        lpPlayReq->pl_addrmd          = ADDR_RED;
        lpPlayReq->pl_start           = start;
        lpPlayReq->pl_num             = CDA_red2bin(length);

        lpPlayReq->pl_rqh.rqh_cmd = DEVSTOP;
        f = SendDriverRequest(did,lpPlayReq);

        if (f && length > 0)
        {
            lpPlayReq->pl_rqh.rqh_cmd = DEVPLAY;
            f = SendDriverRequest(did,lpPlayReq);
        }

        return f ? COMMAND_SUCCESSFUL : COMMAND_FAILED;
}

short FAR PASCAL CDA_stop_audio(DID did)
{
    short sReturn;
    /* we call low level stop twice so pause bit will be unset */
    if ((sReturn = CDA_play_audio(did, (redbook) 0, (redbook) 0))
        != COMMAND_SUCCESSFUL)
        return sReturn;
    return(CDA_play_audio(did, (redbook) 0, (redbook) 0));
}

short FAR PASCAL CDA_pause_audio(DID did)
{
    /* stopping audio once sets pause bit */
    return(CDA_play_audio(did, (redbook) 0, (redbook) 0));
}

short FAR PASCAL CDA_resume_audio(DID did)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);

    lpPlayReq->pl_rqh.rqh_len     = sizeof(PlayReq_Hdr);
    lpPlayReq->pl_rqh.rqh_unit    = 0; // gDev_List[did].sub_unit;
    lpPlayReq->pl_rqh.rqh_cmd     = DEVRESUME;
    lpPlayReq->pl_rqh.rqh_status  = 0;
    lpPlayReq->pl_addrmd          = ADDR_RED;

    return SendDriverRequest(did,lpPlayReq);
}

short FAR PASCAL CDA_pause_info(DID did, redbook FAR *resumeaddress,redbook FAR *endrange)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);

    if (!IOCTL(did,15,10,DEVRDIOCTL))
        return(COMMAND_FAILED);

    if (resumeaddress)
        *resumeaddress = (*((redbook FAR*)&lpIoCtlBuf[3]));
    if (endrange)
        *endrange      = (*((redbook FAR*)&lpIoCtlBuf[5]));

    return(COMMAND_SUCCESSFUL);
}

short FAR PASCAL CDA_get_audio_volume(DID did, short channel,short FAR *volume)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);

    if ((channel > 3) || (channel < 0))
       return(COMMAND_FAILED);

    if (!IOCTL(did,4,9,DEVRDIOCTL))
        return(COMMAND_FAILED);

    *volume = lpChanInfo->chnl_info[channel].volume;

    return COMMAND_SUCCESSFUL;
}

short FAR PASCAL CDA_set_audio_volume(DID did, short channel, short volume)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);

    if ((channel > 3) || (channel < 0))
       return(COMMAND_FAILED);

    /* get current settings..*/
    if (!IOCTL(did,4,9,DEVRDIOCTL))
        return(COMMAND_FAILED);

    lpChanInfo->chnl_info[channel].volume = (unsigned char)volume;

    /* reset settings */
    if (!IOCTL(did,3,9,DEVWRIOCTL))
        return(COMMAND_FAILED);

    return(COMMAND_SUCCESSFUL);
}

short FAR PASCAL CDA_get_channelmapping(DID did, short outputchannel)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);

    if ((outputchannel > 3) || (outputchannel < 0))
       return(COMMAND_FAILED);

    if (!IOCTL(did,4,9,DEVRDIOCTL))
        return(COMMAND_FAILED);

    return (short)lpChanInfo->chnl_info[outputchannel].channel;
}

short FAR PASCAL CDA_map_input_channel (DID did, short outputchannel,short inputchannel)
{
    if (!validdisk(did))
       return(INVALID_DRIVE);

    if ( ((outputchannel > 3) || (outputchannel < 0) ||
          (inputchannel > 3)  || (inputchannel < 0)) )
       return(COMMAND_FAILED);

    /* get current settings..*/
    if (!IOCTL(did,4,9,DEVRDIOCTL))
        return(COMMAND_FAILED);

    lpChanInfo->chnl_info[outputchannel].channel = (unsigned char)inputchannel;

    /* reset settings */
    if (!IOCTL(did,3,9,DEVWRIOCTL))
        return(COMMAND_FAILED);

    return(COMMAND_SUCCESSFUL);
}

short FAR PASCAL CDA_time_info(DID did, redbook FAR *tracktime, redbook FAR *disctime)
{
    short   f;
    short   trk;
    redbook rb;
    WORD    wCount = 0;

    if (tracktime == NULL)
	tracktime = &rb;
    if (disctime == NULL)
	disctime = &rb;

    if (!validdisk(did))
    {
	*tracktime = INVALID_TRACK;
        *disctime = INVALID_TRACK;
	return(INVALID_DRIVE);
    }
    /*
       we only want time, not upc code, so we look at
       ADR nibble. Assume values 0 and 1 mean time.
    */
    while ((f = IOCTL(did,IOI_audio_qchaninfo,11,DEVRDIOCTL))
        && ((lpQchan->ctrl & 0x0F) > 1) )
	/* skip upc code */
        if (++wCount > MAX_Q_CHANNEL_TRIES)
            return COMMAND_FAILED;

    if (!f)
    {
	*tracktime = INVALID_TRACK;
	*disctime  = INVALID_TRACK;
	return(COMMAND_FAILED);
    }
    else
    {
        *tracktime = MAKERED(lpQchan->min, lpQchan->sec, lpQchan->frame);
        *disctime  = MAKERED(lpQchan->amin,lpQchan->asec,lpQchan->aframe);

        trk        = bcd2bin(lpQchan->TNO);
        *tracktime = REDTH(*tracktime,trk);
        *disctime  = REDTH(*disctime,trk);
	return(COMMAND_SUCCESSFUL);
    }
}

char FAR PASCAL CDA_get_driveletter(DID did)
{
    if (!validdisk(did))
        return(INVALID_DRIVE);

    return(char)(gDriveInfo[did].io_handle + 'A' - 1);
}

DID FAR PASCAL CDA_get_driveindex(char driveletter)
{
    DID did;

    driveletter |= 0x20;

    for(did=0;did<MAXDRIVES;did++)
    {
        if ((gDriveInfo[did].io_handle + 'a' - 1) == driveletter)
	{
            return(did);
	}
    }
    return(INVALID_DRIVE);
}

long FAR PASCAL CDA_disc_id(DID did)
{
    short trk;
    short nTracks;
    long  idDisc = 0L;

    if (!validdisk(did))
       return(INVALID_DRIVE);

    nTracks = gDriveInfo[did].Disc.high;

    for (trk = 1; trk <= nTracks; trk++)
        idDisc += CDA_track_start(did,trk) & 0x00FFFFFF;

    if (nTracks <= 2)
        idDisc += CDA_red2bin(CDA_disc_length(did));

    return idDisc;
}

redbook FAR PASCAL CDA_disc_end(DID did)
{
#ifdef DEBUG
    DOUT ("CDA_disc_end: leadout =");
    redout (gDriveInfo[did].Disc.leadout);
#endif
// Some devices don't like to access the last frame
    return reddiff(gDriveInfo[did].Disc.leadout, 1);
}
