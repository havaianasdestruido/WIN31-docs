/*lint -e755 */

// macros for calling Windows API using an hwnd value. Use idmacro.h if
// dialog id values are available

// *************************** List Box macros ******************************

#define wndListBox_Enable(hwnd, fEnable) EnableWindow((hwnd), (fEnable))

#define wndListBox_GetCount(hwnd) ((int)(DWORD)SendMessage((hwnd), LB_GETCOUNT, 0, 0L))
#define wndListBox_ResetContent(hwnd) ((VOID)(UINT)SendMessage((hwnd), LB_RESETCONTENT, 0, 0L))

#define wndListBox_AddString(hwnd, lpsz) ((int)(DWORD)SendMessage((hwnd), LB_ADDSTRING, 0, (LPARAM)(LPCSTR)(lpsz)))
#define wndListBox_InsertString(hwnd, lpsz, index) ((int)(DWORD)SendMessage((hwnd), LB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpsz)))

#define wndListBox_AddItemData(hwnd, data) ((int)(DWORD)SendMessage((hwnd), LB_ADDSTRING, 0, (LPARAM)(data)))
#define wndListBox_InsertItemData(hwnd, lpsz, index) ((int)(DWORD)SendMessage((hwnd), LB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(data)))

#define wndListBox_DeleteString(hwnd, index) ((int)(DWORD)SendMessage((hwnd), LB_DELETESTRING, (WPARAM)(int)(index), 0L))

#define wndListBox_GetTextLen(hwnd, index) ((int)(DWORD)SendMessage((hwnd), LB_GETTEXTLEN, (WPARAM)(int)(index), 0L))
#define wndListBox_GetText(hwnd, index, lpszBuffer) ((int)(DWORD)SendMessage((hwnd), LB_GETTEXT, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpszBuffer)))

#define wndListBox_GetItemData(hwnd, index) ((LRESULT)(DWORD)SendMessage((hwnd), LB_GETITEMDATA, (WPARAM)(int)(index), 0L))
#define wndListBox_SetItemData(hwnd, index, data) ((int)(DWORD)SendMessage((hwnd), LB_SETITEMDATA, (WPARAM)(int)(index), (LPARAM)(data)))

#define wndListBox_FindString(hwnd, indexStart, lpszFind) ((int)(DWORD)SendMessage((hwnd), LB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define wndListBox_FindItemData(hwnd, indexStart, data) ((int)(DWORD)SendMessage((hwnd), LB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define wndListBox_SetSel(hwnd, fSelect, index) ((int)(DWORD)SendMessage((hwnd), LB_SETSEL, (WPARAM)(BOOL)(fSelect), MAKELPARAM((index), 0)))
#define wndListBox_SelItemRange(hwnd, fSelect, first, last) ((int)(DWORD)SendMessage((hwnd), LB_SELITEMRANGE, (WPARAM)(BOOL)(fSelect), MAKELPARAM((first), (last))))

#define wndListBox_GetCurSel(hwnd) ((int)(DWORD)SendMessage((hwnd), LB_GETCURSEL, 0, 0L))
#define wndListBox_SetCurSel(hwnd, index) ((int)(DWORD)SendMessage((hwnd), LB_SETCURSEL, (WPARAM)(int)(index), 0L))

#define wndListBox_SelectString(hwnd, indexStart, lpszFind) ((int)(DWORD)SendMessage((hwnd), LB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define wndListBox_SelectItemData(hwnd, indexStart, data) ((int)(DWORD)SendMessage((hwnd), LB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define wndListBox_GetSel(hwnd, index) ((int)(DWORD)SendMessage((hwnd), LB_GETSEL, (WPARAM)(int)(index), 0L))
#define wndListBox_GetSelCount(hwnd) ((int)(DWORD)SendMessage((hwnd), LB_GETSELCOUNT, 0, 0L))
#define wndListBox_GetTopIndex(hwnd) ((int)(DWORD)SendMessage((hwnd), LB_GETTOPINDEX, 0, 0L))
#define wndListBox_GetSelItems(hwnd, cItems, lpIndices) ((int)(DWORD)SendMessage((hwnd), LB_GETSELITEMS, (WPARAM)(int)(cItems), (LPARAM)(int FAR*)(lpItems)))

