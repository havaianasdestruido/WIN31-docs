;******************************************************************************
;
; NAME: DMQSINIT.INC
;
; DESCRIPTION: Include file to declare externals for general DMQS service
;              routines.
;
; CHANGE HISTORY:
;
;    11/06/91 <KJE> - Creation
;
;******************************************************************************

;******************************************************************************
;
; FUNCTION: DMQSConvertSegToSel
;
; DESCRIPTION:
;
; This function will convert the provided segment value into the appropriate
; 386 selector value IF the system is in 386 Enhanced mode. If the system
; is not in 386 enhanced mode, then the return value will be set to zero.
;
; INPUT:
;
;  SegementValue (ParmW) - Segment to be converted.
;
; RETURN:
;
;  AX - The selector value if in 386 mode, 0 otherwise.
;
;******************************************************************************
EXTRN DMQSConvertSegToSel:     FAR

;******************************************************************************
;
; FUNCTION: DMQSGetXGAConfig
;
; DESCRIPTION:
;
; This function will choose the BEST XGA Adapater and Monitor configuration
; that is available on the system. This function will utilise the DMQS EBIOS
; services that are available on the system to obtain the needed information
; to choose the best Adapter/Monitor configuration available. Additionally,
; this function will require access to the MCF (Monitor Configuration File)
; information that is provided with the XGA systems and should be installed
; on the current system.
;
; NOTE: Two criterion must be satisfied in order for this function to work
;       properly.
;
;       1)The DMQS EBIOS INT 10h/AH=1Dh service must be available on the
;         system.
;
;       2)The MCF files must be on the running system and available to
;         this routine under either the default DMQSPATH (XGA$DMQS) or
;         specified either by the value of the DOS environment variable
;         (DMQSPATH).
;
;       If either of these criterion are not met, the this service will
;       fail and the appropriate error messages shall be displayed with
;       a -1 return code being returned back to the calling function.
;
; INPUT:
;
;  pInfoPointer (ParmD) - The pointer to a PhyDevInfo structure which will
;                         contain general information about the XGA Display
;                         Adapter and display selected.
;
; RETURN:
;
;  pInfoPointer (Parameter) - Will be updated to contain information
;                             about the best adapater/monitore configuration
;                             that was chosen.
;
;
;  AX - 0 = Function completed successfully.
;       1 = Function failed.
;
;******************************************************************************
EXTRN DMQSGetXGAConfig:        FAR

;******************************************************************************
;
; FUNCTION: DMQSInitXGAModeRegs
;
; DESCRIPTION:
;
; This function will initialise the XGA hardware for the best monitor. The
; that the hardware will be set into will be the mode that was selected as
; the best mode available for the specific adapter/monitor configuration
; found for the specified XGA adapter card. The XGA adapter card is specified
; via the index that is passed in as a parameter. This index is the index
; that is used to point to the array of DMQS structure elements that are
; passed back by the DMQS service call. Additionally, there is a parallel
; array that is built along with the DMQS array that will contain the monitor
; information for the selected best mode available for the attached monitor
; on the XGA adapter card.
;
;
; NOTE: This routine must only be called once the Get XGA Config routine
;       has been called. The Get XGA config routine will initialize all
;       of the data structures that this routine will use in setting the
;       XGA hardware.
;
; INPUT:
;
;  DMQSArrayIndex (ParmW) - Index into DMQS array. (See DMQS services
;                           Global Data definition file for more information
;                           on the data structures and their use).
;
; RETURN: NONE.
;
;******************************************************************************
EXTRN DMQSInitXGAModeRegs:     FAR

;******************************************************************************
;
; FUNCTION: DMQSIsColorMonitor
;
; DESCRIPTION:
;
; This function will return a boolean indicating whether or not the attached
; monitor on the best selected XGA is a color or monochrome monitor.
;
; NOTE: This routine must only be called once the Get XGA Config routine
;       has been called. The Get XGA config routine will initialize all
;       of the data structures that this routine will use in setting the
;       XGA hardware.
;
; INPUT: NONE.
;
; RETURN:
;
;  AX - TRUE=1 If monitor is a color monitor.
;       FALSE=0 If monitor is a monchrome monitor.
;
;******************************************************************************
EXTRN DMQSIsColorMonitor:      FAR

