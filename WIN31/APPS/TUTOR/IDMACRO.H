/*lint -e755 */

// macros for calling Windows API. Unlike the original macros in windows.h,
// these macros assume a variable hwndDlg, and take an ID value rather then
// an hwnd.

// *************************** List Box macros ******************************

#define idListBox_Enable(id, fEnable) EnableWindow(GetDlgItem(hwndDlg, (id)), (fEnable))

#define idListBox_GetCount(id) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETCOUNT, 0, 0L))
#define idListBox_ResetContent(id) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), LB_RESETCONTENT, 0, 0L))

#define idListBox_AddString(id, lpsz) ((int)SendDlgItemMessage(hwndDlg, (id), LB_ADDSTRING, 0, (LPARAM)(LPCSTR)(lpsz)))
#define idListBox_InsertString(id, lpsz, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpsz)))

#define idListBox_AddItemData(id, data) ((int)SendDlgItemMessage(hwndDlg, (id), LB_ADDSTRING, 0, (LPARAM)(data)))
#define idListBox_InsertItemData(id, lpsz, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(data)))

#define idListBox_DeleteString(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_DELETESTRING, (WPARAM)(int)(index), 0L))

#define idListBox_GetTextLen(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETTEXTLEN, (WPARAM)(int)(index), 0L))
#define idListBox_GetText(id, index, lpszBuffer) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETTEXT, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpszBuffer)))

#define idListBox_GetItemData(id, index) ((LRESULT)SendDlgItemMessage(hwndDlg, (id), LB_GETITEMDATA, (WPARAM)(int)(index), 0L))
#define idListBox_SetItemData(id, index, data) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SETITEMDATA, (WPARAM)(int)(index), (LPARAM)(data)))

#define idListBox_FindString(id, indexStart, lpszFind) ((int)SendDlgItemMessage(hwndDlg, (id), LB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define idListBox_FindItemData(id, indexStart, data) ((int)SendDlgItemMessage(hwndDlg, (id), LB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define idListBox_SetSel(id, fSelect, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SETSEL, (WPARAM)(BOOL)(fSelect), MAKELPARAM((index), 0)))
#define idListBox_SelItemRange(id, fSelect, first, last) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SELITEMRANGE, (WPARAM)(BOOL)(fSelect), MAKELPARAM((first), (last))))

#define idListBox_GetCurSel(id) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETCURSEL, 0, 0L))
#define idListBox_SetCurSel(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SETCURSEL, (WPARAM)(int)(index), 0L))

#define idListBox_SelectString(id, indexStart, lpszFind) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define idListBox_SelectItemData(id, indexStart, data) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define idListBox_GetSel(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETSEL, (WPARAM)(int)(index), 0L))
#define idListBox_GetSelCount(id) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETSELCOUNT, 0, 0L))
#define idListBox_GetTopIndex(id) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETTOPINDEX, 0, 0L))
#define idListBox_GetSelItems(id, cItems, lpItems) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETSELITEMS, (WPARAM)(int)(cItems), (LPARAM)(int FAR*)(lpItems)))

#define idListBox_SetTopIndex(id, indexTop) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SETTOPINDEX, (WPARAM)(int)(indexTop), 0L))

#define idListBox_SetColumnWidth(id, cxColumn) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), LB_SETCOLUMNWIDTH, (WPARAM)(int)(cxColumn), 0L))
#define idListBox_GetHorizontalExtent(id) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETHORIZONTALEXTENT, 0, 0L))
#define idListBox_SetHorizontalExtent(id, cxExtent) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), LB_SETHORIZONTALEXTENT, (WPARAM)(int)(cxExtent), 0L))

#define idListBox_SetTabStops(id, cTabs, lpTabs) ((BOOL)(DWORD)SendDlgItemMessage(hwndDlg, (id), LB_SETTABSTOPS, (WPARAM)(int)(cTabs), (LPARAM)(int FAR*)(lpTabs)))

#define idListBox_GetItemRect(id, index, lprc) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETITEMRECT, (WPARAM)(int)(index), (LPARAM)(RECT FAR*)(lprc)))

#define idListBox_SetCaretIndex(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SETCARETINDEX, (WPARAM)(int)(index), 0L))
#define idListBox_GetCaretIndex(id) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETCARETINDEX, 0, 0L))

#define idListBox_SetItemHeight(id, index, cy) ((int)SendDlgItemMessage(hwndDlg, (id), LB_SETITEMHEIGHT, (WPARAM)(int)(index), MAKELPARAM((cy), 0)))
#define idListBox_GetItemHeight(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), LB_GETITEMHEIGHT, (WPARAM)(int)(index), 0L))

