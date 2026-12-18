/****************************************************************************/
/* SftDate/DLL 2.0 - Date and Calendar Controls for C/C++                   */
/* Copyright (C) 2026  Softel vdm, Inc. All Rights Reserved.                */
/****************************************************************************/
/* SftDate/DLL 2.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftDate-DLL-2.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftDate-DLL-2.0-reference.txt - see AGENTS.md. */

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>

#include "SftDate.h"                    /* SftDate/DLL Header File */

#define SFTDARKMODE_IMPLEMENTATION
#include "SftDarkMode.h"                /* Dark mode support */

#include "resource.h"                   // application resources

#define WM_APP_LAYOUT   (WM_APP + 1)

HINSTANCE g_hInst;                      // App Instance Handle

static TCHAR g_szLastEvent[200];        // the last event logged, so repeated events are collapsed
static BOOL g_fLastEventDup;

/**********************************************************************/
/*                             Event Log                              */
/**********************************************************************/

static void AddEvent(HWND hwndDlg, LPCTSTR lpszTitle, LPCTSTR lpszData)
{
    HWND hwndList = GetDlgItem(hwndDlg, IDC_EVENTS);
    TCHAR szSuppressed[300];
    LVITEM item;
    int index;

    if (lstrcmp(g_szLastEvent, lpszTitle) == 0) {
        if (g_fLastEventDup)
            return;
        g_fLastEventDup = TRUE;
        wsprintf(szSuppressed, TEXT("Additional %s events ... now suppressed"), lpszTitle);
        lpszData = szSuppressed;
    } else {
        lstrcpyn(g_szLastEvent, lpszTitle, 200);
        g_fLastEventDup = FALSE;
    }

    memset(&item, 0, sizeof(item));
    item.mask = LVIF_TEXT;
    item.iItem = ListView_GetItemCount(hwndList);
    item.pszText = (LPTSTR) lpszTitle;
    index = ListView_InsertItem(hwndList, &item);
    ListView_SetItemText(hwndList, index, 1, (LPTSTR) lpszData);
    ListView_SetItemState(hwndList, -1, 0, LVIS_SELECTED);
    ListView_SetItemState(hwndList, index, LVIS_SELECTED, LVIS_SELECTED);
    ListView_EnsureVisible(hwndList, index, FALSE);
}

static void ClearEvents(HWND hwndDlg)
{
    ListView_DeleteAllItems(GetDlgItem(hwndDlg, IDC_EVENTS));
    g_szLastEvent[0] = 0;
    g_fLastEventDup = FALSE;
}

static LPCTSTR FormatDate(const SYSTEMTIME* lpDate, BOOL fValid, LPTSTR lpszText)
{
    if (fValid)
        wsprintf(lpszText, TEXT("%04d-%02d-%02d %02d:%02d"), lpDate->wYear, lpDate->wMonth, lpDate->wDay, lpDate->wHour, lpDate->wMinute);
    else
        lstrcpy(lpszText, TEXT("(none)"));
    return lpszText;
}

static int DayOfWeek(const SYSTEMTIME* lpDate)
{
    FILETIME ft;
    SYSTEMTIME st;
    SystemTimeToFileTime(lpDate, &ft);
    FileTimeToSystemTime(&ft, &st);
    return st.wDayOfWeek;
}

