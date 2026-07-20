// RegInfoDlg.cpp : implementation file

#include "pch.h"
#include "eVCUDiagAgent.h"
#include "afxdialogex.h"
#include "RegInfoDlg.h"
#include "eVCUDiagAgentDlg.h"

IMPLEMENT_DYNAMIC(CRegInfoDlg, CDialogEx)

CRegInfoDlg::CRegInfoDlg(Mode mode, CWnd* pParent)
    : CDialogEx(IDD_REGINFO_DLG, pParent)
    , m_eMode(mode)
{
}

CRegInfoDlg::~CRegInfoDlg()
{
}

void CRegInfoDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_COMBO_TARGET_EQUIP,   m_comboTargetEquip);
    DDX_Control(pDX, IDC_COMBO_EQUIP_SPEC,     m_comboEquipSpec);
    DDX_Control(pDX, IDC_COMBO_BATTERY_SPEC,   m_comboBatterySpec);
    DDX_Control(pDX, IDC_DATETIMEPICKER_MANUF, m_dtPickerManuf);
    DDX_Control(pDX, IDC_COMBO_REGION_MAJOR,   m_comboRegionMajor);
    DDX_Control(pDX, IDC_COMBO_REGION_DETAIL,  m_comboRegionDetail);
    DDX_Control(pDX, IDC_EDIT_SERIAL_NO,       m_editSerialNo);
}

BOOL CRegInfoDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    switch (m_eMode)
    {
    case Mode::Read:
        SetWindowText(_T("Register Info Read"));
        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->SetWindowText(_T("Read"));
        break;
    case Mode::Write:
        SetWindowText(_T("Register Info Write"));
        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->SetWindowText(_T("Write"));
        break;
    case Mode::Modify:
        SetWindowText(_T("Register Info Modify"));
        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->SetWindowText(_T("Modify"));
        break;
    }

    // ── 대상 장비 ──────────────────────────────────────────────────────
    m_comboTargetEquip.AddString(_T("0: Reserved"));
    m_comboTargetEquip.AddString(_T("1: AERIAL WORK"));
    m_comboTargetEquip.AddString(_T("2: LADDER TRUCK"));
    m_comboTargetEquip.AddString(_T("3: MIXER TRUCK"));
    m_comboTargetEquip.AddString(_T("4: FORK LIFT"));
    m_comboTargetEquip.AddString(_T("5: EXCAVATOR"));
    m_comboTargetEquip.SetCurSel(0);

    // ── 장비 사양 ──────────────────────────────────────────────────────
    m_comboEquipSpec.AddString(_T("0: 6루베"));
    m_comboEquipSpec.AddString(_T("1: 7루베"));
    m_comboEquipSpec.AddString(_T("2: 1톤"));
    m_comboEquipSpec.AddString(_T("3: 2톤"));
    m_comboEquipSpec.AddString(_T("4: 3톤"));
    m_comboEquipSpec.AddString(_T("5: 4톤"));
    m_comboEquipSpec.AddString(_T("6: 5톤"));
    m_comboEquipSpec.AddString(_T("7: 6톤"));
    m_comboEquipSpec.AddString(_T("8: 7톤"));
    m_comboEquipSpec.AddString(_T("9: 8톤"));
    m_comboEquipSpec.SetCurSel(0);

    // ── 배터리 사양 ────────────────────────────────────────────────────
    m_comboBatterySpec.AddString(_T("0: Reserved"));
    m_comboBatterySpec.AddString(_T("1: LIP_HEV"));
    m_comboBatterySpec.AddString(_T("2: NCM"));
    m_comboBatterySpec.AddString(_T("3: LFP"));
    m_comboBatterySpec.SetCurSel(0);

    // ── 개조 년월: 년/월만 표시 ────────────────────────────────────────
    m_dtPickerManuf.SetFormat(_T("yyyy'년' MM'월'"));
    {
        SYSTEMTIME st = {};
        GetLocalTime(&st);
        st.wDay = 1;
        m_dtPickerManuf.SetTime(&st);
    }

    // ── 출하지역_광역 ──────────────────────────────────────────────────
    m_comboRegionMajor.AddString(_T("0: Reserved"));
    m_comboRegionMajor.AddString(_T("1: Reserved"));
    m_comboRegionMajor.AddString(_T("2: 서울"));
    m_comboRegionMajor.AddString(_T("3: 경기"));
    m_comboRegionMajor.AddString(_T("4: 충청"));
    m_comboRegionMajor.AddString(_T("5: 경상"));
    m_comboRegionMajor.AddString(_T("6: 전라"));
    m_comboRegionMajor.AddString(_T("7: 울산"));
    m_comboRegionMajor.AddString(_T("8: 광주"));
    m_comboRegionMajor.AddString(_T("9: 인천"));
    m_comboRegionMajor.AddString(_T("A: 제주"));
    m_comboRegionMajor.AddString(_T("B: 대전"));
    m_comboRegionMajor.AddString(_T("C: 강원"));
    m_comboRegionMajor.AddString(_T("D: 부산"));
    m_comboRegionMajor.AddString(_T("E: 대구"));
    m_comboRegionMajor.AddString(_T("F: 기타지역"));
    m_comboRegionMajor.SetCurSel(0);

    // ── 출하지역_상세: 광역 선택 후 채워짐 ────────────────────────────
    prvUpdateRegionDetail(0);

    // Read 모드: 편집 불가
    if (m_eMode == Mode::Read)
        prvSetControlsEnabled(false);

    // Modify 모드: 열자마자 자동 Read (세션 → Read 순서)
    if (m_eMode == Mode::Modify)
    {
        prvSetControlsEnabled(false);
        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->EnableWindow(FALSE);
        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->SetWindowText(_T("불러오는 중..."));
        prvSendSessionRequest(PendingAction::Read);
    }

    return TRUE;
}

