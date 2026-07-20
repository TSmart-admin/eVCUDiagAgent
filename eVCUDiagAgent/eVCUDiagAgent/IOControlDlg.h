#pragma once
#include "afxdialogex.h"


// CIOControlDlg dialog

class CeVCUDiagAgentDlg;   // forward declaration

class CIOControlDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CIOControlDlg)

public:
	CIOControlDlg(CWnd* pParent = nullptr);   // standard constructor
	virtual ~CIOControlDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_IO_CTRL_DLG };
#endif

private:
	void prvAppendCtrl(const CString& item, const CString& cmd, const CString& state);

public:
	CeVCUDiagAgentDlg* m_pMainDlg;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
	virtual void PostNcDestroy();
public:
	afx_msg void OnClose();
	CListCtrl m_listCtrl;
	afx_msg void OnLvnItemchangedListIoCtrl(NMHDR* pNMHDR, LRESULT* pResult);
	virtual BOOL OnInitDialog();
	afx_msg void OnBnClickedButtonOn();
	afx_msg void OnBnClickedButtonOff();
};
