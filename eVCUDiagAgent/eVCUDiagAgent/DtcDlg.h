#pragma once
#include "afxdialogex.h"

#include <vector>
#include <cstdint>
#include "VehicleType.h"

// CDtcDlg dialog
class CeVCUDiagAgentDlg;

class CDtcDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CDtcDlg)

public:
	CDtcDlg(CWnd* pParent = nullptr);   // standard constructor
	virtual ~CDtcDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DTC_DLG };
#endif

public:
	CeVCUDiagAgentDlg* m_pMainDlg;

private:
	CRect m_rcDlgPos;
	CRect m_rcListCtrlPos;

	CRect m_rcCheckBtnPos;
	LONG m_lCheckBtnHMargin;
	CRect m_rcClearBtnPos;
	LONG m_lClearBtnHMargin;
	CRect m_rcDtcCheckBtnPos;
	LONG m_lDtcCheckBtnHMargin;
	CRect m_rcDtcClearBtnPos;
	LONG m_lDtcClearBtnHMargin;

	CRect m_rcVcuChbxPos;
	LONG m_lVcuChbxHMargin;
	CRect m_rcBmsChbxPos;
	LONG m_lBmsChbxHMargin;
	CRect m_rcObcChbxPos;
	LONG m_lObcChbxHMargin;
	CRect m_rcMcuChbxPos;
	LONG m_lMcuChbxHMargin;
	CRect m_rcEwpChbxPos;
	LONG m_lEwpChbxHMargin;

	CRect m_rcStaticPos;
	long m_lStaticHMargin;
	long m_lStaticVMargin;
	CRect m_rcPorgressPos;
	long m_lProgressHMargin;
	long m_lProgressVMargin;

private:
	struct DtcItem
	{
		CString ecu;
		CString dtcCode;
		CString name;
		CString status;
		CString recordNo;
	};

	std::vector<DtcItem> m_xDtcItemList;

