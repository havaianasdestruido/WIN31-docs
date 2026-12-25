;******************************************************************************
;
; NAME: DMQSDATA.ASM
;
; DESCRIPTION: Global data area used for DMQS initialization routines
;              this is where the DMQS data will reside and all XGA DD
;              references to the DMQS data will be directed to this area.
;
; CHANGE HISTORY:
;
;    11/04/91 <KJE> - Creation
;
;******************************************************************************

include cmacros.inc
include dmqsequ.inc
include dmqsstrc.inc

;******************************************************************************
; Public Definition Section.
;******************************************************************************
Public DMQSConfig
Public MCFConfig
Public ConfigWeights
Public DMQSConfigSize
Public DMQSIndex
Public BestDMQSIndex
Public DMQSPhyDevInfo
Public DMQSCount
Public MCFRegIndex
Public MCFHeader
Public MCFSeg
Public MCFArraySize
Public CurrentMCF
Public MCFCount
Public DMQSIsSupported

;******************************************************************************
; Data Segment Definition Section.
;******************************************************************************
sBegin DATA

DMQSConfig      DB MAX_SYSTEM_SLOTS DUP ((SIZE DMQSStruc) DUP (0))
                                       ; Allocate array of XGA configuration
                                       ;  structures for each available slot
                                       ;  on the computer system.

MCFConfig       DB MAX_SYSTEM_SLOTS DUP ((SIZE MCFModeStruc) DUP (0))
                                       ; Allocate array of Monitor
                                       ;  Mode Configurations that will map
                                       ;  to the DMQSConfig array. Each
                                       ;  entry will end up being the best
                                       ;  mode available for the Adapter and
                                       ;  Monitor configuration OR the mode
                                       ;  that was selected as the prefered
                                       ;  mode for the XGA monitor.

ConfigWeights   DW MAX_SYSTEM_SLOTS DUP (0)
                                       ; Allocate array of weights that will
                                       ;  be computed for each XGA available
                                       ;  on the system. Each weight in the
                                       ;  array will be the resulting weight
                                       ;  assigned to the best mode selected
                                       ;  for the XGA.

DMQSConfigSize  DW ?                   ; The size of the data area that the
                                       ;  DMQS array will take up.

DMQSIndex       DW ?                   ; Index into the DMQS array defined.

BestDMQSIndex   DW ?                   ; Index into the DMQS array for the
                                       ;  best available XGA configuration.

DMQSPhyDevInfo  DB (SIZE PhyDevInfo) DUP (0)
                                       ; Define the data area that will contain
                                       ;  the information needed by the XGA
                                       ;  WINDOWS Devices Driver. This info
                                       ;  will be extracted from the resultant
                                       ;  BEST XGA configuration chosen.

DMQSCount       DW ?                   ; The number of DMQS records returned
                                       ;  by the EBIOS DMQS service.

MCFRegIndex     DW ?                   ; Index into the MCF Register array.

MCFHeader       DB (SIZE MCFHeaderStruc) DUP (0)
                                       ; The MCF header record read in from
                                       ;  file.

MCFSeg          DW MCFModeStruc        ; Segment of the dynamically allocated
                                       ;  MCF array read in from file.

MCFArraySize    DW ?                   ; The size of the MCF Mode array that
                                       ;  is dynamically allocated.

CurrentMCF      DW ?                   ; Index into the MCF File Buffer
                                       ;  array which is dynamically
                                       ;  allocated.

MCFCount        DB ?                   ; Count of MCF structures.

DMQSIsSupported DB FALSE               ; Global flag to indicate if DMQS
                                       ;  services are supported or not.

sEnd Data
End
