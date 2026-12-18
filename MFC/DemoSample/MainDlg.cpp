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

static const int g_fieldIds[CMainDlg::FIELDS] = {
    IDC_DATE, IDC_LONGDATE, IDC_TIMELIST, IDC_TIMECLOCK, IDC_DATETIME,
    IDC_RANGE, IDC_OPTIONAL, IDC_EMPTY, IDC_FREEFORM, IDC_CUSTOM,
};

// A culture is a locale name (NULL for the Windows setting) and a calendar (0 for the locale's own, otherwise its alternate calendar)
static const struct {
    LPCTSTR lpszName;
    LPCTSTR lpszLocale;
    CALID calendar;
} g_cultures[] = {
    { _T("(Windows setting)"), NULL, 0 },
    { _T("English (United States)"), _T("en-US"), 0 },
    { _T("German (Germany)"), _T("de-DE"), 0 },
    { _T("French (France)"), _T("fr-FR"), 0 },
    { _T("Japanese (Japan), Japanese calendar"), _T("ja-JP"), CAL_JAPAN },
    { _T("Arabic (Saudi Arabia), Um Al Qura calendar"), _T("ar-SA"), 0 },
    { _T("Hebrew (Israel), Hebrew calendar"), _T("he-IL"), CAL_HEBREW },
    { _T("Thai (Thailand), Buddhist calendar"), _T("th-TH"), 0 },
    { _T("Persian (Iran), Persian calendar"), _T("fa-IR"), 0 },
};

static LPCTSTR g_modes[] = { _T("Off"), _T("On"), _T("Auto") };
static LPCTSTR g_buttons[] = { _T("Dropdown"), _T("Up/down"), _T("Dropdown, up/down"), _T("None") };
static LPCTSTR g_borders[] = { _T("Single"), _T("3D"), _T("None") };
static const int g_borderStyles[] = { SFTDATE_BORDER_FIXEDSINGLE, SFTDATE_BORDER_FIXED3D, SFTDATE_BORDER_NONE };
static LPCTSTR g_alignments[] = { _T("Near"), _T("Far") };
static LPCTSTR g_across[] = { _T("1"), _T("2"), _T("3") };
static LPCTSTR g_down[] = { _T("1"), _T("2") };
static LPCTSTR g_weekNumbers[] = { _T("None"), _T("Culture rule"), _T("ISO 8601") };
static LPCTSTR g_firstDays[] = {
    _T("(Culture)"), _T("Sunday"), _T("Monday"), _T("Tuesday"), _T("Wednesday"), _T("Thursday"), _T("Friday"), _T("Saturday"),
};
static LPCTSTR g_views[] = { _T("All"), _T("Month and year"), _T("Month only") };
static const int g_viewSets[] = { SFTDATE_VIEWS_ALL, SFTDATE_VIEWS_MONTH | SFTDATE_VIEWS_YEAR, SFTDATE_VIEWS_MONTH };

// Colors set by the application are used as given in dark mode too, so the scheme has a variant for each mode.
static const struct {
    int index;
    COLORREF light, dark;
} g_colors[] = {
    { SFTDATE_COLOR_TITLEBACK, RGB(0, 95, 115), RGB(0, 95, 115) },
    { SFTDATE_COLOR_TITLEFORE, RGB(255, 255, 255), RGB(255, 255, 255) },
    { SFTDATE_COLOR_DAYOFWEEKFORE, RGB(0, 95, 115), RGB(110, 190, 205) },
    { SFTDATE_COLOR_WEEKNUMBERFORE, RGB(0, 95, 115), RGB(110, 190, 205) },
    { SFTDATE_COLOR_TODAY, RGB(225, 140, 30), RGB(225, 140, 30) },
    { SFTDATE_COLOR_SELECTEDBACK, RGB(225, 140, 30), RGB(225, 140, 30) },
    { SFTDATE_COLOR_SELECTEDFORE, RGB(255, 255, 255), RGB(255, 255, 255) },
    { SFTDATE_COLOR_RANGEBACK, RGB(250, 225, 190), RGB(95, 60, 20) },
    { SFTDATE_COLOR_SEGMENTBACK, RGB(225, 140, 30), RGB(225, 140, 30) },
    { SFTDATE_COLOR_SEGMENTFORE, RGB(255, 255, 255), RGB(255, 255, 255) },
};