private:
	// ── DTC 시퀀스 상태 머신 ────────────────────────────────────────────────
	// Check 흐름:  SESSION_CHECK → QUERY1 → QUERY2 → QUERY3 → IDLE
	// Clear 흐름:  SESSION_CLEAR → QUERY1 → QUERY2 → QUERY3 → CLEAR → IDLE
	// 배치 흐름:   위 시퀀스를 제어기별로 반복 (WAIT_BEFORE_NEXT_ECU로 연결)
	enum class DtcClearState {
		IDLE,                       // 대기 상태
		WAIT_BEFORE_NEXT_ECU,       // 배치: 다음 제어기 시작 전 200ms 대기
		WAIT_TP_PRE,                // 동작 전 TesterPresent 2회 확인 (연결 검증)
		WAIT_TP_POST,               // 동작 후 TesterPresent 2회 확인 (연결 유지 확인)
		// ── SM3 BMS DTC Clear 전용 상태 (0x79B/0x7BB, KWP2000-like) ──
		WAIT_SM3_SESSION_RESP,      // 10 C0 전송 후 50 대기
		WAIT_SM3_READ_RESP,         // 21 80 전송 후 멀티프레임 수신 대기
		WAIT_SM3_TP_RESP,           // 3E 01 전송 후 7E 대기
		WAIT_SM3_CLEAR_RESP,        // 14 FF FF FF 전송 후 응답 대기
		// ── KONA OBC 전용 상태 (0x7E5/0x7ED, 단일 쿼리) ──
		WAIT_KONA_OBC_SESSION_RESP, // 10 81 전송 후 50 81 대기 (Check/Clear 공통)
		WAIT_KONA_OBC_QUERY_RESP,   // 18 00 FF 00 전송 후 응답 대기
		// ── Check / Clear 공통 상태 ──
		WAIT_SESSION_RESP_CHECK,    // Check용 DiagnosticSessionControl(10 90) 응답 대기
		WAIT_SESSION_RESP_CLEAR,    // Clear용 DiagnosticSessionControl(10 90) 응답 대기
		WAIT_BEFORE_CLEAR,          // DTC Clear 요청 전 100ms 대기
		WAIT_CLEAR_RESP,            // ClearDiagnosticInformation(14 FF 00) 응답 대기
		WAIT_BEFORE_QUERY1,         // 그룹1 쿼리(18 20 FF) 전 100ms 대기
		WAIT_QUERY1_RESP,           // 그룹1 ReadDTCByStatusMask 응답 대기
		WAIT_BEFORE_QUERY2,         // 그룹2 쿼리(18 40 FF) 전 100ms 대기
		WAIT_QUERY2_RESP,           // 그룹2 응답 대기
		WAIT_BEFORE_QUERY3,         // 그룹3 쿼리(18 60 FF) 전 100ms 대기
		WAIT_QUERY3_RESP,           // 그룹3 응답 대기
	};
	DtcClearState m_eDtcClearState = DtcClearState::IDLE;
	UINT_PTR m_uDtcClearTimer = 0;

	unsigned long m_uClearTxId = 0x7E4;  // 현재 통신 중인 제어기 TX ID (BMS=7E4, MCU=7E3, LDC=7E6)
	uint8_t m_uLastReqSid = 0;           // 마지막으로 보낸 요청 SID (응답 검증 시 +0x40 비교)
	bool m_bCheckOnly = false;           // true=Check만, false=Clear
	std::vector<unsigned long> m_xPendingEcus;  // 배치 처리 대기 중인 제어기 TX ID 큐
	bool m_bBatchClear = false;          // 배치 모드에서 Check(false)인지 Clear(true)인지
	int m_iTpCount = 0;                  // 현재 TP 확인 단계에서 보낸 횟수
	int m_iTpConfirmed = 0;             // 현재 TP 확인 단계에서 받은 응답 수
	CString m_strQueryStatus;           // 현재 쿼리 그룹의 상태 문자열 (빈 문자열 = statusByte 파싱)

	// ── ISO-TP 멀티프레임 수신 버퍼 ─────────────────────────────────────────
	// First Frame → 버퍼 시작, Consecutive Frame → 누적, 완성 시 파싱
	// BS=8: 8개 CF 수신 후 버퍼 미완성이면 FC 재전송 + SN 리셋
	std::vector<uint8_t> m_isoTpBuffer;
	int m_isoTpTotalLength = 0;  // FF에서 선언한 전체 데이터 길이
	int m_isoTpSequence = 0;     // 다음에 올 CF의 예상 시퀀스 번호
	int m_isoTpBlockCount = 0;   // 현재 블록에서 받은 CF 개수 (8개마다 FC 재전송)

private:
	void prvAddDtc(const DtcItem& item);
	void prvAppendDtc(const DtcItem& item);
	void prvClearDtcList();
	void prvCheckOnly(int nID);
	void prvParseBmsDtcResponse(const std::vector<uint8_t>& payload);
	void prvHandleDtcQueryResponse(const std::vector<uint8_t>& isotpData, unsigned long txId);
	void prvUpdateProgress(int percent, LPCTSTR statusText);
	void prvStartNextEcu();
	void prvTryNextEcu();
	void prvMarkDtcsAsCleared();
	void prvStartTpPreVerify();
	void prvStartTpPostVerify();

public:
	bool IsIdle() const;
	bool IsWaitingForTpResponse() const;
	bool prvHandleIsoTpFrame(const std::vector<uint8_t>& payload, unsigned long fcTxId);
	void UpdateCheckboxAvailability(VehicleType bmsType, VehicleType obcType, VehicleType mcuType, VehicleType ldcType);

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	CListCtrl m_listDtc;
	afx_msg void OnLvnItemchangedListSheetDtc(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnBnClickedCheckVcu();
	afx_msg void OnBnClickedCheckBms();
	afx_msg void OnBnClickedCheckObc();
	afx_msg void OnBnClickedCheckMcu();
	afx_msg void OnBnClickedCheckEwp();
	afx_msg void OnBnClickedButtonDtcChckAll();
	afx_msg void OnBnClickedButtonClearAll();
	afx_msg void OnBnClickedButtonDtcCheck();
	afx_msg void OnBnClickedButtonDtcClear();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	void OnBmsCanResponse(const std::vector<uint8_t>& payload);
};