// Logs a notification with its data; DAYFORMATTING is left out, it is sent for every day shown.
static void LogNotification(HWND hwndDlg, LPNMHDR lpnmhdr)
{
    static LPCTSTR views[] = { TEXT("Month"), TEXT("Year"), TEXT("Decade"), TEXT("Century") };
    TCHAR szTitle[200], szData[400], szValue[100], szDate1[40], szDate2[40];
    LPCTSTR lpszControl, lpszCode;
    SYSTEMTIME st;

    szData[0] = 0;
    szValue[0] = 0;
    switch (lpnmhdr->idFrom) {
    case IDC_APPOINTMENT: lpszControl = TEXT("Appointment"); break;
    case IDC_DUEDATE: lpszControl = TEXT("DueDate"); break;
    default: lpszControl = TEXT("Calendar"); break;
    }

    switch (lpnmhdr->code) {
    case NM_SFTDATE_VALUECHANGED:
        lpszCode = TEXT("NM_SFTDATE_VALUECHANGED");
        if (lpnmhdr->idFrom == IDC_CALENDAR)
            FormatDate(&st, SftDate_GetValue(lpnmhdr->hwndFrom, &st), szValue);
        else
            GetWindowText(lpnmhdr->hwndFrom, szValue, 100);
        break;
    case NM_SFTDATE_RANGECHANGED:
        lpszCode = TEXT("NM_SFTDATE_RANGECHANGED");
        break;
    case NM_SFTDATE_VALUEVALIDATING: {
        LPSFTDATE_NMVALIDATING lpVal = (LPSFTDATE_NMVALIDATING) lpnmhdr;
        lpszCode = lpVal->fCancel ? TEXT("NM_SFTDATE_VALUEVALIDATING (canceled, a weekend)") : TEXT("NM_SFTDATE_VALUEVALIDATING");
        wsprintf(szData, TEXT("fHasValue=%d newValue=%s fHasRangeEnd=%d newRangeEnd=%s fCancel=%d"),
            lpVal->fHasValue, FormatDate(&lpVal->newValue, lpVal->fHasValue, szDate1),
            lpVal->fHasRangeEnd, FormatDate(&lpVal->newRangeEnd, lpVal->fHasRangeEnd, szDate2), lpVal->fCancel);
        break;
     }
    case NM_SFTDATE_TEXTPARSING: {
        LPSFTDATE_NMTEXTPARSING lpParse = (LPSFTDATE_NMTEXTPARSING) lpnmhdr;
        lpszCode = TEXT("NM_SFTDATE_TEXTPARSING");
        wsprintf(szData, TEXT("lpszText=%.80s fHasCurrent=%d current=%s fHandled=%d fHasValue=%d value=%s"),
            lpParse->lpszText, lpParse->fHasCurrent, FormatDate(&lpParse->current, lpParse->fHasCurrent, szDate1),
            lpParse->fHandled, lpParse->fHasValue, FormatDate(&lpParse->value, lpParse->fHasValue, szDate2));
        break;
     }
    case NM_SFTDATE_DROPDOWNOPENING:
        lpszCode = TEXT("NM_SFTDATE_DROPDOWNOPENING");
        wsprintf(szData, TEXT("fCancel=%d"), ((LPSFTDATE_NMCANCEL) lpnmhdr)->fCancel);
        break;
    case NM_SFTDATE_DROPDOWNOPENED:
        lpszCode = TEXT("NM_SFTDATE_DROPDOWNOPENED");
        break;
    case NM_SFTDATE_DROPDOWNCLOSED:
        lpszCode = TEXT("NM_SFTDATE_DROPDOWNCLOSED");
        break;
    case NM_SFTDATE_DATEACTIVATED:
        lpszCode = TEXT("NM_SFTDATE_DATEACTIVATED");
        wsprintf(szData, TEXT("date=%s"), FormatDate(&((LPSFTDATE_NMDATE) lpnmhdr)->date, TRUE, szDate1));
        break;
    case NM_SFTDATE_VIEWCHANGED: {
        int view = SftDate_GetView(lpnmhdr->hwndFrom);
        lpszCode = TEXT("NM_SFTDATE_VIEWCHANGED");
        lstrcpy(szValue, view >= 0 && view < 4 ? views[view] : TEXT("?"));
        break;
     }
    case NM_SFTDATE_DISPLAYCHANGED:
        lpszCode = TEXT("NM_SFTDATE_DISPLAYCHANGED");
        FormatDate(&st, SftDate_GetDisplayStart(lpnmhdr->hwndFrom, &st), szValue);
        break;
    case NM_SFTDATE_TODAYCLICKED:
        lpszCode = TEXT("NM_SFTDATE_TODAYCLICKED");
        break;
    case NM_SFTDATE_CLEARCLICKED:
        lpszCode = TEXT("NM_SFTDATE_CLEARCLICKED");
        break;
    case NM_SFTDATE_KEYDOWN: {
        LPSFTDATE_NMKEYDOWN lpKey = (LPSFTDATE_NMKEYDOWN) lpnmhdr;
        lpszCode = TEXT("NM_SFTDATE_KEYDOWN");
        wsprintf(szData, TEXT("vk=0x%02X modifiers=0x%X fHandled=%d"), lpKey->vk, lpKey->modifiers, lpKey->fHandled);
        break;
     }
    case NM_SFTDATE_DARKMODE_CHANGED:
        lpszCode = TEXT("NM_SFTDATE_DARKMODE_CHANGED");
        wsprintf(szData, TEXT("active=%d"), SftDate_IsDarkModeActive(lpnmhdr->hwndFrom));
        break;
    case NM_SFTDATE_HIGHCONTRAST_CHANGED:
        lpszCode = TEXT("NM_SFTDATE_HIGHCONTRAST_CHANGED");
        wsprintf(szData, TEXT("active=%d"), SftDate_IsHighContrastActive(lpnmhdr->hwndFrom));
        break;
    case NM_SFTDATE_DPI_CHANGED:
        lpszCode = TEXT("NM_SFTDATE_DPI_CHANGED");
        wsprintf(szData, TEXT("dpi=%d"), SftDate_GetDPI(lpnmhdr->hwndFrom));
        break;
    case NM_SETFOCUS:
        lpszCode = TEXT("NM_SETFOCUS");
        break;
    case NM_KILLFOCUS:
        lpszCode = TEXT("NM_KILLFOCUS");
        break;
    default:
        return;
    }

    if (szValue[0])
        wsprintf(szTitle, TEXT("%s: %s (%s)"), lpszControl, lpszCode, szValue);
    else
        wsprintf(szTitle, TEXT("%s: %s"), lpszControl, lpszCode);
    AddEvent(hwndDlg, szTitle, szData);
}

