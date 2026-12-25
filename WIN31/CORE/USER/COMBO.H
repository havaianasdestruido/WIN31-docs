/*
 * combo.h - Include file for combo boxen.
 */
#include "combcom.h"

/*
 * This macro is used to isolate the combo box style bits.  Ie if it the combo
 * box is simple, atomic, dropdown, or a dropdown listbox.
 */
#define COMBOBOXSTYLE(style)   ((LOBYTE(style)) & 3)


/*
 * Note that I depend on the fact that these CBN_ defines are the same as
 * their listbox counterparts.  These defines are found in windows.h.
 * #define CBN_ERRSPACE	 (-1) 
 * #define CBN_SELCHANGE 1 
 * #define CBN_DBLCLK	 2
 */

/* Procedures for combo boxes. */
LRESULT NEAR PASCAL CBCommandHandler(register PCBOX, WORD, WPARAM, LPARAM);
LRESULT NEAR PASCAL CBMessageItemHandler(register PCBOX, register WORD, LPSTR);
int  FAR  PASCAL CBDir(register PCBOX, WORD, LPSTR);
void NEAR PASCAL CBPaintHandler(register PCBOX, HDC);

/* Initialization code */
LRESULT FAR  PASCAL CBNcCreateHandler(HWND, LPCREATESTRUCT);
LRESULT FAR  PASCAL CBCreateHandler(register PCBOX, HWND, LPCREATESTRUCT);
void NEAR PASCAL CBCalcControlRects(register PCBOX, LPRECT, LPRECT, LPRECT);

/* Destruction code */
void FAR  PASCAL CBNcDestroyHandler(HWND, register PCBOX, WPARAM, LPARAM);

/* Generic often used routines */
void FAR  PASCAL CBNotifyParent(register PCBOX, short);
void NEAR PASCAL CBUpdateListBoxWindow(register PCBOX, BOOL);


/* Helpers' */
void NEAR PASCAL CBInternalUpdateEditWindow(PCBOX, HDC);
void NEAR PASCAL CBCompleteEditWindow(PCBOX);
void NEAR PASCAL CBGetFocusHelper(register PCBOX);
void NEAR PASCAL CBKillFocusHelper(register PCBOX);
void NEAR PASCAL CBInvertStaticWindow(register PCBOX,BOOL,HDC);
void FAR  PASCAL CBSetFontHandler(register PCBOX, HANDLE, BOOL);
void FAR  PASCAL CBSizeHandler(register PCBOX);
LRESULT NEAR PASCAL CBGetTextHelper(PCBOX, int, LPSTR);
LRESULT FAR  PASCAL CBSetEditItemHeight(PCBOX, int);

#define IsComboVisible(pcbox) (!pcbox->fNoRedraw && IsVisible(pcbox->hwnd, TRUE))
