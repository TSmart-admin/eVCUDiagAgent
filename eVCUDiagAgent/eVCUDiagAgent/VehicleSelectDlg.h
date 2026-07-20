#pragma once
#include "afxdialogex.h"
#include "VehicleType.h"

class CVehicleSelectDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CVehicleSelectDlg)

public:
    CVehicleSelectDlg(CWnd* pParent = nullptr);
    virtual ~CVehicleSelectDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_VEHICLE_SELECT_DLG };
#endif

    VehicleType m_nBmsType = VEHICLE_NONE;
    VehicleType m_nObcType = VEHICLE_NONE;
    VehicleType m_nMcuType = VEHICLE_NONE;
    VehicleType m_nLdcType = VEHICLE_NONE;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void OnOK();

    DECLARE_MESSAGE_MAP()

private:
    HBITMAP   m_hLogoBitmap;
    CComboBox m_cboBms;
    CComboBox m_cboObc;
    CComboBox m_cboMcu;
    CComboBox m_cboLdc;

    static VehicleType ComboToType(CComboBox& cbo);
    static void PopulateCombo(CComboBox& cbo);
};
