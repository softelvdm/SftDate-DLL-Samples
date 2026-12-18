/****************************************************************************/
/* SftDate/DLL 2.0 - Date and Calendar Controls for C/C++                   */
/* Copyright (C) 2026  Softel vdm, Inc. All Rights Reserved.                */
/****************************************************************************/
/* SftDate/DLL 2.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftDate-DLL-2.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftDate-DLL-2.0-reference.txt - see AGENTS.md. */

#include "stdafx.h"
#include "MainDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

#define WM_APP_LAYOUT   (WM_APP + 1)

static CString FormatDate(const SYSTEMTIME& date, BOOL fValid)
{
    CString s = _T("(none)");
    if (fValid)
        s.Format(_T("%04d-%02d-%02d %02d:%02d"), date.wYear, date.wMonth, date.wDay, date.wHour, date.wMinute);
    return s;
}

static int DayOfWeek(const SYSTEMTIME& date)
{
    FILETIME ft;
    SYSTEMTIME st;
    SystemTimeToFileTime(&date, &ft);
    FileTimeToSystemTime(&ft, &st);
    return st.wDayOfWeek;
}

/////////////////////////////////////////////////////////////////////////////
// Application logic

// Appointments are only accepted on weekdays.
static void ValidateAppointment(LPSFTDATE_NMVALIDATING lpVal)
{
    if (lpVal->fHasValue) {
        int day = DayOfWeek(lpVal->newValue);
        if (day == 0 || day == 6)
            lpVal->fCancel = TRUE;
    }
}

// Besides dates in the culture's format, the due date accepts +n and -n days from today.
static void ParseDueDate(LPSFTDATE_NMTEXTPARSING lpParse)
{
    CString text = lpParse->lpszText;
    text.Remove(_T(' '));
    if (text.GetLength() < 2 || text.GetLength() > 5 || (text[0] != _T('+') && text[0] != _T('-')))
        return;
    if (text.Mid(1).SpanIncluding(_T("0123456789")) != text.Mid(1))
        return;
    int days = _ttoi(text.Mid(1)) * (text[0] == _T('-') ? -1 : 1);

    SYSTEMTIME today;
    GetLocalTime(&today);
    today.wHour = today.wMinute = today.wSecond = today.wMilliseconds = 0;
    FILETIME ft;
    SystemTimeToFileTime(&today, &ft);
    ULONGLONG t = ((ULONGLONG) ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    t += (LONGLONG) days * 24 * 60 * 60 * 10000000;
    ft.dwLowDateTime = (DWORD) t;
    ft.dwHighDateTime = (DWORD) (t >> 32);
    FileTimeToSystemTime(&ft, &lpParse->value);
    lpParse->fHasValue = TRUE;
    lpParse->fHandled = TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

BEGIN_MESSAGE_MAP(CMainDlg, CDialog)
    ON_BN_CLICKED(IDC_CLEAR, OnClear)
    ON_MESSAGE(WM_DPICHANGED, OnDpiChanged)
    ON_MESSAGE(WM_APP_LAYOUT, OnAppLayout)
END_MESSAGE_MAP()

CMainDlg::CMainDlg(CWnd* pParent) : CDialog(CMainDlg::IDD, pParent), m_fLastEventDup(FALSE)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CMainDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_APPOINTMENT, m_Appointment);
    DDX_Control(pDX, IDC_DUEDATE, m_DueDate);
    DDX_Control(pDX, IDC_CALENDAR, m_Calendar);
    DDX_Control(pDX, IDC_EVENTS, m_Events);
}

LRESULT CMainDlg::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    // Route through SftDarkMode first so it can handle WM_CTLCOLOR*, WM_ERASEBKGND, etc.
    INT_PTR dmResult;
    BOOL fHandled = SftDarkMode_HandleDialogMessage(m_hWnd, message, wParam, lParam, &dmResult);
    if (message == WM_SETTINGCHANGE)
        ApplyListColors();
    if (fHandled)
        return dmResult;
    return CDialog::WindowProc(message, wParam, lParam);
}