/**********************************************************************/
/*                         Application Logic                          */
/**********************************************************************/

// Appointments are only accepted on weekdays.
static void ValidateAppointment(LPSFTDATE_NMVALIDATING lpVal)
{
    if (lpVal->fHasValue) {
        int day = DayOfWeek(&lpVal->newValue);
        if (day == 0 || day == 6)
            lpVal->fCancel = TRUE;
    }
}

// Besides dates in the culture's format, the due date accepts +n and -n days from today.
static void ParseDueDate(LPSFTDATE_NMTEXTPARSING lpParse)
{
    LPCTSTR p = lpParse->lpszText;
    int sign, days = 0, digits = 0;
    FILETIME ft;
    LARGE_INTEGER li;
    SYSTEMTIME today;

    while (*p == TEXT(' '))
        ++p;
    if (*p != TEXT('+') && *p != TEXT('-'))
        return;
    sign = *p++ == TEXT('-') ? -1 : 1;
    while (*p == TEXT(' '))
        ++p;
    while (*p >= TEXT('0') && *p <= TEXT('9') && digits < 5) {
        days = days * 10 + (*p++ - TEXT('0'));
        ++digits;
    }
    while (*p == TEXT(' '))
        ++p;
    if (digits == 0 || digits > 4 || *p)
        return;

    GetLocalTime(&today);
    today.wHour = today.wMinute = today.wSecond = today.wMilliseconds = 0;
    SystemTimeToFileTime(&today, &ft);
    li.LowPart = ft.dwLowDateTime;
    li.HighPart = (LONG) ft.dwHighDateTime;
    li.QuadPart += (LONGLONG) sign * days * 24 * 60 * 60 * 10000000;
    ft.dwLowDateTime = li.LowPart;
    ft.dwHighDateTime = (DWORD) li.HighPart;
    FileTimeToSystemTime(&ft, &lpParse->value);
    lpParse->fHasValue = TRUE;
    lpParse->fHandled = TRUE;
}

/**********************************************************************/
/*                              Layout                                */
/**********************************************************************/

