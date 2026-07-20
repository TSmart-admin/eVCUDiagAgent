
// eVCUDiagAgentDlg.cpp : implementation file
//

#include "pch.h"
#include "framework.h"
#include "eVCUDiagAgent.h"
#include "eVCUDiagAgentDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CeVCUDiagAgentDlg dialog

CeVCUDiagAgentDlg::CeVCUDiagAgentDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_EVCUDIAGAGENT_DIALOG, pParent),
	m_xCcp(&m_xCanComm, &m_xLog),
	m_totalBytes(),
	m_bytesSent(),
	m_pDownloadDlg(nullptr),
	m_pIOCtrlDlg(nullptr),
	m_lDevice_type(-1),
	m_lDevice_ch(0),
	m_lDevice_speed(0),
	m_hLogoBitmap(nullptr),
	m_hTscanBitmap(nullptr),
	m_lTscanRightMargin(0),
	m_lTscanBottomMargin(0),
	m_szTscanLast({0,0})
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

	m_pDlgFont = new CFont;
	m_pDlgFont->CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
		OUT_CHARACTER_PRECIS, CLIP_CHARACTER_PRECIS, DEFAULT_QUALITY,
		DEFAULT_PITCH | FF_DONTCARE, L"Tahoma");

	m_pLogFont = new CFont;
	m_pLogFont->CreateFont(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
		OUT_CHARACTER_PRECIS, CLIP_CHARACTER_PRECIS, DEFAULT_QUALITY,
		DEFAULT_PITCH | FF_DONTCARE, L"Consolas");

	m_dwTxId = ReadProfileUInt(L"CAN", L"TxId", L"0x7E0", &m_strTxId);
	m_dwRxId = ReadProfileUInt(L"CAN", L"RxId", L"0x7E8", &m_strRxId);;
	m_dwStationId = ReadProfileUInt(L"CAN", L"Station", L"0x0000", &m_strStationId);

	m_xCcp.m_dwTxId = m_dwTxId;
	m_xCcp.m_dwRxId = m_dwRxId;
	m_xCcp.m_dwStationId = m_dwStationId;
}

void CeVCUDiagAgentDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_TAB_MAIN, m_tab);
	DDX_Control(pDX, IDC_RICHEDIT2_LOG, m_editLog);
	DDX_Control(pDX, IDC_BUTTON_TEST, m_btnTest);
}