#define idListBox_Dir(id, attrs, lpszFileSpec) ((int)SendDlgItemMessage(hwndDlg, (id), LB_DIR, (WPARAM)(UINT)(attrs), (LPARAM)(LPCSTR)(lpszFileSpec)))

// *************************** Combination Box macros **********************

#define idComboBox_Enable(id, fEnable) EnableWindow(GetDlgItem(hwndDlg, (id)), (fEnable))

#define idComboBox_GetText(id, lpch, cchMax) GetWindowText(GetDlgItem(hwndDlg, (id)), (lpch), (cchMax))
#define idComboBox_GetTextLength(id) GetWindowTextLength(GetDlgItem(hwndDlg, (id)))
#define idComboBox_SetText(id, lpsz) SetWindowText(GetDlgItem(hwndDlg, (id)), (lpsz))

#define idComboBox_LimitText(id, cchLimit) ((int)SendDlgItemMessage(hwndDlg, (id), CB_LIMITTEXT, (WPARAM)(int)(cchLimit)))

#define idComboBox_GetEditSel(id) ((DWORD)SendDlgItemMessage(hwndDlg, (id), CB_GETEDITSEL, 0, 0L))
#define idComboBox_SetEditSel(id, ichStart, ichEnd) ((int)SendDlgItemMessage(hwndDlg, (id), CB_SETEDITSEL, 0, MAKELPARAM((ichStart), (ichEnd))))

#define idComboBox_GetCount(id) ((int)SendDlgItemMessage(hwndDlg, (id), CB_GETCOUNT, 0, 0L))
#define idComboBox_ResetContent(id) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), CB_RESETCONTENT, 0, 0L))

#define idComboBox_AddString(id, lpsz) ((int)SendDlgItemMessage(hwndDlg, (id), CB_ADDSTRING, 0, (LPARAM)(LPCSTR)(lpsz)))
#define idComboBox_InsertString(id, index, lpsz) ((int)SendDlgItemMessage(hwndDlg, (id), CB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpsz)))

#define idComboBox_AddItemData(id, data) ((int)SendDlgItemMessage(hwndDlg, (id), CB_ADDSTRING, 0, (LPARAM)(data)))
#define idComboBox_InsertItemData(id, index, data) ((int)SendDlgItemMessage(hwndDlg, (id), CB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(data)))

#define idComboBox_DeleteString(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), CB_DELETESTRING, (WPARAM)(int)(index), 0L))

#define idComboBox_GetLBTextLen(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), CB_GETLBTEXTLEN, (WPARAM)(int)(index), 0L))
#define idComboBox_GetLBText(id, index, lpszBuffer) ((int)SendDlgItemMessage(hwndDlg, (id), CB_GETLBTEXT, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpszBuffer)))

#define idComboBox_GetItemData(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), CB_GETITEMDATA, (WPARAM)(int)(index), 0L))
#define idComboBox_SetItemData(id, index, data) ((int)SendDlgItemMessage(hwndDlg, (id), CB_SETITEMDATA, (WPARAM)(int)(index), (LPARAM)(data)))

#define idComboBox_FindString(id, indexStart, lpszFind) ((int)SendDlgItemMessage(hwndDlg, (id), CB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define idComboBox_FindItemData(id, indexStart, data) ((int)SendDlgItemMessage(hwndDlg, (id), CB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define idComboBox_GetCurSel(id) ((int)SendDlgItemMessage(hwndDlg, (id), CB_GETCURSEL, 0, 0L))
#define idComboBox_SetCurSel(id, index) ((int)SendDlgItemMessage(hwndDlg, (id), CB_SETCURSEL, (WPARAM)(int)(index), 0L))

#define idComboBox_SelectString(id, indexStart, lpszSelect) ((int)SendDlgItemMessage(hwndDlg, (id), CB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszSelect)))
#define idComboBox_SelectItemData(id, indexStart, data) ((int)SendDlgItemMessage(hwndDlg, (id), CB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define idComboBox_Dir(id, attrs, lpszFileSpec) ((int)SendDlgItemMessage(hwndDlg, (id), CB_DIR, (WPARAM)(UINT)(attrs), (LPARAM)(LPCSTR)(lpszFileSpec)))

#define idComboBox_ShowDropdown(id, fShow) ((int)SendDlgItemMessage(hwndDlg, (id), CB_SHOWDROPDOWN, (WPARAM)(BOOL)(fShow), 0L))