/////////////////////////////////////////////////////////////////////////////
// Event log

void CMainDlg::AddEvent(const CString& title, const CString& data)
{
    CString text = data;
    if (m_lastEvent == title) {
        if (m_fLastEventDup)
            return;
        m_fLastEventDup = TRUE;
        text = _T("Additional ") + title + _T(" events ... now suppressed");
    } else {
        m_lastEvent = title;
        m_fLastEventDup = FALSE;
    }
    int index = m_Events.InsertItem(m_Events.GetItemCount(), title);
    m_Events.SetItemText(index, 1, text);
    m_Events.SetItemState(-1, 0, LVIS_SELECTED);
    m_Events.SetItemState(index, LVIS_SELECTED, LVIS_SELECTED);
    m_Events.EnsureVisible(index, FALSE);
}

void CMainDlg::OnClear()
{
    m_Events.DeleteAllItems();
    m_lastEvent.Empty();
    m_fLastEventDup = FALSE;
}

BOOL CMainDlg::OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult)
{
    NMHDR* pNMHDR = (NMHDR*) lParam;
    if (pNMHDR->idFrom == IDC_APPOINTMENT || pNMHDR->idFrom == IDC_DUEDATE || pNMHDR->idFrom == IDC_CALENDAR) {
        if (pNMHDR->idFrom == IDC_APPOINTMENT && pNMHDR->code == NM_SFTDATE_VALUEVALIDATING)
            ValidateAppointment((LPSFTDATE_NMVALIDATING) pNMHDR);
        else if (pNMHDR->idFrom == IDC_DUEDATE && pNMHDR->code == NM_SFTDATE_TEXTPARSING)
            ParseDueDate((LPSFTDATE_NMTEXTPARSING) pNMHDR);
        // LPSFTDATE_NMCANCEL->fCancel = TRUE in NM_SFTDATE_DROPDOWNOPENING would keep a dropdown closed
        LogNotification(pNMHDR);
        if (pNMHDR->code == NM_SFTDATE_DPI_CHANGED && pNMHDR->idFrom == IDC_CALENDAR)
            PostMessage(WM_APP_LAYOUT);
        *pResult = 0;
        return TRUE;
    }
    return CDialog::OnNotify(wParam, lParam, pResult);
}