BEGIN_MESSAGE_MAP(CeVCUDiagAgentDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_SIZE()
	ON_NOTIFY(TCN_SELCHANGE, IDC_TAB_MAIN, &CeVCUDiagAgentDlg::OnTcnSelchangeTabMain)
	ON_EN_CHANGE(IDC_RICHEDIT2_LOG, &CeVCUDiagAgentDlg::OnEnChangeRichedit2Log)
	ON_COMMAND(ID_TARGET_CONNECT, &CeVCUDiagAgentDlg::OnTargetConnect)
	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_COMMAND(ID_TARGET_DISCONNECT, &CeVCUDiagAgentDlg::OnTargetDisconnect)
	ON_BN_CLICKED(IDC_BUTTON_TEST, &CeVCUDiagAgentDlg::OnBnClickedButtonTest)
	ON_COMMAND(ID_DOWNLOAD_VCUDOWNLOAD, &CeVCUDiagAgentDlg::OnDownloadVcudownload)
	ON_COMMAND(ID_IO_CONTROL, &CeVCUDiagAgentDlg::OnIoControl)
	ON_COMMAND(ID_REGINFO_READ,   &CeVCUDiagAgentDlg::OnRegInfoRead)
	ON_COMMAND(ID_REGINFO_WRITE,  &CeVCUDiagAgentDlg::OnRegInfoWrite)
	ON_COMMAND(ID_REGINFO_MODIFY, &CeVCUDiagAgentDlg::OnRegInfoModify)

	ON_MESSAGE(WM_CAN_RESPONSE, OnCcpResponse)
	ON_MESSAGE(WM_UPDATE_PROGRESS, OnUpdateProgress)
//blee@260629 1V04
	ON_MESSAGE(WM_UPDATE_DOWNLOAD_STAT, OnUpdateDownloadStat)
END_MESSAGE_MAP()


// CeVCUDiagAgentDlg message handlers

BOOL CeVCUDiagAgentDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	SetWindowText(_T("T-scan Plus "_E_VERSION_));

	m_xLog.AttachRichEdit(&m_editLog);

	// Save window postions and margins(for resizing)
	GetClientRect(&m_rcDlgPos);

	m_tab.GetWindowRect(&m_rcTabPos);
	ScreenToClient(&m_rcTabPos);

	m_editLog.GetWindowRect(&m_rcDebugPos);
	ScreenToClient(&m_rcDebugPos);

	m_btnTest.GetWindowRect(&m_rcTestBtnPos);
	ScreenToClient(&m_rcTestBtnPos);
	m_lTestBtnVMargin = m_rcDlgPos.bottom - m_rcTestBtnPos.bottom; // For bottom alignment

	GetDlgItem(IDC_CHECK_LOG)->GetWindowRect(&m_rcLogChbxPos);
	ScreenToClient(&m_rcLogChbxPos);
	m_lLogChbxVMargin = m_rcDlgPos.bottom - m_rcLogChbxPos.bottom; // For bottom alignment

	// 로고 컨트롤 숨김
	GetDlgItem(IDC_STATIC_LOGO)->ShowWindow(SW_HIDE);

	// T-Scan Plus 이미지 패널 위치 추적 및 초기 로딩
	{
		CWnd* pTscan = GetDlgItem(IDC_STATIC_TSCAN);
		if (pTscan)
		{
			pTscan->GetWindowRect(&m_rcTscanPos);
			ScreenToClient(&m_rcTscanPos);
			m_lTscanRightMargin  = m_rcDlgPos.right  - m_rcTscanPos.right;
			m_lTscanBottomMargin = m_rcDlgPos.bottom - m_rcTscanPos.bottom;
			CRect rc;
			pTscan->GetClientRect(&rc);
			prvRefreshTscanImage(rc.Width(), rc.Height());
		}
	}

	//*------------------------------------------------ Add tab items */
	m_tab.InsertItem(0, L"DTC");
	m_tab.InsertItem(1, L"Sensor Data");

	// Create child dialogs (parent = tab)
	m_dtcDlg.Create(IDD_DTC_DLG, &m_tab);
	m_dtcDlg.m_pMainDlg = this;
	m_dtcDlg.UpdateCheckboxAvailability(m_nBmsType, m_nObcType, m_nMcuType, m_nLdcType);
	m_sensorDlg.Create(IDD_SENSOR_DLG, &m_tab);
	m_sensorDlg.m_pMainDlg = this;

	// Position inside tab client area
	CRect rc;
	m_tab.GetClientRect(&rc);
	m_tab.AdjustRect(FALSE, &rc); // get display area

	m_dtcDlg.MoveWindow(rc);
	m_sensorDlg.MoveWindow(rc);

	// Show first tab only
	m_dtcDlg.ShowWindow(SW_SHOW);
	m_sensorDlg.ShowWindow(SW_HIDE);

	m_editLog.SetBackgroundColor(FALSE, ::GetSysColor(COLOR_WINDOW));
	m_editLog.SetReadOnly(TRUE);
	m_editLog.ModifyStyle(WS_TABSTOP, 0);

	// Font settings
	m_editLog.SetFont(m_pLogFont);
	GetDlgItem(IDC_CHECK_LOG)->SetFont(m_pDlgFont);

	// 50ms flush timer
	m_pLogTimer = SetTimer(1, 50, nullptr);

	m_xModel = std::make_shared<CModel>();

	// CANlib initialization
	canInitializeLibrary();  

	m_editLog.SendMessage(EM_EXLIMITTEXT, 0, 10 * 1024 * 1024);

	m_xCanComm.m_hOwnerWnd = this->GetSafeHwnd();
	m_xCanComm.m_uiRcvMsgId = WM_CAN_RESPONSE;

//blee@260629 1V04
	m_xCcp.m_hOwnerWnd = this->GetSafeHwnd();

	((CButton*)GetDlgItem(IDC_CHECK_LOG))->SetCheck(TRUE);

	{
		auto typeStr = [](VehicleType t) -> LPCTSTR {
			switch (t) {
			case VEHICLE_YF_SONATA: return _T("YF Sonata");
			case VEHICLE_SM3:       return _T("SM3");
			case VEHICLE_KONA:      return _T("KONA");
			default:                return _T("None");
			}
		};
		Printf("[INFO] BMS:%s  OBC:%s  MCU:%s  LDC:%s\r\n",
			typeStr(m_nBmsType), typeStr(m_nObcType), typeStr(m_nMcuType), typeStr(m_nLdcType));
	}

	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CeVCUDiagAgentDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CeVCUDiagAgentDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CeVCUDiagAgentDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);

	// TODO: Add your message handler code here
	if (!::IsWindow(m_tab.GetSafeHwnd()))
		return;

	int deltax = cx - m_rcDlgPos.Width();
	int deltay = cy - m_rcDlgPos.Height();

	// 이미지 패널 너비/우측 여백 기준으로 좌측 영역 최대 우측 경계 계산
	int tscanPanelW = m_rcTscanPos.IsRectEmpty() ? 0 : (m_rcTscanPos.Width() + 4);
	int leftMaxRight = cx - m_lTscanRightMargin - tscanPanelW;

	// Resize tab (높이 성장, 너비는 이미지 패널 직전까지)
	CRect nue = m_rcTabPos;
	nue.right  = leftMaxRight;
	nue.bottom += deltay;
	m_tab.MoveWindow(nue);

	// Resize log (높이/위치 성장, 너비는 이미지 패널 직전까지)
	nue = m_rcDebugPos;
	nue.right  = leftMaxRight;
	nue.top    += deltay;
	nue.bottom += deltay;
	m_editLog.MoveWindow(nue);

	// 이미지 패널: 우측 정렬, 높이는 다이얼로그에 맞춰 성장
	if (!m_rcTscanPos.IsRectEmpty())
	{
		CRect tsNue;
		tsNue.right  = cx - m_lTscanRightMargin;
		tsNue.left   = tsNue.right - m_rcTscanPos.Width();
		tsNue.top    = m_rcTscanPos.top;
		tsNue.bottom = cy - m_lTscanBottomMargin;
		GetDlgItem(IDC_STATIC_TSCAN)->MoveWindow(tsNue);
		int w = tsNue.Width(), h = tsNue.Height();
		if (w != m_szTscanLast.cx || h != m_szTscanLast.cy)
			prvRefreshTscanImage(w, h);
	}

	// alignment items
	CRect cli;
	int width;
	int height;

	GetClientRect(&cli);

	// 'TEST' button: bottom alignment
	width = m_rcTestBtnPos.Width();
	height = m_rcTestBtnPos.Height();
	nue.left = m_rcTestBtnPos.left;
	nue.top = cli.bottom - m_lTestBtnVMargin - height;
	nue.right = nue.left + width;
	nue.bottom = nue.top + height;
	m_btnTest.MoveWindow(nue);

	// 'LOG' Check Box: bottom alignment
	width = m_rcLogChbxPos.Width();
	height = m_rcLogChbxPos.Height();
	nue.left = m_rcLogChbxPos.left;
	nue.top = cli.bottom - m_lLogChbxVMargin - height;
	nue.right = nue.left + width;
	nue.bottom = nue.top + height;
	GetDlgItem(IDC_CHECK_LOG)->MoveWindow(nue);

	// Resize child dialogs to fit tab area
	CRect rc;
	m_tab.GetClientRect(&rc);
	m_tab.AdjustRect(FALSE, &rc);

	m_dtcDlg.MoveWindow(rc);
	m_sensorDlg.MoveWindow(rc);
}