#define idComboBox_GetDroppedState(id) ((BOOL)(DWORD)SendDlgItemMessage(hwndDlg, (id), CB_GETDROPPEDSTATE, 0, 0L))
#define idComboBox_GetDroppedControlRc(id, lprc) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), CB_GETDROPPEDCONTROLRECT, 0, (LPARAM)(RECT FAR*)(lprc)))

#define idComboBox_GetItemHeight(id) ((int)SendDlgItemMessage(hwndDlg, (id), CB_GETITEMHEIGHT, 0, 0L))
#define idComboBox_SetItemHeight(id, cyItem) ((int)SendDlgItemMessage(hwndDlg, (id), CB_SETITEMHEIGHT, (WPARAM)(int)(index), 0L))

#define idComboBox_GetExtendedUI(id) ((UINT)(DWORD)SendDlgItemMessage(hwndDlg, (id), CB_GETEXTENDEDUI, 0, 0L))
#define idComboBox_SetExtendedUI(id, flags) ((int)SendDlgItemMessage(hwndDlg, (id), CB_SETEXTENDEDUI, (WPARAM)(UINT)(flags), 0L))

// *************************** Static control macros ******************************

#define idStatic_Enable(id, fEnable) EnableWindow(GetDlgItem(hwndDlg, (id)), (fEnable))

#define idStatic_GetText(id, lpch, cchMax) GetWindowText(GetDlgItem(hwndDlg, (id)), (lpch), (cchMax))
#define idStatic_GetTextLength(id) GetWindowTextLength(GetDlgItem(hwndDlg, (id)))
#define idStatic_SetText(id, lpsz) SetWindowText(GetDlgItem(hwndDlg, (id)), (lpsz))

#define idStatic_SetIcon(id, hIcon) ((HICON)(DWORD)SendDlgItemMessage(hwndDlg, (id), STM_SETICON, (WPARAM)(HICON)(hIcon), 0L))
#define idStatic_GetIcon(id, hIcon) ((HICON)(DWORD)SendDlgItemMessage(hwndDlg, (id), STM_GETICON, 0, 0L))

// *************************** Button control macros ******************************

#define idButton_Enable(id, fEnable) EnableWindow(GetDlgItem(hwndDlg, (id)), (fEnable))

#define idButton_GetText(id, lpch, cchMax) GetWindowText(GetDlgItem(hwndDlg, (id)), (lpch), (cchMax))
#define idButton_GetTextLength(id) GetWindowTextLength(GetDlgItem(hwndDlg, (id)))
#define idButton_SetText(id, lpsz) SetWindowText(GetDlgItem(hwndDlg, (id)), (lpsz))

#define idButton_GetCheck(id) ((int)SendDlgItemMessage(hwndDlg, (id), BM_GETCHECK, 0, 0L))
#define idButton_SetCheck(id, check) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), BM_SETCHECK, (WPARAM)(int)(check), 0L))

#define idButton_GetState(id) ((int)SendDlgItemMessage(hwndDlg, (id), BM_GETSTATE, 0, 0L))
#define idButton_SetState(id, state) ((UINT)(DWORD)SendDlgItemMessage(hwndDlg, (id), BM_SETSTATE, (WPARAM)(int)(state), 0L))

#define idButton_SetStyle(id, style, fRedraw) ((UINT)SendDlgItemMessage(hwndDlg, (id), BM_SETSTYLE, (WPARAM)LOWORD(style), MAKELPARAM(((fRedraw) ? TRUE : FALSE), 0)))

// *************************** Edit control macros ******************************

#define idEdit_Enable(id, fEnable) EnableWindow(GetDlgItem(hwndDlg, (id)), (fEnable))

#define idEdit_GetText(id, lpch, cchMax) GetWindowText(GetDlgItem(hwndDlg, (id)), (lpch), (cchMax))
#define idEdit_GetTextLength(id) GetWindowTextLength(GetDlgItem(hwndDlg, (id)))
#define idEdit_SetText(id, lpsz) SetWindowText(GetDlgItem(hwndDlg, (id)), (lpsz))

#define idEdit_LimitText(id, cchMax) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_LIMITTEXT, (WPARAM)(cchMax), 0L))

#define idEdit_GetLineCount(id) ((int)SendDlgItemMessage(hwndDlg, (id), EM_GETLINECOUNT, 0, 0L))
#define idEdit_GetLine(id, line, lpch, cchMax) ((*((LPINT)(lpch)) = (cchMax)), ((int)SendDlgItemMessage(hwndDlg, (id), EM_GETLINE, (WPARAM)(int)(line), (LPARAM)(LPSTR)(lpch))))

