PAGE 58,132
;******************************************************************************
TITLE dmdebug.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1990
;
;   Title:	dmdebug.asm -
;
;   Version:	1.00
;
;   Date:	29-Dec-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   29-Dec-1990 RAL Debug code for DOSMGR device
;
;==============================================================================


	.386p

.XLIST
	INCLUDE VMM.Inc
	INCLUDE opttest.inc
	INCLUDE Debug.Inc
.LIST



IFDEF DEBUG



;******************************************************************************
;******************************************************************************


VxD_DATA_SEG

Gen_Call_Name MACRO Number, Name
DOS_Call_Name_&Number LABEL BYTE
	db	"&Name", 0
	ENDM




Gen_Call_Name 00, <Terminate process>
Gen_Call_Name 01, <Char input with echo>
Gen_Call_Name 02, <Character output>
Gen_Call_Name 03, <Auxiliary input>
Gen_Call_Name 04, <Auxiliary output>
Gen_Call_Name 05, <Print character>
Gen_Call_Name 06, <Direct console I/O>
Gen_Call_Name 07, <Unfiltered char input>
Gen_Call_Name 08, <Char input w/o echo>
Gen_Call_Name 09, <Display $ term string>
Gen_Call_Name 0A, <Buffered keyboard input>
Gen_Call_Name 0B, <Check keyboard status>
Gen_Call_Name 0C, <Flush buff, Read kbd>
Gen_Call_Name 0D, <Disk reset>
Gen_Call_Name 0E, <Select disk>
Gen_Call_Name 0F, <Open file with FCB>
Gen_Call_Name 10, <Close file with FCB>
Gen_Call_Name 11, <Find First File>
Gen_Call_Name 12, <Find Next File>
Gen_Call_Name 13, <Delete File>
Gen_Call_Name 14, <Sequential Read>
Gen_Call_Name 15, <Sequential Write
Gen_Call_Name 16, <Create File With FCB>
Gen_Call_Name 17, <Rename File With FCB>
Gen_Call_Name 18, <UNUSED>
Gen_Call_Name 19, <Get Current Disk>
Gen_Call_Name 1A, <Set DTA Address>
Gen_Call_Name 1B, <Get Default Drive Data>
Gen_Call_Name 1C, <Get Drive Data>
Gen_Call_Name 1D, <UNUSED>
Gen_Call_Name 1E, <UNUSED>
Gen_Call_Name 1F, <Get Drive Parameter Blk>
Gen_Call_Name 20, <UNUSED>
Gen_Call_Name 21, <Random Read>
Gen_Call_Name 22, <Random Write>
Gen_Call_Name 23, <Get File Size>
Gen_Call_Name 24, <Set Relative Record>
Gen_Call_Name 25, <Set interrupt vector>
Gen_Call_Name 26, <Create PSP>
Gen_Call_Name 27, <Random block read>
Gen_Call_Name 28, <Random block write>
Gen_Call_Name 29, <Parse filename>
Gen_Call_Name 2A, <Get date>
Gen_Call_Name 2B, <Set date>
Gen_Call_Name 2C, <Get time>
Gen_Call_Name 2D, <Set time>
Gen_Call_Name 2E, <Set/Reset verify flag>
Gen_Call_Name 2F, <Get DTA address>
Gen_Call_Name 30, <Get DOS version>
Gen_Call_Name 31, <Terminate and Stay Res>
Gen_Call_Name 32, <Get device parameter blk>
Gen_Call_Name 33, <Get/Set Control-C Flag>
Gen_Call_Name 34, <Get Address of InDOS>
Gen_Call_Name 35, <Get Interrupt Vector>
Gen_Call_Name 36, <Get Disk Free Space>
Gen_Call_Name 37, <Char Oper>
Gen_Call_Name 38, <Get/Set Current Country>
Gen_Call_Name 39, <Create Directory>
Gen_Call_Name 3A, <Remove Directory>
Gen_Call_Name 3B, <Change Current Directory>
Gen_Call_Name 3C, <Create File with Handle>
Gen_Call_Name 3D, <Open File with Handle>
Gen_Call_Name 3E, <Close File with Handle>
Gen_Call_Name 3F, <Read File or Device>
Gen_Call_Name 40, <Write File or Device>
Gen_Call_Name 41, <Delete File>
Gen_Call_Name 42, <Move file pointer>
Gen_Call_Name 43, <Get/Set File Attributes>
Gen_Call_Name 44, <IOCTL>
Gen_Call_Name 45, <Duplicate File Handle>
Gen_Call_Name 46, <Force Duplicate Handle>
Gen_Call_Name 47, <Get Current Directory>
Gen_Call_Name 48, <Allocate Memory Block>
Gen_Call_Name 49, <Free Memory Block>
Gen_Call_Name 4A, <Resize Memory Block>
Gen_Call_Name 4B, <Load and Exec Program>
Gen_Call_Name 4C, <Terminate with Ret Code>
Gen_Call_Name 4D, <Get Ret Code Child Proc>
Gen_Call_Name 4E, <Find First File>
Gen_Call_Name 4F, <Find Next File>
Gen_Call_Name 50, <Set PSP Segment>
Gen_Call_Name 51, <Get PSP Segment>
Gen_Call_Name 52, <Get List of Lists (invars)>
Gen_Call_Name 53, <Translate BPB>
Gen_Call_Name 54, <Get Verify Flag>
Gen_Call_Name 55, <Create PSP>
Gen_Call_Name 56, <Rename File>
Gen_Call_Name 57, <Get/Set Date/Time File>
Gen_Call_Name 58, <Get/Set Alloc Strategy>
Gen_Call_Name 59, <Get Extended Error Info>
Gen_Call_Name 5A, <Create Temporary File>
Gen_Call_Name 5B, <Create New File>
Gen_Call_Name 5C, <Lock/Unlock File Region>
Gen_Call_Name 5D, <Server DOS call>
Gen_Call_Name 5E, <Net Name/Printer Setup>
Gen_Call_Name 5F, <Network redir stuff>
Gen_Call_Name 60, <NameTrans>
Gen_Call_Name 61, <UNUSED>
Gen_Call_Name 62, <Get PSP Address>
Gen_Call_Name 63, <Hangool call>
Gen_Call_Name 64, <Set Prn Flag>
Gen_Call_Name 65, <Get Extended Country Info>
Gen_Call_Name 66, <Get/Set Global Code Page>
Gen_Call_Name 67, <Set Handle Count>
Gen_Call_Name 68, <Commit File>



