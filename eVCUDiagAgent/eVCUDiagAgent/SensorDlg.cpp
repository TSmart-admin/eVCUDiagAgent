// CSensorDlg.cpp : implementation file
//

#include "pch.h"
#include "eVCUDiagAgent.h"
#include "eVCUDiagAgentDlg.h"
#include "afxdialogex.h"
#include "SensorDlg.h"


// CSensorDlg dialog

IMPLEMENT_DYNAMIC(CSensorDlg, CDialogEx)

CSensorDlg::CSensorDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_SENSOR_DLG, pParent),
	m_pMainDlg(nullptr)
{

}

CSensorDlg::~CSensorDlg()
{
}

void CSensorDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_SHEET_SENS, m_listSens);
}


BEGIN_MESSAGE_MAP(CSensorDlg, CDialogEx)
	ON_WM_SIZE()
	ON_BN_CLICKED(IDC_BUTTON_SENSORDATA, &CSensorDlg::OnBnClickedButtonSenSorData)
	ON_BN_CLICKED(IDC_BUTTON_LOG_START, &CSensorDlg::OnBnClickedButtonLogStart)
	ON_BN_CLICKED(IDC_BUTTON_LOG_STOP, &CSensorDlg::OnBnClickedButtonLogStop)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_SHEET_SENS, &CSensorDlg::OnItemchangedListSheetSens)
END_MESSAGE_MAP()


// CSensorDlg message handlers

BOOL CSensorDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// TODO:  Add extra initialization here

	// Save window postions and margins(for resizing)
	GetClientRect(&m_rcDlgPos);

	GetDlgItem(IDC_LIST_SHEET_SENS)->GetWindowRect(&m_rcListCtrlPos);
	ScreenToClient(&m_rcListCtrlPos);

	GetDlgItem(IDC_BUTTON_SENSORDATA)->GetWindowRect(&m_rcSensorBtnPos);
	ScreenToClient(&m_rcSensorBtnPos);
	m_lSensorBtnHMargin = m_rcDlgPos.right - m_rcSensorBtnPos.right; // For right,top alignment

	GetDlgItem(IDC_BUTTON_LOG_START)->GetWindowRect(&m_rcStartBtnPos);
	ScreenToClient(&m_rcStartBtnPos);
	m_lStartBtnHMargin = m_rcDlgPos.right - m_rcStartBtnPos.right; // For right,top alignment

	GetDlgItem(IDC_BUTTON_LOG_STOP)->GetWindowRect(&m_rcStopBtnPos);
	ScreenToClient(&m_rcStopBtnPos);
	m_lStopBtnHMargin = m_rcDlgPos.right - m_rcStopBtnPos.right; // For right,top alignment

	GetDlgItem(IDC_STATIC_STAT)->GetWindowRect(&m_rcStaticPos);
	ScreenToClient(&m_rcStaticPos);
	m_lStaticHMargin = m_rcDlgPos.right - m_rcStaticPos.right; // For right,bottom alignment
	m_lStaticVMargin = m_rcDlgPos.bottom - m_rcStaticPos.bottom;

	// ===== List initialization =====
	m_listSens.ModifyStyle(0, LVS_REPORT | LVS_SINGLESEL);

	m_listSens.SetExtendedStyle(
		LVS_EX_FULLROWSELECT |
		LVS_EX_GRIDLINES |
		LVS_EX_DOUBLEBUFFER |
		LVS_EX_CHECKBOXES
	);

	// Column setup
	m_listSens.InsertColumn(0, _T("Log"), LVCFMT_LEFT, 100);
	m_listSens.InsertColumn(1, _T("Controller"), LVCFMT_LEFT, 100);
	m_listSens.InsertColumn(2, _T("Description"), LVCFMT_LEFT, 220);
	m_listSens.InsertColumn(3, _T("Value"), LVCFMT_LEFT, 100);
	m_listSens.InsertColumn(4, _T("Unit"), LVCFMT_LEFT, 80);

	// Test data
	prvAppendSensor(_T("VCU"), _T("12V Supply voltage"), _T("11.5"), _T("V"));
	prvAppendSensor(_T("VCU"), _T("Charge Wakeup"), _T("On"), _T(""));

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

void CSensorDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);

	// TODO: Add your message handler code here
	if (!::IsWindow(GetDlgItem(IDC_LIST_SHEET_SENS)->GetSafeHwnd()))
		return;

	// TODO: Add your message handler code here
	int deltax = cx - m_rcDlgPos.Width();
	int deltay = cy - m_rcDlgPos.Height();

	// resizing ListControl
	CRect neu = m_rcListCtrlPos;
	neu.right += deltax;
	neu.bottom += deltay;
	GetDlgItem(IDC_LIST_SHEET_SENS)->MoveWindow(neu);

	// alignment items
	CRect cli;
	int width;
	int height;

	GetClientRect(&cli);

	// Log 'SensorData' button: right and top alignment
	width = m_rcSensorBtnPos.Width();
	height = m_rcSensorBtnPos.Height();
	neu.left = cli.right - m_lSensorBtnHMargin - width;
	neu.top = m_rcSensorBtnPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_BUTTON_SENSORDATA)->MoveWindow(neu);

	// Log 'START' button: right and top alignment
	width = m_rcStartBtnPos.Width();
	height = m_rcStartBtnPos.Height();
	neu.left = cli.right - m_lStartBtnHMargin - width;
	neu.top = m_rcStartBtnPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_BUTTON_LOG_START)->MoveWindow(neu);

	// Log 'STOP' button: right and top alignment
	width = m_rcStopBtnPos.Width();
	height = m_rcStopBtnPos.Height();
	neu.left = cli.right - m_lStopBtnHMargin - width;
	neu.top = m_rcStopBtnPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_BUTTON_LOG_STOP)->MoveWindow(neu);

	// Static: right and top alignment
	width = m_rcStaticPos.Width();
	height = m_rcStaticPos.Height();
	neu.left = cli.right - m_lStaticHMargin - width;
	neu.top = cli.bottom - m_lStaticVMargin - height;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_STATIC_STAT)->MoveWindow(neu);
}

void CSensorDlg::OnBnClickedButtonSenSorData()
{
	// TODO: Add your control notification handler code here
	/*GetDlgItem(IDC_BUTTON_LOG_START)->EnableWindow(FALSE);
	GetDlgItem(IDC_BUTTON_LOG_STOP)->EnableWindow(TRUE);*/
}

void CSensorDlg::OnBnClickedButtonLogStart()
{
	// TODO: Add your control notification handler code here
	GetDlgItem(IDC_BUTTON_LOG_START)->EnableWindow(FALSE);
	GetDlgItem(IDC_BUTTON_LOG_STOP)->EnableWindow(TRUE);
}

void CSensorDlg::OnBnClickedButtonLogStop()
{
	// TODO: Add your control notification handler code here
	GetDlgItem(IDC_BUTTON_LOG_STOP)->EnableWindow(FALSE);
	GetDlgItem(IDC_BUTTON_LOG_START)->EnableWindow(TRUE);
}

void CSensorDlg::OnItemchangedListSheetSens(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: Add your control notification handler code here
	if ((pNMLV->uChanged & LVIF_STATE) && (pNMLV->uNewState & LVIS_STATEIMAGEMASK))
	{
		int index = pNMLV->iItem;

		if (m_listSens.GetCheck(index))
		{
			int count = m_listSens.GetItemCount();
			for (int i = 0; i < count; i++)
			{
				if (i != index)
					m_listSens.SetCheck(i, FALSE);
			}
		}
	}
	*pResult = 0;
}

void CSensorDlg::prvAppendSensor(const CString& ctrl, const CString& item, const CString& state, const CString& unit)
{
	int index = m_listSens.InsertItem(m_listSens.GetItemCount(), _T(""));

	m_listSens.SetItemText(index, 1, ctrl);
	m_listSens.SetItemText(index, 2, item);
	m_listSens.SetItemText(index, 3, state);
	m_listSens.SetItemText(index, 4, unit);

	m_listSens.SetCheck(index, FALSE);
}