#define idEdit_GetRect(id, lprc) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_GETRECT, 0, (LPARAM)(RECT FAR*)(lprc)))
#define idEdit_SetRect(id, lprc) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_SETRECT, 0, (LPARAM)(const RECT FAR*)(lprc)))
#define idEdit_SetRectNoPaint(id, lprc) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_SETRECTNP, 0, (LPARAM)(const RECT FAR*)(lprc)))

#define idEdit_GetSel(id) ((DWORD)SendDlgItemMessage(hwndDlg, (id), EM_GETSEL, 0, 0L))
#define idEdit_SetSel(id, ichStart, ichEnd) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_SETSEL, 0, MAKELPARAM((ichStart), (ichEnd))))
#define idEdit_ReplaceSel(id, lpszReplace) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_REPLACESEL, 0, (LPARAM)(LPCSTR)(lpszReplace)))

#define idEdit_GetModify(id) ((BOOL)SendDlgItemMessage(hwndDlg, (id), EM_GETMODIFY, 0, 0L))
#define idEdit_SetModify(id, fModified) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_SETMODIFY, (WPARAM)(UINT)(fModified), 0L))

#define idEdit_LineFromChar(id, ich) ((int)SendDlgItemMessage(hwndDlg, (id), EM_LINEFROMCHAR, (WPARAM)(int)(ich), 0L))
#define idEdit_LineIndex(id, line) ((int)SendDlgItemMessage(hwndDlg, (id), EM_LINEINDEX, (WPARAM)(int)(line), 0L))
#define idEdit_LineLength(id, line) ((int)SendDlgItemMessage(hwndDlg, (id), EM_LINELENGTH, (WPARAM)(int)(line), 0L))

#define idEdit_Scroll(id, dv, dh) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_LINESCROLL, 0, MAKELPARAM((dv), (dh))))

#define idEdit_CanUndo(id) ((BOOL)SendDlgItemMessage(hwndDlg, (id), EM_CANUNDO, 0, 0L))
#define idEdit_Undo(id) ((BOOL)SendDlgItemMessage(hwndDlg, (id), EM_UNDO, 0, 0L))
#define idEdit_EmptyUndoBuffer(id) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_EMPTYUNDOBUFFER, 0, 0L))

#define idEdit_SetPasswordChar(id, ch) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_SETPASSWORDCHAR, (WPARAM)(UINT)(ch), 0L))
#define idEdit_SetTabStops(id, cTabs, lpTabs) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_SETTABSTOPS, (WPARAM)(int)(cTabs), (LPARAM)(const int FAR*)(lpTabs)))
#define idEdit_SetWordBreak(id, lpfnWordBreak)((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_SETWORDBREAK, 0, (LPARAM)(EDITWORDBREAKPROC)(lpfnWordBreak)))

#define idEdit_FmtLines(id, fAddEOL) ((BOOL)SendDlgItemMessage(hwndDlg, (id), EM_FMTLINES, (WPARAM)(BOOL)(fAddEOL), 0L))

#define idEdit_GetHandle(id) ((HLOCAL)SendDlgItemMessage(hwndDlg, (id), EM_GETHANDLE, 0, 0L))
#define idEdit_SetHandle(id, h) ((void)(UINT)SendDlgItemMessage(hwndDlg, (id), EM_SETHANDLE, (UINT)(HLOCAL)(h), 0L))

#define idEdit_GetFirstVisible(id) ((int)SendDlgItemMessage(hwndDlg, (id), EM_GETFIRSTVISIBLE, 0, 0L))

// *************************** Scroll Bar macros ******************************

#define idScrollBar_Enable(id, flags) EnableScrollBar(GetDlgItem(hwndDlg, (id))), SB_CTL, (flags))

#define idScrollBar_Show(id, fShow) ShowWindow(GetDlgItem(hwndDlg, (id)), (fShow) ? SW_SHOWNORMAL : SW_HIDE)

#define idScrollBar_SetPos(id, pos, fRedraw) SetScrollPos(GetDlgItem(hwndDlg, (id)), SB_CTL, (pos), (fRedraw))
#define idScrollBar_GetPos(id) GetScrollPos(GetDlgItem(hwndDlg, (id)), SB_CTL)

#define idScrollBar_SetRange(id, posMin, posMax, fRedraw) SetScrollRange(GetDlgItem(hwndDlg, (id)), SB_CTL, (posMin), (posMax), (fRedraw))
#define idScrollBar_GetRange(id, lpposMin, lpposMax) GetScrollRange(GetDlgItem(hwndDlg, (id)), SB_CTL, (lpposMin), (lpposMax))

/*lint +e755 */