// Logs a notification with its data; DAYFORMATTING is left out, it is sent for every day shown.
void CMainDlg::LogNotification(NMHDR* pNMHDR)
{
    static LPCTSTR views[] = { _T("Month"), _T("Year"), _T("Decade"), _T("Century") };
    CString control = pNMHDR->idFrom == IDC_APPOINTMENT ? _T("Appointment") : pNMHDR->idFrom == IDC_DUEDATE ? _T("DueDate") : _T("Calendar");
    CString code, data, value;
    CWnd* pCtl = CWnd::FromHandle(pNMHDR->hwndFrom);
    SYSTEMTIME st;

    switch (pNMHDR->code) {
    case NM_SFTDATE_VALUECHANGED:
        code = _T("NM_SFTDATE_VALUECHANGED");
        if (pNMHDR->idFrom == IDC_CALENDAR)
            value = FormatDate(st, m_Calendar.GetValue(&st));
        else
            pCtl->GetWindowText(value);
        break;
    case NM_SFTDATE_RANGECHANGED:
        code = _T("NM_SFTDATE_RANGECHANGED");
        break;
    case NM_SFTDATE_VALUEVALIDATING: {
        LPSFTDATE_NMVALIDATING lpVal = (LPSFTDATE_NMVALIDATING) pNMHDR;
        code = lpVal->fCancel ? _T("NM_SFTDATE_VALUEVALIDATING (canceled, a weekend)") : _T("NM_SFTDATE_VALUEVALIDATING");
        data.Format(_T("fHasValue=%d newValue=%s fHasRangeEnd=%d newRangeEnd=%s fCancel=%d"),
            lpVal->fHasValue, (LPCTSTR) FormatDate(lpVal->newValue, lpVal->fHasValue),
            lpVal->fHasRangeEnd, (LPCTSTR) FormatDate(lpVal->newRangeEnd, lpVal->fHasRangeEnd), lpVal->fCancel);
        break;
     }
    case NM_SFTDATE_TEXTPARSING: {
        LPSFTDATE_NMTEXTPARSING lpParse = (LPSFTDATE_NMTEXTPARSING) pNMHDR;
        code = _T("NM_SFTDATE_TEXTPARSING");
        data.Format(_T("lpszText=%.80s fHasCurrent=%d current=%s fHandled=%d fHasValue=%d value=%s"),
            lpParse->lpszText, lpParse->fHasCurrent, (LPCTSTR) FormatDate(lpParse->current, lpParse->fHasCurrent),
            lpParse->fHandled, lpParse->fHasValue, (LPCTSTR) FormatDate(lpParse->value, lpParse->fHasValue));
        break;
     }
    case NM_SFTDATE_DROPDOWNOPENING:
        code = _T("NM_SFTDATE_DROPDOWNOPENING");
        data.Format(_T("fCancel=%d"), ((LPSFTDATE_NMCANCEL) pNMHDR)->fCancel);
        break;
    case NM_SFTDATE_DROPDOWNOPENED:
        code = _T("NM_SFTDATE_DROPDOWNOPENED");
        break;
    case NM_SFTDATE_DROPDOWNCLOSED:
        code = _T("NM_SFTDATE_DROPDOWNCLOSED");
        break;
    case NM_SFTDATE_DATEACTIVATED:
        code = _T("NM_SFTDATE_DATEACTIVATED");
        data = _T("date=") + FormatDate(((LPSFTDATE_NMDATE) pNMHDR)->date, TRUE);
        break;
    case NM_SFTDATE_VIEWCHANGED: {
        int view = m_Calendar.GetView();
        code = _T("NM_SFTDATE_VIEWCHANGED");
        value = view >= 0 && view < 4 ? views[view] : _T("?");
        break;
     }
    case NM_SFTDATE_DISPLAYCHANGED:
        code = _T("NM_SFTDATE_DISPLAYCHANGED");
        value = FormatDate(st, m_Calendar.GetDisplayStart(&st));
        break;
    case NM_SFTDATE_TODAYCLICKED:
        code = _T("NM_SFTDATE_TODAYCLICKED");
        break;
    case NM_SFTDATE_CLEARCLICKED:
        code = _T("NM_SFTDATE_CLEARCLICKED");
        break;
    case NM_SFTDATE_KEYDOWN: {
        LPSFTDATE_NMKEYDOWN lpKey = (LPSFTDATE_NMKEYDOWN) pNMHDR;
        code = _T("NM_SFTDATE_KEYDOWN");
        data.Format(_T("vk=0x%02X modifiers=0x%X fHandled=%d"), lpKey->vk, lpKey->modifiers, lpKey->fHandled);
        break;
     }
    case NM_SFTDATE_DARKMODE_CHANGED:
        code = _T("NM_SFTDATE_DARKMODE_CHANGED");
        data.Format(_T("active=%d"), SftDate_IsDarkModeActive(pNMHDR->hwndFrom));
        break;
    case NM_SFTDATE_HIGHCONTRAST_CHANGED:
        code = _T("NM_SFTDATE_HIGHCONTRAST_CHANGED");
        data.Format(_T("active=%d"), SftDate_IsHighContrastActive(pNMHDR->hwndFrom));
        break;
    case NM_SFTDATE_DPI_CHANGED:
        code = _T("NM_SFTDATE_DPI_CHANGED");
        data.Format(_T("dpi=%d"), SftDate_GetDPI(pNMHDR->hwndFrom));
        break;
    case NM_SETFOCUS:
        code = _T("NM_SETFOCUS");
        break;
    case NM_KILLFOCUS:
        code = _T("NM_KILLFOCUS");
        break;
    default:
        return;
    }

    CString title = control + _T(": ") + code;
    if (!value.IsEmpty())
        title += _T(" (") + value + _T(")");
    AddEvent(title, data);
}