void CeVCUDiagAgentDlg::OnTcnSelchangeTabMain(NMHDR* pNMHDR, LRESULT* pResult)
{
	// TODO: Add your control notification handler code here
	int sel = m_tab.GetCurSel();

	// Sensor Data 탭 비활성화 — 기능 구현 전까지 진입 차단
	if (sel == 1)
	{
		m_tab.SetCurSel(0);
		sel = 0;
	}

	m_dtcDlg.ShowWindow(sel == 0 ? SW_SHOW : SW_HIDE);
	m_sensorDlg.ShowWindow(sel == 1 ? SW_SHOW : SW_HIDE);

	if (sel == 1 && !m_xPending7DFResps.empty())
	{
		// 아직 응답 안 한 ECU가 있으면 7DF 주기 전송 재개
		m_bWaitResponse7EC = true;
		m_uPeriodicTxTimer = SetTimer(2000, 1000, nullptr);
	}

	*pResult = 0;
}

void CeVCUDiagAgentDlg::OnEnChangeRichedit2Log()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}

void CeVCUDiagAgentDlg::OnTimer(UINT_PTR nIDEvent)
{
	// TODO: Add your message handler code here and/or call default
	if (nIDEvent == 1)
	{
		m_xLog.FlushLogQueue();
	}
	else if (nIDEvent == 1001)
	{
		// TesterPresent 주기 전송: 활성화된 ECU에만 전송
		// 응답 없으면 noRespTicks 증가 → 3초 초과 시 "Connect Fail" 로그 후 제거

		// 체크박스 초기 확인: 2회 전송 후 무조건 중단
		for (auto it = m_xTpEcus.begin(); it != m_xTpEcus.end(); )
		{
			if (it->sentCount < 2)
			{
				std::vector<uint8_t> tp = { 0x02, 0x3E, it->subFunc, 0x00, 0x00, 0x00, 0x00, 0x00 };
				m_xCanComm.SendFrame(tp, it->txId);
				it->sentCount++;
				++it;
			}
			else
			{
				// 2회 완료 → 결과 평가 후 제거
				if (!it->confirmed)
					CPrintf(LOG_COLOR_ERROR, "[Connect Fail] No TesterPresent response from 0x%03lX\r\n", it->rxId);
				it = m_xTpEcus.erase(it);
			}
		}

		if (m_xTpEcus.empty() && m_uPeriodicTxTimer != 0)
		{
			KillTimer(m_uPeriodicTxTimer);
			m_uPeriodicTxTimer = 0;
		}
	}
	else if (nIDEvent == 2000)		//SensorData
	{
		if (m_bWaitResponse7EC)
		{
			m_n7DFRetryCount++;
			if (m_n7DFRetryCount >= 5)
			{
				m_bWaitResponse7EC = false;
				KillTimer(m_uPeriodicTxTimer);
				m_uPeriodicTxTimer = 0;
				m_xPending7DFResps.clear();
				Printf("[INFO] 0x7DF timeout: proceeding with responded ECUs\r\n");
			}
			else
			{
				std::vector<uint8_t> payload = { 0x02, 0x10, 0x81, 0x00, 0x00, 0x00, 0x00, 0x00 };
				SendCanFrameFromChild(0x7DF, payload);
			}
		}
	}
	else if (nIDEvent == 3001)  // SM3 StopDiagnosisSession 응답 타임아웃
	{
		Printf("[SM3] StopDiagnosisSession timeout, disconnecting anyway\r\n");
		prvDoDisconnect();
	}

	CDialogEx::OnTimer(nIDEvent);
}

void CeVCUDiagAgentDlg::OnDestroy()
{
	CDialogEx::OnDestroy();

	// TODO: Add your message handler code here
	if (m_pLogTimer != 0)
	{
		KillTimer(m_pLogTimer);
		m_pLogTimer = 0;
	}

	if (m_uPeriodicTxTimer != 0)
	{
		KillTimer(m_uPeriodicTxTimer);
		m_uPeriodicTxTimer = 0;
	}

	if (m_hLogoBitmap)
	{
		DeleteObject(m_hLogoBitmap);
		m_hLogoBitmap = nullptr;
	}

	if (m_hTscanBitmap)
	{
		DeleteObject(m_hTscanBitmap);
		m_hTscanBitmap = nullptr;
	}
}

void CeVCUDiagAgentDlg::prvRefreshTscanImage(int w, int h)
{
	CWnd* pCtrl = GetDlgItem(IDC_STATIC_TSCAN);
	if (!pCtrl || w <= 0 || h <= 0) return;

	if (m_hTscanBitmap)
	{
		((CStatic*)pCtrl)->SetBitmap(NULL);
		DeleteObject(m_hTscanBitmap);
		m_hTscanBitmap = nullptr;
	}

	HRSRC hRes = FindResource(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_TSCANPLUS_PNG), _T("PNG"));
	if (!hRes) return;

	HGLOBAL hGlobal = LoadResource(AfxGetInstanceHandle(), hRes);
	LPVOID pRawData = LockResource(hGlobal);
	DWORD dwSize = SizeofResource(AfxGetInstanceHandle(), hRes);

	HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, dwSize);
	LPVOID pMem = GlobalLock(hMem);
	memcpy(pMem, pRawData, dwSize);
	GlobalUnlock(hMem);

	IStream* pStream = nullptr;
	CreateStreamOnHGlobal(hMem, TRUE, &pStream);

	// GDI+ 고품질 보간으로 렌더링
	Gdiplus::Bitmap* pBmp = Gdiplus::Bitmap::FromStream(pStream);
	pStream->Release();
	if (!pBmp || pBmp->GetLastStatus() != Gdiplus::Ok) { delete pBmp; return; }

	HDC hScreenDC = ::GetDC(NULL);
	HDC hMemDC    = CreateCompatibleDC(hScreenDC);
	m_hTscanBitmap = CreateCompatibleBitmap(hScreenDC, w, h);
	HBITMAP hOldBmp = (HBITMAP)SelectObject(hMemDC, m_hTscanBitmap);

	Gdiplus::Graphics g(hMemDC);
	COLORREF bg = ::GetSysColor(COLOR_3DFACE);
	Gdiplus::SolidBrush bgBrush(Gdiplus::Color(GetRValue(bg), GetGValue(bg), GetBValue(bg)));
	g.FillRectangle(&bgBrush, 0, 0, w, h);

	g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
	g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
	g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

	int srcW = (int)pBmp->GetWidth(), srcH = (int)pBmp->GetHeight();
	float ratioW = (float)w / srcW, ratioH = (float)h / srcH;
	float ratio  = ratioW < ratioH ? ratioW : ratioH;
	int drawW = (int)(srcW * ratio), drawH = (int)(srcH * ratio);
	int drawX = (w - drawW) / 2,    drawY = (h - drawH) / 2;

	g.DrawImage(pBmp, drawX, drawY, drawW, drawH);
	delete pBmp;

	SelectObject(hMemDC, hOldBmp);
	DeleteDC(hMemDC);
	::ReleaseDC(NULL, hScreenDC);

	((CStatic*)pCtrl)->SetBitmap(m_hTscanBitmap);
	m_szTscanLast = { w, h };
}