;==============================================================================

PUBLIC Debug_Name_Off_Table


Debug_Name_Off_Table LABEL DWORD
	dd	OFFSET32 DOS_Call_Name_00
	dd	OFFSET32 DOS_Call_Name_01
	dd	OFFSET32 DOS_Call_Name_02
	dd	OFFSET32 DOS_Call_Name_03
	dd	OFFSET32 DOS_Call_Name_04
	dd	OFFSET32 DOS_Call_Name_05
	dd	OFFSET32 DOS_Call_Name_06
	dd	OFFSET32 DOS_Call_Name_07
	dd	OFFSET32 DOS_Call_Name_08
	dd	OFFSET32 DOS_Call_Name_09
	dd	OFFSET32 DOS_Call_Name_0A
	dd	OFFSET32 DOS_Call_Name_0B
	dd	OFFSET32 DOS_Call_Name_0C
	dd	OFFSET32 DOS_Call_Name_0D
	dd	OFFSET32 DOS_Call_Name_0E
	dd	OFFSET32 DOS_Call_Name_0F
	dd	OFFSET32 DOS_Call_Name_10
	dd	OFFSET32 DOS_Call_Name_11
	dd	OFFSET32 DOS_Call_Name_12
	dd	OFFSET32 DOS_Call_Name_13
	dd	OFFSET32 DOS_Call_Name_14
	dd	OFFSET32 DOS_Call_Name_15
	dd	OFFSET32 DOS_Call_Name_16
	dd	OFFSET32 DOS_Call_Name_17
	dd	OFFSET32 DOS_Call_Name_18
	dd	OFFSET32 DOS_Call_Name_19
	dd	OFFSET32 DOS_Call_Name_1A
	dd	OFFSET32 DOS_Call_Name_1B
	dd	OFFSET32 DOS_Call_Name_1C
	dd	OFFSET32 DOS_Call_Name_1D
	dd	OFFSET32 DOS_Call_Name_1E
	dd	OFFSET32 DOS_Call_Name_1F
	dd	OFFSET32 DOS_Call_Name_20
	dd	OFFSET32 DOS_Call_Name_21
	dd	OFFSET32 DOS_Call_Name_22
	dd	OFFSET32 DOS_Call_Name_23
	dd	OFFSET32 DOS_Call_Name_24
	dd	OFFSET32 DOS_Call_Name_25
	dd	OFFSET32 DOS_Call_Name_26
	dd	OFFSET32 DOS_Call_Name_27
	dd	OFFSET32 DOS_Call_Name_28
	dd	OFFSET32 DOS_Call_Name_29
	dd	OFFSET32 DOS_Call_Name_2A
	dd	OFFSET32 DOS_Call_Name_2B
	dd	OFFSET32 DOS_Call_Name_2C
	dd	OFFSET32 DOS_Call_Name_2D
	dd	OFFSET32 DOS_Call_Name_2E
	dd	OFFSET32 DOS_Call_Name_2F
	dd	OFFSET32 DOS_Call_Name_30
	dd	OFFSET32 DOS_Call_Name_31
	dd	OFFSET32 DOS_Call_Name_32
	dd	OFFSET32 DOS_Call_Name_33
	dd	OFFSET32 DOS_Call_Name_34
	dd	OFFSET32 DOS_Call_Name_35
	dd	OFFSET32 DOS_Call_Name_36
	dd	OFFSET32 DOS_Call_Name_37
	dd	OFFSET32 DOS_Call_Name_38
	dd	OFFSET32 DOS_Call_Name_39
	dd	OFFSET32 DOS_Call_Name_3A
	dd	OFFSET32 DOS_Call_Name_3B
	dd	OFFSET32 DOS_Call_Name_3C
	dd	OFFSET32 DOS_Call_Name_3D
	dd	OFFSET32 DOS_Call_Name_3E
	dd	OFFSET32 DOS_Call_Name_3F
	dd	OFFSET32 DOS_Call_Name_40
	dd	OFFSET32 DOS_Call_Name_41
	dd	OFFSET32 DOS_Call_Name_42
	dd	OFFSET32 DOS_Call_Name_43
	dd	OFFSET32 DOS_Call_Name_44
	dd	OFFSET32 DOS_Call_Name_45
	dd	OFFSET32 DOS_Call_Name_46
	dd	OFFSET32 DOS_Call_Name_47
	dd	OFFSET32 DOS_Call_Name_48
	dd	OFFSET32 DOS_Call_Name_49
	dd	OFFSET32 DOS_Call_Name_4A
	dd	OFFSET32 DOS_Call_Name_4B
	dd	OFFSET32 DOS_Call_Name_4C
	dd	OFFSET32 DOS_Call_Name_4D
	dd	OFFSET32 DOS_Call_Name_4E
	dd	OFFSET32 DOS_Call_Name_4F
	dd	OFFSET32 DOS_Call_Name_50
	dd	OFFSET32 DOS_Call_Name_51
	dd	OFFSET32 DOS_Call_Name_52
	dd	OFFSET32 DOS_Call_Name_53
	dd	OFFSET32 DOS_Call_Name_54
	dd	OFFSET32 DOS_Call_Name_55
	dd	OFFSET32 DOS_Call_Name_56
	dd	OFFSET32 DOS_Call_Name_57
	dd	OFFSET32 DOS_Call_Name_58
	dd	OFFSET32 DOS_Call_Name_59
	dd	OFFSET32 DOS_Call_Name_5A
	dd	OFFSET32 DOS_Call_Name_5B
	dd	OFFSET32 DOS_Call_Name_5C
	dd	OFFSET32 DOS_Call_Name_5D
	dd	OFFSET32 DOS_Call_Name_5E
	dd	OFFSET32 DOS_Call_Name_5F
	dd	OFFSET32 DOS_Call_Name_60
	dd	OFFSET32 DOS_Call_Name_61
	dd	OFFSET32 DOS_Call_Name_62
	dd	OFFSET32 DOS_Call_Name_63
	dd	OFFSET32 DOS_Call_Name_64
	dd	OFFSET32 DOS_Call_Name_65
	dd	OFFSET32 DOS_Call_Name_66
	dd	OFFSET32 DOS_Call_Name_67
	dd	OFFSET32 DOS_Call_Name_68


VxD_DATA_ENDS



ENDIF

	END