#define wndListBox_SetTopIndex(hwnd, indexTop) ((int)(DWORD)SendMessage((hwnd), LB_SETTOPINDEX, (WPARAM)(int)(indexTop), 0L))

#define wndListBox_SetColumnWidth(hwnd, cxColumn) ((VOID)(UINT)SendMessage((hwnd), LB_SETCOLUMNWIDTH, (WPARAM)(int)(cxColumn), 0L))
#define wndListBox_GetHorizontalExtent(hwnd) ((int)(DWORD)SendMessage((hwnd), LB_GETHORIZONTALEXTENT, 0, 0L))
#define wndListBox_SetHorizontalExtent(hwnd, cxExtent) ((VOID)(UINT)SendMessage((hwnd), LB_SETHORIZONTALEXTENT, (WPARAM)(int)(cxExtent), 0L))

#define wndListBox_SetTabStops(hwnd, cTabs, lpTabs) ((BOOL)(DWORD)SendMessage((hwnd), LB_SETTABSTOPS, (WPARAM)(int)(cTabs), (LPARAM)(int FAR*)(lpTabs)))

#define wndListBox_GetItemRect(hwnd, index, lprc) ((int)(DWORD)SendMessage((hwnd), LB_GETITEMRECT, (WPARAM)(int)(index), (LPARAM)(RECT FAR*)(lprc)))

#define wndListBox_SetCaretIndex(hwnd, index) ((int)SendMessage((hwnd), LB_SETCARETINDEX, (WPARAM)(int)(index), 0L))
#define wndListBox_GetCaretIndex(hwnd) ((int)SendMessage((hwnd), LB_GETCARETINDEX, 0, 0L))

#define wndListBox_SetItemHeight(hwnd, index, cy) ((int)SendMessage((hwnd), LB_SETITEMHEIGHT, (WPARAM)(int)(index), MAKELPARAM((cy), 0)))
#define wndListBox_GetItemHeight(hwnd, index) ((int)SendMessage((hwnd), LB_GETITEMHEIGHT, (WPARAM)(int)(index), 0L))

#define wndListBox_Dir(hwnd, attrs, lpszFileSpec) ((int)(DWORD)SendMessage((hwnd), LB_DIR, (WPARAM)(UINT)(attrs), (LPARAM)(LPCSTR)(lpszFileSpec)))

// *************************** Combination Box macros **********************

#define wndComboBox_Enable(hwnd, fEnable) EnableWindow((hwnd), (fEnable))

#define wndComboBox_GetText(hwnd, lpch, cchMax) GetWindowText((hwnd), (lpch), (cchMax))
#define wndComboBox_GetTextLength(hwnd) GetWindowTextLength(hwnd)
#define wndComboBox_SetText(hwnd, lpsz) SetWindowText((hwnd), (lpsz))

#define wndComboBox_LimitText(hwnd, cchLimit) ((int)(DWORD)SendMessage((hwnd), CB_LIMITTEXT, (WPARAM)(int)(cchLimit)))

#define wndComboBox_GetEditSel(hwnd) ((DWORD)SendMessage((hwnd), CB_GETEDITSEL, 0, 0L))
#define wndComboBox_SetEditSel(hwnd, ichStart, ichEnd) ((int)(DWORD)SendMessage((hwnd), CB_SETEDITSEL, 0, MAKELPARAM((ichStart), (ichEnd))))

#define wndComboBox_GetCount(hwnd) ((int)(DWORD)SendMessage((hwnd), CB_GETCOUNT, 0, 0L))
#define wndComboBox_ResetContent(hwnd) ((VOID)(UINT)SendMessage((hwnd), CB_RESETCONTENT, 0, 0L))

#define wndComboBox_AddString(hwnd, lpsz) ((int)(DWORD)SendMessage((hwnd), CB_ADDSTRING, 0, (LPARAM)(LPCSTR)(lpsz)))
#define wndComboBox_InsertString(hwnd, index, lpsz) ((int)(DWORD)SendMessage((hwnd), CB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpsz)))

