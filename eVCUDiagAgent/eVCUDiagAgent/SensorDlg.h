#pragma once
#include "afxdialogex.h"


// CSensorDlg dialog
class CeVCUDiagAgentDlg;

class CSensorDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CSensorDlg)

public:
	CSensorDlg(CWnd* pParent = nullptr);   // standard constructor
	virtual ~CSensorDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_SENSOR_DLG	};
#endif

public:
	CeVCUDiagAgentDlg* m_pMainDlg = nullptr;

private:
	CRect m_rcDlgPos;
	CRect m_rcListCtrlPos;

	CRect m_rcSensorBtnPos;
	LONG m_lSensorBtnHMargin;

	CRect m_rcStartBtnPos;
	LONG m_lStartBtnHMargin;

	CRect m_rcStopBtnPos;
	LONG m_lStopBtnHMargin;

	CRect m_rcStaticPos;
	LONG m_lStaticHMargin;
	LONG m_lStaticVMargin;

private:
	void prvAppendSensor(const CString& ctrl, const CString& item, const CString& state, const CString& unit);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnBnClickedButtonSenSorData();
	afx_msg void OnBnClickedButtonLogStart();
	afx_msg void OnBnClickedButtonLogStop();
	CListCtrl m_listSens;
	afx_msg void OnItemchangedListSheetSens(NMHDR* pNMHDR, LRESULT* pResult);
};
