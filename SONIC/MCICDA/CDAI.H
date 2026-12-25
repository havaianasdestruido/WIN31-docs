#define NULL 0

#define MIN_VERSION 0x020A	/* Version 2.10 */

//#define REDTH(red,trk) ((((char FAR *)(&(red)))[3] = (char)(trk)), red)


typedef struct Request_Hdr
{
	unsigned char		rqh_len;
	unsigned char		rqh_unit;
	unsigned char		rqh_cmd;
	unsigned short		rqh_status;
	unsigned char		rqh_rsvd[8];

} Request_Hdr;

typedef struct Init_Hdr
{
	Request_Hdr	init_rqh;
	unsigned char		init_units;
	unsigned char	FAR	*init_endaddr;
	unsigned char	FAR	*init_bpbarr;
	unsigned char		init_devno;

} Init_Hdr;

typedef struct Ioctl_Hdr
{
	Request_Hdr	ioctl_rqh;
	unsigned char		ioctl_media;
	unsigned char FAR	*ioctl_xfer;
	unsigned short		ioctl_nbytes;
	unsigned short		ioctl_sector;
	unsigned char FAR	*ioctl_volid;

} Ioctl_Hdr;

typedef struct ReadWriteL_Hdr
{
	Request_Hdr	rwl_rqh;
	unsigned char		rwl_addrmd;
	unsigned char FAR	*rwl_xfer;
	unsigned short		rwl_nsects;
	unsigned long		rwl_sectno;
	unsigned char		rwl_mode;
	unsigned char		rwl_ilsize;
	unsigned char		rwl_ilskip;
	unsigned short		rwl_reqno;

} ReadWriteL_Hdr;

typedef struct PlayReq_Hdr
{
        Request_Hdr             pl_rqh;
	unsigned char		pl_addrmd;
	unsigned long		pl_start;
	unsigned long		pl_num;

} PlayReq_Hdr;

typedef struct SeekReq_Hdr
{
    Request_Hdr         se_rqh;
    unsigned char       se_addrmd;
    unsigned long       se_xfer_address;
    unsigned short      se_sectors;
    unsigned long       se_address;
} SeekReq_Hdr;

typedef struct DISC_INFO
{
	unsigned char Controlblock;
	unsigned char low;
	unsigned char high;
	unsigned long leadout;

} DISC_INFO;

typedef struct TRACK_INFO
{
	unsigned char ControlBlock;
	unsigned char number;
	unsigned long start;
	unsigned char control;

} TRACK_INFO;

typedef struct QCHAN_INFO
{
	unsigned char	ControlBlock;
	unsigned char	ctrl;
	unsigned char	TNO;
	unsigned char	X;
	unsigned char	min;
	unsigned char	sec;
	unsigned char	frame;
	unsigned char	zero;
	unsigned char	amin;
	unsigned char	asec;
	unsigned char	aframe;

} QCHAN_INFO;

typedef struct CHAN_INFO
{
        unsigned char	channel;
        unsigned char	volume;

} CHAN_INFO;

typedef struct CHAN_INFO_BLOCK
{
	unsigned char	 ControlBlock;
        struct CHAN_INFO chnl_info[4];

} CHAN_INFO_BLOCK;

typedef struct Info_List
{
        short      io_handle;       // MSCDEX disk id
        DISC_INFO  Disc;            // The Disc info (ie TOC)
	short      DataLow;
} Info_List;

#define MAXDRIVES 26

#define ADDR_HSG        0
#define	ADDR_RED	1

#define	MODE_COOKED	0
#define	MODE_RAW	1

#define	IOI_ret_addr		0
#define	IOI_loc_head		1
#define	IOI_io_query		2
#define	IOI_err_stats		3
#define	IOI_audio_info		4
#define	IOI_rd_drv_bytes	5
#define	IOI_dev_status		6
#define	IOI_ret_sectsize	7
#define	IOI_ret_volsize		8
#define	IOI_media_changed	9
#define	IOI_audio_diskinfo	10
#define IOI_audio_trackinfo	11
#define	IOI_audio_qchaninfo	12
#define	IOI_audio_subinfo	13
#define	IOI_cmd_max		13

#define	IOO_eject_disc		0
#define	IOO_lock_door		1
#define	IOO_reset_drv		2
#define	IOO_set_audio_param	3
#define	IOO_wr_drv_bytes	4
#define	IOO_cmd_max		4

#define DEVRDIOCTL	 3	/* IOCTL read			*/
#define DEVWRIOCTL	12	/* IOCTL write			*/
#define DEVOPEN         13      /* open command                 */
#define DEVCLOSE        14      /* close command                */
#define DEVSEEK		131
#define	DEVPLAY		132	/* Device Play			*/
#define DEVSTOP 	133	/* Stop device play		*/
#define DEVRESUME	136	/* Resume play			*/

#define bcd2bin(num) ((((((int) (num)) & 0xF0) >> 4)* 10) + (((int) (num)) & 0x000F))
#define validdisk(did) (did >= 0 && did < MAXDRIVES && gDriveInfo[did].io_handle != -1)

/*
 *  these functions are in io.asm
 */
extern void FAR * NEAR PASCAL AllocRequestBuf(short);
extern void       NEAR PASCAL FreeRequestBuf(void);
extern int        NEAR PASCAL initMSCDEX(char FAR *);
extern int        NEAR PASCAL send_req(short h, void FAR * req);
extern int        NEAR PASCAL versionMSCDEX(void);

/*
 *  global array containing info on each CD-DRIVE
 */
extern Info_List   gDriveInfo[MAXDRIVES];