BEGIN_MESSAGE_MAP(CRegInfoDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BUTTON_REGINFO_ACTION,    &CRegInfoDlg::OnBnClickedButtonRegInfoAction)
    ON_CBN_SELCHANGE(IDC_COMBO_REGION_MAJOR,    &CRegInfoDlg::OnCbnSelchangeComboRegionMajor)
    ON_WM_CLOSE()
END_MESSAGE_MAP()

void CRegInfoDlg::OnBnClickedButtonRegInfoAction()
{
    GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->EnableWindow(FALSE);
    switch (m_eMode)
    {
    case Mode::Read:
        prvSendSessionRequest(PendingAction::Read);
        break;
    case Mode::Write:
    case Mode::Modify:
        prvSendSessionRequest(PendingAction::Write);
        break;
    }
}

void CRegInfoDlg::OnCbnSelchangeComboRegionMajor()
{
    prvUpdateRegionDetail(m_comboRegionMajor.GetCurSel());
}

void CRegInfoDlg::OnClose()
{
    DestroyWindow();
}

void CRegInfoDlg::PostNcDestroy()
{
    if (m_pMainDlg)
        m_pMainDlg->m_pRegInfoDlg = nullptr;
    CDialogEx::PostNcDestroy();
    delete this;
}

// ── Private: CAN 송신 ────────────────────────────────────────────────────────

void CRegInfoDlg::prvSendSessionRequest(PendingAction next)
{
    if (!m_pMainDlg) return;
    m_ePending = next;
    // Extended Diagnostic Session: [02 10 03 00 00 00 00 00]
    std::vector<uint8_t> frame = { 0x02, 0x10, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00 };
    m_pMainDlg->SendCanFrameFromChild(REGINFO_TX_ID, frame);
    prvLog(true, frame);
    m_eState = State::WAIT_SESSION;
}

void CRegInfoDlg::prvSendReadRequest()
{
    if (!m_pMainDlg) return;
    // Single frame: [03 22 F1 90 00 00 00 00]
    std::vector<uint8_t> frame = { 0x03, 0x22, REGINFO_DID_H, REGINFO_DID_L,
                                   0x00, 0x00, 0x00, 0x00 };
    m_pMainDlg->SendCanFrameFromChild(REGINFO_TX_ID, frame);
    prvLog(true, frame);
    m_isoTpBuffer.clear();
    m_eState = State::WAIT_READ_FF;
}