static RECT ChildRect(HWND hwndDlg, int id)
{
    RECT rect;
    GetWindowRect(GetDlgItem(hwndDlg, id), &rect);
    MapWindowPoints(HWND_DESKTOP, hwndDlg, (LPPOINT) &rect, 2);
    return rect;
}

// The calendar sizes itself to its month, so the event list and the dialog follow it.
static void Layout(HWND hwndDlg)
{
    RECT du = { 7, 7, 0, 0 };
    RECT cal = ChildRect(hwndDlg, IDC_CALENDAR);
    RECT clear = ChildRect(hwndDlg, IDC_CLEAR);
    RECT list = ChildRect(hwndDlg, IDC_EVENTS);
    RECT window, client;
    HWND hwndList = GetDlgItem(hwndDlg, IDC_EVENTS);
    int top, width, right, bottom;

    MapDialogRect(hwndDlg, &du);
    top = max(cal.bottom, clear.bottom) + du.top;
    right = max(cal.right, list.right) + du.left;
    width = right - 2 * du.left;
    SetWindowPos(hwndList, NULL, du.left, top, width, list.bottom - list.top, SWP_NOZORDER | SWP_NOACTIVATE);
    bottom = top + list.bottom - list.top + du.top;
    ListView_SetColumnWidth(hwndList, 1, LVSCW_AUTOSIZE_USEHEADER);

    GetWindowRect(hwndDlg, &window);
    GetClientRect(hwndDlg, &client);
    SetWindowPos(hwndDlg, NULL, 0, 0, window.right - window.left - client.right + right, window.bottom - window.top - client.bottom + bottom,
        SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

static void ApplyListColors(HWND hwndList)
{
    BOOL fDark = SftDarkMode_IsActive();
    COLORREF back = fDark ? SFTDARKMODE_BG_COLOR : GetSysColor(COLOR_WINDOW);
    COLORREF text = fDark ? SFTDARKMODE_TEXT_COLOR : GetSysColor(COLOR_WINDOWTEXT);
    ListView_SetBkColor(hwndList, back);
    ListView_SetTextBkColor(hwndList, back);
    ListView_SetTextColor(hwndList, text);
    SetWindowTheme(ListView_GetHeader(hwndList), fDark ? L"DarkMode_ItemsView" : NULL, NULL);
    InvalidateRect(hwndList, NULL, TRUE);
}

static void CenterWindow(HWND hwnd)
{
    RECT rc;
    RECT rcOwner;
    int x, y;

    GetWindowRect(hwnd, &rc);
    GetWindowRect(GetDesktopWindow(), &rcOwner);

    x = rcOwner.left + (((rcOwner.right - rcOwner.left) - (rc.right - rc.left)) / 2);
    y = rcOwner.top + (((rcOwner.bottom - rcOwner.top) - (rc.bottom - rc.top)) / 2);

    SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER);
}

static void InitControls(HWND hwndDlg)
{
    static const int ids[] = { IDC_APPOINTMENT, IDC_DUEDATE, IDC_CALENDAR };
    HWND hwndList = GetDlgItem(hwndDlg, IDC_EVENTS);
    RECT width = { 0, 0, 250, 0 };
    LVCOLUMN col;
    int i;

    for (i = 0; i < 3; ++i) {
        HWND hwnd = GetDlgItem(hwndDlg, ids[i]);
        SftDate_SetDarkMode(hwnd, SFTDATE_DARKMODE_AUTO);
        SftDate_SetHighContrastMode(hwnd, SFTDATE_HIGHCONTRAST_AUTO);
    }
    SftDate_SetFormat(GetDlgItem(hwndDlg, IDC_APPOINTMENT), SFTDATE_FORMAT_SHORTDATETIME);
    SftDate_SetEditStyle(GetDlgItem(hwndDlg, IDC_DUEDATE), SFTDATE_EDIT_FREEFORM);
    SftDate_SetShowWeekNumbers(GetDlgItem(hwndDlg, IDC_CALENDAR), TRUE);
    SftDate_SetCalendarClearButton(GetDlgItem(hwndDlg, IDC_CALENDAR), TRUE);

    ListView_SetExtendedListViewStyle(hwndList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    MapDialogRect(hwndDlg, &width);
    memset(&col, 0, sizeof(col));
    col.mask = LVCF_TEXT | LVCF_WIDTH;
    col.cx = width.right;
    col.pszText = (LPTSTR) TEXT("Event");
    ListView_InsertColumn(hwndList, 0, &col);
    col.pszText = (LPTSTR) TEXT("Event Data");
    ListView_InsertColumn(hwndList, 1, &col);
}

/**********************************************************************/
/*                           Dialog Proc                              */
/**********************************************************************/

INT_PTR CALLBACK MainDialogProc(HWND hwndDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG:
        SendMessage(hwndDlg, WM_SETICON, ICON_BIG, (LPARAM) LoadIcon(g_hInst, MAKEINTRESOURCE(IDI_APP)));
        InitControls(hwndDlg);
        SftDarkMode_ApplyToDialog(hwndDlg);
        ApplyListColors(GetDlgItem(hwndDlg, IDC_EVENTS));
        Layout(hwndDlg);
        CenterWindow(hwndDlg);
        return TRUE;

    case WM_DPICHANGED:
        PostMessage(hwndDlg, WM_APP_LAYOUT, 0, 0);
        break;

    case WM_APP_LAYOUT:
        Layout(hwndDlg);
        return TRUE;

    case WM_SETTINGCHANGE: {
        INT_PTR dmResult;
        BOOL fHandled = SftDarkMode_HandleDialogMessage(hwndDlg, msg, wParam, lParam, &dmResult);
        ApplyListColors(GetDlgItem(hwndDlg, IDC_EVENTS));
        if (fHandled)
            return dmResult;
        return FALSE;
     }

    case WM_NOTIFY: {
        LPNMHDR lpnmhdr = (LPNMHDR) lParam;
        if (lpnmhdr->idFrom != IDC_APPOINTMENT && lpnmhdr->idFrom != IDC_DUEDATE && lpnmhdr->idFrom != IDC_CALENDAR)
            break;
        if (lpnmhdr->idFrom == IDC_APPOINTMENT && lpnmhdr->code == NM_SFTDATE_VALUEVALIDATING)
            ValidateAppointment((LPSFTDATE_NMVALIDATING) lParam);
        else if (lpnmhdr->idFrom == IDC_DUEDATE && lpnmhdr->code == NM_SFTDATE_TEXTPARSING)
            ParseDueDate((LPSFTDATE_NMTEXTPARSING) lParam);
        // LPSFTDATE_NMCANCEL->fCancel = TRUE in NM_SFTDATE_DROPDOWNOPENING would keep a dropdown closed
        LogNotification(hwndDlg, lpnmhdr);
        if (lpnmhdr->code == NM_SFTDATE_DPI_CHANGED && lpnmhdr->idFrom == IDC_CALENDAR)
            PostMessage(hwndDlg, WM_APP_LAYOUT, 0, 0);
        return TRUE;
     }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_CLEAR:
            ClearEvents(hwndDlg);
            return TRUE;
        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        }
        break;
    }

    {
        INT_PTR dmResult;
        if (SftDarkMode_HandleDialogMessage(hwndDlg, msg, wParam, lParam, &dmResult))
            return dmResult;
    }

    return FALSE;
}

/**********************************************************************/
/*                              WinMain                               */
/**********************************************************************/

int PASCAL WinMain(HINSTANCE hinst, HINSTANCE hinstPrev, LPSTR lpszCmdLine, int cmdShow)
{
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES };

    g_hInst = hinst;

    InitCommonControlsEx(&icc);
    SftDarkMode_Init();                 /* Dark mode support */
    SftDate_RegisterApp(hinst);         /* Register with SftDate/DLL */

    DialogBox(g_hInst, MAKEINTRESOURCE(IDD_MAIN), NULL, MainDialogProc);

    SftDate_UnregisterApp(hinst);       /* Unregister from SftDate/DLL */

    return 0;
}
