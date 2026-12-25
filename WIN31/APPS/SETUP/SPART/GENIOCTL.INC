;
; Structures etc. for generic IOCTL Get device parameters call
;
a_BPB			struc
AB_BytesPerSector	dw	?
AB_SectorsPerCluster	db	?
AB_ReservedSectors	dw	?
AB_NumberOfFATs 	db	?
AB_RootEntries		dw	?
AB_TotalSectors 	dw	?
AB_MediaDescriptor	db	?
AB_SectorsPerFAT	dw	?
AB_SectorsPerTrak	dw	?
AB_Heads		dw	?
AB_HiddenSectors	dd	?
AB_BigTotalSectors	dd	?
AB_Resvd2		db	6 dup (0)
a_BPB			ends

A_deviceParameters	struc
AD_SpecialFunctions	db	?
AD_DeviceType		db	?
AD_DeviceAttributes	dw	?
AD_NumberOfCylinders	dw	?
AD_MediaType		db	?
AD_DeviceBPB		db	(SIZE a_BPB) dup (?)
AD_TrackLayout		db	64 dup (?)
A_deviceParameters	ends