void CeVCUDiagAgentDlg::OnTargetDisconnect()
{
	m_bWaitResponse7EC = false;
	m_xPending7DFResps.clear();
	ClearTpEcus();

	if (m_nBmsType == VEHICLE_SM3)
	{
		std::vector<uint8_t> stopSession = { 0x02, 0x10, 0x81, 0x00, 0x00, 0x00, 0x00, 0x00 };
		SendCanFrameFromChild(0x79B, stopSession);
		Printf("[SM3] StopDiagnosisSession sent, waiting response...\r\n");
		m_bWaitingSm3Disconnect = true;
		SetTimer(3001, 2000, nullptr);
		return;
	}

	prvDoDisconnect();
}

void CeVCUDiagAgentDlg::prvDoDisconnect()
{
	m_bWaitingSm3Disconnect = false;
	KillTimer(3001);
	m_xCanComm.Close();
	Printf("Device disconnected.\r\n");
	m_lDevice_type = -1;
	m_lDevice_ch = 0;
	m_lDevice_speed = 0;
}

void CeVCUDiagAgentDlg::OnBnClickedButtonTest()
{
	// TODO: Add your control notification handler code here
	m_xCanComm.SendData((BYTE*)"\x01\x02\x03\x04\x05\x06\x07\x08", 8, m_dwTxId);
}

void CeVCUDiagAgentDlg::OnDownloadVcudownload()
{
	if (m_pDownloadDlg == nullptr)
	{
		m_pDownloadDlg = new CDownloadDlg;
		m_pDownloadDlg->m_pMainDlg = this;
		m_pDownloadDlg->Create(IDD_DOWNLOAD_DLG, nullptr);
		m_pDownloadDlg->ShowWindow(SW_SHOW);
	}
	else
	{
		if (::IsWindow(m_pDownloadDlg->GetSafeHwnd()))
		{
			m_pDownloadDlg->ShowWindow(SW_RESTORE);
			m_pDownloadDlg->SetForegroundWindow();
		}
		else
		{
			// Handle already-destroyed download dialog pointer
			m_pDownloadDlg = nullptr;
			OnDownloadVcudownload(); // Reopen
		}
	}
}

void CeVCUDiagAgentDlg::OnTargetConnect()
{
	// TODO: Add your command handler code here
	CConnectDlg dlg;

	m_lDevice_type = -1;
	m_lDevice_ch = 0;
	m_lDevice_speed = 0;

	if (dlg.DoModal() == IDOK)
	{
		do
		{
			if ((dlg.m_lDeviceType != (LONG)CCanComm::DeviceType::Kvaser) 
					&& (dlg.m_lDeviceType != (LONG)CCanComm::DeviceType::xTM32_CDC))
			{
				CPrintf(LOG_COLOR_ERROR, "Unsupported device type. TYPE=%d\r\n", dlg.m_lDeviceType);
				break;
			}

			if (dlg.m_lDeviceType == (LONG)CCanComm::DeviceType::Kvaser)
			{
				int channel;
				long baudrate;

				channel = (int)dlg.m_lChannel;
				m_lDevice_ch = channel;
				switch (dlg.m_lBitrate)
				{
				case 1000000: baudrate = BAUD_1M; break;
				default:
				case 500000:  baudrate = BAUD_500K; break;
				case 250000:  baudrate = BAUD_250K; break;
				case 125000:  baudrate = BAUD_125K; break;
				case 100000:  baudrate = BAUD_100K; break;
				case 62000:   baudrate = BAUD_62K; break;
				case 50000:   baudrate = BAUD_50K; break;
				case 83000:   baudrate = BAUD_83K; break;
				}
				m_lDevice_speed = dlg.m_lBitrate;

				if (!m_xCanComm.Init(CCanComm::DeviceType::Kvaser, channel, baudrate)) {
					CPrintf(LOG_COLOR_WARN, "CAN init failed! Check device connection.\r\n");
					break;
				}
				Printf("Kvaser CAN init OK! (CH: %d, %d bps)\r\n", channel, dlg.m_lBitrate);
				m_lDevice_type = (int)CCanComm::DeviceType::Kvaser;

				// ECU 타입별로 7DF 응답 대기 세트 구성
				m_xPending7DFResps.clear();
				m_n7DFRetryCount = 0;
				if (m_nBmsType == VEHICLE_YF_SONATA) m_xPending7DFResps.insert(0x7EC);
				if (m_nObcType  == VEHICLE_KONA)     m_xPending7DFResps.insert(0x7ED);
				if (m_nMcuType  != VEHICLE_NONE)     m_xPending7DFResps.insert(0x7EB);
				if (m_nLdcType  != VEHICLE_NONE)     m_xPending7DFResps.insert(0x7EE);
				if (!m_xPending7DFResps.empty())
				{
					m_bWaitResponse7EC = true;
					m_uPeriodicTxTimer = SetTimer(2000, 1000, nullptr);
				}
			}
			else
			{
				int channel = (int)dlg.m_lChannel;
				m_lDevice_ch = channel;

				if (!m_xCanComm.Init(CCanComm::DeviceType::xTM32_CDC, channel, 0)) {
					CPrintf(LOG_COLOR_WARN, "CAN init failed! Check device connection. (COM %d)\r\n", channel);
					break;
				}
				Printf("CDC CAN init OK! (COM %d)\r\n", channel);
				m_lDevice_type = (int)CCanComm::DeviceType::xTM32_CDC;

				m_lDevice_speed = 115200;
			}

#if 0
			m_xCanComm.SetResponseCallback(
				[this](long id, const std::vector<uint8_t>& payload) {
					this->HandleCanResponse(id, payload);
				});
#endif
			m_xCcp.CreateTimerResponseTimeout(m_xModel->GetCcpConfig()->GetTimeout());
			m_xCcp.CreateTimerTriggerSendNextCommandInQueue();
		} while (0);
	}
}

