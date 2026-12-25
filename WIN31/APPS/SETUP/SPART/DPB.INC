;----+----+----+----+----+----+----+----+----+----+----+----+----+----+----;
;	     C	A  V  E  A  T	  P  R	O  G  R  A  M  M  E  R		   ;
;									   ;
dpb3	STRUC
dpb3_drive	     DB      ?		; Logical drive # assoc with DPB (A=0,B=1,...)
dpb3_UNIT	     DB      ?		; Driver unit number of DPB
dpb3_sector_size     DW      ?		; Size of physical sector in bytes
dpb3_cluster_mask    DB      ?		; Sectors/cluster - 1
dpb3_cluster_shift   DB      ?		; Log2 of sectors/cluster
dpb3_first_FAT	     DW      ?		; Starting record of FATs
dpb3_FAT_count	     DB      ?		; Number of FATs for this drive
dpb3_root_entries    DW      ?		; Number of directory entries
dpb3_first_sector    DW      ?		; First sector of first cluster
dpb3_max_cluster     DW      ?		; Number of clusters on drive + 1
dpb3_FAT_size	     DB      ?		; Number of records occupied by FAT
dpb3_dir_sector      DW      ?		; Starting record of directory
dpb3_driver_addr     DD      ?		; Pointer to driver
dpb3_media	     DB      ?		; Media byte
dpb3_first_access    DB      ?		; This is initialized to -1 to force a media
					; check the first time this DPB is used
dpb3_next_dpb	     DD      ?		; Pointer to next Drive parameter block
dpb3_next_free	     DW      ?		; Cluster # of last allocated cluster
dpb3_free_cnt	     DW      ?		; Count of free clusters, -1 if unknown
dpb3	ENDS

DPBSIZ3  EQU	 SIZE dpb3		; Size of the structure in bytes

DSKSIZ3  =	 dpb3_max_cluster	; Size of disk (temp used during init only)

dpb4	STRUC
dpb4_drive	     DB      ?		; Logical drive # assoc with DPB (A=0,B=1,...)
dpb4_UNIT	     DB      ?		; Driver unit number of DPB
dpb4_sector_size     DW      ?		; Size of physical sector in bytes
dpb4_cluster_mask    DB      ?		; Sectors/cluster - 1
dpb4_cluster_shift   DB      ?		; Log2 of sectors/cluster
dpb4_first_FAT	     DW      ?		; Starting record of FATs
dpb4_FAT_count	     DB      ?		; Number of FATs for this drive
dpb4_root_entries    DW      ?		; Number of directory entries
dpb4_first_sector    DW      ?		; First sector of first cluster
dpb4_max_cluster     DW      ?		; Number of clusters on drive + 1
dpb4_FAT_size	     DW      ?		;; Number of records occupied by FAT
dpb4_dir_sector      DW      ?		; Starting record of directory
dpb4_driver_addr     DD      ?		; Pointer to driver
dpb4_media	     DB      ?		; Media byte
dpb4_first_access    DB      ?		; This is initialized to -1 to force a media
					; check the first time this DPB is used
dpb4_next_dpb	     DD      ?		; Pointer to next Drive parameter block
dpb4_next_free	     DW      ?		; Cluster # of last allocated cluster
dpb4_free_cnt	     DW      ?		; Count of free clusters, -1 if unknown
dpb4	ENDS

DPBSIZ4  EQU	 SIZE dpb4		; Size of the structure in bytes

DSKSIZ4  =	 dpb4_max_cluster	; Size of disk (temp used during init only)









;									   ;
;	     C	A  V  E  A  T	  P  R	O  G  R  A  M  M  E  R		   ;
;----+----+----+----+----+----+----+----+----+----+----+----+----+----+----;
