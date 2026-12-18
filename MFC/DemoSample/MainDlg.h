/****************************************************************************/
/* SftDate/DLL 2.0 - Date and Calendar Controls for C/C++                   */
/* Copyright (C) 2026  Softel vdm, Inc. All Rights Reserved.                */
/****************************************************************************/

#include "resource.h"

/////////////////////////////////////////////////////////////////////////////
// CMainDlg dialog

class CMainDlg : public CDialog
{
public:
    CMainDlg(CWnd* pParent = NULL);

    enum { IDD = IDD_MAIN };
    enum { FIELDS = 10, CONTROLS = FIELDS + 1 };    // the fields and the calendar
    CSftDate     m_Fields[FIELDS];
    CSftCalendar m_Calendar;

protected:
    HICON m_hIcon;
    SYSTEMTIME m_minDate, m_maxDate;    // the controls' own limits

    CSftDateBase& Control(int i) { return i < FIELDS ? (CSftDateBase&) m_Fields[i] : (CSftDateBase&) m_Calendar; }
    int CurSel(int id);
    void InitControls();
    void Layout();
    void ShowSelection();
    CString FormatLongDate(const SYSTEMTIME& date);
    void SetHolidays(BOOL fShow);

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);

    afx_msg void OnOption(UINT id);
    afx_msg void OnDayFormatting(UINT id, NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDarkModeChanged(UINT id, NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnCalendarChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnCalendarDpiChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg LRESULT OnDpiChanged(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnAppLayout(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////
