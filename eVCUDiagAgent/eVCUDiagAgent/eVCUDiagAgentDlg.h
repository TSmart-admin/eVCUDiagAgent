
// eVCUDiagAgentDlg.h : header file
//

#pragma once

#include <deque>
#include <set>

#include "canlib.h"

#include "CanComm.h"
#include "xTImer.h"
#include "LogManager.h"
#include "ConnectDlg.h"
#include "DownloadDlg.h"
#include "IOControlDlg.h"
#include "PasswordDlg.h"
#include "DtcDlg.h"
#include "SensorDlg.h"
#include "CanComm.h"
#include "RegInfoDlg.h"

#include "CcpProtocolDefinitions.h"
#include "CcpCommandPayload.h"
#include "CcpMaster.h"
#include "Model.h"
#include "VehicleType.h"

#define WM_CAN_RESPONSE   (WM_USER + 100)
#define WM_UPDATE_PROGRESS (WM_USER + 101)
//blee@260629 1V04
#define WM_UPDATE_DOWNLOAD_STAT  (WM_USER + 102)

class CDownloadDlg;

// CeVCUDiagAgentDlg dialog
class CeVCUDiagAgentDlg : public CDialogEx
{
// User
public:

	CDownloadDlg*  m_pDownloadDlg;
	CIOControlDlg* m_pIOCtrlDlg;
	CRegInfoDlg*   m_pRegInfoDlg = nullptr;
	VehicleType m_nBmsType = VEHICLE_NONE;
	VehicleType m_nObcType = VEHICLE_NONE;
	VehicleType m_nMcuType = VEHICLE_NONE;
	VehicleType m_nLdcType = VEHICLE_NONE;
	UINT_PTR m_uPeriodicTxTimer = 0;
	bool m_bWaitResponse7EC = false;
	std::set<long> m_xPending7DFResps;
	int  m_n7DFRetryCount = 0;

	// TesterPresent 관리: 체크박스 선택 시 해당 ECU 페어만 관리
	struct TpEcu { unsigned long txId; unsigned long rxId; int sentCount; bool confirmed; uint8_t subFunc; };
	std::vector<TpEcu> m_xTpEcus;
	void SetTpEcuActive(unsigned long txId, unsigned long rxId, uint8_t subFunc = 0x00);
	void ClearTpEcus();

	bool m_bWaitingSm3Disconnect = false;
	void prvDoDisconnect();

	UINT_PTR m_pLogTimer = 0;

	CLogManager m_xLog;

#define Printf(fmt, ...) m_xLog.PrintColor(RGB(40,40,40), _T(fmt), __VA_ARGS__)
#define CPrintf(color, fmt, ...) m_xLog.PrintColor(color, _T(fmt), __VA_ARGS__)
	CCcpMaster m_xCcp;

	uint32_t ReadProfileUInt(LPCTSTR section, LPCTSTR key, LPCTSTR defaultValue, CString* pOutString = nullptr);
	void WriteProfileUInt(LPCTSTR section, LPCTSTR key, uint32_t value);
	void WriteProfileStringValue(LPCTSTR section, LPCTSTR key, const CString& value);

	void CheckCanIdSet(void);

	void CreateIOCtrlWindow(void);

	void SendCanFrameFromChild(unsigned long canId, const std::vector<uint8_t>& payload);

private:
	CRect m_rcDlgPos;
	CRect m_rcTabPos;
	CRect m_rcDebugPos;

	CRect m_rcTestBtnPos;
	long m_lTestBtnVMargin;

	CRect m_rcLogChbxPos;
	long m_lLogChbxVMargin;

	CRect m_rcLogoPos;
	long m_lLogoRightMargin;
	long m_lLogoVMargin;
	HBITMAP m_hLogoBitmap;
	HBITMAP m_hTscanBitmap;
	CRect   m_rcTscanPos;
	LONG    m_lTscanRightMargin;
	LONG    m_lTscanBottomMargin;
	SIZE    m_szTscanLast;

	void prvRefreshTscanImage(int w, int h);

public:
	// Log buffer
	struct LogItem
	{
		CString  text;
		COLORREF color;
	};
	std::deque<LogItem> m_xLogItemQueue;
	CCriticalSection m_xLogLockSema;

	CCanComm m_xCanComm;

	DWORD m_dwTxId;
	CString m_strTxId;
	DWORD m_dwRxId;
	CString m_strRxId;
	DWORD m_dwStationId;
	CString m_strStationId;

	int m_lDevice_type;
	int m_lDevice_ch;
	int m_lDevice_speed;

	int m_totalBytes;
	int m_bytesSent;

private:
	CDtcDlg m_dtcDlg;
	CSensorDlg m_sensorDlg;

	CFont* m_pDlgFont;
	CFont* m_pLogFont;

	std::shared_ptr<CModel> m_xModel;

public:
	void HandleCanResponse(long canId, const std::vector<uint8_t>& payload);

// Construction
public:
	CeVCUDiagAgentDlg(CWnd* pParent = nullptr);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_EVCUDIAGAGENT_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnSize(UINT nType, int cx, int cy);
	CTabCtrl m_tab;
	afx_msg void OnTcnSelchangeTabMain(NMHDR* pNMHDR, LRESULT* pResult);
	CMyRichEdit m_editLog;
	afx_msg void OnEnChangeRichedit2Log();
	afx_msg void OnTargetConnect();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg void OnDestroy();
	afx_msg void OnTargetDisconnect();
	afx_msg void OnBnClickedButtonTest();
	afx_msg void OnDownloadVcudownload();
	CButton m_btnTest;
	afx_msg void OnIoControl();
	afx_msg void OnRegInfoRead();
	afx_msg void OnRegInfoWrite();
	afx_msg void OnRegInfoModify();

	afx_msg LRESULT OnCcpResponse(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnUpdateProgress(WPARAM wParam, LPARAM lParam);
//blee@260629 1V04
	afx_msg LRESULT OnUpdateDownloadStat(WPARAM wParam, LPARAM lParam);

private:
	void prvOpenRegInfoDlg(CRegInfoDlg::Mode mode);
};