uint32_t CeVCUDiagAgentDlg::ReadProfileUInt(LPCTSTR section, LPCTSTR key, LPCTSTR defaultValue, CString* pOutString)
{
	CString str = AfxGetApp()->GetProfileString(section, key, defaultValue);

	if (pOutString)
		*pOutString = str;   // Store original value string

	try
	{
		return static_cast<uint32_t>(std::stoul(std::wstring(str), nullptr, 0));
	}
	catch (...)
	{
		return static_cast<uint32_t>(std::stoul(std::wstring(defaultValue), nullptr, 0));
	}
}

void CeVCUDiagAgentDlg::WriteProfileUInt(LPCTSTR section, LPCTSTR key, uint32_t value)
{
	CString str;
	str.Format(L"0x%X", value);

	AfxGetApp()->WriteProfileString(section, key, str);
}

void CeVCUDiagAgentDlg::WriteProfileStringValue(LPCTSTR section, LPCTSTR key, const CString& value)
{
	AfxGetApp()->WriteProfileString(section, key, value);
}

void CeVCUDiagAgentDlg::CheckCanIdSet(void)
{
	USES_CONVERSION; // Required for CT2A macro
	try {

		unsigned long txId = std::stoul(std::string(CT2A(m_strTxId)), nullptr, 0);
		unsigned long rxId = std::stoul(std::string(CT2A(m_strRxId)), nullptr, 0);
		unsigned long stationId = std::stoul(std::string(CT2A(m_strStationId)), nullptr, 0);

		if (m_dwTxId != txId)
		{
			m_dwTxId = txId;
			WriteProfileStringValue(_T("CAN"), _T("TxId"), m_strTxId);
		}

		if (m_dwRxId != rxId)
		{
			m_dwRxId = rxId;
			WriteProfileStringValue(_T("CAN"), _T("RxId"), m_strRxId);
		}

		if (m_dwStationId != stationId)
		{
			m_dwStationId = stationId;
			WriteProfileStringValue(_T("CAN"), _T("Station"), m_strStationId);
		}
	}
	catch (const std::exception&) 
	{
		CPrintf(LOG_COLOR_ERROR, "CAN ID format error. Ex: 0x7E0 or 2016\n");
	}

	m_xCcp.m_dwTxId = m_dwTxId;
	m_xCcp.m_dwRxId = m_dwRxId;
	m_xCcp.m_dwStationId = m_dwStationId;
}

void CeVCUDiagAgentDlg::HandleCanResponse(long canId, const std::vector<uint8_t>& payload)
{
//blee@260629 1V04 아래로 위치 이동
//del	if (m_xCcp.m_pxTimerResponseTimeout != nullptr) m_xCcp.m_pxTimerResponseTimeout->Stop();

	if (canId != m_dwRxId)
	{
		Printf("Unexpected RX ID=%xh\r\n", canId);
		return;
	}

	if (payload.size() < 3)
	{
		CPrintf(LOG_COLOR_ERROR, "Response payload(%d) is too short.\r\n", payload.size());
		return;
	}

//blee@260629 1V04
	if (m_xCcp.m_pxTimerResponseTimeout != nullptr) m_xCcp.m_pxTimerResponseTimeout->Stop();


	BYTE crmStart = payload[0];	// 0xFF
	BYTE status = payload[1];	// 0x00 (CRC_OK)
	BYTE ctrEcho = payload[2];	// ctr we sent

	// Log output
#if SHOW_RAW_LOG
	CPrintf(LOG_COLOR_DEBUG, "RX >> [ID: 0x%03X] DLC=%zu : ", canId, payload.size());

	CString strLog;
	for (size_t i = 0; i < payload.size(); ++i)
	{
		CString byteStr;
		byteStr.Format(_T(" 0x%02X"), payload[i]);
		strLog += byteStr;
	}
	Printf("%s\r\n", strLog);

	Printf("Response data: CRM=0x%02X, STATUS=0x%02X, CTR=0x%02X\r\n", crmStart, status, ctrEcho);
#endif

//blee@260629 1V04
#ifdef DEBUG_PACKET
	{
		CString strText;
		for (size_t i = 0; i < payload.size(); ++i)
		{
			CString byteStr;
			byteStr.Format(_T(" 0x%02X"), payload[i]);
			strText += byteStr;
		}

		WRITE_PAK_LOG((&m_xLog), "[%010u] ", ::GetTickCount());
		WRITE_PAK_LOG((&m_xLog), "RX: % 03X ", canId);
		WRITE_PAK_LOG((&m_xLog), "%s\r\n", strText);
	}
#endif

	if (crmStart == 0xFF && status == 0x00) 
	{
		m_xCcp.m_xLastCommandRequest.m_lRetryCnt = 0;

		switch (m_xCcp.m_xLastCommandRequest.GetCmd())
		{
		case CCP_CMD::CONNECT:
		{
			Printf("Connected to ECU.\r\n");
		}
		break;
		case CCP_CMD::SET_MTA:
			Printf("SET_MTA OK.\r\n");
			break;
		case CCP_CMD::PROGRAM6:
		{
			m_bytesSent += 6; // size byte

			int percent = (m_totalBytes > 0) ? (int)((double)m_bytesSent * 100.0 / m_totalBytes) : 0;

			CString str;
			str.Format(_T("%d %%"), percent);

			if (m_pDownloadDlg && ::IsWindow(m_pDownloadDlg->GetSafeHwnd()))
				PostMessage(WM_UPDATE_PROGRESS, percent, 0);

			//Printf("Program complete.\r\n");
		}
		break;
		case CCP_CMD::PROGRAM:
		{
//blee@260629 1V04
			const CArray<BYTE, BYTE>& req = m_xCcp.m_xLastCommandRequest.GetPayload();

			int programmedBytes = 0;

			if (req.GetSize() >= 3)
				programmedBytes = req[2];

			m_bytesSent += programmedBytes;

			int percent = (m_totalBytes > 0) ? (int)((double)m_bytesSent * 100.0 / (double)m_totalBytes) : 0;

			if (percent > 100)
				percent = 100;

			if (m_pDownloadDlg && ::IsWindow(m_pDownloadDlg->GetSafeHwnd())) 
				PostMessage(WM_UPDATE_PROGRESS, percent, 0);
//End of (blee@260629 1V04)

			//Printf("Program complete.\r\n");
		}
		break;
		case CCP_CMD::DNLOAD:
			break;
		case CCP_CMD::DISCONNECT:
			Printf("DISCONNECT OK\r\n");
			break;
//blee@260629 1V04
		case CCP_CMD::EXCHANGE_ID:
			Printf("EXCHANGE_ID 완료\r\n");
			break;
		case CCP_CMD::CLEAR_MEMORY:
			Printf("CLEAR_MEMORY 완료\r\n");
			break;
		case CCP_CMD::GET_CCP_VERSION:
			{
				Printf("GET_CCP_VERSION 완료\r\n");

				if (::IsWindow(GetSafeHwnd())) 
					PostMessage(WM_UPDATE_DOWNLOAD_STAT, 0, reinterpret_cast<LPARAM>(new CString(_T(STRING_DOWNLOAD_START))));
			}
			break;
		case CCP_CMD::GET_ACTIVE_CAL_PAGE:
			Printf("GET_ACTIVE_CAL_PAGE 완료\r\n");
			break;
		case CCP_CMD::GET_S_STATUS:
			Printf("GET_S_STATUS 완료\r\n");
			break;
		case CCP_CMD::SELECT_CAL_PAGE:
			Printf("SELECT_CAL_PAGE 완료\r\n");
			break;
		case CCP_CMD::UPLOAD:
			Printf("UPLOAD 완료\r\n");
			break;
//End of (blee@260629 1V04)
		default:
			{
				CPrintf(LOG_COLOR_WARN, "Unexpected response (CMD=0x%02X)\r\n", m_xCcp.m_xLastCommandRequest.GetCmd());
			}
			break;
		}

		m_xCcp.EnableCommandQueue(true);
		m_xCcp.SendNextCommandInQueue(); // Auto-send next command
	}
	else 
	{
		CPrintf(LOG_COLOR_WARN, "ECU response is invalid.\r\n");
	}
}

