// ConnectDlg.cpp : implementation file
//

#include "pch.h"
#include "eVCUDiagAgent.h"
#include "afxdialogex.h"
#include "ConnectDlg.h"


// CConnectDlg dialog

IMPLEMENT_DYNAMIC(CConnectDlg, CDialogEx)

CConnectDlg::CConnectDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_CONNECT_DLG, pParent),
	m_lDeviceType(0), 
	m_lChannel(0), 
	m_lBitrate(500000)

{

}

CConnectDlg::~CConnectDlg()
{
}

void CConnectDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_COMBO_DEV_TYPE, m_comboDevice);
	DDX_Control(pDX, IDC_COMBO_CH, m_comboChannel);
	DDX_Control(pDX, IDC_COMBO_BITRATE, m_comboBitrate);
}


BEGIN_MESSAGE_MAP(CConnectDlg, CDialogEx)
	ON_CBN_SELCHANGE(IDC_COMBO_DEV_TYPE, &CConnectDlg::OnCbnSelchangeComboDevType)
	ON_CBN_SELCHANGE(IDC_COMBO_CH, &CConnectDlg::OnCbnSelchangeComboCh)
	ON_CBN_SELCHANGE(IDC_COMBO_BITRATE, &CConnectDlg::OnCbnSelchangeComboBitrate)
	ON_BN_CLICKED(IDOK, &CConnectDlg::OnBnClickedOk)
END_MESSAGE_MAP()


// CConnectDlg message handlers

BOOL CConnectDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// TODO:  Add extra initialization here
	// 
	// Device list
	m_comboDevice.AddString(L"Kvaser");
	m_comboDevice.AddString(L"xTM32CDC");
	m_comboDevice.SetCurSel(0);

	// Bitrate list
	m_comboBitrate.AddString(L"1 Mbps");
	m_comboBitrate.AddString(L"500 kbps");
	m_comboBitrate.AddString(L"250 kbps");
	m_comboBitrate.AddString(L"125 kbps");
	m_comboBitrate.AddString(L"100 kbps");
	m_comboBitrate.AddString(L"62 kbps");
	m_comboBitrate.AddString(L"50 kbps");
	m_comboBitrate.AddString(L"83 kbps");
	m_comboBitrate.SetCurSel(1);

	prvUpdateKvaserChannelList();  // Initialize channel list

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

void CConnectDlg::OnCbnSelchangeComboDevType()
{
	// TODO: Add your control notification handler code here
	int sel = m_comboDevice.GetCurSel();

	if (sel == 0) // Kvaser
	{
		m_comboChannel.EnableWindow(TRUE);
		prvUpdateKvaserChannelList();

		m_comboBitrate.SetCurSel(1);
		m_comboBitrate.EnableWindow(TRUE);
	}
	else // CDC
	{
		m_comboChannel.EnableWindow(TRUE);
		prvUpdateComPortList();

		m_comboBitrate.SetCurSel(1);
		m_comboBitrate.EnableWindow(FALSE);
	}
}

void CConnectDlg::OnCbnSelchangeComboCh()
{
	// TODO: Add your control notification handler code here
}

void CConnectDlg::OnCbnSelchangeComboBitrate()
{
	// TODO: Add your control notification handler code here
}

void CConnectDlg::OnBnClickedOk()
{
	m_lDeviceType = m_comboDevice.GetCurSel();

	int sel = m_comboChannel.GetCurSel();

	if (sel != CB_ERR)
	{
		m_lChannel = (LONG)m_comboChannel.GetItemData(sel);
	}

	if (m_lDeviceType == 0)  // Kvaser
	{
		switch (m_comboBitrate.GetCurSel())
		{
		case 0: m_lBitrate = 1000000; break;
		case 1: m_lBitrate = 500000;  break;
		case 2: m_lBitrate = 250000;  break;
		case 3: m_lBitrate = 125000;  break;
		case 4: m_lBitrate = 100000;  break;
		case 5: m_lBitrate = 62000;   break;
		case 6: m_lBitrate = 50000;   break;
		case 7: m_lBitrate = 83000;   break;
		default: m_lBitrate = 500000; break;
		}
	}
	else  // CDC
	{
		m_lBitrate = 0;  // not used
	}

	CDialogEx::OnOK();
}

void CConnectDlg::prvUpdateKvaserChannelList()
{
	m_comboChannel.ResetContent();

	int count = 0;
	canGetNumberOfChannels(&count);

	for (int i = 0; i < count; i++)
	{
		CString str;
		str.Format(L"Channel %d", i);
		m_comboChannel.AddString(str);
	}

	if (count > 0)
		m_comboChannel.SetCurSel(0);
}

void CConnectDlg::prvUpdateComPortList()
{
	m_comboChannel.ResetContent();

	CRegKey key;
	if (key.Open(HKEY_LOCAL_MACHINE,
		L"HARDWARE\\DEVICEMAP\\SERIALCOMM",
		KEY_READ) != ERROR_SUCCESS)
		return;

	WCHAR valueName[256];
	WCHAR data[256];
	DWORD valueNameSize, dataSize;
	DWORD index = 0;

	while (true)
	{
		valueNameSize = 256;
		dataSize = sizeof(data);

		LONG result = RegEnumValue(
			key,
			index,
			valueName,
			&valueNameSize,
			nullptr,
			nullptr,
			(LPBYTE)data,
			&dataSize);

		if (result != ERROR_SUCCESS)
			break;

		int idx = m_comboChannel.AddString(data);

		int portNum = _wtoi(data + 3);  // "COMx" ¡æ x
		m_comboChannel.SetItemData(idx, portNum);

		index++;
	}

	if (m_comboChannel.GetCount() > 0)
		m_comboChannel.SetCurSel(0);
}