#define wndComboBox_AddItemData(hwnd, data) ((int)(DWORD)SendMessage((hwnd), CB_ADDSTRING, 0, (LPARAM)(data)))
#define wndComboBox_InsertItemData(hwnd, index, data) ((int)(DWORD)SendMessage((hwnd), CB_INSERTSTRING, (WPARAM)(int)(index), (LPARAM)(data)))

#define wndComboBox_DeleteString(hwnd, index) ((int)(DWORD)SendMessage((hwnd), CB_DELETESTRING, (WPARAM)(int)(index), 0L))

#define wndComboBox_GetLBTextLen(hwnd, index) ((int)(DWORD)SendMessage((hwnd), CB_GETLBTEXTLEN, (WPARAM)(int)(index), 0L))
#define wndComboBox_GetLBText(hwnd, index, lpszBuffer) ((int)(DWORD)SendMessage((hwnd), CB_GETLBTEXT, (WPARAM)(int)(index), (LPARAM)(LPCSTR)(lpszBuffer)))

#define wndComboBox_GetItemData(hwnd, index) ((int)(DWORD)SendMessage((hwnd), CB_GETITEMDATA, (WPARAM)(int)(index), 0L))
#define wndComboBox_SetItemData(hwnd, index, data) ((int)(DWORD)SendMessage((hwnd), CB_SETITEMDATA, (WPARAM)(int)(index), (LPARAM)(data)))

#define wndComboBox_FindString(hwnd, indexStart, lpszFind) ((int)(DWORD)SendMessage((hwnd), CB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszFind)))
#define wndComboBox_FindItemData(hwnd, indexStart, data) ((int)(DWORD)SendMessage((hwnd), CB_FINDSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define wndComboBox_GetCurSel(hwnd) ((int)(DWORD)SendMessage((hwnd), CB_GETCURSEL, 0, 0L))
#define wndComboBox_SetCurSel(hwnd, index) ((int)(DWORD)SendMessage((hwnd), CB_SETCURSEL, (WPARAM)(int)(index), 0L))

#define wndComboBox_SelectString(hwnd, indexStart, lpszSelect) ((int)(DWORD)SendMessage((hwnd), CB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(LPCSTR)(lpszSelect)))
#define wndComboBox_SelectItemData(hwnd, indexStart, data) ((int)(DWORD)SendMessage((hwnd), CB_SELECTSTRING, (WPARAM)(int)(indexStart), (LPARAM)(data)))

#define wndComboBox_Dir(hwnd, attrs, lpszFileSpec) ((int)(DWORD)SendMessage((hwnd), CB_DIR, (WPARAM)(UINT)(attrs), (LPARAM)(LPCSTR)(lpszFileSpec)))

#define wndComboBox_ShowDropdown(hwnd, fShow) ((int)(DWORD)SendMessage((hwnd), CB_SHOWDROPDOWN, (WPARAM)(BOOL)(fShow), 0L))

#define wndComboBox_GetDroppedState(hwnd) ((BOOL)(DWORD)SendMessage((hwnd), CB_GETDROPPEDSTATE, 0, 0L))
#define wndComboBox_GetDroppedControlRc(hwnd, lprc) ((VOID)(UINT)SendMessage((hwnd), CB_GETDROPPEDCONTROLRECT, 0, (LPARAM)(RECT FAR*)(lprc)))

#define wndComboBox_GetItemHeight(hwnd) ((int)(DWORD)SendMessage((hwnd), CB_GETITEMHEIGHT, 0, 0L))
#define wndComboBox_SetItemHeight(hwnd, cyItem) ((int)(DWORD)SendMessage((hwnd), CB_SETITEMHEIGHT, (WPARAM)(int)(index), 0L))

#define wndComboBox_GetExtendedUI(hwnd) ((UINT)(DWORD)SendMessage((hwnd), CB_GETEXTENDEDUI, 0, 0L))
#define wndComboBox_SetExtendedUI(hwnd, flags) ((int)(DWORD)SendMessage((hwnd), CB_SETEXTENDEDUI, (WPARAM)(UINT)(flags), 0L))

// *************************** Static control macros ******************************

