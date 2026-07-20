#pragma once
#include "afxdialogex.h"
#include <vector>
#include <cstdint>

class CeVCUDiagAgentDlg;

constexpr DWORD   REGINFO_TX_ID = 0x7E0;
constexpr DWORD   REGINFO_RX_ID = 0x7E8;
constexpr uint8_t REGINFO_DID_H = 0xF1;
constexpr uint8_t REGINFO_DID_L = 0x90;

class CRegInfoDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CRegInfoDlg)

public:
    enum class Mode { Read, Write, Modify };

    CRegInfoDlg(Mode mode, CWnd* pParent = nullptr);
    virtual ~CRegInfoDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_REGINFO_DLG };
#endif

public:
    CeVCUDiagAgentDlg* m_pMainDlg = nullptr;

    void OnCanResponse(const std::vector<uint8_t>& payload);
    bool IsWaiting() const { return m_eState != State::IDLE; }

private:
    Mode m_eMode;

    CComboBox     m_comboTargetEquip;
    CComboBox     m_comboEquipSpec;
    CComboBox     m_comboBatterySpec;
    CDateTimeCtrl m_dtPickerManuf;
    CComboBox     m_comboRegionMajor;
    CComboBox     m_comboRegionDetail;
    CEdit         m_editSerialNo;

    enum class State { IDLE, WAIT_SESSION, WAIT_FC, WAIT_READ_FF, WAIT_READ_CF, WAIT_WRITE_RESP };
    State m_eState = State::IDLE;

    enum class PendingAction { Read, Write };
    PendingAction m_ePending = PendingAction::Read;

    std::vector<uint8_t> m_pendingMsg;
    std::vector<uint8_t> m_isoTpBuffer;
    int m_isoTpExpectedLen = 0;

    void prvSendSessionRequest(PendingAction next);
    void prvSendReadRequest();
    void prvSendWriteRequest();
    std::vector<uint8_t> prvBuildPayload();
    void prvApplyPayload(const std::vector<uint8_t>& data);
    void prvUpdateRegionDetail(int majorIdx);
    void prvSetControlsEnabled(bool enabled);
    void prvLog(bool isTx, const std::vector<uint8_t>& frame);

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    virtual void PostNcDestroy();
    DECLARE_MESSAGE_MAP()

public:
    afx_msg void OnBnClickedButtonRegInfoAction();
    afx_msg void OnCbnSelchangeComboRegionMajor();
    afx_msg void OnClose();
};
