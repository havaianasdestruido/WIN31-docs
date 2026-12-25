' ------------------------------------------------------------------------
''     WINUser1.INC -- Windows 3.0 API Declarations for WATTDrvr
''              Copyright (C) 1991 Microsoft Corporation
''  You have a royalty-free right to use,modify,reproduce and distribute
''  this file (and/or any modified version) in any way you find useful,
''  provided that you agree that Microsoft has no warranty,obligation or
''  liability for its contents.  Refer to the Microsoft Windows Programmer's
''  Reference for further information.
'' ------------------------------------------------------------------------
''-------------------------------------------------------------------------
'' USER SECTION (File1)  File1 and File2 contain the USER.EXE declarations
''                       File3 and File4 contain all the constants for USER.EXE
''              **** Include "WINUSER.INC" to get both automatically *****
''-------------------------------------------------------------------------
'
'Declare Function wvsprintf Lib "User" (lpOutput$,lpFormat$,lpArglist%) As Integer
'Declare Function RegisterWindowMessage Lib "User" (lpString$) As Integer
''  Size Message Commands
''  Message Function Templates
'Declare Function GetMessage Lib "User" (lpMsg&,hWnd%,wMsgFilterMin%,wMsgFilterMax%) As Integer
'Declare Function TranslateMessage Lib "User" (lpMsg&) As Integer
'Declare Function DispatchMessage Lib "User" (lpMsg&) As Long
'Declare Function PeekMessage Lib "User" (lpMsg&,hWnd%,wMsgFilterMin%,wMsgFilterMax%,wRemoveMsg%) As Integer
'
'
'Declare Function lstrcmp Lib "User" (lpString1&,lpString2&) As Integer
'Declare Function lstrcmpi Lib "User" (lpString1&,lpString2&) As Integer
Declare Function lstrcpy Lib "Kernel" (lpString1$,lpString2$) As Long
'Declare Function lstrcat Lib "Kernel" (lpString1&,lpString2&) As Long
'Declare Function lstrlen Lib "Kernel" (lpString&) As Integer
'
''Declare Function lopen Lib "Kernel" Alias "_lopen" (lpPathName$,iReadWrite%) As Integer
''Declare Function lclose Lib "Kernel" Alias "_lclose" (hFile%) As Integer
''Declare Function lcreat Lib "Kernel" Alias "_lcreat" (lpPathName$,iAttribute%) As Integer
''Declare Function llseek Lib "Kernel" Alias "_llseek" (hFile%,lOffset&,iOrigin%) As Long
''Declare Function lread Lib "Kernel" Alias "_lread" (hFile%,lpBuffer$,wBytes%) As Integer
''Declare Function lwrite Lib "Kernel" Alias "_lwrite" (hFile%,lpBuffer$,wBytes%) As Integer
'
'Declare Function ExitWindows Lib "User" (dwReserved&,wReturnCode) As Integer
'Declare Function SwapMouseButton Lib "User" (bSwap%) As Integer
'Declare Function GetMessagePos Lib "User" () As Long
'Declare Function GetMessageTime Lib "User" () As Long
'Declare Function GetSysModalWindow Lib "User" () As Integer
'Declare Function SetSysModalWindow Lib "User" (hWnd%) As Integer
Declare Function SendMessage Lib "User" (hWnd%,wMsg%,wParam%,lParam as pointer to long) As Long
Declare Function PostMessage Lib "User" (hWnd%,wMsg%,wParam%,lParam as pointer to long) As Integer
'Declare Function PostAppMessage Lib "User" (hTask%,wMsg%,wParam%,lParam&) As Integer
'Declare Sub ReplyMessage Lib "User" (lReply&)
'Declare Sub WaitMessage Lib "User" ()
'Declare Function DefWindowProc Lib "User" (hWnd%,wMsg%,wParam%,lParam&) As Long
Declare Sub PostQuitMessage Lib "User" (nExitCode%)
'Declare Function InSendMessage Lib "User" () As Integer
'Declare Function GetDoubleClickTime Lib "User" () As Integer
'Declare Sub SetDoubleClickTime Lib "User" (wCount%)
'Declare Function UnregisterClass Lib "User" (lpClassName$,hInstance%) As Integer
'Declare Function SetMessageQueue Lib "User" (cMsg%) As Integer
'Declare Function CreateWindow Lib "User" (lpClassName,lpWinName$,dwStyle&,X%,Y%,nWidth%,nHeight%,hWndParent%,hMenu%,hInstance%,lpParam$) As Integer
'Declare Function CreateWindowEx Lib "User" (dwExStyle&,lpClassNm$,lpWinNam$,dwStyle&,X%,Y%,nWd%,nHt%,hWndParent%,hMenu%,hInst%,lpParam$) As Integer
Declare Function IsWindow Lib "User" (hWnd%) As Integer
Declare Function IsChild Lib "User" (hWndParent%,hWnd%) As Integer
'Declare Function DestroyWindow Lib "User" (hWnd%) As Integer
Declare Function ShowWindow Lib "User" (hWnd%,nCmdShow%) As Integer
'Declare Function FlashWindow Lib "User" (hWnd%,bInvert%) As Integer
'Declare Sub ShowOwnedPopups Lib "User" (hWnd%,fShow%)
'Declare Function OpenIcon Lib "User" (hWnd%) As Integer
Declare Sub CloseWindow Lib "User" (hWnd%)
'Declare Sub MoveWindow Lib "User" (hWnd%,X%,Y%,nWidth%,nHeight%,bRepaint%)
'Declare Sub SetWindowPos Lib "User" (hWnd%,hWndInsertAfter%,X%,Y%,cx%,cy%,wFlags%)
'Declare Function BeginDeferWindowPos Lib "User" (nNumWindows%) As Integer
'Declare Function DeferWindowPos Lib "User" (hWinPosInfo%,hWnd%,hWndInsertAfter%,x,y,cx,cy,wFlags%) As Integer
'Declare Sub EndDeferWindowPos Lib "User" (hWinPosInfo%)
Declare Function IsWindowVisible Lib "User" (hWnd%) As Integer
Declare Function IsIconic Lib "User" (hWnd%) As Integer
'Declare Function AnyPopup Lib "User" () As Integer
'Declare Sub BringWindowToTop Lib "User" (hWnd%)
Declare Function IsZoomed Lib "User" (hWnd%) As Integer
'Declare Sub EndDialog Lib "User" (hDlg%,nResult%)
'Declare Function GetDlgItem Lib "User" (hDlg%,nIDDlgItem%) As Integer
'Declare Sub SetDlgItemInt Lib "User" (hDlg%,nIDDlgItem%,wValue%,bSigned%)
'Declare Function GetDlgItemInt Lib "User" (hDlg%,nIDDlgItem%,lpTranslated%,bSigned%) As Integer
'Declare Sub SetDlgItemText Lib "User" (hDlg%,nIDDlgItem%,lpString$)
'Declare Function GetDlgItemText Lib "User" (hDlg%,nIDDlgItem%,lpString$,nMaxCount%) As Integer
'Declare Sub CheckDlgButton Lib "User" (hDlg%,nIDButton%,wCheck%)
'Declare Sub CheckRadioButton Lib "User" (hDlg%,nIDFirstButton%,nIDLastButton%,nIDCheckButton%)
'Declare Function IsDlgButtonChecked Lib "User" (hDlg%,nIDButton%) As Integer
'Declare Function SendDlgItemMessage Lib "User" (hDlg%,nIDDlgItem%,wMsg%,wParam%,lParam&) As Long
'Declare Function GetNextDlgGroupItem Lib "User" (hDlg%,hCtl%,bPrevious%) As Integer
'Declare Function GetNextDlgTabItem Lib "User" (hDlg%,hCtl%,bPrevious%) As Integer
'Declare Function GetDlgCtrlID Lib "User" (hWnd%) As Integer
'Declare Function GetDialogBaseUnits Lib "User" () As Long
'Declare Function DefDlgProc Lib "User" (hDlg%,wMsg%,wParam%,lParam&) As Long
'Declare Function CallMsgFilter Lib "User" (lpMsg&,nCode%) As Integer
''  Clipboard Manager Functions
'Declare Function OpenClipboard Lib "User" (hWnd%) As Integer
'Declare Function CloseClipboard Lib "User" () As Integer
'Declare Function GetClipboardOwner Lib "User" () As Integer
'Declare Function SetClipboardViewer Lib "User" (hWnd%) As Integer
'Declare Function GetClipboardViewer Lib "User" () As Integer
'Declare Function ChangeClipboardChain Lib "User" (hWnd%,hWndNext%) As Integer
'Declare Function SetClipboardData Lib "User" (wFormat%,hMem%) As Integer
'Declare Function GetClipboardData Lib "User" (wFormat%) As Integer
'Declare Function RegisterClipboardFormat Lib "User" (lpString$) As Integer
'Declare Function CountClipboardFormats Lib "User" () As Integer
'Declare Function EnumClipboardFormats Lib "User" (wFormat%) As Integer
'Declare Function GetClipboardFormatName Lib "User" (wFormat%,lpString$,nMaxCount%) As Integer
'Declare Function EmptyClipboard Lib "User" () As Integer
'Declare Function IsClipboardFormatAvailable Lib "User" (wFormat%) As Integer
'Declare Function GetPriorityClipboardFormat Lib "User" (lpPriorityList%,nCount%) As Integer
Declare Function SetFocus Lib "User" (hWnd%) As Integer
Declare Function GetFocus Lib "User" () As Integer
Declare Function GetActiveWindow Lib "User" () As Integer
'Declare Function GetKeyState Lib "User" (nVirtKey%) As Integer
'Declare Function GetAsyncKeyState Lib "User" (vKey%) As Integer
'Declare Sub GetKeyboardState Lib "User" (LpKeyState&)
'Declare Sub SetKeyboardState Lib "User" (lpKeyState&)
'Declare Function EnableHardwareInput Lib "User" (bEnableInput%) As Integer
'Declare Function GetInputState Lib "User" () As Integer
'Declare Function GetCapture Lib "User" () As Integer
'Declare Function SetCapture Lib "User" (hWnd%) As Integer
'Declare Sub ReleaseCapture Lib "User" ()
''  Windows Functions
'Declare Function KillTimer Lib "User" (hWnd%,nIDEvent%) As Integer
'Declare Function EnableWindow Lib "User" (hWnd%,aBOOL%) As Integer
Declare Function IsWindowEnabled Lib "User" (hWnd%) As Integer
'Declare Function LoadAccelerators Lib "User" (hInstance%,lpTableName$) As Integer
'Declare Function TranslateAccelerator Lib "User" (hWnd%,hAccTable%,lpMsg&) As Integer
Declare Function GetSystemMetrics Lib "User" (nIndex%) As Integer
'Declare Function LoadMenu Lib "User" (hInstance%,lpString$) As Integer
'Declare Function LoadMenuIndirect Lib "User" (lpMenuTemplate&) As Integer
'Declare Function GetMenu Lib "User" (hWnd%) As Integer
'Declare Function SetMenu Lib "User" (hWnd%,hMenu%) As Integer
'Declare Function ChangeMenu Lib "User" (hMenu%,wID%,lpszNew$,wIDNew%,wChange%) As Integer
'Declare Function HiliteMenuItem Lib "User" (hWnd%,hMenu%,wIDHiliteItem%,wHilite%) As Integer
'Declare Function GetMenuString Lib "User" (hMenu%,wIDItem%,lpString$,nMaxCount%,wFlag%) As Integer
'Declare Function GetMenuState Lib "User" (hMenu%,wId%,wFlags%) As Integer
'Declare Sub DrawMenuBar Lib "User" (hWnd%)
Declare Function GetSystemMenu Lib "User" (hWnd%,bRevert%) As Integer
'Declare Function CreateMenu Lib "User" () As Integer
'Declare Function CreatePopupMenu Lib "User" () As Integer
'Declare Function DestroyMenu Lib "User" (hMenu%) As Integer
'Declare Function CheckMenuItem Lib "User" (hMenu%,wIDCheckItem%,wCheck%) As Integer
'Declare Function EnableMenuItem Lib "User" (hMenu%,wIDEnableItem%,wEnable%) As Integer
'Declare Function GetSubMenu Lib "User" (hMenu%,nPos%) As Integer
'Declare Function GetMenuItemID Lib "User" (hMenu%,nPos%) As Integer
'Declare Function GetMenuItemCount Lib "User" (hMenu%) As Integer
'Declare Function InsertMenu Lib "User" (hMenu%,nPosition%,wFlags%,wIDNewItem%,lpNewItem&) As Integer
'Declare Function AppendMenu Lib "User" (hMenu%,wFlags%,wIDNewItem%,lpNewItem&) As Integer
'Declare Function ModifyMenu Lib "User" (hMenu%,nPosition%,wFlags%,wIDNewItem%,lpString&) As Integer
'Declare Function RemoveMenu Lib "User" (hMenu%,nPosition%,wFlags%) As Integer
'Declare Function DeleteMenu Lib "User" (hMenu%,nPosition%,wFlags%) As Integer
'Declare Function SetMenuItemBitmaps Lib "User" (hMenu%,nPosition%,wFlags%,hBitmapUnchecked%,hBitmapChecked%) As Integer
'Declare Function GetMenuCheckMarkDimensions Lib "User" () As Long
'Declare Function TrackPopupMenu Lib "User" (hMenu%,wFlags%,x%,y%,nReserved%,hWnd%,lpReserved&) As Integer
'Declare Sub UpdateWindow Lib "User" (hWnd%)
Declare Function SetActiveWindow Lib "User" (hWnd%) As Integer
'