#define wndStatic_Enable(hwnd, fEnable) EnableWindow((hwnd), (fEnable))

#define wndStatic_GetText(hwnd, lpch, cchMax) GetWindowText((hwnd), (lpch), (cchMax))
#define wndStatic_GetTextLength(hwnd) GetWindowTextLength(hwnd)
#define wndStatic_SetText(hwnd, lpsz) SetWindowText((hwnd), (lpsz))

#define wndStatic_SetIcon(hwnd, hIcon) ((HICON)(DWORD)SendMessage((hwnd), STM_SETICON, (WPARAM)(HICON)(hIcon), 0L))
#define wndStatic_GetIcon(hwnd, hIcon) ((HICON)(DWORD)SendMessage((hwnd), STM_GETICON, 0, 0L))

// *************************** Button control macros ******************************

#define wndButton_Enable(hwnd, fEnable) EnableWindow((hwnd), (fEnable))

#define wndButton_GetText(hwnd, lpch, cchMax) GetWindowText((hwnd), (lpch), (cchMax))
#define wndButton_GetTextLength(hwnd) GetWindowTextLength(hwnd)
#define wndButton_SetText(hwnd, lpsz) SetWindowText((hwnd), (lpsz))

#define wndButton_GetCheck(hwnd) ((int)(DWORD)SendMessage((hwnd), BM_GETCHECK, 0, 0L))
#define wndButton_SetCheck(hwnd, check) ((VOID)(UINT)SendMessage((hwnd), BM_SETCHECK, (WPARAM)(int)(check), 0L))

#define wndButton_GetState(hwnd) ((int)(DWORD)SendMessage((hwnd), BM_GETSTATE, 0, 0L))
#define wndButton_SetState(hwnd, state) ((UINT)(DWORD)SendMessage((hwnd), BM_SETSTATE, (WPARAM)(int)(state), 0L))

#define wndButton_SetStyle(hwnd, style, fRedraw) ((UINT)SendMessage((hwnd), BM_SETSTYLE, (WPARAM)LOWORD(style), MAKELPARAM(((fRedraw) ? TRUE : FALSE), 0)))

// *************************** Edit control macros ******************************

#define wndEdit_Enable(hwnd, fEnable) EnableWindow((hwnd), (fEnable))

#define wndEdit_GetText(hwnd, lpch, cchMax) GetWindowText((hwnd), (lpch), (cchMax))
#define wndEdit_GetTextLength(hwnd) GetWindowTextLength(hwnd)
#define wndEdit_SetText(hwnd, lpsz) SetWindowText((hwnd), (lpsz))

#define wndEdit_LimitText(hwnd, cchMax) ((VOID)(UINT)SendMessage((hwnd), EM_LIMITTEXT, (WPARAM)(cchMax), 0L))

#define wndEdit_GetLineCount(hwnd) ((int)SendMessage((hwnd), EM_GETLINECOUNT, 0, 0L))
#define wndEdit_GetLine(hwnd, line, lpch, cchMax) ((*((LPINT)(lpch)) = (cchMax)), ((int)SendMessage((hwnd), EM_GETLINE, (WPARAM)(int)(line), (LPARAM)(LPSTR)(lpch))))

#define wndEdit_GetRect(hwnd, lprc) ((VOID)(UINT)SendMessage((hwnd), EM_GETRECT, 0, (LPARAM)(RECT FAR*)(lprc)))
#define wndEdit_SetRect(hwnd, lprc) ((VOID)(UINT)SendMessage((hwnd), EM_SETRECT, 0, (LPARAM)(CONST RECT FAR*)(lprc)))
#define wndEdit_SetRectNoPaint(hwnd, lprc) ((VOID)(UINT)SendMessage((hwnd), EM_SETRECTNP, 0, (LPARAM)(CONST RECT FAR*)(lprc)))

#define wndEdit_GetSel(hwnd) ((DWORD)SendMessage((hwnd), EM_GETSEL, 0, 0L))
#define wndEdit_SetSel(hwnd, ichStart, ichEnd) ((VOID)(UINT)SendMessage((hwnd), EM_SETSEL, 0, MAKELPARAM((ichStart), (ichEnd))))
#define wndEdit_ReplaceSel(hwnd, lpszReplace) ((VOID)(UINT)SendMessage((hwnd), EM_REPLACESEL, 0, (LPARAM)(LPCSTR)(lpszReplace)))