void CRegInfoDlg::prvSendWriteRequest()
{
    if (!m_pMainDlg) return;

    // Full UDS message: [2E F1 90 b0..b7] = 11 bytes
    m_pendingMsg = { 0x2E, REGINFO_DID_H, REGINFO_DID_L };
    auto payload = prvBuildPayload();
    m_pendingMsg.insert(m_pendingMsg.end(), payload.begin(), payload.end());

    // First Frame: [10 0B 2E F1 90 b0 b1 b2]
    std::vector<uint8_t> ff(8, 0x00);
    ff[0] = 0x10;
    ff[1] = (uint8_t)m_pendingMsg.size();   // 0x0B = 11
    for (int i = 0; i < 6; i++)
        ff[2 + i] = m_pendingMsg[i];

    m_pMainDlg->SendCanFrameFromChild(REGINFO_TX_ID, ff);
    prvLog(true, ff);
    m_eState = State::WAIT_FC;
}

// ── Private: 비트 패킹 ───────────────────────────────────────────────────────
//
// Byte 0  [7:4]=장비사양   [3:0]=대상장비
// Byte 1  [7:4]=년월[3:0] [3:0]=배터리사양
// Byte 2       =년월[11:4]  (Intel LE)
// Byte 3  [7:4]=출하지역_상세  [3:0]=출하지역_광역
// Byte 4-7     =일련번호 (LE, LSB first)
//
// 년월 12bit = (년도-2000)<<4 | 월

std::vector<uint8_t> CRegInfoDlg::prvBuildPayload()
{
    uint8_t targetEquip  = (uint8_t)m_comboTargetEquip.GetCurSel();
    uint8_t equipSpec    = (uint8_t)m_comboEquipSpec.GetCurSel();
    uint8_t batterySpec  = (uint8_t)m_comboBatterySpec.GetCurSel();

    SYSTEMTIME st = {};
    m_dtPickerManuf.GetTime(&st);
    uint16_t yearOff   = (st.wYear >= 2000) ? (uint16_t)(st.wYear - 2000) : 0;
    uint16_t month     = (uint16_t)st.wMonth;
    uint16_t manufDate = (uint16_t)((yearOff << 4) | (month & 0x0F));

    uint8_t regionMajor  = (uint8_t)m_comboRegionMajor.GetCurSel();
    uint8_t regionDetail = (uint8_t)m_comboRegionDetail.GetCurSel();

    CString strSerial;
    m_editSerialNo.GetWindowText(strSerial);
    uint32_t serial = strSerial.IsEmpty() ? 0 : (uint32_t)_tcstoul(strSerial, nullptr, 10);

    std::vector<uint8_t> d(8, 0x00);
    d[0] = (uint8_t)((equipSpec   << 4) | (targetEquip  & 0x0F));
    d[1] = (uint8_t)(((manufDate & 0x0F) << 4) | (batterySpec & 0x0F));
    d[2] = (uint8_t)((manufDate >> 4) & 0xFF);
    d[3] = (uint8_t)(((regionDetail & 0x0F) << 4) | (regionMajor & 0x0F));
    d[4] = (uint8_t)( serial        & 0xFF);
    d[5] = (uint8_t)((serial >>  8) & 0xFF);
    d[6] = (uint8_t)((serial >> 16) & 0xFF);
    d[7] = (uint8_t)((serial >> 24) & 0xFF);
    return d;
}

