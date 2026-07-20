#pragma once
#include "afxdialogex.h"

#include "canlib.h"

// CConnectDlg dialog

class CConnectDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CConnectDlg)

public:
	CConnectDlg(CWnd* pParent = nullptr);   // standard constructor
	virtual ~CConnectDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_CONNECT_DLG };
#endif

private:
	void prvUpdateKvaserChannelList();
	void prvUpdateComPortList();

public:
	// Selected parameters
	LONG m_lDeviceType;   // 0=Kvaser, 1=CDC
	LONG m_lChannel;
	LONG m_lBitrate;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();
	CComboBox m_comboDevice;
	afx_msg void OnCbnSelchangeComboDevType();
	CComboBox m_comboChannel;
	afx_msg void OnCbnSelchangeComboCh();
	CComboBox m_comboBitrate;
	afx_msg void OnCbnSelchangeComboBitrate();
	afx_msg void OnBnClickedOk();	
};