static CString Timestamp()
{
	SYSTEMTIME st;
	GetLocalTime(&st);
	CString s;
	s.Format(_T("%02d:%02d:%02d.%03d"), st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
	return s;
}

LRESULT CeVCUDiagAgentDlg::OnCcpResponse(WPARAM wParam, LPARAM lParam)
{
	long canId = (long)wParam;
	std::vector<uint8_t>* payload = reinterpret_cast<std::vector<uint8_t>*>(lParam);

	if (payload == nullptr)
	{
		CPrintf(LOG_COLOR_ERROR, "[RX] payload is nullptr. ID: 0x%03lX\r\n", canId);
		return 0;
	}

	// TesterPresent 긍정 응답 판별 람다: [len] 7E xx 패턴 확인
	// UDS 규칙: 요청 SID(0x3E)에 0x40을 더하면 긍정 응답 SID(0x7E)
	// payload[0]은 ISO-TP 길이 바이트(01 또는 02)이므로 payload[1]만 0x7E 확인
	auto isTpPosResp = [&]() {
		return payload->size() >= 2 && (*payload)[1] == 0x7E;
	};

#if SHOW_RAW_LOG
	CString strLog;
	for (size_t i = 0; i < payload->size(); ++i)
	{
		CString byteStr;
		byteStr.Format(i == payload->size() - 1 ? _T("%02X") : _T("%02X "), (*payload)[i]);
		strLog += byteStr;
	}
#endif

	// TesterPresent 응답 수신 시 해당 ECU의 noRespTicks 리셋 (무응답 타임아웃 방지)
	auto resetTpNoResp = [&](unsigned long rxId) {
		for (auto& ecu : m_xTpEcus)
			if (ecu.rxId == rxId) { ecu.confirmed = true; break; }
	};

	// NRC 설명 반환 (02 7F [svcId] [nrcCode] 형식)
	auto nrcDesc = [](uint8_t code) -> const wchar_t* {
		switch (code) {
		case 0x10: return L"generalReject";
		case 0x11: return L"serviceNotSupported";
		case 0x12: return L"subFunctionNotSupported";
		case 0x13: return L"incorrectMessageLength";
		case 0x22: return L"conditionsNotCorrect";
		case 0x24: return L"requestSequenceError";
		case 0x31: return L"requestOutOfRange";
		case 0x33: return L"securityAccessDenied";
		case 0x35: return L"invalidKey";
		case 0x78: return L"responsePending";
		case 0x79: return L"transferSuspended";
		case 0x7E: return L"subFunctionNotSupportedInActiveSession";
		case 0x7F: return L"serviceNotSupportedInActiveSession";
		default:   return L"unknown";
		}
	};

	// NRC 수신 시 로그 출력 (TesterPresent 포함 모든 서비스)
	// DtcDlg가 IDLE일 때만 출력 - DTC 작업 중이면 DtcDlg의 NRC 핸들러에서 처리
	auto checkNrc = [&]() {
		if (payload->size() >= 4 && (*payload)[1] == 0x7F)
		{
			uint8_t nrcCode = (*payload)[3];
			if (nrcCode != 0x78 && m_dtcDlg.IsIdle())
				CPrintf(LOG_COLOR_ERROR, "Negative Response Code(%s)\r\n", nrcDesc(nrcCode));
		}
	};

	if (canId == 0x7EC)  // BMS
	{
		if (isTpPosResp())
		{
			resetTpNoResp(0x7EC);
			if (m_dtcDlg.IsWaitingForTpResponse())
				m_dtcDlg.OnBmsCanResponse(*payload);
			delete payload;
			return 0;
		}
		checkNrc();

#if SHOW_RAW_LOG
		CString strLog;
		for (size_t i = 0; i < payload->size(); ++i)
		{
			CString byteStr;
			byteStr.Format(i == payload->size() - 1 ? _T("%02X") : _T("%02X "), (*payload)[i]);
			strLog += byteStr;
		}
		Printf("[%s][RX] ID: 0x%03lX, DLC: %d, DATA: %s\r\n", Timestamp(), canId, (int)payload->size(), strLog);
#endif

		if (m_bWaitResponse7EC && payload->size() >= 3 && (*payload)[1] == 0x50 && (*payload)[2] == 0x81)
		{
			m_xPending7DFResps.erase(0x7EC);
			if (m_xPending7DFResps.empty())
			{
				m_bWaitResponse7EC = false;
				KillTimer(m_uPeriodicTxTimer);
				m_uPeriodicTxTimer = 0;
				Printf("[INFO] All ECUs responded, stop periodic TX\r\n");
			}
		}

		m_dtcDlg.OnBmsCanResponse(*payload);

		delete payload;
		return 0;
	}

	if (canId == 0x7ED)  // KONA OBC
	{
		// TP 긍정 응답 또는 TP NRC(OBC는 0x7F 3E XX로 응답) → 연결 확인 처리
		const bool isTpNrc = payload->size() >= 3 && (*payload)[1] == 0x7F && (*payload)[2] == 0x3E;
		if (isTpPosResp() || isTpNrc)
		{
			resetTpNoResp(0x7ED);
			delete payload;
			return 0;
		}

		checkNrc();
#if SHOW_RAW_LOG
		Printf("[%s][RX] ID: 0x%03lX, DLC: %d, DATA: %s\r\n", Timestamp(), canId, (int)payload->size(), strLog);
#endif

		if (m_bWaitResponse7EC && payload->size() >= 3 && (*payload)[1] == 0x50 && (*payload)[2] == 0x81)
		{
			m_xPending7DFResps.erase(0x7ED);
			if (m_xPending7DFResps.empty())
			{
				m_bWaitResponse7EC = false;
				KillTimer(m_uPeriodicTxTimer);
				m_uPeriodicTxTimer = 0;
				Printf("[INFO] All ECUs responded, stop periodic TX\r\n");
			}
		}

		m_dtcDlg.OnBmsCanResponse(*payload);
		delete payload;
		return 0;
	}

	if (canId == 0x7BB)  // SM3 BMS
	{
		if (isTpPosResp())
			resetTpNoResp(0x7BB);
		checkNrc();
#if SHOW_RAW_LOG
		Printf("[%s][RX] ID: 0x%03lX, DLC: %d, DATA: %s\r\n", Timestamp(), canId, (int)payload->size(), strLog);
#endif

		if (m_bWaitingSm3Disconnect && payload->size() >= 2 && (*payload)[1] == 0x50)
		{
			Printf("[SM3] StopDiagnosisSession response OK\r\n");
			delete payload;
			prvDoDisconnect();
			return 0;
		}

		m_dtcDlg.OnBmsCanResponse(*payload);
		delete payload;
		return 0;
	}

	if (canId == 0x7E8)  // VCU
	{
		if (m_pRegInfoDlg && ::IsWindow(m_pRegInfoDlg->GetSafeHwnd()) && m_pRegInfoDlg->IsWaiting())
		{
			m_pRegInfoDlg->OnCanResponse(*payload);
			delete payload;
			return 0;
		}
		checkNrc();
		if (!isTpPosResp())
		{
#if SHOW_RAW_LOG
			CString strLog;
			for (size_t i = 0; i < payload->size(); ++i)
			{
				CString b;
				b.Format(i == payload->size() - 1 ? _T("%02X") : _T("%02X "), (*payload)[i]);
				strLog += b;
			}
			Printf("[%s][RX] ID: 0x%03lX, DLC: %d, DATA: %s\r\n", Timestamp(), canId, (int)payload->size(), strLog);
#endif
		}
		delete payload;
		return 0;
	}

	if (canId == 0x7EE)  // LDC
	{
		if (isTpPosResp())
		{
			resetTpNoResp(0x7EE);
			if (m_dtcDlg.IsWaitingForTpResponse())
				m_dtcDlg.OnBmsCanResponse(*payload);
			delete payload;
			return 0;
		}
		if (m_bWaitResponse7EC && payload->size() >= 3 && (*payload)[1] == 0x50 && (*payload)[2] == 0x81)
		{
			m_xPending7DFResps.erase(0x7EE);
			if (m_xPending7DFResps.empty())
			{
				m_bWaitResponse7EC = false;
				KillTimer(m_uPeriodicTxTimer);
				m_uPeriodicTxTimer = 0;
				Printf("[INFO] All ECUs responded, stop periodic TX\r\n");
			}
		}
		checkNrc();
		if (!isTpPosResp())
		{
#if SHOW_RAW_LOG
			CString strLog;
			for (size_t i = 0; i < payload->size(); ++i)
			{
				CString b;
				b.Format(i == payload->size() - 1 ? _T("%02X") : _T("%02X "), (*payload)[i]);
				strLog += b;
			}
			Printf("[%s][RX] ID: 0x%03lX, DLC: %d, DATA: %s\r\n", Timestamp(), canId, (int)payload->size(), strLog);
#endif
			m_dtcDlg.OnBmsCanResponse(*payload);
		}
		delete payload;
		return 0;
	}

	if (canId == 0x7EB)  // MCU
	{
		if (isTpPosResp())
		{
			resetTpNoResp(0x7EB);
			if (m_dtcDlg.IsWaitingForTpResponse())
				m_dtcDlg.OnBmsCanResponse(*payload);
			delete payload;
			return 0;
		}
		if (m_bWaitResponse7EC && payload->size() >= 3 && (*payload)[1] == 0x50 && (*payload)[2] == 0x81)
		{
			m_xPending7DFResps.erase(0x7EB);
			if (m_xPending7DFResps.empty())
			{
				m_bWaitResponse7EC = false;
				KillTimer(m_uPeriodicTxTimer);
				m_uPeriodicTxTimer = 0;
				Printf("[INFO] All ECUs responded, stop periodic TX\r\n");
			}
		}
		checkNrc();

#if SHOW_RAW_LOG
		CString strLog;
		for (size_t i = 0; i < payload->size(); ++i)
		{
			CString b;
			b.Format(i == payload->size() - 1 ? _T("%02X") : _T("%02X "), (*payload)[i]);
			strLog += b;
		}
		Printf("[%s][RX] ID: 0x%03lX, DLC: %d, DATA: %s\r\n", Timestamp(), canId, (int)payload->size(), strLog);
#endif
		m_dtcDlg.OnBmsCanResponse(*payload);
		delete payload;
		return 0;
	}

	HandleCanResponse(canId, *payload);
	delete payload;

	return 0;
}

LRESULT CeVCUDiagAgentDlg::OnUpdateProgress(WPARAM wParam, LPARAM lParam)
{
	int percent = (int)wParam;

	if (m_pDownloadDlg && ::IsWindow(m_pDownloadDlg->GetSafeHwnd()))
	{
		m_pDownloadDlg->UpdateProgress(percent);
	}

	return 0;
}

//blee@260629 1V04
LRESULT CeVCUDiagAgentDlg::OnUpdateDownloadStat(WPARAM wParam, LPARAM lParam)
{
	CString* pText = reinterpret_cast<CString*>(lParam);

	if (pText)
	{
		if (m_pDownloadDlg && ::IsWindow(m_pDownloadDlg->GetSafeHwnd()))
		{
			m_pDownloadDlg->UpdateStatText(*pText);
		}
		delete pText;
	}
	return 0;
}
//End of (blee@260629 1V04)

void CeVCUDiagAgentDlg::OnIoControl()
{
	// TODO: Add your command handler code here
	CPasswordDlg dlg;

	if (dlg.DoModal() == IDOK)
	{
		if (dlg.m_strPassword == _T("1234"))  // temporary hardcode
		{
			CreateIOCtrlWindow();
		}
		else
		{
			AfxMessageBox(_T("Wrong password."));
		}
	}
}

void CeVCUDiagAgentDlg::CreateIOCtrlWindow(void)
{
	if (m_pIOCtrlDlg == nullptr)
	{
		m_pIOCtrlDlg = new CIOControlDlg;
		m_pIOCtrlDlg->m_pMainDlg = this;
		m_pIOCtrlDlg->Create(IDD_IO_CTRL_DLG, nullptr);
		m_pIOCtrlDlg->ShowWindow(SW_SHOW);
	}
	else
	{
		if (::IsWindow(m_pIOCtrlDlg->GetSafeHwnd()))
		{
			m_pIOCtrlDlg->ShowWindow(SW_RESTORE);
			m_pIOCtrlDlg->SetForegroundWindow();
		}
		else
		{
			m_pIOCtrlDlg = nullptr;
			CreateIOCtrlWindow();
		}
	}
}

void CeVCUDiagAgentDlg::SetTpEcuActive(unsigned long txId, unsigned long rxId, uint8_t subFunc)
{
	for (auto& ecu : m_xTpEcus)
		if (ecu.txId == txId) { ecu.sentCount = 0; ecu.confirmed = false; return; }  // 이미 있으면 리셋

	m_xTpEcus.push_back({ txId, rxId, 0, false, subFunc });

	if (m_uPeriodicTxTimer == 0)
		m_uPeriodicTxTimer = SetTimer(1001, 1000, nullptr);
}

void CeVCUDiagAgentDlg::ClearTpEcus()
{
	m_xTpEcus.clear();
	if (m_uPeriodicTxTimer != 0)
	{
		KillTimer(m_uPeriodicTxTimer);
		m_uPeriodicTxTimer = 0;
	}
}

void CeVCUDiagAgentDlg::prvOpenRegInfoDlg(CRegInfoDlg::Mode mode)
{
	CPasswordDlg pwdDlg;
	if (pwdDlg.DoModal() != IDOK) return;

	if (pwdDlg.m_strPassword != _T("0000"))
	{
		AfxMessageBox(_T("Wrong password."));
		return;
	}

	if (m_pRegInfoDlg && ::IsWindow(m_pRegInfoDlg->GetSafeHwnd()))
	{
		m_pRegInfoDlg->ShowWindow(SW_RESTORE);
		m_pRegInfoDlg->SetForegroundWindow();
		return;
	}

	m_pRegInfoDlg = new CRegInfoDlg(mode, this);
	m_pRegInfoDlg->m_pMainDlg = this;
	m_pRegInfoDlg->Create(IDD_REGINFO_DLG, this);
	m_pRegInfoDlg->ShowWindow(SW_SHOW);
}

void CeVCUDiagAgentDlg::OnRegInfoRead()   { prvOpenRegInfoDlg(CRegInfoDlg::Mode::Read); }
void CeVCUDiagAgentDlg::OnRegInfoWrite()  { prvOpenRegInfoDlg(CRegInfoDlg::Mode::Write); }
void CeVCUDiagAgentDlg::OnRegInfoModify() { prvOpenRegInfoDlg(CRegInfoDlg::Mode::Modify); }

void CeVCUDiagAgentDlg::SendCanFrameFromChild(unsigned long canId, const std::vector<uint8_t>& payload)
{
	m_xCanComm.SendFrame(payload, canId);

#if SHOW_RAW_LOG
	CString strLog;
	for (size_t i = 0; i < payload.size(); ++i)
	{
		CString byteStr;
		byteStr.Format(i == payload.size() - 1 ? _T("%02X") : _T("%02X "), payload[i]);
		strLog += byteStr;
	}
	Printf("[%s][TX] ID: 0x%03lX, DLC: %d, DATA: %s\r\n", Timestamp(), canId, (int)payload.size(), strLog);
#endif
}