void CRegInfoDlg::prvApplyPayload(const std::vector<uint8_t>& d)
{
    if (d.size() < 8) return;

    uint8_t  targetEquip  = d[0] & 0x0F;
    uint8_t  equipSpec    = (d[0] >> 4) & 0x0F;
    uint8_t  batterySpec  = d[1] & 0x0F;
    uint16_t manufDate    = (uint16_t)(((uint16_t)d[2] << 4) | ((d[1] >> 4) & 0x0F));
    uint8_t  yearOff      = (uint8_t)((manufDate >> 4) & 0xFF);
    uint8_t  month        = (uint8_t)(manufDate & 0x0F);
    uint8_t  regionMajor  = d[3] & 0x0F;
    uint8_t  regionDetail = (d[3] >> 4) & 0x0F;
    uint32_t serial       = (uint32_t)d[4]
                          | ((uint32_t)d[5] <<  8)
                          | ((uint32_t)d[6] << 16)
                          | ((uint32_t)d[7] << 24);

    m_comboTargetEquip.SetCurSel(targetEquip);
    m_comboEquipSpec.SetCurSel(equipSpec);
    m_comboBatterySpec.SetCurSel(batterySpec);

    if (month >= 1 && month <= 12)
    {
        SYSTEMTIME st = {};
        st.wYear  = 2000 + yearOff;
        st.wMonth = month;
        st.wDay   = 1;
        m_dtPickerManuf.SetTime(&st);
    }

    m_comboRegionMajor.SetCurSel(regionMajor);
    prvUpdateRegionDetail(regionMajor);
    m_comboRegionDetail.SetCurSel(regionDetail);

    CString strSerial;
    strSerial.Format(_T("%u"), serial);
    m_editSerialNo.SetWindowText(strSerial);
}

void CRegInfoDlg::prvUpdateRegionDetail(int majorIdx)
{
    m_comboRegionDetail.ResetContent();
    // TODO: 광역별 상세 목록 협의 후 추가 예정
    m_comboRegionDetail.AddString(_T("(추후 추가 예정)"));
    m_comboRegionDetail.SetCurSel(0);
}

void CRegInfoDlg::prvSetControlsEnabled(bool enabled)
{
    m_comboTargetEquip.EnableWindow(enabled);
    m_comboEquipSpec.EnableWindow(enabled);
    m_comboBatterySpec.EnableWindow(enabled);
    m_dtPickerManuf.EnableWindow(enabled);
    m_comboRegionMajor.EnableWindow(enabled);
    m_comboRegionDetail.EnableWindow(enabled);
    m_editSerialNo.EnableWindow(enabled);
}