;******************************************************************************
;
; FUNCTION: DMQSIsXGAInVGAMode
;
; DESCRIPTION:
;
; This function will return a boolean indicating whether or not the best
; selected XGA card is in VGA mode.
;
; NOTE: This routine must only be called once the Get XGA Config routine
;       has been called. The Get XGA config routine will initialize all
;       of the data structures that this routine will use in setting the
;       XGA hardware.
;
; INPUT:
;
;  DMQSArrayIndex (ParmW) - Index into DMQS array. (See DMQS services
;                           Global Data definition file for more information
;                           on the data structures and their use).
;
; RETURN:
;
;  AX - TRUE=1 If monitor is in VGA mode.
;       FALSE=0 If monitor is a Enhanced Graphics mode.
;
;******************************************************************************
EXTRN DMQSIsXGAInVGAMode:      FAR

;******************************************************************************
;
; FUNCTION: DMQSSetVGAMode
;
; DESCRIPTION:
;
; This function will set the specified XGA adapter into VGA mode.
;
; NOTE: This routine must only be called once the Get XGA Config routine
;       has been called. The Get XGA config routine will initialize all
;       of the data structures that this routine will use in setting the
;       XGA hardware.
;
; INPUT:
;
;  DMQSArrayIndex (ParmW) - Index into DMQS array. (See DMQS services
;                           Global Data definition file for more information
;                           on the data structures and their use).
;
; RETURN: NONE.
;
;******************************************************************************
EXTRN DMQSSetVGAMode:          FAR

;******************************************************************************
;
; FUNCTION: DMQSSetXGAAddrBases
;
; DESCRIPTION:
;
; This function will return, in the provided parameters, the base seg/offset
; addresses of the selected XGA adapter.
;
; NOTE: This routine must only be called once the Get XGA Config routine
;       has been called. The Get XGA config routine will initialize all
;       of the data structures that this routine will use in setting the
;       XGA hardware.
;
; INPUT:
;
; VRAMBaseSeg     (ParmW) - The memory space to place the XGA's VRAM segement
;                           value.
;
; VRAMBaseOff     (ParmW) - The memory space to place the XGA's VRAM offset
;                           value.
;
; IORegBaseSeg    (ParmW) - The memory space to place the XGA's Input/Output
;                           Register segment value.
;
; IORegBaseOff    (ParmW) - The memory space to place the XGA's Input/Output
;                           Register offset value.
;
; MemRegBaseSeg   (ParmW) - The memory space to place the XGA's Memory Based
;                           Register segment value.
;
; MemRegBaseOff   (ParmW) - The memory space to place the XGA's Memory Based
;                           Register offset value.
;
; DMQSIndexOffset (ParmW) - Index into DMQS array. (See DMQS services
;                           Global Data definition file for more information
;                           on the data structures and their use).
;
; RETURN: Input values (above) will contain seg/offset values of the specified
;         XGA Adpater.
;
;
;******************************************************************************
EXTRN DMQSSetXGAAddrBases:     FAR

;******************************************************************************
;
; FUNCTION: DMQSGetLowResForBestXGA
;
; DESCRIPTION:
;
; This function will set the Monitor mode information for the best selected
; XGA adapter so that it will reflect the mode of the lowest resolution
; available for the attached monitor.
;
; NOTE: This routine must only be called once the Get XGA Config routine
;       has been called. The Get XGA config routine will initialize all
;       of the data structures that this routine will use in setting the
;       XGA hardware.
;
; INPUT: NONE.
;
; RETURN: NONE.
;
;******************************************************************************
EXTRN DMQSGetLowResForBestXGA: FAR
