// VehicleSelectDlg.cpp

#include "pch.h"
#include "framework.h"
#include "eVCUDiagAgent.h"
#include "afxdialogex.h"
#include "VehicleSelectDlg.h"

IMPLEMENT_DYNAMIC(CVehicleSelectDlg, CDialogEx)

CVehicleSelectDlg::CVehicleSelectDlg(CWnd* pParent /*=nullptr*/)
    : CDialogEx(IDD_VEHICLE_SELECT_DLG, pParent)
    , m_hLogoBitmap(nullptr)
{
}

CVehicleSelectDlg::~CVehicleSelectDlg()
{
    if (m_hLogoBitmap)
    {
        DeleteObject(m_hLogoBitmap);
        m_hLogoBitmap = nullptr;
    }
}

void CVehicleSelectDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_COMBO_BMS_VEHICLE, m_cboBms);
    DDX_Control(pDX, IDC_COMBO_OBC_VEHICLE, m_cboObc);
    DDX_Control(pDX, IDC_COMBO_MCU_VEHICLE, m_cboMcu);
    DDX_Control(pDX, IDC_COMBO_LDC_VEHICLE, m_cboLdc);
}

BEGIN_MESSAGE_MAP(CVehicleSelectDlg, CDialogEx)
END_MESSAGE_MAP()

// combo index → VehicleType: 0=None, 1=YF Sonata, 2=SM3, 3=KONA
VehicleType CVehicleSelectDlg::ComboToType(CComboBox& cbo)
{
    switch (cbo.GetCurSel())
    {
    case 1: return VEHICLE_YF_SONATA;
    case 2: return VEHICLE_SM3;
    case 3: return VEHICLE_KONA;
    default: return VEHICLE_NONE;
    }
}

void CVehicleSelectDlg::PopulateCombo(CComboBox& cbo)
{
    cbo.AddString(_T("None"));
    cbo.AddString(_T("YF Sonata"));
    cbo.AddString(_T("SM3"));
    cbo.AddString(_T("KONA"));
    cbo.SetCurSel(0);
}

BOOL CVehicleSelectDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // Load ROC logo from embedded PNG resource
    HRSRC hRes = FindResource(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_ROC_LOGO), _T("PNG"));
    if (hRes)
    {
        HGLOBAL hGlobal = LoadResource(AfxGetInstanceHandle(), hRes);
        LPVOID  pRawData = LockResource(hGlobal);
        DWORD   dwSize   = SizeofResource(AfxGetInstanceHandle(), hRes);

        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, dwSize);
        LPVOID  pMem = GlobalLock(hMem);
        memcpy(pMem, pRawData, dwSize);
        GlobalUnlock(hMem);

        IStream* pStream = nullptr;
        CreateStreamOnHGlobal(hMem, TRUE, &pStream);

        CImage img;
        img.Load(pStream);
        pStream->Release();

        if (!img.IsNull())
        {
            CRect rcCtrl;
            GetDlgItem(IDC_STATIC_LOGO_VS)->GetClientRect(&rcCtrl);
            int dstW = rcCtrl.Width();
            int dstH = rcCtrl.Height();

            HDC hScreenDC = ::GetDC(NULL);
            HDC hMemDC    = CreateCompatibleDC(hScreenDC);
            m_hLogoBitmap = CreateCompatibleBitmap(hScreenDC, dstW, dstH);
            HBITMAP hOldBmp = (HBITMAP)SelectObject(hMemDC, m_hLogoBitmap);

            RECT fillRc = { 0, 0, dstW, dstH };
            HBRUSH hBrush = CreateSolidBrush(::GetSysColor(COLOR_3DFACE));
            FillRect(hMemDC, &fillRc, hBrush);
            DeleteObject(hBrush);

            int srcW  = img.GetWidth();
            int srcH  = img.GetHeight();
            int drawH = dstH;
            int drawW = (srcH > 0) ? (drawH * srcW / srcH) : dstW;
            int drawX = (dstW - drawW) / 2;
            if (drawX < 0) { drawX = 0; drawW = dstW; }

            SetStretchBltMode(hMemDC, HALFTONE);
            img.Draw(hMemDC, drawX, 0, drawW, drawH, 0, 0, srcW, srcH);

            SelectObject(hMemDC, hOldBmp);
            DeleteDC(hMemDC);
            ::ReleaseDC(NULL, hScreenDC);

            ((CStatic*)GetDlgItem(IDC_STATIC_LOGO_VS))->SetBitmap(m_hLogoBitmap);
        }
    }

    PopulateCombo(m_cboBms);
    PopulateCombo(m_cboObc);
    PopulateCombo(m_cboMcu);
    PopulateCombo(m_cboLdc);

    return TRUE;
}

void CVehicleSelectDlg::OnOK()
{
    m_nBmsType = ComboToType(m_cboBms);
    m_nObcType = ComboToType(m_cboObc);
    m_nMcuType = ComboToType(m_cboMcu);
    m_nLdcType = ComboToType(m_cboLdc);
    CDialogEx::OnOK();
}