void CRegInfoDlg::prvLog(bool isTx, const std::vector<uint8_t>& frame)
{
    if (!m_pMainDlg) return;

    SYSTEMTIME st = {};
    GetLocalTime(&st);
    CString ts;
    ts.Format(_T("%02d:%02d:%02d.%03d"), st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

    CString strData;
    for (size_t i = 0; i < frame.size(); i++)
        strData.AppendFormat(i == frame.size() - 1 ? _T("%02X") : _T("%02X "), frame[i]);

    DWORD  id    = isTx ? REGINFO_TX_ID : REGINFO_RX_ID;
    COLORREF col = isTx ? RGB(30, 30, 180) : RGB(20, 130, 20);
    m_pMainDlg->m_xLog.PrintColor(col, _T("[%s][RegInfo %s] ID:0x%03X  %s\r\n"),
        ts, isTx ? _T("TX") : _T("RX"), id, strData);
}

// ── CAN 응답 처리 (메인 다이얼로그에서 호출) ─────────────────────────────────

void CRegInfoDlg::OnCanResponse(const std::vector<uint8_t>& payload)
{
    if (payload.empty()) return;
    prvLog(false, payload);
    uint8_t pciType = (payload[0] >> 4) & 0x0F;

    switch (m_eState)
    {
    // ── Extended Session 응답 수신 ──────────────────────────────────────
    case State::WAIT_SESSION:
        if (payload.size() >= 3 && payload[1] == 0x50 && payload[2] == 0x03)
        {
            // 세션 성공 → 예약된 동작 실행
            if (m_ePending == PendingAction::Read)
                prvSendReadRequest();
            else
                prvSendWriteRequest();
        }
        else if (payload.size() >= 2 && payload[1] == 0x7F)
        {
            AfxMessageBox(_T("Session 진입 실패 (NRC 수신)"), MB_ICONERROR | MB_OK);
            GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->EnableWindow(TRUE);
            if (m_eMode == Mode::Modify)
                GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->SetWindowText(_T("Modify"));
            m_eState = State::IDLE;
        }
        break;

    // ── Write: Flow Control 수신 후 Consecutive Frame 전송 ──────────────
    case State::WAIT_FC:
        if (pciType == 0x3)  // FC
        {
            // CF: [21 b3 b4 b5 b6 b7 00 00]
            std::vector<uint8_t> cf(8, 0x00);
            cf[0] = 0x21;
            for (int i = 0; i < 5 && (i + 6) < (int)m_pendingMsg.size(); i++)
                cf[1 + i] = m_pendingMsg[6 + i];
            m_pMainDlg->SendCanFrameFromChild(REGINFO_TX_ID, cf);
            prvLog(true, cf);
            m_eState = State::WAIT_WRITE_RESP;
        }
        break;

    // ── Write: 긍정/부정 응답 수신 ──────────────────────────────────────
    case State::WAIT_WRITE_RESP:
        if (payload.size() >= 4 && payload[1] == 0x6E &&
            payload[2] == REGINFO_DID_H && payload[3] == REGINFO_DID_L)
        {
            AfxMessageBox(_T("Write 완료"), MB_ICONINFORMATION | MB_OK);
        }
        else if (payload.size() >= 2 && payload[1] == 0x7F)
        {
            AfxMessageBox(_T("Write 실패 (NRC 수신)"), MB_ICONERROR | MB_OK);
        }
        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->EnableWindow(TRUE);
        m_eState = State::IDLE;
        break;

    // ── Read: First Frame 수신 ──────────────────────────────────────────
    case State::WAIT_READ_FF:
        if (pciType == 0x1)
        {
            m_isoTpExpectedLen = ((payload[0] & 0x0F) << 8) | payload[1];
            m_isoTpBuffer.clear();
            for (int i = 2; i < 8; i++)
                m_isoTpBuffer.push_back(payload[i]);

            // Flow Control 전송
            std::vector<uint8_t> fc = { 0x30,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
            m_pMainDlg->SendCanFrameFromChild(REGINFO_TX_ID, fc);
            prvLog(true, fc);
            m_eState = State::WAIT_READ_CF;
        }
        break;

    // ── Read: Consecutive Frame 수신 ────────────────────────────────────
    case State::WAIT_READ_CF:
        if (pciType == 0x2)
        {
            for (int i = 1; i < 8 && (int)m_isoTpBuffer.size() < m_isoTpExpectedLen; i++)
                m_isoTpBuffer.push_back(payload[i]);

            if ((int)m_isoTpBuffer.size() >= m_isoTpExpectedLen)
            {
                // 버퍼: [62 F1 90 b0..b7] = 11 bytes
                if ((int)m_isoTpBuffer.size() >= 11 &&
                    m_isoTpBuffer[0] == 0x62 &&
                    m_isoTpBuffer[1] == REGINFO_DID_H &&
                    m_isoTpBuffer[2] == REGINFO_DID_L)
                {
                    std::vector<uint8_t> data(m_isoTpBuffer.begin() + 3,
                                              m_isoTpBuffer.begin() + 11);
                    prvApplyPayload(data);

                    if (m_eMode == Mode::Modify)
                    {
                        prvSetControlsEnabled(true);
                        m_editSerialNo.EnableWindow(FALSE);  // 일련번호는 수정 불가
                        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->SetWindowText(_T("Modify"));
                        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->EnableWindow(TRUE);
                    }
                    else  // Read
                    {
                        GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->EnableWindow(TRUE);
                    }
                }
                else
                {
                    AfxMessageBox(_T("Read 응답 오류"), MB_ICONERROR | MB_OK);
                    GetDlgItem(IDC_BUTTON_REGINFO_ACTION)->EnableWindow(TRUE);
                }
                m_eState = State::IDLE;
            }
        }
        break;

    default:
        break;
    }
}