typedef unsigned long  redbook;   /* redbook address */
typedef short DID;		  /* drive id */

#define MIN_VERSION		0x020A		/* 2.1 spec	*/

#define INVALID_DRIVE		 -1
#define NO_EXTENSIONS		 -1
#define BAD_EXTENSIONS_VERSION	 -2
#define NO_REQUEST_BUFF          -3
#define TRAY_OPEN		  1
#define TRAY_CLOSED		  2
#define INVALID_TRACK		  0xFF000000
#define COMMAND_FAILED		  1
#define COMMAND_SUCCESSFUL	  0
#define SUPPORTS_REDBOOKAUDIO	  1
#define SUPPORTS_CHANNELCONTROL   2
#define	DISC_IN_DRIVE             4
#define DISC_PLAYING		  1
#define DISC_PAUSED		  2
#define DISC_NOT_READY		  3
#define DISC_READY		  4
#define NEW_DISC		  5
#define SAME_DISC		  6


#if 0
#define REDFRAME(x)  ((int)( (x) & 0x0000007F))
#define REDSECOND(x) ((int)(((x) & 0x00007F00)>>8))
#define REDMINUTE(x) ((int)(((x) & 0x007F0000)>>16))
#define REDTRACK(x)  ((int)(((x) & 0x7F000000)>>24))
#endif

#define REDFRAME(x)  ((int)(((char FAR *)&(x))[0]))
#define REDSECOND(x) ((int)(((char FAR *)&(x))[1]))
#define REDMINUTE(x) ((int)(((char FAR *)&(x))[2]))
#define REDTRACK(x)  ((int)(((char FAR *)&(x))[3]))

#define MAKERED(m,s,f) ((unsigned long)(((unsigned char)(f) | \
                       ((unsigned short)(s)<<8)) | \
                       (((unsigned long)(unsigned char)(m))<<16)))

#define REDTH(red,trk) ((((char FAR *)(&(red)))[3] = (char)(trk)), red)

#define TRACK_ERROR (0xFF000000)
#define reddiff(high,low) (CDA_bin2red(CDA_red2bin((high)) - CDA_red2bin((low))))
#define redadd(onered,twored) (CDA_bin2red(CDA_red2bin((onered)) + CDA_red2bin((twored))))

extern redbook          FAR PASCAL CDA_bin2red (unsigned long ul);
extern unsigned long    FAR PASCAL CDA_red2bin (redbook red);

extern DID              FAR PASCAL CDA_open(char FAR *sz);
extern short            FAR PASCAL CDA_close(DID did);
extern short		FAR PASCAL CDA_seek_audio(DID did, redbook address);
extern short            FAR PASCAL CDA_init_audio(char FAR *);
extern short            FAR PASCAL CDA_terminate_audio(void);

extern long             FAR PASCAL CDA_disc_id(DID did);
extern short            FAR PASCAL CDA_disc_ready(DID did);
extern short            FAR PASCAL CDA_num_tracks(DID did);
extern redbook          FAR PASCAL CDA_track_start(DID did, short whichtrack);
extern redbook          FAR PASCAL CDA_track_length(DID did, short whichtrack);
extern short            FAR PASCAL CDA_play_audio(DID did, redbook start, redbook length);
extern short            FAR PASCAL CDA_stop_audio(DID did);
extern char FAR*        FAR PASCAL CDA_Red2Str(char FAR *sz,redbook red);
extern short		FAR PASCAL CDA_eject(DID did);
extern int		FAR PASCAL CDA_version();
extern short            FAR PASCAL CDA_closetray(DID did);
extern short            FAR PASCAL CDA_resetdrive(DID did);
extern short            FAR PASCAL CDA_traystate(DID did);
extern redbook          FAR PASCAL CDA_disc_length(DID did);
extern redbook          FAR PASCAL CDA_remainder_length(DID did, redbook startaddr);
extern char             FAR PASCAL CDA_get_driveletter(DID did);
extern DID              FAR PASCAL CDA_get_driveindex(char driveletter);
extern unsigned long    FAR PASCAL CDA_get_support_info(DID did);
extern short            FAR PASCAL CDA_drive_status (DID did);
extern short            FAR PASCAL CDA_disc_changed(DID did);
extern short            FAR PASCAL CDA_pause_audio(DID did);
extern short            FAR PASCAL CDA_resume_audio(DID did);
extern short            FAR PASCAL CDA_pause_info(DID did, redbook FAR *resumeaeddress,redbook FAR *endrange);
extern short            FAR PASCAL CDA_time_info(DID did, redbook FAR *disctime, redbook FAR *tracktime);
extern short            FAR PASCAL CDA_set_audio_volume(DID did, short channel, short volume);
extern short            FAR PASCAL CDA_get_audio_volume(DID did, short channel, short FAR *volume);
extern short            FAR PASCAL CDA_map_input_channel (DID did, short outputchannel,short inputchannel);
extern short            FAR PASCAL CDA_get_channelmapping(DID did, short outputchannel);
extern redbook		FAR PASCAL CDA_disc_end( DID did); //leadout
