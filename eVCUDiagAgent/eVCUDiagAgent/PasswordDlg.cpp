// PasswordDlg.cpp : implementation file
//

#include "pch.h"
#include "eVCUDiagAgent.h"
#include "afxdialogex.h"
#include "PasswordDlg.h"


// CPasswordDlg dialog

IMPLEMENT_DYNAMIC(CPasswordDlg, CDialogEx)

CPasswordDlg::CPasswordDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_PASSWORD_DLG, pParent)
	, m_strPassword(_T(""))
{

}

CPasswordDlg::~CPasswordDlg()
{
}

void CPasswordDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_PASSWORD, m_strPassword);
}


BEGIN_MESSAGE_MAP(CPasswordDlg, CDialogEx)
	ON_EN_CHANGE(IDC_EDIT_PASSWORD, &CPasswordDlg::OnEnChangeEditPassword)
END_MESSAGE_MAP()


// CPasswordDlg message handlers

void CPasswordDlg::OnEnChangeEditPassword()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here
}