static void SetColorScheme(CSftDateBase& control, BOOL fOn)
{
    BOOL fDark = control.IsDarkModeActive();
    for (int k = 0; k < _countof(g_colors); ++k)
        control.SetColor(g_colors[k].index, !fOn ? SFTDATE_NOCOLOR : fDark ? g_colors[k].dark : g_colors[k].light);
}

static SYSTEMTIME MakeDate(int year, int month, int day)
{
    SYSTEMTIME st;
    memset(&st, 0, sizeof(st));
    st.wYear = (WORD) year;
    st.wMonth = (WORD) month;
    st.wDay = (WORD) day;
    return st;
}

static SYSTEMTIME AddDays(const SYSTEMTIME& date, int days)
{
    FILETIME ft;
    SYSTEMTIME st;
    SystemTimeToFileTime(&date, &ft);
    ULONGLONG t = ((ULONGLONG) ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    t += (LONGLONG) days * 24 * 60 * 60 * 10000000;
    ft.dwLowDateTime = (DWORD) t;
    ft.dwHighDateTime = (DWORD) (t >> 32);
    FileTimeToSystemTime(&ft, &st);
    return st;
}

static void FillCombo(CComboBox* pCombo, LPCTSTR* lpszItems, int count, int sel)
{
    for (int i = 0; i < count; ++i)
        pCombo->AddString(lpszItems[i]);
    pCombo->SetCurSel(sel >= 0 && sel < count ? sel : 0);
}

static int IndexOf(const int* values, int count, int value)
{
    for (int i = 0; i < count; ++i)
        if (values[i] == value)
            return i;
    return 0;
}

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

BEGIN_MESSAGE_MAP(CMainDlg, CDialog)
    ON_CONTROL_RANGE(CBN_SELCHANGE, IDC_CULTURE, IDC_VIEWS, OnOption)
    ON_CONTROL_RANGE(BN_CLICKED, IDC_TRAILING, IDC_THEMES, OnOption)
    ON_NOTIFY_RANGE(NM_SFTDATE_DAYFORMATTING, IDC_DATE, IDC_CALENDAR, OnDayFormatting)
    ON_NOTIFY_RANGE(NM_SFTDATE_DARKMODE_CHANGED, IDC_DATE, IDC_CALENDAR, OnDarkModeChanged)
    ON_NOTIFY(NM_SFTDATE_VALUECHANGED, IDC_CALENDAR, OnCalendarChanged)
    ON_NOTIFY(NM_SFTDATE_RANGECHANGED, IDC_CALENDAR, OnCalendarChanged)
    ON_NOTIFY(NM_SFTDATE_DPI_CHANGED, IDC_CALENDAR, OnCalendarDpiChanged)
    ON_MESSAGE(WM_DPICHANGED, OnDpiChanged)
    ON_MESSAGE(WM_APP_LAYOUT, OnAppLayout)
END_MESSAGE_MAP()

CMainDlg::CMainDlg(CWnd* pParent) : CDialog(CMainDlg::IDD, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CMainDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    for (int i = 0; i < FIELDS; ++i)
        DDX_Control(pDX, g_fieldIds[i], m_Fields[i]);
    DDX_Control(pDX, IDC_CALENDAR, m_Calendar);
}

LRESULT CMainDlg::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    // Route through SftDarkMode first so it can handle WM_CTLCOLOR*, WM_ERASEBKGND, etc.
    INT_PTR dmResult;
    if (SftDarkMode_HandleDialogMessage(m_hWnd, message, wParam, lParam, &dmResult))
        return dmResult;
    return CDialog::WindowProc(message, wParam, lParam);
}

int CMainDlg::CurSel(int id)
{
    int sel = ((CComboBox*) GetDlgItem(id))->GetCurSel();
    return sel < 0 ? 0 : sel;
}

/////////////////////////////////////////////////////////////////////////////
// Selected dates

CString CMainDlg::FormatLongDate(const SYSTEMTIME& date)
{
    int i = CurSel(IDC_CULTURE);
    DWORD flags = DATE_LONGDATE;
    if (g_cultures[i].calendar != 0)
        flags |= DATE_USE_ALT_CALENDAR;
    WCHAR szText[80];
    if (!GetDateFormatEx(g_cultures[i].lpszLocale, flags, &date, NULL, szText, 80, NULL))
        szText[0] = 0;
    return szText;
}