/////////////////////////////////////////////////////////////////////////////
// Layout

static CRect ChildRect(CWnd* pDlg, int id)
{
    CRect rect;
    pDlg->GetDlgItem(id)->GetWindowRect(&rect);
    pDlg->ScreenToClient(&rect);
    return rect;
}

// The calendar sizes itself to its month, so the event list and the dialog follow it.
void CMainDlg::Layout()
{
    CRect du(7, 7, 0, 0);
    CRect cal = ChildRect(this, IDC_CALENDAR);
    CRect clear = ChildRect(this, IDC_CLEAR);
    CRect list = ChildRect(this, IDC_EVENTS);

    MapDialogRect(&du);
    int top = max(cal.bottom, clear.bottom) + du.top;
    int right = max(cal.right, list.right) + du.left;
    m_Events.SetWindowPos(NULL, du.left, top, right - 2 * du.left, list.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
    int bottom = top + list.Height() + du.top;
    m_Events.SetColumnWidth(1, LVSCW_AUTOSIZE_USEHEADER);

    CRect window, client;
    GetWindowRect(&window);
    GetClientRect(&client);
    SetWindowPos(NULL, 0, 0, window.Width() - client.Width() + right, window.Height() - client.Height() + bottom,
        SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

LRESULT CMainDlg::OnDpiChanged(WPARAM wParam, LPARAM lParam)
{
    LRESULT result = Default();
    PostMessage(WM_APP_LAYOUT);
    return result;
}

LRESULT CMainDlg::OnAppLayout(WPARAM wParam, LPARAM lParam)
{
    Layout();
    return 0;
}

void CMainDlg::ApplyListColors()
{
    if (!m_Events.m_hWnd)
        return;
    BOOL fDark = SftDarkMode_IsActive();
    COLORREF back = fDark ? SFTDARKMODE_BG_COLOR : GetSysColor(COLOR_WINDOW);
    COLORREF text = fDark ? SFTDARKMODE_TEXT_COLOR : GetSysColor(COLOR_WINDOWTEXT);
    m_Events.SetBkColor(back);
    m_Events.SetTextBkColor(back);
    m_Events.SetTextColor(text);
    SetWindowTheme(m_Events.GetHeaderCtrl()->m_hWnd, fDark ? L"DarkMode_ItemsView" : NULL, NULL);
    m_Events.Invalidate();
}

/////////////////////////////////////////////////////////////////////////////
// Initialization

BOOL CMainDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    SetIcon(m_hIcon, TRUE);   // Set big icon
    SetIcon(m_hIcon, FALSE);  // Set small icon

    CSftDateBase* controls[] = { &m_Appointment, &m_DueDate, &m_Calendar };
    for (int i = 0; i < _countof(controls); ++i) {
        controls[i]->SetDarkMode(SFTDATE_DARKMODE_AUTO);
        controls[i]->SetHighContrastMode(SFTDATE_HIGHCONTRAST_AUTO);
    }
    m_Appointment.SetFormat(SFTDATE_FORMAT_SHORTDATETIME);
    m_DueDate.SetEditStyle(SFTDATE_EDIT_FREEFORM);
    m_Calendar.SetShowWeekNumbers(TRUE);
    m_Calendar.SetCalendarClearButton(TRUE);

    m_Events.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    CRect width(0, 0, 250, 0);
    MapDialogRect(&width);
    m_Events.InsertColumn(0, _T("Event"), LVCFMT_LEFT, width.right);
    m_Events.InsertColumn(1, _T("Event Data"), LVCFMT_LEFT, width.right);

    SftDarkMode_ApplyToDialog(m_hWnd);
    ApplyListColors();
    Layout();
    CenterWindow();

    return TRUE;
}

void CMainDlg::OnOK()
{
    // Enter must not close the sample
}
