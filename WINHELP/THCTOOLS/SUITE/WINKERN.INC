' ------------------------------------------------------------------------
''     WINKERN.INC -- Windows 3.0 API Declarations for WATTDrvr
''
''              Copyright (C) 1991 Microsoft Corporation
''
''  You have a royalty-free right to use,modify,reproduce and distribute
''  this file (and/or any modified version) in any way you find useful,
''  provided that you agree that Microsoft has no warranty,obligation or
''  liability for its contents.  Refer to the Microsoft Windows Programmer's
''  Reference for further information.
'' ------------------------------------------------------------------------
'
'
'' --------------------------------------------------------------------------
''   Kernel Section
'' --------------------------------------------------------------------------
''  Loader Routines
'Declare Function GetVersion Lib "Kernel" () As Integer
'Declare Function GetNumTasks Lib "Kernel" () As Integer
'Declare Function GetModuleHandle Lib "Kernel" (lpModuleName$) As Integer
'Declare Function GetModuleUsage Lib "Kernel" (hModule%) As Integer
'Declare Function GetModuleFileName Lib "Kernel" (hModule%,lpFilename$,nSize%) As Integer
'Declare Function GetInstanceData Lib "Kernel" (hInstance%,pData%,nCount%) As Integer
'Declare Function LoadLibrary Lib "Kernel" (lpLibFileName$) As Integer
'Declare Function LoadModule Lib "Kernel" (lpModuleName$,lpParameterBlock&) As Integer
'Declare Sub FreeModule Lib "Kernel" (hModule%) 
'Declare Sub FreeLibrary Lib "Kernel" (hLibModule%)
'Declare Function GetFreeSpace Lib "Kernel" (wFlags%) As Long
Declare Function WinExec Lib "Kernel" (lpCmdLine$,nCmdShow%) As Integer
'Declare Sub DebugBreak Lib "Kernel" ()
'Declare Sub OutputDebugString Lib "Kernel" (lpOutputString$)
'Declare Sub SwitchStackBack Lib "Kernel" ()
'Declare Sub SwitchStackTo Lib "Kernel" (wStackSegment%,wStackPointer%,wStackTop%)
'Declare Function GetCurrentPDB Lib "Kernel" () As Integer
'
''  OpenFile() Flags
'Const OF_READ = &H0
'Const OF_WRITE = &H1
'Const OF_READWRITE = &H2
'Const OF_SHARE_COMPAT = &H0
'Const OF_SHARE_EXCLUSIVE = &H10
'Const OF_SHARE_DENY_WRITE = &H20
'Const OF_SHARE_DENY_READ = &H30
'Const OF_SHARE_DENY_NONE = &H40
'Const OF_PARSE = &H100
'Const OF_DELETE = &H200
'Const OF_VERIFY = &H400
'Const OF_CANCEL = &H800
'Const OF_CREATE = &H1000
'Const OF_PROMPT = &H2000
'Const OF_EXIST = &H4000
'Const OF_REOPEN = &H8000
'
'Declare Function OpenFile Lib "Kernel" (lpFileName$,lpReOpenBuff&,wStyle%) As Integer
'
''  GetTempFileName() Flags
''
'Const TF_FORCEDRIVE = &H80
'
'Declare Function GetTempDrive Lib "Kernel" (cDriveLetter%) As Integer
'Declare Function GetTempFileName Lib "Kernel" (cDriveLetter%,lpPrefixString$,wUnique%,lpTempFileName$) As Integer
'Declare Function SetHandleCount Lib "Kernel" (wNumber%) As Integer
'
'Declare Function GetDriveType Lib "Kernel" (nDrive%) As Integer
''  GetDriveType return values
'Const DRIVE_REMOVABLE = 2
'Const DRIVE_FIXED = 3
'Const DRIVE_REMOTE = 4
'
''  Global Memory Flags
'Const GMEM_FIXED = &H0
'Const GMEM_MOVEABLE = &H2
'Const GMEM_NOCOMPACT = &H10
'Const GMEM_NODISCARD = &H20
'Const GMEM_ZEROINIT = &H40
'Const GMEM_MODIFY = &H80
'Const GMEM_DISCARDABLE = &H100
'Const GMEM_NOT_BANKED = &H1000
'Const GMEM_SHARE = &H2000
'Const GMEM_DDESHARE = &H2000
'Const GMEM_NOTIFY = &H4000
'Const GMEM_LOWER = GMEM_NOT_BANKED
'Const GHND = (GMEM_MOVEABLE Or GMEM_ZEROINIT)
'Const GPTR = (GMEM_FIXED Or GMEM_ZEROINIT)
'
'Declare Function GlobalAlloc Lib "Kernel" (wFlags%,dwBytes&) As Integer
'Declare Function GlobalCompact Lib "Kernel" (dwMinFree&) As Long
'Declare Function GlobalFree Lib "Kernel" (hMem%) As Integer
'Declare Function GlobalHandle Lib "Kernel" (wMem%) As Long
'Declare Function GlobalLock Lib "Kernel" (hMem%) As Long
'Declare Function GlobalReAlloc Lib "Kernel" (hMem%,dwBytes&,wFlags%) As Integer
'Declare Function GlobalSize Lib "Kernel" (hMem%) As Long
'Declare Function GlobalUnlock Lib "Kernel" (hMem%) As Integer
'Declare Function GlobalFlags Lib "Kernel" (hMem%) As Integer
'Declare Function GlobalWire Lib "Kernel" (hMem%) As Long
'Declare Function GlobalUnWire Lib "Kernel" (hMem%) As Integer
'Declare Function GlobalLRUNewest Lib "Kernel" (hMem%) As Integer
'Declare Function GlobalLRUOldest Lib "Kernel" (hMem%) As Integer
'Declare Function GlobalPageLock Lib "Kernel" (wSelector%) As Integer
'Declare Function GlobalPageUnlock Lib "Kernel" (wSelector%) As Integer
'Declare Sub GlobalFix Lib "Kernel" (hMem%)
'Declare Function GlobalUnfix Lib "Kernel" (hMem%) As Integer
'
''  Flags returned by GlobalFlags (in addition to GMEM_DISCARDABLE)
'Const GMEM_DISCARDED = &H4000
'Const GMEM_LOCKCOUNT = &HFF
'Declare Function LockSegment Lib "Kernel" (wSegment%) As Integer
'Declare Function UnlockSegment Lib "Kernel" (wSegment%) As Integer
'
''  Local Memory Flags
'Const LMEM_FIXED = &H0
'Const LMEM_MOVEABLE = &H2
'Const LMEM_NOCOMPACT = &H10
'Const LMEM_NODISCARD = &H20
'Const LMEM_ZEROINIT = &H40
'Const LMEM_MODIFY = &H80
'Const LMEM_DISCARDABLE = &HF00
'Const LHND = (LMEM_MOVEABLE+LMEM_ZEROINIT)
'Const LPTR = (LMEM_FIXED+LMEM_ZEROINIT)
'Const NONZEROLHND = (LMEM_MOVEABLE)
'Const NONZEROLPTR = (LMEM_FIXED)
'Const LNOTIFY_OUTOFMEM = 0
'Const LNOTIFY_MOVE = 1
'Const LNOTIFY_DISCARD = 2
'
'Declare Function LocalAlloc Lib "Kernel" (wFlags%,wBytes%) As Integer
'Declare Function LocalCompact Lib "Kernel" (wMinFree%) As Integer
'Declare Function LocalFree Lib "Kernel" (hMem%) As Integer
'Declare Function LocalHandle Lib "Kernel" (wMem%) As Integer
'Declare Function LocalInit Lib "Kernel" (wSegment%,pStart%,pEnd%) As Integer
'Declare Function LocalLock Lib "Kernel" (hMem%) As Integer '(returns a near pointer)
'Declare Function LocalReAlloc Lib "Kernel" (hMem%,wBytes%,wFlags%) As Integer
'Declare Function LocalSize Lib "Kernel" (hMem%) As Integer
'Declare Function LocalUnlock Lib "Kernel" (hMem%) As Integer
'Declare Function LocalFlags Lib "Kernel" (hMem%) As Integer
'Declare Function LocalShrink Lib "Kernel" (hSeg%,wSize%) As Integer
'
''  Flags returned by LocalFlags (in addition to LMEM_DISCARDABLE)
'Const LMEM_DISCARDED = &H4000
'Const LMEM_LOCKCOUNT = &HFF
'
'Declare Function SetSwapAreaSize Lib "Kernel" (rsSize%) As Long
'Declare Function ValidateFreeSpaces Lib "Kernel" () As Long
'Declare Sub LimitEmsPages Lib "Kernel" (dwKbytes&)
'Declare Function SetErrorMode Lib "Kernel" (wMode%) As Integer
'Declare Sub ValidateCodeSegments Lib "Kernel" ()
'Declare Function GetDOSEnvironment Lib "Kernel" () As Long
'Declare Function AllocDStoCSAlias Lib "Kernel" (wSelector%) As Integer
'Declare Function AllocSelector Lib "Kernel" (wSelector%) As Integer
'Declare Function ChangeSelector Lib "Kernel" (wDestSelector%,wSourceSelector%) As Integer
'Declare Function FreeSelector Lib "Kernel" (wSelector%) As Integer
'Declare Function FindResource Lib "Kernel" (hInstance%,lpName$,lpType&) As Integer
'Declare Function LoadResource Lib "Kernel" (hInstance%,hResInfo%) As Integer
'Declare Function FreeResource Lib "Kernel" (hResData%) As Integer
'Declare Function LockResource Lib "Kernel" (hResData%) As Long
'Declare Function AllocResource Lib "Kernel" (hInstance%,hResInfo%,dwSize&) As Integer
'Declare Function SizeofResource Lib "Kernel" (hInstance%,hResInfo%) As Integer
'Declare Function AccessResource Lib "Kernel" (hInstance%,hResInfo%) As Integer
'
''  Predefined Resource Types
'Const RT_CURSOR = 1
'Const RT_BITMAP = 2
'Const RT_ICON = 3
'Const RT_MENU = 4
'Const RT_DIALOG = 5
'Const RT_STRING = 6
'Const RT_FONTDIR = 7
'Const RT_FONT = 8
'Const RT_ACCELERATOR = 9
'Const RT_RCDATA = 10
'
'Declare Sub Yield Lib "Kernel" ()
'Declare Function GetCurrentTask Lib "Kernel" () As Integer
'Declare Function InitAtomTable Lib "Kernel" (nSize%) As Integer
'Declare Function AddAtom Lib "Kernel" (lpString$) As Integer
'Declare Function DeleteAtom Lib "Kernel" (nAtom%) As Integer
'Declare Function FindAtom Lib "Kernel" (lpString$) As Integer
'Declare Function GetAtomName Lib "Kernel" (nAtom%,lpBuffer$,nSize%) As Integer
'Declare Function GlobalAddAtom Lib "Kernel" (lpString$) As Integer
'Declare Function GlobalDeleteAtom Lib "Kernel" (nAtom%) As Integer
'Declare Function GlobalFindAtom Lib "Kernel" (lpString$) As Integer
'Declare Function GlobalGetAtomName Lib "Kernel" (nAtom%,lpbuffer$,nSize%) As Integer
'Declare Function GetAtomHandle Lib "Kernel" (wAtom%) As Integer
'
''  User Profile Routines
Declare Function GetProfileInt Lib "Kernel" (lpAppName$,lpKeyName$,nDefault%) As Integer
Declare Function GetProfileString Lib "Kernel" (lpAppName$,lpKeyName$,lpDefault$,lpReturnedString$,nSize%) As Integer
Declare Function WriteProfileString Lib "Kernel" (lpApplicationName$,lpKeyName$,lpString$) As Integer
Declare Function GetPrivateProfileInt Lib "Kernel" (lpApplicationName$,lpKeyName$,nDefault%,lpFileName$) As Integer
Declare Function GetPrivateProfileString Lib "Kernel" (lpApplicationName$,lpKeyName$,lpDefault$,lpReturnedString$,nSize%,lpFileName$) As Integer
Declare Function WritePrivateProfileString Lib "Kernel" (lpApplicationName$,lpKeyName$,lpString$,lplFileName$) As Integer
Declare Function GetWindowsDirectory Lib "Kernel" (lpBuffer$,nSize%) As Integer
'Declare Function GetSystemDirectory Lib "Kernel" (lpBuffer$,nSize%) As Integer
'
''NOTE: Catch/Throw expect a long pointer to an 18-byte buffer (lpCatchBuf)
'' 	Dim Buffer(1 To 9) As Integer
''	result% = Catch (Buffer(1))		
'Declare Function Catch Lib "Kernel" (lpCatchBuf&) As Integer
'Declare Sub Throw Lib "Kernel" (lpCatchBuf&,nThrowBack%)
'Declare Sub FatalExit Lib "Kernel" (Code%)
'Declare Sub SwapRecording Lib "Kernel" (wFlag%)
'
''  Character Translation Routines
'Declare Function AnsiToOem Lib "Keyboard" (lpAnsiStr$,lpOemStr$) As Integer
'Declare Function OemToAnsi Lib "Keyboard" (lpOemStr$,lpAnsiStr$) As Integer
'Declare Sub AnsiToOemBuff Lib "Keyboard" (lpAnsiStr$,lpOemStr$,nLength%)
'Declare Sub OemToAnsiBuff Lib "Keyboard" (lpOemStr$,lpAnsiStr$,nLength%)
'Declare Function AnsiUpper Lib "User" (lpString$) As Long
'Declare Function AnsiUpperBuff Lib "User" (lpString$,aWORD%) As Integer
'Declare Function AnsiLower Lib "User" (lpString$) As Long
'Declare Function AnsiLowerBuff Lib "User" (lpString$,aWORD%) As Integer
'Declare Function AnsiNext Lib "User" (lpString$) As Long
'Declare Function AnsiPrev Lib "User" (lpString$,lpString$) As Long
'
''  Keyboard Information Routines
'Declare Function OemKeyScan Lib "Keyboard" (wOemChar%) As Long
'Declare Function VkKeyScan Lib "Keyboard" (cChar%) As Integer
'Declare Function GetKeyboardType Lib "Keyboard" (nTypeFlag%) As Integer
'Declare Function MapVirtualKey Lib "Keyboard" (wCode%,wMapType%) As Integer
'Declare Function GetKBCodePage Lib "Keyboard" () As Integer
'Declare Function GetKeyNameText Lib "Keyboard" (lParam&,lpBuffer$,nSize%) As Integer
'Declare Function ToAscii Lib "Keyboard" (wVirtKey%,wScanCode%,lpKeyState&,lpChar&,wFlags%) As Integer
'
''  Language dependent Routines
'Declare Function IsCharAlpha Lib "User" (cChar%) As Integer
'Declare Function IsCharAlphaNumeric Lib "User" (cChar%) As Integer
'Declare Function IsCharUpper Lib "User" (cChar%) As Integer
'Declare Function IsCharLower Lib "User" (cChar%) As Integer
'Declare Function GetWinFlags Lib "Kernel" () As Long
'
'Const WF_PMODE = &H1
'Const WF_CPU286 = &H2
'Const WF_CPU386 = &H4
'Const WF_CPU486 = &H8
'Const WF_STANDARD = &H10
'Const WF_WIN286 = &H10
'Const WF_ENHANCED = &H20
'Const WF_WIN386 = &H20
'Const WF_CPU086 = &H40
'Const WF_CPU186 = &H80
'Const WF_LARGEFRAME = &H100
'Const WF_SMALLFRAME = &H200
'Const WF_80x87 = &H400
'
''  WEP fSystemExit flag values
'Const WEP_SYSTEM_EXIT = 1
'Const WEP_FREE_DLL = 0
'
''  OEM Resource Ordinal Numbers
'Const OBM_CLOSE = 32754
'Const OBM_UPARROW = 32753
'Const OBM_DNARROW = 32752
'Const OBM_RGARROW = 32751
'Const OBM_LFARROW = 32750
'Const OBM_REDUCE = 32749
'Const OBM_ZOOM = 32748
'Const OBM_RESTORE = 32747
'Const OBM_REDUCED = 32746
'Const OBM_ZOOMD = 32745
'Const OBM_RESTORED = 32744
'Const OBM_UPARROWD = 32743
'Const OBM_DNARROWD = 32742
'Const OBM_RGARROWD = 32741
'Const OBM_LFARROWD = 32740
'Const OBM_MNARROW = 32739
'Const OBM_COMBO = 32738
'
'Const OBM_OLD_CLOSE = 32767
'Const OBM_SIZE = 32766
'Const OBM_OLD_UPARROW = 32765
'Const OBM_OLD_DNARROW = 32764
'Const OBM_OLD_RGARROW = 32763
'Const OBM_OLD_LFARROW = 32762
'Const OBM_BTSIZE = 32761
'Const OBM_CHECK = 32760
'Const OBM_CHECKBOXES = 32759
'Const OBM_BTNCORNERS = 32758
'Const OBM_OLD_REDUCE = 32757
'Const OBM_OLD_ZOOM = 32756
'Const OBM_OLD_RESTORE = 32755
'
'Const OCR_NORMAL = 32512
'Const OCR_IBEAM = 32513
'Const OCR_WAIT = 32514
'Const OCR_CROSS = 32515
'Const OCR_UP = 32516
'Const OCR_SIZE = 32640
'Const OCR_ICON = 32641
'Const OCR_SIZENWSE = 32642
'Const OCR_SIZENESW = 32643
'Const OCR_SIZEWE = 32644
'Const OCR_SIZENS = 32645
'Const OCR_SIZEALL = 32646
'Const OCR_ICOCUR = 32647
'
'Const OIC_SAMPLE = 32512
'Const OIC_HAND = 32513
'Const OIC_QUES = 32514
'Const OIC_BANG = 32515
'Const OIC_NOTE = 32516
'

