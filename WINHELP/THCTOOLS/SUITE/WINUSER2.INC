' ------------------------------------------------------------------------
''     WINUser2.INC -- Windows 3.0 API Declarations for WATTDrvr
''              Copyright (C) 1991 Microsoft Corporation
''  You have a royalty-free right to use,modify,reproduce and distribute
''  this file (and/or any modified version) in any way you find useful,
''  provided that you agree that Microsoft has no warranty,obligation or
''  liability for its contents.  Refer to the Microsoft Windows Programmer's
''  Reference for further information.
'' ------------------------------------------------------------------------
''-------------------------------------------------------------------------
'' USER SECTION (File2)  File1 and File2 contain the USER.EXE declarations
''                       File3 and File4 contain all the constants for USER.EXE
''              **** Include "WINUSER.INC" to get both automatically *****
''-------------------------------------------------------------------------
'Declare Function BeginPaint Lib "User" (hWnd%,lpPaint&) As Integer
'Declare Sub EndPaint Lib "User" (hWnd%,lpPaint&)
'Declare Function GetUpdateRect Lib "User" (hWnd%,lpRect&,bErase%) As Integer
'Declare Function GetUpdateRgn Lib "User" (hWnd%,hRgn%,fErase%) As Integer
'Declare Function ExcludeUpdateRgn Lib "User" (hDC%,hWnd%) As Integer
'Declare Sub InvalidateRect Lib "User" (hWnd%,lpRect&,bErase%)
'Declare Sub ValidateRect Lib "User" (hWnd%,lpRect&)
'Declare Sub InvalidateRgn Lib "User" (hWnd%,hRgn%,bErase%)
'Declare Sub ValidateRgn Lib "User" (hWnd%,hRgn%)
'Declare Sub ScrollWindow Lib "User" (hWnd%,XAmount%,YAmount%,lpRect&,lpClipRect&)
'Declare Function ScrollDC Lib "User" (hDC%,dx%,dy%,lprcScroll&,lprcClip&,hRgnUpdate%,lprcUpdate&) As Integer
'Declare Function SetScrollPos Lib "User" (hWnd%,nBar%,nPos%,bRedraw%) As Integer
Declare Function GetScrollPos Lib "User" (hWnd%,nBar%) As Integer
'Declare Sub SetScrollRange Lib "User" (hWnd%,nBar%,nMinPos%,nMaxPos%,bRedraw%)
Declare Function GetScrollRange Lib "User" (hWnd%,nBar%,lpMinPos as pointer to long,lpMaxPos as pointer to long) as integer
'Declare Sub ShowScrollBar Lib "User" (hWnd%,wBar%,bShow%)
'Declare Function SetProp Lib "User" (hWnd%,lpString$,hData%) As Integer
'Declare Function GetProp Lib "User" (hWnd%,lpString&) As Integer
'Declare Function RemoveProp Lib "User" (hWnd%,lpString$) As Integer
'Declare Sub SetWindowText Lib "User" (hWnd%,lpString$)
Declare Function GetWindowText Lib "User" (hWnd%,lpString$,aint%) As Integer
'Declare Function GetWindowTextLength Lib "User" (hWnd%) As Integer
Declare Sub GetClientRect Lib "User" (hWnd%,lpRect&)
Declare Sub GetWindowRect Lib "User" (hWnd%,lpRect as rect)
'Declare Sub AdjustWindowRect Lib "User" (lpRect&,dwStyle&,bMenu%)
'Declare Sub AdjustWindowRectEx Lib "User" (lpRect&,dsStyle&,bMenu%,dwEsStyle&)
Declare Function MessageBox Lib "User" (hWnd%,lpText$,lpCaption$,wType%) As Integer
'Declare Sub MessageBeep Lib "User" (wType%)
'Declare Function ShowCursor Lib "User" (bShow%) As Integer
'Declare Sub SetCursorPos Lib "User" (X%,Y%)
'Declare Function SetCursor Lib "User" (hCursor%) As Integer
'Declare Sub GetCursorPos Lib "User" (lpPoint&)
'Declare Sub ClipCursor Lib "User" (lpRect&)
'Declare Sub CreateCaret Lib "User" (hWnd%,hBitmap%,nWidth%,nHeight%)
'Declare Function GetCaretBlinkTime Lib "User" () As Integer
'Declare Sub SetCaretBlinkTime Lib "User" (wMSeconds%)
'Declare Sub DestroyCaret Lib "User" ()
'Declare Sub HideCaret Lib "User" (hWnd%)
'Declare Sub ShowCaret Lib "User" (hWnd%)
'Declare Sub SetCaretPos Lib "User" (X%,Y%)
'Declare Sub GetCaretPos Lib "User" (lpPoint&)
'Declare Sub ClientToScreen Lib "User" (hWnd%,lpPoint&)
'Declare Sub ScreenToClient Lib "User" (hWnd%,lpPoint&)
'Declare Function WindowFromPoint Lib "User" (Point&) As Integer
'Declare Function ChildWindowFromPoint Lib "User" (hWnd%,Point&) As Integer
'Declare Function GetSysColor Lib "User" (nIndex%) As Long
'Declare Sub SetSysColors Lib "User" (nChanges%,lpSysColor%,lpColorValues&)
'Declare Function FillRgn Lib "User" (hDC%,hRgn%,hBrush%) As Integer
'Declare Function FrameRgn Lib "User" (hDC%,hRgn%,hBrush%,nWidth%,nHeight%) As Integer
'Declare Function InvertRgn Lib "User" (hDC%,hRgn%) As Integer
'Declare Function PaintRgn Lib "User" (hDC%,hRgn%) As Integer
'Declare Function PtInRegion Lib "User" (hRgn%,X%,Y%) As Integer
'Declare Sub DrawFocusRect Lib "User" (hDC%,lpRect&)
'Declare Function FillRect Lib "User" (hDC%,lpRect&,hBrush%) As Integer
'Declare Function FrameRect Lib "User" (hDC%,lpRect&,hBrush%) As Integer
'Declare Sub InvertRect Lib "User" (hDC%,lpRect&)
'Declare Sub SetRect Lib "User" (lpRect&,X1%,Y1%,X2%,Y2%)
'Declare Sub SetRectEmpty Lib "User" (lpRect&)
'Declare Function CopyRect Lib "User" (lpDestRect&,lpSourceRect&) As Integer
'Declare Sub InflateRect Lib "User" (lpRect&,X%,Y%)
'Declare Function IntersectRect Lib "User" (lpDestRect&,lpSrc1Rect&,lpSrc2Rect&) As Integer
'Declare Function UnionRect Lib "User" (lpDestRect&,lpSrc1Rect&,lpSrc2Rect&) As Integer
'Declare Sub OffsetRect Lib "User" (lpRect&,X%,Y%)
'Declare Function IsRectEmpty Lib "User" (lpRect&) As Integer
'Declare Function EqualRect Lib "User" (lpRect1&,lpRect2&) As Integer
'Declare Function PtInRect Lib "User" (lpRect&,Point&) As Integer
'Declare Function RectVisible Lib "User" (hDC%,lpRect&) As Integer
'Declare Function RectInRegion Lib "User" (hRgn%,lpRect&) As Integer
'Declare Function GetCurrentTime Lib "User" () As Long
'Declare Function GetTickCount Lib "User" () As Long
Declare Function GetWindowWord Lib "User" (hWnd%,nIndex%) As Integer
'Declare Function SetWindowWord Lib "User" (hWnd%,nIndex%,wNewWord%) As Integer
Declare Function GetWindowLong Lib "User" (hWnd%,nIndex%) As Long
'Declare Function SetWindowLong Lib "User" (hWnd%,nIndex%,dwNewLong&) As Long
'Declare Function GetClassWord Lib "User" (hWnd%,nIndex%) As Integer
'Declare Function SetClassWord Lib "User" (hWnd%,nIndex%,wNewWord%) As Integer
'Declare Function GetClassLong Lib "User" (hWnd%,nIndex%) As Long
'Declare Function SetClassLong Lib "User" (hWnd%,nIndex%,dwNewLong&) As Long
Declare Function GetDesktopHwnd Lib "User" () As Integer
Declare Function GetDesktopWindow Lib "User" () As Integer
Declare Function GetParent Lib "User" (hWnd%) As Integer
'Declare Function SetParent Lib "User" (hWndChild%,hWndNewParent%) As Integer
Declare Function FindWindow Lib "User" (lpClassName$,lpWindowName$) As Integer
Declare Function GetClassName Lib "User" (hWnd%,lpClassName$,nMaxCount%) As Integer
'Declare Function GetTopWindow Lib "User" (hWnd%) As Integer
Declare Function GetNextWindow Lib "User" (hWnd%,wFlag%) As Integer
'Declare Function GetWindowTask Lib "User" (hWnd%) As Integer
'Declare Function GetLastActivePopup Lib "User" (hwndOwnder%) As Integer
Declare Function GetWindow Lib "User" (hWnd%,wCmd%) As Integer
'Declare Function LoadBitmap Lib "User" (hInstance%,lpBitmapName&) As Integer
'Declare Function LoadCursor Lib "User" (hInstance%,lpCursorName&) As Integer
'Declare Function CreateCursor Lib "User" (hInstance%,nXhotspot%,nYhotspot%,nWidth%,nHeight%,lpANDbitPlane&,lpXORbitPlane&) As Integer
'Declare Function DestroyCursor Lib "User" (hCursor%) As Integer
'Declare Function LoadIcon Lib "User" (hInstance%,lpIconName&) As Integer
'Declare Function CreateIcon Lib "User" (hInstance%,nWidth%,nHeight%,nPlanes%,nBitsPixel%,lpANDbits&,lpXORbits&) As Integer
'Declare Function DestroyIcon Lib "User" (hIcon%) As Integer
'Declare Function LoadString Lib "User" (hInstance%,wID%,lpBuffer&,nBufferMax%) As Integer
'Declare Function AddFontResource Lib "GDI" (lpFilename&) As Integer
'Declare Function RemoveFontResource Lib "GDI" (lpFilename&) As Integer
'Declare Function IsDialogMessage Lib "User" (hDlg%,lpMsg&) As Integer
'Declare Sub MapDialogRect Lib "User" (hDlg%,lpRect&)
'Declare Function DlgDirList Lib "User" (hDlg%,lpPathSpec$,nIDListBox%,nIDStaticPath%,wFiletype%) As Integer
'Declare Function DlgDirSelect Lib "User" (hDlg%,lpString$,nIDListBox%) As Integer
'Declare Function DlgDirListComboBox Lib "User" (hDlg%,lpPathSpec$,nIDComboBox%,nIDStaticPath%,wFileType%) As Integer
'Declare Function DlgDirSelectComboBox Lib "User" (hDlg%,lpString$,nIDComboBox%) As Integer
'Declare Function OpenSound Lib "Sound" () As Integer
'Declare Sub CloseSound Lib "Sound" ()
'Declare Function SetVoiceQueueSize Lib "Sound" (nVoice%,nBytes%) As Integer
'Declare Function SetVoiceNote Lib "Sound" (nVoice%,nValue%,nLength%,nCdots%) As Integer
'Declare Function SetVoiceAccent Lib "Sound" (nVoice%,nTempo%,nVolume%,nMode%,nPitch%) As Integer
'Declare Function SetVoiceEnvelope Lib "Sound" (nVoice%,nShape%,nRepeat%) As Integer
'Declare Function SetSoundNoise Lib "Sound" (nSource%,nDuration%) As Integer
'Declare Function SetVoiceSound Lib "Sound" (nVoice%,lFrequency&,nDuration%) As Integer
'Declare Function StartSound Lib "Sound" () As Integer
'Declare Function StopSound Lib "Sound" () As Integer
'Declare Function WaitSoundState Lib "Sound" (nState%) As Integer
'Declare Function SyncAllVoices Lib "Sound" () As Integer
'Declare Function CountVoiceNotes Lib "Sound" (nVoice%) As Integer
'Declare Function GetThresholdEvent Lib "Sound" () As Integer
'Declare Function GetThresholdStatus Lib "Sound" () As Integer
'Declare Function SetVoiceThreshold Lib "Sound" (nVoice%,nNotes%) As Integer
Declare Function OpenComm Lib "User" (lpComName$,wInQueue%,wOutQueue%) As Integer
Declare Function SetCommState Lib "User" (lpDCB as DCB) As Integer
Declare Function GetCommState Lib "User" (nCid%,lpDCB as DCB) As Integer
Declare Function GetCommError Lib "User" (nCid%,lpCOMSTAT as COMSTAT) As Integer
Declare Function ReadComm Lib "User" (nCid%,lpBuf$,nSize%) As Integer
'Declare Function UngetCommChar Lib "User" (nCid%,cChar%) As Integer
Declare Function WriteComm Lib "User" (nCid%,lpBuf$,nSize%) As Integer
Declare Function CloseComm Lib "User" (nCid%) As Integer
Declare Function BuildCommDCB Lib "User" (lpDef$,lpDCB as DCB) As Integer
'Declare Function TransmitCommChar Lib "User" (nCid%,cChar%) As Integer
Declare Function SetCommEventMask Lib "User" (nCid%,nEvtMask%) As Long
Declare Function GetCommEventMask Lib "User" (nCid%,nEvtMask%) As Integer
'Declare Function SetCommBreak Lib "User" (nCid%) As Integer
'Declare Function ClearCommBreak Lib "User" (nCid%) As Integer
Declare Function FlushComm Lib "User" (nCid%,nQueue%) As Integer
Declare Function EscapeCommFunction Lib "User" (nCid%,nFunc%) As Integer
'Declare Function DefFrameProc Lib "User" (hWnd%,hWndMDIClient%,wMsg%,wParam%,lParam&) As Long
'Declare Function DefMDIChildProc Lib "User" (hWnd%,wMsg%,wParam%,lParam&) As Long
'Declare Function TranslateMDISysAccel Lib "User" (hWndClient%,lpMsg&) As Integer
'Declare Function ArrangeIconicWindows Lib "User" (hWnd%) As Integer
Declare Function WinHelp Lib "User" (hWnd%,lpHelpFile$,wCommand%,dwData&) As Integer
'Declare Function WinHelp Lib "User" (hWnd%,lpHelpFile&,wCommand%,dwData&) As Integer
'Declare Function ProfInsChk Lib "User" () As Integer
'Declare Sub ProfSetup Lib "User" (nBufferSize%,nSamples%)
'Declare Sub ProfSampRate Lib "User" (nRate286%,nRate386%)
'Declare Sub ProfStart Lib "User" ()
'Declare Sub ProfStop Lib "User" ()
'Declare Sub ProfClear Lib "User" ()
'Declare Sub ProfFlush Lib "User" ()
'Declare Sub ProfFinish Lib "User" ()