void CMainDlg::ShowSelection()
{
    CString text = _T("Selected: (none)");
    SYSTEMTIME start, end;
    if (m_Calendar.GetSelectionMode() == SFTDATE_SELECTION_RANGE) {
        if (m_Calendar.GetRangeStart(&start)) {
            if (!m_Calendar.GetRangeEnd(&end))
                end = start;
            text = _T("Selected: ") + FormatLongDate(start) + _T(" - ") + FormatLongDate(end);
        }
    } else if (m_Calendar.GetValue(&start))
        text = _T("Selected: ") + FormatLongDate(start);
    SetDlgItemText(IDC_SELECTION, text);
}

void CMainDlg::OnCalendarChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
    ShowSelection();
    *pResult = 0;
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

// The calendar sizes itself to its months, so its group box, the selection text, the Close button and the dialog follow it.
void CMainDlg::Layout()
{
    CRect du(7, 12, 0, 4);              // margin, group box title, -, gap
    CRect options = ChildRect(this, IDC_GROUP_OPTIONS);
    CRect group = ChildRect(this, IDC_GROUP_CALENDAR);
    CRect cal = ChildRect(this, IDC_CALENDAR);
    CRect label = ChildRect(this, IDC_SELECTION);
    CRect help = ChildRect(this, IDC_HELPTEXT);
    CRect close = ChildRect(this, IDCANCEL);

    MapDialogRect(&du);
    int x = group.left + du.left;
    int y = group.top + du.top;
    m_Calendar.SetWindowPos(NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    y += cal.Height() + du.bottom;
    int width = max(options.Width(), cal.Width() + 2 * du.left);
    GetDlgItem(IDC_SELECTION)->SetWindowPos(NULL, x, y, width - 2 * du.left, label.Height(), SWP_NOZORDER | SWP_NOACTIVATE);
    y += label.Height() + du.bottom * 2;
    GetDlgItem(IDC_GROUP_CALENDAR)->SetWindowPos(NULL, 0, 0, width, y - group.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

    int right = group.left + width + du.left;
    int bottom = max(y, help.bottom) + du.bottom;
    GetDlgItem(IDCANCEL)->SetWindowPos(NULL, right - du.left - close.Width(), bottom, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    bottom += close.Height() + du.bottom * 2;

    CRect window, client;
    GetWindowRect(&window);
    GetClientRect(&client);
    SetWindowPos(NULL, 0, 0, window.Width() - client.Width() + right, window.Height() - client.Height() + bottom,
        SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    Invalidate();
}

LRESULT CMainDlg::OnDpiChanged(WPARAM wParam, LPARAM lParam)
{
    // the dialog scales itself; the calendar's new size is known afterwards
    LRESULT result = Default();
    PostMessage(WM_APP_LAYOUT);
    return result;
}

void CMainDlg::OnCalendarDpiChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
    PostMessage(WM_APP_LAYOUT);
    *pResult = 0;
}

LRESULT CMainDlg::OnAppLayout(WPARAM wParam, LPARAM lParam)
{
    Layout();
    return 0;
}

/////////////////////////////////////////////////////////////////////////////
// Options

// Special dates repeat every year, month or week, and can be bold, colored, disabled, show a picture and a tooltip.
void CMainDlg::SetHolidays(BOOL fShow)
{
    SYSTEMTIME today;
    GetLocalTime(&today);
    SYSTEMTIME monday = AddDays(today, -((today.wDayOfWeek + 6) % 7));

    SFTDATE_SPECIALDATE days[5];
    memset(days, 0, sizeof(days));
    for (int d = 0; d < 5; ++d) {
        days[d].cbSize = sizeof(SFTDATE_SPECIALDATE);
        days[d].recurrence = SFTDATE_RECURRENCE_ANNUALLY;
        days[d].fBold = TRUE;
        days[d].colorBg = SFTDATE_NOCOLOR;
        days[d].colorFg = RGB(178, 34, 34);
        days[d].fEnabled = TRUE;
    }
    days[0].date = MakeDate(today.wYear, 1, 1);
    days[0].lpszToolTip = _T("New Year's Day");
    days[1].date = MakeDate(today.wYear, 7, 4);
    days[1].lpszToolTip = _T("Independence Day");
    days[2].date = MakeDate(today.wYear, 12, 25);
    days[2].colorBg = RGB(255, 228, 225);
    days[2].lpszToolTip = _T("Christmas Day");
    days[3].date = MakeDate(today.wYear, 1, 15);
    days[3].recurrence = SFTDATE_RECURRENCE_MONTHLY;
    days[3].fBold = FALSE;
    days[3].colorFg = SFTDATE_NOCOLOR;
    days[3].fEnabled = FALSE;
    days[3].lpszToolTip = _T("Closed for inventory");
    days[4].date = MakeDate(monday.wYear, monday.wMonth, monday.wDay);
    days[4].recurrence = SFTDATE_RECURRENCE_WEEKLY;
    days[4].fBold = FALSE;
    days[4].colorFg = RGB(65, 105, 225);
    Sft_SetPictureColorSample(&days[4].Picture, 6, 6, RGB(65, 105, 225), RGB(65, 105, 225));
    days[4].lpszToolTip = _T("Team meeting");

    for (int i = 0; i < CONTROLS; ++i) {
        Control(i).ClearSpecialDates();
        if (fShow)
            for (int d = 0; d < 5; ++d)
                Control(i).AddSpecialDate(&days[d]);
    }
}

void CMainDlg::OnOption(UINT id)
{
    int sel = 0;
    BOOL fChecked = FALSE;
    if (id >= IDC_CULTURE && id <= IDC_VIEWS)
        sel = CurSel(id);
    else
        fChecked = IsDlgButtonChecked(id) == BST_CHECKED;

    switch (id) {
    case IDC_CULTURE: {
        DWORD rtl = 0;
        GetLocaleInfoEx(g_cultures[sel].lpszLocale ? g_cultures[sel].lpszLocale : LOCALE_NAME_USER_DEFAULT,
            LOCALE_IREADINGLAYOUT | LOCALE_RETURN_NUMBER, (LPWSTR) &rtl, sizeof(rtl) / sizeof(WCHAR));
        for (int i = 0; i < CONTROLS; ++i) {
            Control(i).SetCulture(g_cultures[sel].lpszLocale, g_cultures[sel].calendar);
            Control(i).SetRightToLeft(rtl == 1);
        }
        ShowSelection();
        break;
     }
    case IDC_DARKMODE:
        for (int i = 0; i < CONTROLS; ++i) {
            Control(i).SetDarkMode(sel);
            SetColorScheme(Control(i), IsDlgButtonChecked(IDC_COLORS) == BST_CHECKED);
        }
        break;
    case IDC_HIGHCONTRAST:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetHighContrastMode(sel);
        break;
    case IDC_BUTTONS:
        for (int i = 0; i < FIELDS; ++i)
            m_Fields[i].SetButtons(sel);
        break;
    case IDC_BORDER:
        for (int i = 0; i < FIELDS; ++i)
            m_Fields[i].SetBorderStyle(g_borderStyles[sel]);
        break;
    case IDC_ALIGNMENT:
        for (int i = 0; i < FIELDS; ++i)
            m_Fields[i].SetDropDownAlignment(sel);
        break;
    case IDC_ACROSS:
        m_Calendar.SetMonthsAcross(sel + 1);
        break;
    case IDC_DOWN:
        m_Calendar.SetMonthsDown(sel + 1);
        break;
    case IDC_WEEKNUMBERS:
        for (int i = 0; i < CONTROLS; ++i) {
            Control(i).SetShowWeekNumbers(sel > 0);
            Control(i).SetWeekNumberRule(sel == 2 ? SFTDATE_WEEKRULE_ISO8601 : SFTDATE_WEEKRULE_CULTURE);
        }
        break;
    case IDC_FIRSTDAY:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetFirstDayOfWeek(sel);
        break;
    case IDC_VIEWS:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetAllowedViews(g_viewSets[sel]);
        break;
    case IDC_TRAILING:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetShowTrailingDates(fChecked);
        break;
    case IDC_TODAYBUTTON:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetShowTodayButton(fChecked);
        break;
    case IDC_HIGHLIGHTTODAY:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetHighlightToday(fChecked);
        break;
    case IDC_CLEARBUTTON:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetCalendarClearButton(fChecked);
        break;
    case IDC_HOLIDAYS:
        SetHolidays(fChecked);
        break;
    case IDC_WEEKENDS:
        // NM_SFTDATE_DAYFORMATTING colors the days; RefreshDays asks for them again
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).RefreshDays();
        break;
    case IDC_DISABLEWEEKENDS:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetDisabledDaysOfWeek(fChecked ? SFTDATE_DAYS_WEEKEND : SFTDATE_DAYS_NONE);
        break;
    case IDC_RANGESELECT:
        m_Calendar.SetSelectionMode(fChecked ? SFTDATE_SELECTION_RANGE : SFTDATE_SELECTION_SINGLE);
        ShowSelection();
        break;
    case IDC_THISYEAR: {
        SYSTEMTIME today;
        GetLocalTime(&today);
        SYSTEMTIME first = MakeDate(today.wYear, 1, 1), last = MakeDate(today.wYear, 12, 31);
        for (int i = 0; i < CONTROLS; ++i) {
            Control(i).SetMinDate(fChecked ? &first : &m_minDate);
            Control(i).SetMaxDate(fChecked ? &last : &m_maxDate);
        }
        ShowSelection();
        break;
     }
    case IDC_DROPONFOCUS:
        for (int i = 0; i < FIELDS; ++i)
            m_Fields[i].SetDropOnFocus(fChecked);
        break;
    case IDC_AUTOADVANCE:
        for (int i = 0; i < FIELDS; ++i)
            m_Fields[i].SetAutoAdvance(fChecked);
        break;
    case IDC_COLORS:
        for (int i = 0; i < CONTROLS; ++i)
            SetColorScheme(Control(i), fChecked);
        break;
    case IDC_THEMES:
        for (int i = 0; i < CONTROLS; ++i)
            Control(i).SetUseThemes(fChecked);
        break;
    }
    Layout();
}

void CMainDlg::OnDarkModeChanged(UINT id, NMHDR* pNMHDR, LRESULT* pResult)
{
    for (int i = 0; i < CONTROLS; ++i)
        if (Control(i).m_hWnd == pNMHDR->hwndFrom)
            SetColorScheme(Control(i), IsDlgButtonChecked(IDC_COLORS) == BST_CHECKED);
    *pResult = 0;
}

void CMainDlg::OnDayFormatting(UINT id, NMHDR* pNMHDR, LRESULT* pResult)
{
    // any day of any calendar can be changed here; this colors weekends that aren't special dates
    LPSFTDATE_NMDAYFORMATTING lpDay = (LPSFTDATE_NMDAYFORMATTING) pNMHDR;
    if (IsDlgButtonChecked(IDC_WEEKENDS) == BST_CHECKED && lpDay->fWeekend && lpDay->specialDate < 0)
        lpDay->colorFg = RGB(205, 92, 92);
    *pResult = 0;
}

/////////////////////////////////////////////////////////////////////////////
// Initialization

void CMainDlg::InitControls()
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    SYSTEMTIME weekLater = AddDays(now, 6);

    for (int i = 0; i < CONTROLS; ++i) {
        Control(i).SetDarkMode(SFTDATE_DARKMODE_AUTO);
        Control(i).SetHighContrastMode(SFTDATE_HIGHCONTRAST_AUTO);
        Control(i).SetImageScaling(SFTDATE_IMAGESCALING_STRETCH);
        Control(i).SetValue(&now);
    }

    m_Fields[1].SetFormat(SFTDATE_FORMAT_LONGDATE);

    m_Fields[2].SetFormat(SFTDATE_FORMAT_SHORTTIME);
    m_Fields[2].SetTimeInterval(15);

    m_Fields[3].SetFormat(SFTDATE_FORMAT_SHORTTIME);
    m_Fields[3].SetTimeDropDownStyle(SFTDATE_TIMESTYLE_CLOCK);

    m_Fields[4].SetFormat(SFTDATE_FORMAT_SHORTDATETIME);

    m_Fields[5].SetSelectionMode(SFTDATE_SELECTION_RANGE);
    m_Fields[5].SetRange(&now, &weekLater);

    m_Fields[6].SetShowCheckBox(TRUE);
    m_Fields[6].SetChecked(FALSE);

    m_Fields[7].SetAllowEmpty(TRUE);
    m_Fields[7].SetPlaceholderText(_T("No date"));
    m_Fields[7].SetShowClearButton(TRUE);
    m_Fields[7].SetValue(NULL);

    m_Fields[8].SetEditStyle(SFTDATE_EDIT_FREEFORM);

    m_Fields[9].SetCustomFormat(_T("ddd, MMM d, yyyy 'at' HH:mm"));
    m_Fields[9].SetFormat(SFTDATE_FORMAT_CUSTOM);

    m_Calendar.SetMonthsAcross(2);

    m_Calendar.GetMinDate(&m_minDate);
    m_Calendar.GetMaxDate(&m_maxDate);

    SetDlgItemText(IDC_HELPTEXT,
        _T("Type into the parts of a field, change a part with the Up and Down keys or the mouse wheel, and open the ")
        _T("dropdown with F4 or Alt+Down. In the dropdown of the date and time field, Tab switches between the calendar ")
        _T("and the time. The free-form field parses what you type in the selected culture.\r\n\r\n")
        _T("The options apply to all fields and calendars; the month counts apply to the SftCalendar control."));

    // the options start out with the controls' settings
    CComboBox* pCulture = (CComboBox*) GetDlgItem(IDC_CULTURE);
    for (int i = 0; i < _countof(g_cultures); ++i)
        pCulture->AddString(g_cultures[i].lpszName);
    pCulture->SetCurSel(0);
    CRect width(0, 0, 170, 0);
    MapDialogRect(&width);
    pCulture->SetDroppedWidth(width.right);

    FillCombo((CComboBox*) GetDlgItem(IDC_DARKMODE), g_modes, 3, m_Calendar.GetDarkMode());
    FillCombo((CComboBox*) GetDlgItem(IDC_HIGHCONTRAST), g_modes, 3, m_Calendar.GetHighContrastMode());
    FillCombo((CComboBox*) GetDlgItem(IDC_BUTTONS), g_buttons, 4, m_Fields[0].GetButtons());
    FillCombo((CComboBox*) GetDlgItem(IDC_BORDER), g_borders, 3, IndexOf(g_borderStyles, 3, m_Fields[0].GetBorderStyle()));
    FillCombo((CComboBox*) GetDlgItem(IDC_ALIGNMENT), g_alignments, 2, m_Fields[0].GetDropDownAlignment());
    FillCombo((CComboBox*) GetDlgItem(IDC_ACROSS), g_across, 3, m_Calendar.GetMonthsAcross() - 1);
    FillCombo((CComboBox*) GetDlgItem(IDC_DOWN), g_down, 2, m_Calendar.GetMonthsDown() - 1);
    FillCombo((CComboBox*) GetDlgItem(IDC_WEEKNUMBERS), g_weekNumbers, 3,
        !m_Calendar.GetShowWeekNumbers() ? 0 : m_Calendar.GetWeekNumberRule() == SFTDATE_WEEKRULE_ISO8601 ? 2 : 1);
    FillCombo((CComboBox*) GetDlgItem(IDC_FIRSTDAY), g_firstDays, 8, m_Calendar.GetFirstDayOfWeek());
    FillCombo((CComboBox*) GetDlgItem(IDC_VIEWS), g_views, 3, IndexOf(g_viewSets, 3, m_Calendar.GetAllowedViews()));
    CheckDlgButton(IDC_TRAILING, m_Calendar.GetShowTrailingDates() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_TODAYBUTTON, m_Calendar.GetShowTodayButton() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_HIGHLIGHTTODAY, m_Calendar.GetHighlightToday() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_CLEARBUTTON, m_Calendar.GetCalendarClearButton() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_DROPONFOCUS, m_Fields[0].GetDropOnFocus() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_AUTOADVANCE, m_Fields[0].GetAutoAdvance() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_THEMES, m_Calendar.GetUseThemes() ? BST_CHECKED : BST_UNCHECKED);

    ShowSelection();
}

BOOL CMainDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    SetIcon(m_hIcon, TRUE);   // Set big icon
    SetIcon(m_hIcon, FALSE);  // Set small icon

    InitControls();
    SftDarkMode_ApplyToDialog(m_hWnd);
    Layout();
    CenterWindow();

    return TRUE;
}

void CMainDlg::OnOK()
{
    // Enter must not close the sample
}
