
// eVCUDiagAgent.cpp : Defines the class behaviors for the application.
//

#include "pch.h"
#include "framework.h"
#include "eVCUDiagAgent.h"
#include "eVCUDiagAgentDlg.h"
#include "VehicleSelectDlg.h"
#include "LicenseManager.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CeVCUDiagAgentApp

BEGIN_MESSAGE_MAP(CeVCUDiagAgentApp, CWinApp)
	ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
END_MESSAGE_MAP()


// CeVCUDiagAgentApp construction

CeVCUDiagAgentApp::CeVCUDiagAgentApp()
{
	// support Restart Manager
	m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_RESTART;

	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}


// The one and only CeVCUDiagAgentApp object

CeVCUDiagAgentApp theApp;


// CeVCUDiagAgentApp initialization

static ULONG_PTR s_gdiplusToken = 0;

BOOL CeVCUDiagAgentApp::InitInstance()
{
	Gdiplus::GdiplusStartupInput gdiplusInput;
	Gdiplus::GdiplusStartup(&s_gdiplusToken, &gdiplusInput, nullptr);
	// InitCommonControlsEx() is required on Windows XP if an application
	// manifest specifies use of ComCtl32.dll version 6 or later to enable
	// visual styles.  Otherwise, any window creation will fail.
	INITCOMMONCONTROLSEX InitCtrls;
	InitCtrls.dwSize = sizeof(InitCtrls);
	// Set this to include all the common control classes you want to use
	// in your application.
	InitCtrls.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&InitCtrls);

	CWinApp::InitInstance();

	// Extract canlib32.dll embedded in resources and load it
	{
		HRSRC hRes = FindResource(NULL, MAKEINTRESOURCE(IDR_CANLIB32_DLL), _T("RCDATA"));
		if (hRes)
		{
			HGLOBAL hGlobal  = LoadResource(NULL, hRes);
			LPVOID  pData    = LockResource(hGlobal);
			DWORD   dwSize   = SizeofResource(NULL, hRes);

			TCHAR szExeDir[MAX_PATH] = {};
			GetModuleFileName(NULL, szExeDir, MAX_PATH);
			for (int i = lstrlen(szExeDir) - 1; i >= 0; i--)
			{
				if (szExeDir[i] == _T('\\')) { szExeDir[i + 1] = _T('\0'); break; }
			}

			TCHAR szDllPath[MAX_PATH] = {};
			_tcscpy_s(szDllPath, szExeDir);
			_tcscat_s(szDllPath, _T("canlib32.dll"));

			HANDLE hFile = CreateFile(szDllPath, GENERIC_WRITE, 0, NULL,
			                          CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
			if (hFile != INVALID_HANDLE_VALUE)
			{
				DWORD dwWritten = 0;
				WriteFile(hFile, pData, dwSize, &dwWritten, NULL);
				CloseHandle(hFile);
			}
			LoadLibrary(szDllPath);
		}
	}

	AfxInitRichEdit2();


	AfxEnableControlContainer();

	// Create the shell manager, in case the dialog contains
	// any shell tree view or shell list view controls.
	CShellManager *pShellManager = new CShellManager;

	// Activate "Windows Native" visual manager for enabling themes in MFC controls
	CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerWindows));

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	// of your final executable, you should remove from the following
	// the specific initialization routines you do not need
	// Change the registry key under which our settings are stored
	// TODO: You should modify this string to be something appropriate
	// such as the name of your company or organization
	SetRegistryKey(_T("Local AppWizard-Generated Applications"));

	// ── 라이선스 확인 ────────────────────────────────────────────────────────
	{
		LicenseManager::Result licResult = LicenseManager::CheckLicense();

		if (licResult == LicenseManager::Result::ExpiringSoon)
		{
			CString expiryStr(LicenseManager::GetExpiryDateStr().c_str());
			CString msg;
			msg.Format(_T("라이선스 유효기간이 %s까지입니다.\n지금 연장 요청하시겠습니까?"), (LPCTSTR)expiryStr);
			if (AfxMessageBox(msg, MB_YESNO | MB_ICONWARNING) == IDYES)
			{
				if (LicenseManager::RenewLicense() == LicenseManager::Result::OK)
					AfxMessageBox(_T("라이선스가 연장되었습니다."), MB_OK | MB_ICONINFORMATION);
				else
					AfxMessageBox(_T("연장 요청에 실패했습니다.\n인터넷 연결을 확인하세요."), MB_OK | MB_ICONWARNING);
			}
			licResult = LicenseManager::Result::OK;
		}
		else if (licResult == LicenseManager::Result::Expired)
		{
			CString expiryStr(LicenseManager::GetExpiryDateStr().c_str());
			CString msg;
			msg.Format(_T("라이선스 유효기간이 %s에 만료되었습니다.\n연장 요청하시겠습니까?"), (LPCTSTR)expiryStr);
			if (AfxMessageBox(msg, MB_YESNO | MB_ICONERROR) == IDYES)
			{
				if (LicenseManager::RenewLicense() == LicenseManager::Result::OK)
				{
					AfxMessageBox(_T("라이선스가 연장되었습니다."), MB_OK | MB_ICONINFORMATION);
					licResult = LicenseManager::Result::OK;
				}
				else
				{
					AfxMessageBox(_T("연장 요청에 실패했습니다.\n구매처로 문의하세요."), MB_OK | MB_ICONERROR);
				}
			}
		}

		if (licResult != LicenseManager::Result::OK)
		{
			LPCTSTR msg = nullptr;
			switch (licResult)
			{
			case LicenseManager::Result::LimitExceeded:
				msg = _T("라이선스 허용 수량을 초과하였습니다.\n구매처로 문의하세요.");
				break;
			case LicenseManager::Result::CompanyNotFound:
				msg = _T("등록되지 않은 회사 코드입니다.\n구매처로 문의하세요.");
				break;
			case LicenseManager::Result::MappingError:
				msg = _T("이미 다른 회사로 등록된 PC입니다.\n구매처로 문의하세요.");
				break;
			case LicenseManager::Result::ServerUnreachable:
				msg = _T("미인증 PC입니다.\n인터넷에 연결한 후 다시 실행하세요.\n(최초 1회 인터넷 연결 필요)");
				break;
			case LicenseManager::Result::InvalidLicense:
				msg = _T("이 PC에 유효하지 않은 라이선스 파일입니다.\n구매처로 문의하세요.");
				break;
			case LicenseManager::Result::Expired:
				msg = _T("라이선스가 만료되었습니다.\n구매처로 문의하세요.");
				break;
			default:
				msg = _T("라이선스 확인에 실패했습니다.");
				break;
			}
			AfxMessageBox(msg, MB_OK | MB_ICONERROR);
			if (pShellManager != nullptr) delete pShellManager;
			if (s_gdiplusToken) Gdiplus::GdiplusShutdown(s_gdiplusToken);
			return FALSE;
		}
	}

	CVehicleSelectDlg vehicleDlg;
	if (vehicleDlg.DoModal() != IDOK)
	{
		if (pShellManager != nullptr)
			delete pShellManager;
		return FALSE;
	}

	CeVCUDiagAgentDlg dlg;
	dlg.m_nBmsType = vehicleDlg.m_nBmsType;
	dlg.m_nObcType = vehicleDlg.m_nObcType;
	dlg.m_nMcuType = vehicleDlg.m_nMcuType;
	dlg.m_nLdcType = vehicleDlg.m_nLdcType;
	m_pMainWnd = &dlg;
	INT_PTR nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}
	else if (nResponse == -1)
	{
		TRACE(traceAppMsg, 0, "Warning: dialog creation failed, so application is terminating unexpectedly.\n");
		TRACE(traceAppMsg, 0, "Warning: if you are using MFC controls on the dialog, you cannot #define _AFX_NO_MFC_CONTROLS_IN_DIALOGS.\n");
	}

	// Delete the shell manager created above.
	if (pShellManager != nullptr)
	{
		delete pShellManager;
	}

#if !defined(_AFXDLL) && !defined(_AFX_NO_MFC_CONTROLS_IN_DIALOGS)
	ControlBarCleanUp();
#endif

	if (s_gdiplusToken)
		Gdiplus::GdiplusShutdown(s_gdiplusToken);

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}

