/****************************************************************************/
/* SftDate/DLL 2.0 - Date and Calendar Controls for C/C++                   */
/* Copyright (C) 2026  Softel vdm, Inc. All Rights Reserved.                */
/****************************************************************************/
/* SftDate/DLL 2.0 sample. Guide: https://softelvdm.com/Vault/Softelvdm.com/llms/SftDate-DLL-2.0.txt, API reference: https://softelvdm.com/Vault/Softelvdm.com/llms/SftDate-DLL-2.0-reference.txt - see AGENTS.md. */

#include "stdafx.h"
#include "EventViewer.h"

#include "MainDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char BASED_CODE THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSampleApp

BEGIN_MESSAGE_MAP(CSampleApp, CWinApp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// The one and only CSampleApp object

CSampleApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CSampleApp initialization

CSampleApp::CSampleApp()
{
}

BOOL CSampleApp::InitInstance()
{
    SftDarkMode_Init();                  /* Dark mode support */
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icc);
    CSftDate::RegisterApp();             /* Register with SftDate/DLL */

    CMainDlg dlg;
    m_pMainWnd = &dlg;
    dlg.DoModal();

    // Since the dialog has been closed, return FALSE so that we exit the
    //  application, rather than start the application's message pump.
    return FALSE;
}

/////////////////////////////////////////////////////////////////////////////
// CSampleApp termination

int CSampleApp::ExitInstance()
{
    CSftDate::UnregisterApp();           /* Unregister from SftDate/DLL */

    return CWinApp::ExitInstance();
}
