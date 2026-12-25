#include <windows.h>
#include <mmsystem.h>
#include "speaker.h"

extern HANDLE ghInstance;
extern int leave_interrupts_enabled;

SZCODE      szFixedFormat[]   = "%d.%02d";
SZCODE      szSystemDefault[] = "SystemDefault";
SZCODE      szSounds[]        = "Sounds";
SZCODE      szNull[]          = "";

BOOL FAR PASCAL _loadds
WaveAdjWndProc(HWND hDlg, WORD message, WORD wParam, LONG lParam)
{
    HANDLE hScroll;
    char   ach[128];
    int    i;
    BOOL fTranslated;

    int speed;
    int volume;

    static HANDLE hWaveTest;
    static int old_speed;
    static int old_volume;
    static int old_max_seconds;
    static BOOL old_leave_interrupts_enabled;

    switch (message) {
        case WM_COMMAND:
            switch (wParam) {
                case IDCANCEL:
                    SetCPUSpeed(old_speed);
                    SetMultiplier(old_volume);
                    set_max_seconds(old_max_seconds);
                    leave_interrupts_enabled = old_leave_interrupts_enabled;

                    // fall through

                case IDOK:
                    if (hWaveTest)
                        DiscardWaveFile(hWaveTest);

                    if (wParam == IDOK) {
                        i = GetDlgItemInt(hDlg, ID_MAX_SECONDS, (BOOL FAR *) &fTranslated, FALSE);
                        if (fTranslated && (i != 0)) {
                            set_max_seconds(i);
                        } else {
                            MessageBeep(0);
                            SetFocus(GetDlgItem(hDlg, ID_MAX_SECONDS));
                            return TRUE;
                        }
                        write_system_ini();
                    }

                    EndDialog( hDlg, wParam == IDOK);
                    return TRUE;

                case ID_RESET:
                    CheckDlgButton(hDlg, ID_INTERRUPTS, leave_interrupts_enabled = FALSE);
                    SetCPUSpeed(get_cpu_speed());
                    SetMultiplier(DEFAULT_MULTIPLIER);
                    set_max_seconds(DEFAULT_MAX_SECONDS);
                    goto init_dialog;
                    break;

                case ID_TEST:
                    PlayWaveFile(hWaveTest);
                    break;

                case ID_INTERRUPTS:
                    leave_interrupts_enabled = !IsDlgButtonChecked(hDlg, wParam);
                    CheckDlgButton(hDlg, ID_INTERRUPTS, leave_interrupts_enabled);
                    break;
            }
            return TRUE;

        case WM_HSCROLL:
            hScroll = HIWORD(lParam);
            if (hScroll == GetDlgItem(hDlg, ID_SPEED_SCROLL)) {
                i = GetScrollPos(hScroll, SB_CTL);

                switch (wParam) {
                    case SB_PAGEDOWN:
                        i += MAXSPEED / 10;
                        i = min(MAXSPEED, i);
                        break;
                    case SB_LINEDOWN:
                        i = min(MAXSPEED, i+1);
                        break;
                    case SB_PAGEUP:
                        i -= MAXSPEED / 10;
                        i = max(MINSPEED, i);
                        break;
                    case SB_LINEUP:
                        i = max(MINSPEED, i-1);
                        break;
                    case SB_LEFT:
                        i = MINSPEED;
                        break;
                    case SB_RIGHT:
                        i = MAXSPEED;
                        break;
                    case SB_THUMBPOSITION:
                    case SB_THUMBTRACK:
                        i = LOWORD(lParam);
                        break;
                    }

                SetScrollPos(hScroll, SB_CTL, i, TRUE);
                SetDlgItemInt(hDlg, ID_SPEED_VALUE, i, TRUE);

                speed = MAXSPEED - (i-MINSPEED);
                SetCPUSpeed(speed);

            } else if (HIWORD(lParam) == GetDlgItem(hDlg, ID_VOLUME_SCROLL)) {
                volume = GetMultiplier();

                switch (wParam) {
                    case SB_PAGEDOWN:
                        volume += 100 - 10;
                    case SB_LINEDOWN:
                        volume = min(MAXVOLUME, volume+10);
                        break;
                    case SB_PAGEUP:
                        volume -= 100-10;
                    case SB_LINEUP:
                        volume = max(MINVOLUME, volume-10);
                        break;
                    case SB_LEFT:
                        volume = MINVOLUME;
                        break;
                    case SB_RIGHT:
                        volume = MAXVOLUME;
                        break;
                    case SB_THUMBPOSITION:
                    case SB_THUMBTRACK:
                        volume = LOWORD(lParam);
                        break;
                }
                wsprintf(ach, szFixedFormat, volume/100, volume%100);
                SetDlgItemText(hDlg, ID_VOLUME_VALUE, ach);
                SetScrollPos(hScroll, SB_CTL, volume, TRUE);
                SetMultiplier(volume);
            }
            return TRUE;

        case WM_INITDIALOG:
            //
            //  load the "SystemDefault"
            //
            //  !!! what do we do if we can't load it
            //
            GetProfileString(szSounds,szSystemDefault,szNull,ach,sizeof(ach));

            for (i=0; ach[i]; i++)
                if (ach[i] == ' ' || ach[i] == ',')
                    ach[i] = 0;

            hWaveTest = LoadWaveFile(ach);

            if (!hWaveTest)
            {
                // can't load the test file, just disable the button
                // mabey put up a message box....
                // mabey play a default resource.

                EnableWindow(GetDlgItem(hDlg, ID_TEST), FALSE);
            }
#if 0
            hBogus = LoadResource(ghInstance, FindResource(ghInstance, MAKEINTRESOURCE(1), "RIFF"));
            if (hBogus) {
                PlayWaveResource(hBogus);
                FreeResource(hBogus);
            }
#endif

init_dialog:
            old_speed  = speed  = GetCPUSpeed();
            old_volume = volume = GetMultiplier();
            old_max_seconds = max_seconds;
            old_leave_interrupts_enabled = leave_interrupts_enabled;

            i = MAXSPEED - (speed-MINSPEED);
            SetDlgItemInt(hDlg, ID_SPEED_VALUE, i, TRUE);
            hScroll = GetDlgItem(hDlg, ID_SPEED_SCROLL);
            SetScrollRange(hScroll, SB_CTL, MINSPEED, MAXSPEED, TRUE);
            SetScrollPos(hScroll, SB_CTL, i, TRUE);

            wsprintf(ach, szFixedFormat, volume/100, volume%100);
            SetDlgItemText(hDlg, ID_VOLUME_VALUE, ach);
            hScroll = GetDlgItem(hDlg, ID_VOLUME_SCROLL);
            SetScrollRange(hScroll, SB_CTL, MINVOLUME, MAXVOLUME, TRUE);
            SetScrollPos(hScroll, SB_CTL, volume, TRUE);

            SetDlgItemInt(hDlg, ID_MAX_SECONDS, max_seconds, TRUE);

            CheckDlgButton(hDlg, ID_INTERRUPTS, leave_interrupts_enabled);
            return TRUE;
    }

    return FALSE;
}
