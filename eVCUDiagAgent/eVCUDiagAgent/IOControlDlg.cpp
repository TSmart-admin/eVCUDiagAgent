// IOControlDlg.cpp : implementation file
//

#include "pch.h"
#include "eVCUDiagAgent.h"
#include "eVCUDiagAgentDlg.h"
#include "afxdialogex.h"
#include "IOControlDlg.h"


// CIOControlDlg dialog

IMPLEMENT_DYNAMIC(CIOControlDlg, CDialogEx)

CIOControlDlg::CIOControlDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_IO_CTRL_DLG, pParent),
	m_pMainDlg(nullptr)
{

}

CIOControlDlg::~CIOControlDlg()
{
}

void CIOControlDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_IO_CTRL, m_listCtrl);
}


BEGIN_MESSAGE_MAP(CIOControlDlg, CDialogEx)
	ON_WM_CLOSE()
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_IO_CTRL, &CIOControlDlg::OnLvnItemchangedListIoCtrl)
	ON_BN_CLICKED(IDC_BUTTON_ON, &CIOControlDlg::OnBnClickedButtonOn)
	ON_BN_CLICKED(IDC_BUTTON_OFF, &CIOControlDlg::OnBnClickedButtonOff)
END_MESSAGE_MAP()


// CIOControlDlg message handlers

void CIOControlDlg::PostNcDestroy()
{
	// TODO: Add your specialized code here and/or call the base class
	if (m_pMainDlg)
		m_pMainDlg->m_pIOCtrlDlg = nullptr;

	CDialogEx::PostNcDestroy();
	delete this;
}

void CIOControlDlg::OnClose()
{
	// TODO: Add your message handler code here and/or call default
	DestroyWindow();
	//CDialogEx::OnClose();
}

void CIOControlDlg::OnLvnItemchangedListIoCtrl(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: Add your control notification handler code here
	if ((pNMLV->uChanged & LVIF_STATE) && (pNMLV->uNewState & LVIS_STATEIMAGEMASK))
	{
		int index = pNMLV->iItem;

		if (m_listCtrl.GetCheck(index))
		{
			int count = m_listCtrl.GetItemCount();
			for (int i = 0; i < count; i++)
			{
				if (i != index)
					m_listCtrl.SetCheck(i, FALSE);
			}
		}
	}
	*pResult = 0;
}

BOOL CIOControlDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// TODO:  Add extra initialization here
	// Extended style
	// ===== List initialization =====
	m_listCtrl.ModifyStyle(0, LVS_REPORT | LVS_SINGLESEL);

	m_listCtrl.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER | LVS_EX_CHECKBOXES);

	// Column setup
	CRect rect;
	m_listCtrl.GetClientRect(&rect);
	m_listCtrl.InsertColumn(0, _T("Sel"), LVCFMT_LEFT, (rect.Width() * 8) / 100);
	m_listCtrl.InsertColumn(1, _T("No."), LVCFMT_LEFT, (rect.Width() * 10) / 100);
	m_listCtrl.InsertColumn(2, _T("Description"), LVCFMT_LEFT, (rect.Width() * 40) / 100);
	m_listCtrl.InsertColumn(3, _T("Command"), LVCFMT_LEFT, (rect.Width() * 22) / 100);
	m_listCtrl.InsertColumn(4, _T("State"), LVCFMT_LEFT, (rect.Width() * 20) / 100);

	//Exmaple
	prvAppendCtrl(L"Main Relay", L"", L"");
	prvAppendCtrl(L"Elec. Water Pump Relay", L"", L"");
	prvAppendCtrl(L"MCU En Relay", L"", L"");
	prvAppendCtrl(L"BMS Injection Relay", L"", L"");

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

void CIOControlDlg::prvAppendCtrl(const CString& item, const CString& cmd, const CString& state)
{
	int index = m_listCtrl.InsertItem(m_listCtrl.GetItemCount(), _T(""));

	CString szNum;
	szNum.Format(L"%d", index+1);
	m_listCtrl.SetItemText(index, 1, szNum);
	m_listCtrl.SetItemText(index, 2, item);
	m_listCtrl.SetItemText(index, 3, cmd);
	m_listCtrl.SetItemText(index, 4, state);

	m_listCtrl.SetCheck(index, FALSE);
}

void CIOControlDlg::OnBnClickedButtonOn()
{
	// TODO: Add your control notification handler code here
	GetDlgItem(IDC_BUTTON_ON)->EnableWindow(FALSE);
	GetDlgItem(IDC_BUTTON_OFF)->EnableWindow(TRUE);
}

void CIOControlDlg::OnBnClickedButtonOff()
{
	// TODO: Add your control notification handler code here
	GetDlgItem(IDC_BUTTON_ON)->EnableWindow(TRUE);
	GetDlgItem(IDC_BUTTON_OFF)->EnableWindow(FALSE);
}
