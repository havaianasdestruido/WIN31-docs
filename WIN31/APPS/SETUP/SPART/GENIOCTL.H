/*
 * Structures etc. for generic IOCTL Get device parameters call
 */
typedef struct {
    unsigned int  AB_BytesPerSector;
    unsigned char AB_SectorsPerCluster;
    unsigned int  AB_ReservedSectors;
    unsigned char AB_NumberOfFATs;
    unsigned int  AB_RootEntries;
    unsigned int  AB_TotalSectors;
    unsigned char AB_MediaDescriptor;
    unsigned int  AB_SectorsPerFAT;
    unsigned int  AB_SectorsPerTrak;
    unsigned int  AB_Heads;
    unsigned long AB_HiddenSectors;
    unsigned long AB_BigTotalSectors;
    unsigned char AB_Resvd2[6];
} a_BPB;

typedef struct {
    unsigned char AD_SpecialFunctions;
    unsigned char AD_DeviceType;
    unsigned int  AD_DeviceAttributes;
    unsigned int  AD_NumberOfCylinders;
    unsigned char AD_MediaType;
    a_BPB	  AD_DeviceBPB;
    unsigned char AD_TrackLayout[64];
} A_deviceParameters;