#define wndEdit_GetModify(hwnd) ((BOOL)SendMessage((hwnd), EM_GETMODIFY, 0, 0L))
#define wndEdit_SetModify(hwnd, fModified) ((VOID)(UINT)SendMessage((hwnd), EM_SETMODIFY, (WPARAM)(UINT)(fModified), 0L))

#define wndEdit_LineFromChar(hwnd, ich) ((int)SendMessage((hwnd), EM_LINEFROMCHAR, (WPARAM)(int)(ich), 0L))
#define wndEdit_LineIndex(hwnd, line) ((int)SendMessage((hwnd), EM_LINEINDEX, (WPARAM)(int)(line), 0L))
#define wndEdit_LineLength(hwnd, line) ((int)SendMessage((hwnd), EM_LINELENGTH, (WPARAM)(int)(line), 0L))

#define wndEdit_Scroll(hwnd, dv, dh) ((VOID)(UINT)SendMessage((hwnd), EM_LINESCROLL, 0, MAKELPARAM((dv), (dh))))

#define wndEdit_CanUndo(hwnd) ((BOOL)SendMessage((hwnd), EM_CANUNDO, 0, 0L))
#define wndEdit_Undo(hwnd) ((BOOL)SendMessage((hwnd), EM_UNDO, 0, 0L))
#define wndEdit_EmptyUndoBuffer(hwnd) ((VOID)(UINT)SendMessage((hwnd), EM_EMPTYUNDOBUFFER, 0, 0L))

#define wndEdit_SetPasswordChar(hwnd, ch) ((VOID)(UINT)SendMessage((hwnd), EM_SETPASSWORDCHAR, (WPARAM)(UINT)(ch), 0L))
#define wndEdit_SetTabStops(hwnd, cTabs, lpTabs) ((VOID)(UINT)SendMessage((hwnd), EM_SETTABSTOPS, (WPARAM)(int)(cTabs), (LPARAM)(CONST int FAR*)(lpTabs)))
#define wndEdit_SetWordBreak(hwnd, lpfnWordBreak)((VOID)(UINT)SendMessage((hwnd), EM_SETWORDBREAK, 0, (LPARAM)(EDITWORDBREAKPROC)(lpfnWordBreak)))

#define wndEdit_FmtLines(hwnd, fAddEOL) ((BOOL)SendMessage((hwnd), EM_FMTLINES, (WPARAM)(BOOL)(fAddEOL), 0L))

#define wndEdit_GetHandle(hwnd) ((HLOCAL)SendMessage((hwnd), EM_GETHANDLE, 0, 0L))
#define wndEdit_SetHandle(hwnd, h) ((VOID)(UINT)SendMessage((hwnd), EM_SETHANDLE, (UINT)(HLOCAL)(h), 0L))

#define wndEdit_GetFirstVisible(hwnd) ((int)SendMessage((hwnd), EM_GETFIRSTVISIBLE, 0, 0L))

// *************************** Scroll Bar macros ******************************

#define wndScrollBar_Enable(hwnd, flags) EnableScrollBar((hwnd), SB_CTL, (flags))

#define wndScrollBar_Show(hwnd, fShow) ShowWindow((hwnd), (fShow) ? SW_SHOWNORMAL : SW_HIDE)

#define wndScrollBar_SetPos(hwnd, pos, fRedraw) SetScrollPos((hwnd), SB_CTL, (pos), (fRedraw))
#define wndScrollBar_GetPos(hwnd) GetScrollPos((hwnd), SB_CTL)

#define wndScrollBar_SetRange(hwnd, posMin, posMax, fRedraw) SetScrollRange((hwnd), SB_CTL, (posMin), (posMax), (fRedraw))
#define wndScrollBar_GetRange(hwnd, lpposMin, lpposMax) GetScrollRange((hwnd), SB_CTL, (lpposMin), (lpposMax))

/*lint +e755 */
