;******************************************************************************
;
; NAME: DMQSDATA.INC
;
; DESCRIPTION: General include file that defines the GLOBAL data that is used
;              by the DMQS (Display Mode Query and Set) Extended BIOS function
;              support for the XGA Display Hardware.
;
; CHANGE HISTORY:
;
;    11/04/91 <KJE> - Creation
;
;******************************************************************************

;******************************************************************************
; External Data definition area for GLOBAL data used by DMQS services.
;******************************************************************************
sBegin Data

ExternB DMQSConfig
ExternB MCFConfig
ExternW ConfigWeights
ExternW DMQSConfigSize
ExternW DMQSIndex
ExternW BestDMQSIndex
ExternB DMQSPhyDevInfo
ExternW DMQSCount
ExternW MCFRegIndex
ExternB MCFHeader
ExternW MCFSeg
ExternW MCFArraySize
ExternW CurrentMCF
ExternB MCFCount
ExternB DMQSIsSupported

sEnd Data
