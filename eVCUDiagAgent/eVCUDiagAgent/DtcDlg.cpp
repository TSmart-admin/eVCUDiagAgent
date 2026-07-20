// CDtcDlg.cpp : implementation file
//

#include "pch.h"
#include "eVCUDiagAgent.h"
#include "eVCUDiagAgentDlg.h"
#include "afxdialogex.h"
#include "DtcDlg.h"

#define DTC_CLEAR_TIMER_ID  20

// ─── DTC Database ────────────────────────────────────────────────────────────
struct DtcDef { const wchar_t* code; const wchar_t* name; };

static const DtcDef g_YfVcu[] = {
	{ L"P0504", L"브레이크 \"A\"/\"B\" 스위치 및 회로 고장" },
	{ L"P0341", L"변속기 유압 센서/스위치 회로 성능 이상" },
	{ L"P0942", L"1차 클러치 압력센서 회로이상 - 신호값 낮음" },
	{ L"P0943", L"1차 클러치 압력센서 회로이상 - 신호값 높음" },
	{ L"P0A0F", L"엔진동작 이상" },
	{ L"P1610", L"이모빌라이저 - 미작동 ECU 강탈" },
	{ L"P1679", L"이모빌라이저 - EMS 데이터 이상" },
	{ L"P1696", L"이모빌라이저 - 인증실패" },
	{ L"P1744", L"변속기 엔진 클러치 시스템 성능 이상" },
	{ L"P1A77", L"제네레이터(HSG) 벨트 이상" },
	{ L"P1A86", L"SOC 이상" },
	{ L"U0001", L"CAN 통신 이상" },
	{ L"U0100", L"CAN 통신 회로 - EMS 응답 지연 (C-CAN)" },
	{ L"U0110", L"CAN 통신 회로 - MCU 응답 지연" },
	{ L"U0111", L"CAN 통신 회로 - BMS 응답 지연" },
	{ L"U0298", L"CAN 통신 회로 - DC컨버터모듈 응답 지연" },
	{ L"U1001", L"CAN 버스 OFF (H-CAN)" },
	{ L"U1002", L"CAN 통신 회로 - EMS 응답 지연 (H-CAN)" },
	{ L"U1005", L"CAN 통신 회로 - MCU 응답 지연 (H-CAN)" },
	{ L"U1006", L"CAN 통신 회로 - BMS 응답 지연 (H-CAN)" },
};

static const DtcDef g_YfBms[] = {
	{ L"P0A0D", L"고전압 배터리 안전 플러그 개방" },
	{ L"P0A7E", L"고전압 배터리 과온" },
	{ L"P0A7F", L"고전압 배터리 성능저하" },
	{ L"P0A3D", L"고전압 배터리 온도센서 1회로 접지 단락" },
	{ L"P0A9E", L"고전압 배터리 온도센서 1회로 전원선 단락 또는 단선" },
	{ L"P0A06", L"고전압 배터리 셀전압 이상" },
	{ L"P0AAD", L"고전압 배터리 흡기온 센서 이상" },
	{ L"P0AAE", L"고전압 배터리 흡기온 센서 접지 단락" },
	{ L"P0AAF", L"고전압 배터리 흡기온 센서 전원선 단락" },
	{ L"P0AC1", L"고전압 배터리 전류 센서 단선 또는 접지 단락" },
	{ L"P0AC2", L"고전압 배터리 전류 센서 전원선 단락" },
	{ L"P0AC7", L"고전압 배터리 온도센서 2회로 접지 단락" },
	{ L"P0AC8", L"고전압 배터리 온도센서 2회로 전원선 단락 또는 단선" },
	{ L"P0AC9", L"고전압 배터리 온도센서 3회로 접지 단락" },
	{ L"P0ACA", L"고전압 배터리 온도센서 3회로 전원선 단락 또는 단선" },
	{ L"P0ACD", L"고전압 배터리 온도센서 4회로 접지 단락" },
	{ L"P0ACE", L"고전압 배터리 온도센서 4회로 전원선 단락" },
	{ L"P0AEB", L"고전압 배터리 온도센서 5회로 접지 단락" },
	{ L"P0BC4", L"고전압 배터리 온도센서 5회로 접지 단락" },
	{ L"P0BC5", L"고전압 배터리 온도센서 5회로 전원선 단락 또는 단선" },
	{ L"P1B03", L"보조 배터리 온도센서 회로 이상" },
	{ L"P1B25", L"고전압 배터리 고전압 경로 이상" },
	{ L"P1B62", L"고전압 배터리 전류센싱 라인 이상" },
	{ L"P1B70", L"고전압 배터리 저전압" },
	{ L"P1B71", L"고전압 배터리 과전압" },
	{ L"P1B74", L"고전압 배터리 전압밸런싱 라인 단선" },
	{ L"P1B76", L"고전압 배터리 릴레이 흡착" },
	{ L"P1B77", L"고전압 배터리 프리차징 실패" },
	{ L"P1B96", L"고전압 배터리 전압불일치 이상" },
	{ L"P1B97", L"고전압 배터리 온도센서 이상" },
	{ L"P1B8A", L"고전압 배터리 팬 모듈 고장" },
	{ L"U0001", L"CAN 통신 이상 (C-CAN)" },
	{ L"U0110", L"CAN 통신 회로 - MCU 응답 지연 (C-CAN)" },
	{ L"U1005", L"CAN 통신 회로 - MCU 응답 지연 (H-CAN)" },
};

static const DtcDef g_YfMcu[] = {
	{ L"P0A0D", L"고전압 시스템 인터록 회로 미체결" },
	{ L"P0A1B", L"구동 모터 제어기 이상" },
	{ L"P0A2B", L"구동 모터 온도센서 성능 이상" },
	{ L"P0A2C", L"구동 모터 온도센서 전압 낮음" },
	{ L"P0A2D", L"구동 모터 온도센서 전압 높음" },
	{ L"P0A2F", L"구동 모터 과열" },
	{ L"P0A37", L"제너레이터(HSG) 온도센서 성능 이상" },
	{ L"P0A38", L"제너레이터(HSG) 온도센서 전압 낮음" },
	{ L"P0A39", L"제너레이터(HSG) 온도센서 전압 높음" },
	{ L"P0A3B", L"제너레이터(HSG) 과열" },
	{ L"P0A3C", L"구동 모터 인버터 과열" },
	{ L"P0A3E", L"제너레이터(HSG) 인버터 과열" },
	{ L"P0A40", L"구동 모터 위치센서 성능 이상" },
	{ L"P0A41", L"구동 모터 위치센서 전압 낮음" },
	{ L"P0A42", L"구동 모터 위치센서 전압 높음" },
	{ L"P0A4C", L"제너레이터(HSG) 위치센서 성능 이상" },
	{ L"P0A4D", L"제너레이터(HSG) 위치센서 전압 낮음" },
	{ L"P0A4E", L"제너레이터(HSG) 위치센서 전압 높음" },
	{ L"P0A5D", L"구동 모터 전류 센서 U상 이상" },
	{ L"P0A5E", L"구동 모터 U상 전류센서 전압 낮음" },
	{ L"P0A5F", L"구동 모터 U상 전류센서 전압 높음" },
	{ L"P0A60", L"구동 모터 전류 센서 V상 이상" },
	{ L"P0A61", L"구동 모터 V상 전류센서 전압 낮음" },
	{ L"P0A62", L"구동 모터 V상 전류센서 전압 높음" },
	{ L"P0A72", L"제너레이터(HSG) U상 전류 센서 이상" },
	{ L"P0A73", L"제너레이터(HSG) U상 전류센서 전압 낮음" },
	{ L"P0A74", L"제너레이터(HSG) U상 전류센서 전압 높음" },
	{ L"P0A75", L"제너레이터(HSG) V상 전류 센서 이상" },
	{ L"P0A76", L"제너레이터(HSG) V상 전류센서 전압 낮음" },
	{ L"P0A77", L"제너레이터(HSG) V상 전류센서 전압 높음" },
	{ L"P0A78", L"구동 모터 성능 이상" },
	{ L"P0A7A", L"제너레이터(HSG) 인버터 성능 이상" },
	{ L"P0A93", L"인버터 A 냉각 시스템 성능 이상" },
	{ L"P0AEE", L"구동 모터 인버터 온도센서 성능 이상" },
	{ L"P0AEF", L"구동 모터 온도센서 전압 낮음" },
	{ L"P0AF0", L"구동 모터 온도센서 전압 높음" },
	{ L"P0BCD", L"제너레이터(HSG) 인버터 온도센서 성능 이상" },
	{ L"P0BCE", L"제너레이터(HSG) 인버터 온도센서 전압 낮음" },
	{ L"P0BCF", L"제너레이터(HSG) 인버터 온도센서 전압 높음" },
	{ L"P0C17", L"구동 모터 위치센서 미배정" },
	{ L"P0C31", L"인버터 B 냉각 시스템 성능 이상" },
	{ L"P0C73", L"전동식 워터 펌프 (EWP) 성능 이상" },
	{ L"P1C64", L"구동 모터 케이블 단선" },
	{ L"P1C6A", L"제너레이터(HSG) 케이블 단선" },
	{ L"P1C76", L"제너레이터(HSG) 위치센서 미배정" },
	{ L"P1A89", L"LDC 전류센서 이상" },
	{ L"U0001", L"CAN 통신 이상 (C-CAN)" },
	{ L"U0100", L"CAN 통신 회로 - TCU 응답 지연(C-CAN)" },
	{ L"U0111", L"CAN 통신 회로 - BMS 응답 지연(C-CAN)" },
	{ L"U0122", L"CAN 통신 회로 - TCS(VDC) 응답 지연" },
	{ L"U0129", L"CAN 통신 회로 - BRAKE 응답 지연" },
	{ L"U0293", L"CAN 통신 회로 - HCU/VCU 응답 지연(C-CAN)" },
	{ L"U1001", L"CAN 버스 OFF(H-CAN)" },
	{ L"U1003", L"CAN 통신 회로 - TCU 응답 지연 (H-CAN)" },
	{ L"U1004", L"CAN 통신 회로 - HCU 응답 지연 (H-CAN)" },
	{ L"U1006", L"CAN 통신 회로 - BMS 응답 지연 (H-CAN)" },
	{ L"U1116", L"CAN 통신 회로 - EWP 응답 지연 (C-CAN)" },
};

static const DtcDef g_YfLdc[] = {
	{ L"P0A94", L"LDC 성능이상" },
	{ L"P0C3A", L"LDC 온도센서 이상-단선" },
	{ L"P0C3B", L"LDC 온도센서 이상-단락" },
	{ L"P1A88", L"LDC 냉각 시스템 이상" },
	{ L"P1A89", L"LDC 전류센서 이상" },
	{ L"U0001", L"CAN 통신 이상 (C-CAN)" },
	{ L"U0110", L"CAN 통신 회로 - MCU 응답 지연(C-CAN)" },
	{ L"U0111", L"CAN 통신 회로 - BMS 응답 지연(C-CAN)" },
	{ L"U0293", L"CAN 통신 회로 - HCU/VCU 응답 지연(C-CAN)" },
};

static const DtcDef g_Konaobc[] = {
	{ L"P0D09", L"고전압 배터리 전압과 OBC 출력전압 편차 높음" },
	{ L"P0D21", L"배터리 충전기 출력 전압 낮음" },
	{ L"P0D24", L"배터리 충전기 과열" },
	{ L"P0D27", L"배터리 충전기 입력 전압 낮음" },
	{ L"P0D28", L"배터리 충전기 입력 전압 높음" },
	{ L"P0D2A", L"배터리 충전기 입력 전류 높음" },
	{ L"P0D39", L"배터리 충전기 입력 전류 센서 성능 이상" },
	{ L"P0D3A", L"배터리 충전기 입력 전류 센서 전압 낮음" },
	{ L"P0D3B", L"배터리 충전기 입력 전압 센서 전압 높음" },
	{ L"P0D3E", L"배터리 충전기 입력 전압 센서 성능 이상" },
	{ L"P0D3F", L"배터리 충전기 입력 전압 센서 전압 낮음" },
	{ L"P0D40", L"배터리 충전기 입력 전압 센서 전압 높음" },
	{ L"P0D4E", L"배터리 충전기 출력 전압 센서 전압 낮음" },
	{ L"P0D4F", L"배터리 충전기 출력 전압 센서 전압 높음" },
	{ L"P0D52", L"배터리 충전기 출력 전압 센서 성능 이상" },
	{ L"P0D53", L"배터리 충전기 출력 전류 센서 전압 낮음" },
	{ L"P0D54", L"배터리 충전기 출력 전류 센서 전압 높음" },
	{ L"P0D58", L"근접감지 회로 전압 낮음" },
	{ L"P0D59", L"근접감지 회로 전압 높음" },
	{ L"P0D5C", L"배터리 충전기 출력파워 성능 이상" },
	{ L"P0D67", L"배터리 충전기 제어모듈 성능 이상" },
	{ L"P0D90", L"배터리 충전기 입력 주파수 이상" },
	{ L"P1CFA", L"외부 완속충전기 CP신호 이상" },
	{ L"P1CFB", L"외부 급속충전기 CP신호 이상" },
	{ L"P1E01", L"배터리 충전기 PFC전압 센서 성능 이상" },
	{ L"P1E02", L"배터리 충전기 PFC전압 센서 전압 낮음" },
	{ L"P1E03", L"배터리 충전기 PFC전압 센서 전압 높음" },
	{ L"P1E04", L"배터리 충전기 온도 센서 A 성능 이상" },
	{ L"P1E05", L"배터리 충전기 온도 센서 A 전압 낮음" },
	{ L"P1E06", L"배터리 충전기 온도 센서 A 전압 높음" },
	{ L"P1E07", L"배터리 충전기 온도 센서 B 성능 이상" },
	{ L"P1E08", L"배터리 충전기 온도 센서 B 전압 낮음" },
	{ L"P1E09", L"배터리 충전기 온도 센서 B 전압 높음" },
	{ L"P1E0A", L"배터리 충전기 출력 전압 높음" },
	{ L"P1E0B", L"배터리 충전기 출력 전류 높음" },
	{ L"P1E0C", L"배터리 충전기 입력 릴레이 융착" },
	{ L"P1E13", L"배터리 충전기 파워모듈 전원 이상" },
	{ L"P1E14", L"배터리 충전기 PFC 출력 전압 높음" },
	{ L"P1E1F", L"IG3릴레이 오픈" },
	{ L"P1E20", L"IG3릴레이 제어 회로 이상" },
	{ L"P1E21", L"인렛 잠금 모드 스위치 LED 제어회로 이상" },
	{ L"U0001", L"CAN 통신 이상(P-CAN)" },
	{ L"U0110", L"CAN 통신 회로 - MCU 응답 지연 (P-CAN)" },
	{ L"U0111", L"CAN 통신 회로 - BMS 응답 지연 (P-CAN)" },
	{ L"U0146", L"CAN 통신 회로 - 게이트웨이 응답 지연 (P-CAN)" },
	{ L"U0293", L"CAN 통신 회로 - HCU/VCU 응답 지연 (P-CAN)" },
};
// ─────────────────────────────────────────────────────────────────────────────


// CDtcDlg dialog

IMPLEMENT_DYNAMIC(CDtcDlg, CDialogEx)

CDtcDlg::CDtcDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_DTC_DLG, pParent),
	m_pMainDlg(nullptr)
{

}

CDtcDlg::~CDtcDlg()
{
}

void CDtcDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_LIST_SHEET_DTC, m_listDtc);
}


BEGIN_MESSAGE_MAP(CDtcDlg, CDialogEx)
	ON_WM_SIZE()
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_SHEET_DTC, &CDtcDlg::OnLvnItemchangedListSheetDtc)
	ON_BN_CLICKED(IDC_CHECK_VCU, &CDtcDlg::OnBnClickedCheckVcu)
	ON_BN_CLICKED(IDC_CHECK_BMS, &CDtcDlg::OnBnClickedCheckBms)
	ON_BN_CLICKED(IDC_CHECK_OBC, &CDtcDlg::OnBnClickedCheckObc)
	ON_BN_CLICKED(IDC_CHECK_MCU, &CDtcDlg::OnBnClickedCheckMcu)
	ON_BN_CLICKED(IDC_CHECK_EWP, &CDtcDlg::OnBnClickedCheckEwp)
	ON_BN_CLICKED(IDC_BUTTON_DTC_CHCK_ALL, &CDtcDlg::OnBnClickedButtonDtcChckAll)
	ON_BN_CLICKED(IDC_BUTTON_CLEAR_ALL, &CDtcDlg::OnBnClickedButtonClearAll)
	ON_BN_CLICKED(IDC_BUTTON_DTC_CHECK, &CDtcDlg::OnBnClickedButtonDtcCheck)
	ON_BN_CLICKED(IDC_BUTTON_DTC_CLEAR, &CDtcDlg::OnBnClickedButtonDtcClear)
	ON_WM_TIMER()
END_MESSAGE_MAP()


// CDtcDlg message handlers

BOOL CDtcDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// TODO:  Add extra initialization here

	// Save window postions and margins(for resizing)
	GetClientRect(&m_rcDlgPos);

	GetDlgItem(IDC_LIST_SHEET_DTC)->GetWindowRect(&m_rcListCtrlPos);
	ScreenToClient(&m_rcListCtrlPos);

	GetDlgItem(IDC_BUTTON_DTC_CHCK_ALL)->GetWindowRect(&m_rcCheckBtnPos);
	ScreenToClient(&m_rcCheckBtnPos);
	m_lCheckBtnHMargin = m_rcDlgPos.right - m_rcCheckBtnPos.right;  // For right,top alignment

	GetDlgItem(IDC_BUTTON_CLEAR_ALL)->GetWindowRect(&m_rcClearBtnPos);
	ScreenToClient(&m_rcClearBtnPos);
	m_lClearBtnHMargin = m_rcDlgPos.right - m_rcClearBtnPos.right;  // For right,top alignment

	GetDlgItem(IDC_BUTTON_DTC_CHCK_ALL)->EnableWindow(FALSE);
	GetDlgItem(IDC_BUTTON_CLEAR_ALL)->EnableWindow(FALSE);

	GetDlgItem(IDC_BUTTON_DTC_CHECK)->GetWindowRect(&m_rcDtcCheckBtnPos);
	ScreenToClient(&m_rcDtcCheckBtnPos);
	m_lDtcCheckBtnHMargin = m_rcDlgPos.right - m_rcDtcCheckBtnPos.right;  // For right,top alignment

	GetDlgItem(IDC_BUTTON_DTC_CLEAR)->GetWindowRect(&m_rcDtcClearBtnPos);
	ScreenToClient(&m_rcDtcClearBtnPos);
	m_lDtcClearBtnHMargin = m_rcDlgPos.right - m_rcDtcClearBtnPos.right;  // For right,top alignment

	GetDlgItem(IDC_CHECK_VCU)->GetWindowRect(&m_rcVcuChbxPos);
	ScreenToClient(&m_rcVcuChbxPos);
	m_lVcuChbxHMargin = m_rcDlgPos.right - m_rcVcuChbxPos.right;  // For right,top alignment

	GetDlgItem(IDC_CHECK_BMS)->GetWindowRect(&m_rcBmsChbxPos);
	ScreenToClient(&m_rcBmsChbxPos);
	m_lBmsChbxHMargin = m_rcDlgPos.right - m_rcBmsChbxPos.right;  // For right,top alignment

	GetDlgItem(IDC_CHECK_OBC)->GetWindowRect(&m_rcObcChbxPos);
	ScreenToClient(&m_rcObcChbxPos);
	m_lObcChbxHMargin = m_rcDlgPos.right - m_rcObcChbxPos.right;  // For right,top alignment

	GetDlgItem(IDC_CHECK_MCU)->GetWindowRect(&m_rcMcuChbxPos);
	ScreenToClient(&m_rcMcuChbxPos);
	m_lMcuChbxHMargin = m_rcDlgPos.right - m_rcMcuChbxPos.right;  // For right,top alignment

	GetDlgItem(IDC_CHECK_EWP)->GetWindowRect(&m_rcEwpChbxPos);
	ScreenToClient(&m_rcEwpChbxPos);
	m_lEwpChbxHMargin = m_rcDlgPos.right - m_rcEwpChbxPos.right;  // For right,top alignment

	GetDlgItem(IDC_STATIC_STATUS)->GetWindowRect(&m_rcStaticPos);
	ScreenToClient(&m_rcStaticPos);
	m_lStaticHMargin = m_rcDlgPos.right - m_rcStaticPos.right;  // For right,bottom alignment
	m_lStaticVMargin = m_rcDlgPos.bottom - m_rcStaticPos.bottom;

	GetDlgItem(IDC_PROGRESS_DTC)->GetWindowRect(&m_rcPorgressPos);
	ScreenToClient(&m_rcPorgressPos);
	m_lProgressHMargin = m_rcDlgPos.right - m_rcPorgressPos.right;  // For right,bottom alignment
	m_lProgressVMargin = m_rcDlgPos.bottom - m_rcPorgressPos.bottom;

	((CProgressCtrl*)GetDlgItem(IDC_PROGRESS_DTC))->SetRange(0, 100);
	((CProgressCtrl*)GetDlgItem(IDC_PROGRESS_DTC))->SetPos(0);

	// Extended style
	m_listDtc.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

	// Columns
	CRect rect;
	m_listDtc.GetClientRect(&rect);
	m_listDtc.InsertColumn(0, _T("ECU"), LVCFMT_LEFT, (rect.Width() * 10) / 100); 
	m_listDtc.InsertColumn(1, _T("DTC CODE"), LVCFMT_LEFT, (rect.Width() * 20) / 100);
	m_listDtc.InsertColumn(2, _T("NAME"), LVCFMT_LEFT, (rect.Width() * 40) / 100);
	m_listDtc.InsertColumn(3, _T("STATUS"), LVCFMT_LEFT, (rect.Width() * 15) / 100);
	m_listDtc.InsertColumn(4, _T("RECORD #"), LVCFMT_CENTER, (rect.Width() * 15) / 100);

	// example
	DtcItem dtc;
	dtc.ecu = _T("VCU");
	dtc.dtcCode = _T("P0123");
	dtc.name = _T("Throttle Position Sensor");
	dtc.status = _T("Active");
	dtc.recordNo = _T("1");

	prvAppendDtc(dtc);

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

void CDtcDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);

	if (!::IsWindow(GetDlgItem(IDC_LIST_SHEET_DTC)->GetSafeHwnd()))
		return;

	// TODO: Add your message handler code here
	int deltax = cx - m_rcDlgPos.Width();
	int deltay = cy - m_rcDlgPos.Height();

	// resizing ListControl
	CRect neu = m_rcListCtrlPos;
	neu.right += deltax;
	neu.bottom += deltay;
	GetDlgItem(IDC_LIST_SHEET_DTC)->MoveWindow(neu);

	// alignment items
	CRect cli;
	int width;
	int height;

	GetClientRect(&cli);

	// 'Check All' button: right and top alignment
	width = m_rcCheckBtnPos.Width();
	height = m_rcCheckBtnPos.Height();
	neu.left = cli.right - m_lCheckBtnHMargin - width;
	neu.top = m_rcCheckBtnPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_BUTTON_DTC_CHCK_ALL)->MoveWindow(neu);

	// 'Clear' button: right and top alignment
	width = m_rcClearBtnPos.Width();
	height = m_rcClearBtnPos.Height();
	neu.left = cli.right - m_lClearBtnHMargin - width;
	neu.top = m_rcClearBtnPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_BUTTON_CLEAR_ALL)->MoveWindow(neu);

	// 'DTC Check' button: right and top alignment
	width = m_rcDtcCheckBtnPos.Width();
	height = m_rcDtcCheckBtnPos.Height();
	neu.left = cli.right - m_lDtcCheckBtnHMargin - width;
	neu.top = m_rcDtcCheckBtnPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_BUTTON_DTC_CHECK)->MoveWindow(neu);

	// 'DTC Clear' button: right and top alignment
	width = m_rcDtcClearBtnPos.Width();
	height = m_rcDtcClearBtnPos.Height();
	neu.left = cli.right - m_lDtcClearBtnHMargin - width;
	neu.top = m_rcDtcClearBtnPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_BUTTON_DTC_CLEAR)->MoveWindow(neu);

	// 'VCU' check box: right and top alignment
	width = m_rcVcuChbxPos.Width();
	height = m_rcVcuChbxPos.Height();
	neu.left = cli.right - m_lVcuChbxHMargin - width;
	neu.top = m_rcVcuChbxPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_CHECK_VCU)->MoveWindow(neu);

	// 'BMS' check box: right and top alignment
	width = m_rcBmsChbxPos.Width();
	height = m_rcBmsChbxPos.Height();
	neu.left = cli.right - m_lBmsChbxHMargin - width;
	neu.top = m_rcBmsChbxPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_CHECK_BMS)->MoveWindow(neu);

	// 'OBC' check box: right and top alignment
	width = m_rcObcChbxPos.Width();
	height = m_rcObcChbxPos.Height();
	neu.left = cli.right - m_lObcChbxHMargin - width;
	neu.top = m_rcObcChbxPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_CHECK_OBC)->MoveWindow(neu);

	// 'MCU' check box: right and top alignment
	width = m_rcMcuChbxPos.Width();
	height = m_rcMcuChbxPos.Height();
	neu.left = cli.right - m_lMcuChbxHMargin - width;
	neu.top = m_rcMcuChbxPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_CHECK_MCU)->MoveWindow(neu);

	// 'EWP' check box: right and top alignment
	width = m_rcEwpChbxPos.Width();
	height = m_rcEwpChbxPos.Height();
	neu.left = cli.right - m_lEwpChbxHMargin - width;
	neu.top = m_rcEwpChbxPos.top;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_CHECK_EWP)->MoveWindow(neu);

	// Static Box: right and bottom alignment
	width = m_rcStaticPos.Width();
	height = m_rcStaticPos.Height();
	neu.left = cli.right - m_lStaticHMargin - width;
	neu.top = cli.bottom - m_lStaticVMargin - height;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_STATIC_STATUS)->MoveWindow(neu);

	// Progress Bar: right and bottom alignment
	width = m_rcPorgressPos.Width();
	height = m_rcPorgressPos.Height();
	neu.left = cli.right - m_lProgressHMargin - width;
	neu.top = cli.bottom - m_lProgressVMargin - height;
	neu.right = neu.left + width;
	neu.bottom = neu.top + height;
	GetDlgItem(IDC_PROGRESS_DTC)->MoveWindow(neu);
}

void CDtcDlg::OnLvnItemchangedListSheetDtc(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: Add your control notification handler code here
	*pResult = 0;
}

void CDtcDlg::prvAppendDtc(const DtcItem& item)
{
	int index = m_listDtc.InsertItem(m_listDtc.GetItemCount(), item.ecu);

	m_listDtc.SetItemText(index, 1, item.dtcCode);
	m_listDtc.SetItemText(index, 2, item.name);
	m_listDtc.SetItemText(index, 3, item.status);
	m_listDtc.SetItemText(index, 4, item.recordNo);
}

void CDtcDlg::prvAddDtc(const DtcItem& item)
{
	m_xDtcItemList.push_back(item);
	prvAppendDtc(item);
}

void CDtcDlg::prvClearDtcList()
{
	m_xDtcItemList.clear();
	m_listDtc.DeleteAllItems();
}

void CDtcDlg::prvCheckOnly(int nID)
{
	int ids[] = {
		IDC_CHECK_VCU,
		IDC_CHECK_BMS,
		IDC_CHECK_OBC,
		IDC_CHECK_MCU,
		IDC_CHECK_EWP
	};

	for (int i = 0; i < 5; i++)
		CheckDlgButton(ids[i], ids[i] == nID ? BST_CHECKED : BST_UNCHECKED);
}


void CDtcDlg::OnBnClickedCheckVcu()
{
	prvCheckOnly(IDC_CHECK_VCU);
	if (m_pMainDlg) m_pMainDlg->ClearTpEcus();  // VCU는 TP 없음
}

void CDtcDlg::OnBnClickedCheckBms()
{
	prvCheckOnly(IDC_CHECK_BMS);
	if (m_pMainDlg) {
		m_pMainDlg->ClearTpEcus();
		switch (m_pMainDlg->m_nBmsType)
		{
		case VEHICLE_SM3:       break;  // SM3는 Clear 시퀀스 내에서 TP 처리, 주기 전송 불필요
		case VEHICLE_YF_SONATA: m_pMainDlg->SetTpEcuActive(0x7E4, 0x7EC); break;
		default: break;
		}
	}
}

void CDtcDlg::OnBnClickedCheckObc()
{
	prvCheckOnly(IDC_CHECK_OBC);
	if (m_pMainDlg) {
		m_pMainDlg->ClearTpEcus();
		if (m_pMainDlg->m_nObcType == VEHICLE_KONA)
			m_pMainDlg->SetTpEcuActive(0x7E5, 0x7ED);
	}
}

void CDtcDlg::OnBnClickedCheckMcu()
{
	prvCheckOnly(IDC_CHECK_MCU);
	if (m_pMainDlg) {
		m_pMainDlg->ClearTpEcus();
		m_pMainDlg->SetTpEcuActive(0x7E3, 0x7EB);  // MCU: 7E3 → 7EB
	}
}

void CDtcDlg::OnBnClickedCheckEwp()
{
	prvCheckOnly(IDC_CHECK_EWP);
	if (m_pMainDlg) {
		m_pMainDlg->ClearTpEcus();
		m_pMainDlg->SetTpEcuActive(0x7E6, 0x7EE);  // LDC: 7E6 → 7EE
	}
}

// [DTC Check All] 버튼: 활성화된 ECU(None 제외)를 대상으로 배치 DTC 조회
void CDtcDlg::OnBnClickedButtonDtcChckAll()
{
	if (!m_pMainDlg) return;
	if (m_uDtcClearTimer != 0) { KillTimer(DTC_CLEAR_TIMER_ID); m_uDtcClearTimer = 0; }

	m_pMainDlg->ClearTpEcus();
	m_xPendingEcus.clear();

	// MCU → BMS(Sonata) → LDC 순으로 배치 큐 등록 (non-None ECU만)
	if (m_pMainDlg->m_nMcuType != VEHICLE_NONE)
	{
		m_pMainDlg->SetTpEcuActive(0x7E3, 0x7EB);
		m_xPendingEcus.push_back(0x7E3);
	}
	if (m_pMainDlg->m_nBmsType == VEHICLE_YF_SONATA)
	{
		m_pMainDlg->SetTpEcuActive(0x7E4, 0x7EC);
		m_xPendingEcus.push_back(0x7E4);
	}
	if (m_pMainDlg->m_nLdcType != VEHICLE_NONE)
	{
		m_pMainDlg->SetTpEcuActive(0x7E6, 0x7EE);
		m_xPendingEcus.push_back(0x7E6);
	}

	if (m_xPendingEcus.empty()) return;

	prvClearDtcList();
	m_bBatchClear = false;
	prvStartNextEcu();
}

void CDtcDlg:: OnBnClickedButtonDtcCheck()
{
	if (!m_pMainDlg) return;

	if (m_uDtcClearTimer != 0) { KillTimer(DTC_CLEAR_TIMER_ID); m_uDtcClearTimer = 0; }
	m_eDtcClearState = DtcClearState::IDLE;

	auto startLiveDtcCheck = [&](unsigned long txId) {
		prvClearDtcList();
		m_uClearTxId = txId;
		m_uLastReqSid = 0x10;
		m_bCheckOnly = true;
		m_xPendingEcus.clear();
		prvStartTpPreVerify();
	};

	if (IsDlgButtonChecked(IDC_CHECK_BMS) == BST_CHECKED && m_pMainDlg->m_nBmsType == VEHICLE_YF_SONATA)
		startLiveDtcCheck(0x7E4);
	else if (IsDlgButtonChecked(IDC_CHECK_OBC) == BST_CHECKED && m_pMainDlg->m_nObcType == VEHICLE_KONA)
	{
		prvClearDtcList();
		m_uClearTxId   = 0x7E5;
		m_uLastReqSid  = 0x10;
		m_bCheckOnly   = true;
		m_xPendingEcus.clear();
		prvUpdateProgress(0, _T("DTC Checking..."));
		m_pMainDlg->m_xLog.PrintColor(RGB(0, 100, 200), _T("[KONA OBC] DTC Check 시작\r\n"));
		m_strQueryStatus.Empty();
		std::vector<uint8_t> session = { 0x02, 0x10, 0x81, 0x00, 0x00, 0x00, 0x00, 0x00 };
		m_pMainDlg->SendCanFrameFromChild(0x7E5, session);
		m_eDtcClearState = DtcClearState::WAIT_KONA_OBC_SESSION_RESP;
	}
	else if (IsDlgButtonChecked(IDC_CHECK_MCU) == BST_CHECKED && m_pMainDlg->m_nMcuType != VEHICLE_NONE)
		startLiveDtcCheck(0x7E3);
	else if (IsDlgButtonChecked(IDC_CHECK_EWP) == BST_CHECKED && m_pMainDlg->m_nLdcType != VEHICLE_NONE)
		startLiveDtcCheck(0x7E6);
	else if (IsDlgButtonChecked(IDC_CHECK_VCU) == BST_CHECKED && m_pMainDlg->m_nBmsType == VEHICLE_YF_SONATA)
	{
		prvClearDtcList();
		for (int i = 0; i < (int)_countof(g_YfVcu); i++) {
			DtcItem item;
			item.ecu = L"VCU"; item.dtcCode = g_YfVcu[i].code; item.name = g_YfVcu[i].name;
			prvAddDtc(item);
		}
	}
}

void CDtcDlg::OnBnClickedButtonDtcClear()
{
	if (!m_pMainDlg) return;

	// Cancel any in-progress sequence and restart
	if (m_uDtcClearTimer != 0) { KillTimer(DTC_CLEAR_TIMER_ID); m_uDtcClearTimer = 0; }
	m_eDtcClearState = DtcClearState::IDLE;

	auto startClear = [&](unsigned long txId) {
		prvClearDtcList();
		m_uClearTxId = txId;
		m_uLastReqSid = 0x10;
		m_bCheckOnly = false;
		m_xPendingEcus.clear();
		prvStartTpPreVerify();
	};

	if (IsDlgButtonChecked(IDC_CHECK_BMS) == BST_CHECKED)
	{
		switch (m_pMainDlg->m_nBmsType)
		{
		case VEHICLE_YF_SONATA:
			startClear(0x7E4);
			break;
		case VEHICLE_SM3:
			prvClearDtcList();
			m_uClearTxId = 0x79B;
			m_uLastReqSid = 0x10;
			m_xPendingEcus.clear();
			m_isoTpBuffer.clear();
			m_isoTpTotalLength = 0;
			m_isoTpSequence = 0;
			m_isoTpBlockCount = 0;
			prvUpdateProgress(0, _T("DTC Clearing..."));
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 100, 200), _T("[SM3 BMS] DTC Clear 시작\r\n"));
			m_pMainDlg->SendCanFrameFromChild(0x79B, { 0x02, 0x10, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00 });
			m_eDtcClearState = DtcClearState::WAIT_SM3_SESSION_RESP;
			break;
		default:
			break;
		}
	}
	else if (IsDlgButtonChecked(IDC_CHECK_OBC) == BST_CHECKED && m_pMainDlg->m_nObcType == VEHICLE_KONA)
	{
		prvClearDtcList();
		m_uClearTxId   = 0x7E5;
		m_uLastReqSid  = 0x10;
		m_bCheckOnly   = false;
		m_xPendingEcus.clear();
		m_isoTpBuffer.clear();
		prvUpdateProgress(0, _T("DTC Clearing..."));
		m_pMainDlg->m_xLog.PrintColor(RGB(0, 100, 200), _T("[KONA OBC] DTC Clear 시작\r\n"));
		m_eDtcClearState = DtcClearState::WAIT_BEFORE_CLEAR;
		m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 100, nullptr);
	}
	else if (IsDlgButtonChecked(IDC_CHECK_MCU) == BST_CHECKED && m_pMainDlg->m_nMcuType != VEHICLE_NONE)
		startClear(0x7E3);
	else if (IsDlgButtonChecked(IDC_CHECK_EWP) == BST_CHECKED && m_pMainDlg->m_nLdcType != VEHICLE_NONE)
		startClear(0x7E6);
	else
		m_pMainDlg->m_xLog.PrintColor(RGB(200, 100, 0), _T("[DTC Clear] 체크박스를 선택하세요.\r\n"));
}

void CDtcDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == DTC_CLEAR_TIMER_ID)
	{
		KillTimer(DTC_CLEAR_TIMER_ID);
		m_uDtcClearTimer = 0;

		// 타이머 만료 시 현재 상태에 따라 다음 UDS 요청 전송
		switch (m_eDtcClearState)
		{
		case DtcClearState::WAIT_QUERY1_RESP:
		case DtcClearState::WAIT_QUERY2_RESP:
		case DtcClearState::WAIT_QUERY3_RESP:
			// FF 수신 후 3초 내 Consecutive Frame 미수신 → 타임아웃
			m_pMainDlg->m_xLog.PrintColor(RGB(200, 0, 0),
				_T("[ISO-TP Timeout] Consecutive Frame not received within 3 seconds\r\n"));
			m_isoTpBuffer.clear();
			m_xPendingEcus.clear();
			prvUpdateProgress(0, _T(""));
			m_eDtcClearState = DtcClearState::IDLE;
			break;
		case DtcClearState::WAIT_BEFORE_NEXT_ECU:
			prvStartNextEcu();
			break;

		case DtcClearState::WAIT_TP_PRE:
		{
			if (m_iTpCount < 1)
			{
				std::vector<uint8_t> tp = { 0x02, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
				m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, tp);
				m_iTpCount++;
				m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 1000, nullptr);
			}
			else
			{
				// 1회 전송 완료 → 결과 평가
				if (m_iTpConfirmed > 0)
				{
					m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[연결 확인] TesterPresent 응답 OK, 동작 시작\r\n"));
					m_uLastReqSid = 0x10;
					std::vector<uint8_t> session = { 0x02, 0x10, 0x90, 0x00, 0x00, 0x00, 0x00, 0x00 };
					m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, session);
					m_eDtcClearState = m_bCheckOnly
						? DtcClearState::WAIT_SESSION_RESP_CHECK
						: DtcClearState::WAIT_SESSION_RESP_CLEAR;
				}
				else
				{
					m_pMainDlg->m_xLog.PrintColor(RGB(200, 0, 0), _T("[연결 안됨] TesterPresent 응답 없음, 동작 취소\r\n"));
					m_xPendingEcus.clear();
					prvUpdateProgress(0, _T(""));
					m_eDtcClearState = DtcClearState::IDLE;
				}
			}
			break;
		}

		case DtcClearState::WAIT_TP_POST:
		{
			if (m_iTpCount < 2)
			{
				std::vector<uint8_t> tp = { 0x02, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
				m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, tp);
				m_iTpCount++;
				m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 1000, nullptr);
			}
			else
			{
				// 동작 후 연결 유지 확인 결과
				if (m_iTpConfirmed > 0)
					m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[연결 유지] 동작 후 연결 정상\r\n"));
				else
					m_pMainDlg->m_xLog.PrintColor(RGB(200, 100, 0), _T("[연결 끊김] 동작 후 TesterPresent 응답 없음\r\n"));
				prvTryNextEcu();  // 배치 남은 것 있으면 다음, 없으면 IDLE
			}
			break;
		}

		case DtcClearState::WAIT_BEFORE_CLEAR:
		{
			m_uLastReqSid = 0x14;
			std::vector<uint8_t> dtcClear = { 0x03, 0x14, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00 };
			m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, dtcClear);
			m_eDtcClearState = DtcClearState::WAIT_CLEAR_RESP;
			break;
		}
		case DtcClearState::WAIT_BEFORE_QUERY1:
		{
			m_strQueryStatus = _T("현재");
			m_uLastReqSid = 0x18;
			std::vector<uint8_t> query1 = { 0x04, 0x18, 0x20, 0xFF, 0x00, 0x00, 0x00, 0x00 };
			m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, query1);
			m_eDtcClearState = DtcClearState::WAIT_QUERY1_RESP;
			break;
		}
		case DtcClearState::WAIT_BEFORE_QUERY2:
		{
			m_strQueryStatus = _T("과거");
			m_uLastReqSid = 0x18;
			std::vector<uint8_t> query2 = { 0x04, 0x18, 0x40, 0xFF, 0x00, 0x00, 0x00, 0x00 };
			m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, query2);
			m_eDtcClearState = DtcClearState::WAIT_QUERY2_RESP;
			break;
		}
		case DtcClearState::WAIT_BEFORE_QUERY3:
		{
			m_strQueryStatus = _T("임시");
			m_uLastReqSid = 0x18;
			std::vector<uint8_t> query3 = { 0x04, 0x18, 0x60, 0xFF, 0x00, 0x00, 0x00, 0x00 };
			m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, query3);
			m_eDtcClearState = DtcClearState::WAIT_QUERY3_RESP;
			break;
		}
		default:
			break;
		}
	}

	CDialogEx::OnTimer(nIDEvent);
}

static const wchar_t* NrcDescription(uint8_t code)
{
	switch (code)
	{
	case 0x10: return L"generalReject";
	case 0x11: return L"serviceNotSupported";
	case 0x12: return L"subFunctionNotSupported";
	case 0x13: return L"incorrectMessageLength";
	case 0x22: return L"conditionsNotCorrect";
	case 0x24: return L"requestSequenceError";
	case 0x25: return L"noResponseFromSubnetComponent";
	case 0x26: return L"failurePreventsExecution";
	case 0x31: return L"requestOutOfRange";
	case 0x33: return L"securityAccessDenied";
	case 0x35: return L"invalidKey";
	case 0x36: return L"exceededNumberOfAttempts";
	case 0x37: return L"requiredTimeDelayNotExpired";
	case 0x78: return L"responsePending";
	case 0x79: return L"transferSuspended";
	case 0x7E: return L"subFunctionNotSupportedInActiveSession";
	case 0x7F: return L"serviceNotSupportedInActiveSession";
	default:   return L"unknown";
	}
}

void CDtcDlg::OnBmsCanResponse(const std::vector<uint8_t>& payload)
{
	if (payload.size() < 2) return;
	if (m_eDtcClearState == DtcClearState::IDLE) return;

	// NRC 처리: 03 7F [svcId] [nrcCode]
	if (payload.size() >= 4 && payload[1] == 0x7F)
	{
		uint8_t svcId   = payload[2];
		uint8_t nrcCode = payload[3];

		if (nrcCode == 0x78)  // responsePending: ECU 처리 중, 상태 유지하고 계속 대기
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(200, 120, 0),
				_T("[NRC] 0x78 responsePending (SVC:0x%02X) - waiting...\r\n"), svcId);
			return;
		}

		// TP 연결 확인 중 NRC = 미응답으로 처리, 시퀀스 중단 안 함
		if (m_eDtcClearState == DtcClearState::WAIT_TP_PRE ||
		    m_eDtcClearState == DtcClearState::WAIT_TP_POST)
			return;

		// KONA OBC: NRC는 로그만 남기고 시퀀스 계속 진행
		if (m_uClearTxId == 0x7E5)
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(200, 120, 0),
				_T("[KONA OBC][NRC] 0x%02X (%s) - continuing...\r\n"), nrcCode, NrcDescription(nrcCode));
			return;
		}

		// 그 외 NRC: 시퀀스 중단
		m_pMainDlg->m_xLog.PrintColor(RGB(200, 0, 0),
			_T("Negative Response Code(%s)\r\n"),
			NrcDescription(nrcCode));

		if (m_uDtcClearTimer != 0) { KillTimer(DTC_CLEAR_TIMER_ID); m_uDtcClearTimer = 0; }
		m_isoTpBuffer.clear();
		m_xPendingEcus.clear();
		prvUpdateProgress(0, _T(""));
		m_eDtcClearState = DtcClearState::IDLE;
		return;
	}

	switch (m_eDtcClearState)
	{
	// ── SM3 BMS DTC Clear 시퀀스 ──────────────────────────────────────────
	case DtcClearState::WAIT_SM3_SESSION_RESP:
		if (payload.size() >= 2 && payload[1] == 0x50)
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[SM3] Session 0xC0 OK\r\n"));
			prvUpdateProgress(25, _T("DTC Clearing..."));
			std::vector<uint8_t> readReq = { 0x02, 0x21, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00 };
			m_pMainDlg->SendCanFrameFromChild(0x79B, readReq);
			m_eDtcClearState = DtcClearState::WAIT_SM3_READ_RESP;
		}
		else
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(200, 0, 0), _T("[SM3] Session FAILED\r\n"));
			prvUpdateProgress(0, _T(""));
			m_eDtcClearState = DtcClearState::IDLE;
		}
		break;

	case DtcClearState::WAIT_SM3_READ_RESP:
	{
		uint8_t frameType = (payload[0] >> 4) & 0x0F;
		if (frameType == 0)  // Single Frame - 응답이 짧은 경우
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[SM3] Read data OK\r\n"));
			prvUpdateProgress(60, _T("DTC Clearing..."));
			std::vector<uint8_t> tp = { 0x02, 0x3E, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00 };
			m_pMainDlg->SendCanFrameFromChild(0x79B, tp);
			m_eDtcClearState = DtcClearState::WAIT_SM3_TP_RESP;
		}
		else if (frameType == 1)  // First Frame
		{
			m_isoTpTotalLength = ((payload[0] & 0x0F) << 8) | payload[1];
			m_isoTpBuffer.clear();
			m_isoTpBuffer.insert(m_isoTpBuffer.end(), payload.begin() + 2, payload.end());
			m_isoTpSequence = 1;
			m_isoTpBlockCount = 0;
			// SM3는 BS=0 (무제한 전송)
			std::vector<uint8_t> fc = { 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
			m_pMainDlg->SendCanFrameFromChild(0x79B, fc);
			prvUpdateProgress(40, _T("DTC Clearing..."));
		}
		else if (frameType == 2)  // Consecutive Frame
		{
			uint8_t sn = payload[0] & 0x0F;
			if (sn == (m_isoTpSequence & 0x0F))
			{
				m_isoTpBuffer.insert(m_isoTpBuffer.end(), payload.begin() + 1, payload.end());
				m_isoTpSequence++;
				if ((int)m_isoTpBuffer.size() >= m_isoTpTotalLength)
				{
					m_isoTpBuffer.resize(m_isoTpTotalLength);
					m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[SM3] Read data complete\r\n"));
					prvUpdateProgress(60, _T("DTC Clearing..."));
					std::vector<uint8_t> tp = { 0x02, 0x3E, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00 };
					m_pMainDlg->SendCanFrameFromChild(0x79B, tp);
					m_eDtcClearState = DtcClearState::WAIT_SM3_TP_RESP;
				}
			}
		}
		break;
	}

	case DtcClearState::WAIT_SM3_TP_RESP:
		if (payload.size() >= 2 && payload[1] == 0x7E)
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[SM3] TesterPresent OK\r\n"));
			prvUpdateProgress(80, _T("DTC Clearing..."));
			std::vector<uint8_t> clearReq = { 0x04, 0x14, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00 };
			m_pMainDlg->SendCanFrameFromChild(0x79B, clearReq);
			m_eDtcClearState = DtcClearState::WAIT_SM3_CLEAR_RESP;
		}
		break;

	case DtcClearState::WAIT_SM3_CLEAR_RESP:
		// 응답 수신 (0x54 = 0x14+0x40) → 완료
		m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[SM3] DTC Clear 완료\r\n"));
		prvUpdateProgress(100, _T("DTC Clearing..."));
		m_eDtcClearState = DtcClearState::IDLE;
		break;

	case DtcClearState::WAIT_KONA_OBC_SESSION_RESP:
		if (payload.size() >= 3 && payload[1] == 0x50 && payload[2] == 0x81)
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[KONA OBC] Session 0x81 OK\r\n"));
			prvUpdateProgress(20, m_bCheckOnly ? _T("DTC Checking...") : _T("DTC Clearing..."));
			if (m_bCheckOnly)
			{
				m_uLastReqSid = 0x18;
				std::vector<uint8_t> query = { 0x04, 0x18, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00 };
				m_pMainDlg->SendCanFrameFromChild(0x7E5, query);
				m_eDtcClearState = DtcClearState::WAIT_KONA_OBC_QUERY_RESP;
			}
			else
			{
				m_eDtcClearState = DtcClearState::WAIT_BEFORE_CLEAR;
				m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 100, nullptr);
			}
		}
		else
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(200, 0, 0), _T("[KONA OBC] Session FAILED\r\n"));
			prvUpdateProgress(0, _T(""));
			m_eDtcClearState = DtcClearState::IDLE;
		}
		break;

	case DtcClearState::WAIT_KONA_OBC_QUERY_RESP:
		if (prvHandleIsoTpFrame(payload, m_uClearTxId))
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[KONA OBC] DTC Check 완료\r\n"));
			prvUpdateProgress(100, _T("DTC Checking..."));
			m_eDtcClearState = DtcClearState::IDLE;
		}
		break;

	case DtcClearState::WAIT_TP_PRE:
	case DtcClearState::WAIT_TP_POST:
		// TesterPresent 긍정 응답(02 7E 00) 수신 → 확인 카운트 증가
		if (payload.size() >= 2 && payload[0] == 0x02 && payload[1] == 0x7E)
			m_iTpConfirmed++;
		break;

	case DtcClearState::WAIT_SESSION_RESP_CHECK:
	{
		uint8_t expectedPosSid = m_uLastReqSid + 0x40;
		if (payload.size() >= 3 && payload[1] == expectedPosSid && payload[2] == 0x90)
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[DTC Check] Session OK\r\n"));
			prvUpdateProgress(25, _T("DTC Checking..."));
			m_eDtcClearState = DtcClearState::WAIT_BEFORE_QUERY1;
			m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 100, nullptr);
		}
		else
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(200, 0, 0), _T("[DTC Check] Session FAILED (0x%02X 0x%02X)\r\n"),
				payload.size() > 1 ? payload[1] : 0, payload.size() > 2 ? payload[2] : 0);
			m_eDtcClearState = DtcClearState::IDLE;
		}
		break;
	}

	case DtcClearState::WAIT_SESSION_RESP_CLEAR:
	{
		uint8_t expectedPosSid = m_uLastReqSid + 0x40;
		if (payload.size() >= 3 && payload[1] == expectedPosSid && payload[2] == 0x90)
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[DTC Clear] Session 0x90 OK\r\n"));
			prvUpdateProgress(20, _T("DTC Clearing..."));
			// KONA OBC: ReadDTC 단계 없이 바로 Clear
			m_eDtcClearState = (m_uClearTxId == 0x7E5)
				? DtcClearState::WAIT_BEFORE_CLEAR
				: DtcClearState::WAIT_BEFORE_QUERY1;
			m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 100, nullptr);
		}
		else
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(200, 0, 0), _T("[DTC Clear] Session FAILED (0x%02X 0x%02X)\r\n"),
				payload.size() > 1 ? payload[1] : 0, payload.size() > 2 ? payload[2] : 0);
			m_eDtcClearState = DtcClearState::IDLE;
		}
		break;
	}

	case DtcClearState::WAIT_CLEAR_RESP:
	{
		uint8_t expectedPosSid = m_uLastReqSid + 0x40;
		if (payload.size() >= 2 && payload[1] == expectedPosSid)
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[DTC Clear] Clear OK\r\n"));
			prvMarkDtcsAsCleared();
			prvUpdateProgress(100, _T("DTC Clearing..."));
			m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[DTC Clear] DTCs cleared\r\n"));
			if (m_xPendingEcus.empty())
				prvStartTpPostVerify();
			else
				prvTryNextEcu();
		}
		else
		{
			m_pMainDlg->m_xLog.PrintColor(RGB(200, 0, 0), _T("[DTC Clear] Clear FAILED (0x%02X)\r\n"),
				payload.size() > 1 ? payload[1] : 0);
			m_eDtcClearState = DtcClearState::IDLE;
		}
		break;
	}

	case DtcClearState::WAIT_QUERY1_RESP:
		if (prvHandleIsoTpFrame(payload, m_uClearTxId))
		{
			prvUpdateProgress(m_bCheckOnly ? 50 : 40,
				m_bCheckOnly ? _T("DTC Checking...") : _T("DTC Clearing..."));
			m_eDtcClearState = DtcClearState::WAIT_BEFORE_QUERY2;
			m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 100, nullptr);
		}
		break;

	case DtcClearState::WAIT_QUERY2_RESP:
		if (prvHandleIsoTpFrame(payload, m_uClearTxId))
		{
			prvUpdateProgress(m_bCheckOnly ? 75 : 60,
				m_bCheckOnly ? _T("DTC Checking...") : _T("DTC Clearing..."));
			m_eDtcClearState = DtcClearState::WAIT_BEFORE_QUERY3;
			m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 100, nullptr);
		}
		break;

	case DtcClearState::WAIT_QUERY3_RESP:
		if (prvHandleIsoTpFrame(payload, m_uClearTxId))
		{
			if (!m_bCheckOnly)
			{
				prvUpdateProgress(80, _T("DTC Clearing..."));
				m_eDtcClearState = DtcClearState::WAIT_BEFORE_CLEAR;
				m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 100, nullptr);
			}
			else
			{
				m_pMainDlg->m_xLog.PrintColor(RGB(0, 150, 0), _T("[DTC Check] Sequence complete\r\n"));
				prvUpdateProgress(100, _T("DTC Checking..."));
				if (m_xPendingEcus.empty())
					prvStartTpPostVerify();  // 마지막/단일 제어기: 동작 후 연결 확인
				else
					prvTryNextEcu();
			}
		}
		break;

	default:
		break;
	}
}

// ISO-TP(ISO 15765-2) 프레임 수신 처리기.
// Single Frame(0x0N): 데이터 즉시 파싱 → true 반환
// First Frame(0x1N):  버퍼 초기화, Flow Control(30 00 00) 전송 → false 반환(CF 대기)
// Consecutive Frame(0x2N): 버퍼에 누적, 완성 시 파싱 → true 반환
// fcTxId: Flow Control을 보낼 TX ID (진단 요청 보낸 주소)
bool CDtcDlg::prvHandleIsoTpFrame(const std::vector<uint8_t>& payload, unsigned long fcTxId)
{
	if (payload.empty()) return false;
	uint8_t frameType = (payload[0] >> 4) & 0x0F;
	

	if (frameType == 0)  // Single frame: byte[0] 하위 4비트 = 데이터 길이
	{
		uint8_t dataLen = payload[0] & 0x0F;
		if (dataLen > 0 && payload.size() > 1)
		{
			size_t end = 1 + (size_t(dataLen) < payload.size() - 1 ? size_t(dataLen) : payload.size() - 1);
			std::vector<uint8_t> data(payload.begin() + 1, payload.begin() + end);
			prvHandleDtcQueryResponse(data, fcTxId);
		}

		return true;
	}
	else if (frameType == 1)  // First frame
	{
		if (payload.size() < 2) return false;
		m_isoTpTotalLength = ((payload[0] & 0x0F) << 8) | payload[1];
		m_isoTpBuffer.clear();
		m_isoTpBuffer.insert(m_isoTpBuffer.end(), payload.begin() + 2, payload.end());
		m_isoTpSequence = 1;
		m_isoTpBlockCount = 0;
		// BS=8: 한 번에 CF 8개씩 요청
		std::vector<uint8_t> fc = { 0x30, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
		m_pMainDlg->SendCanFrameFromChild(fcTxId, fc);
		// 3초 안에 CF 안 오면 타임아웃 처리
		if (m_uDtcClearTimer != 0) { KillTimer(DTC_CLEAR_TIMER_ID); m_uDtcClearTimer = 0; }
		m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 3000, nullptr);
		return false;
	}
	else if (frameType == 2)  // Consecutive frame
	{
		uint8_t sn = payload[0] & 0x0F;
		if (sn == (m_isoTpSequence & 0x0F))
		{
			m_isoTpBuffer.insert(m_isoTpBuffer.end(), payload.begin() + 1, payload.end());
			m_isoTpSequence++;
			m_isoTpBlockCount++;

			if ((int)m_isoTpBuffer.size() >= m_isoTpTotalLength)
			{
				// 수신 완료: 타이머 해제 후 파싱
				if (m_uDtcClearTimer != 0) { KillTimer(DTC_CLEAR_TIMER_ID); m_uDtcClearTimer = 0; }
				m_isoTpBuffer.resize(m_isoTpTotalLength);
				prvHandleDtcQueryResponse(m_isoTpBuffer, fcTxId);
				return true;
			}
			else if (m_isoTpBlockCount >= 8)
			{
				// 블록 8개 수신 완료, 데이터 아직 남음 → FC 재전송 + SN 리셋 + 타이머 리셋
				m_isoTpSequence = 1;
				m_isoTpBlockCount = 0;
				std::vector<uint8_t> fc = { 0x30, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
				m_pMainDlg->SendCanFrameFromChild(fcTxId, fc);
				if (m_uDtcClearTimer != 0) { KillTimer(DTC_CLEAR_TIMER_ID); m_uDtcClearTimer = 0; }
				m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 3000, nullptr);
			}
		}
	}
	return false;
}

// ISO-TP 조립이 완료된 UDS 응답 데이터를 DTC 코드로 파싱해 리스트에 추가한다.
// isotpData 형식: [58] [numDTCs] [dtcHigh dtcLow status] × N
// SAE J2012 DTC 인코딩: byte1 bits[7:6]=P/C/B/U, bits[5:4]=1번째 숫자, bits[3:0]=2번째 숫자, byte2=마지막 2자리
// DB 매칭된 DTC는 먼저 표시, 미등록 DTC는 이름 "-"로 뒤에 표시
void CDtcDlg::prvHandleDtcQueryResponse(const std::vector<uint8_t>& isotpData, unsigned long txId)
{
	// [SID+0x40] = 요청 SID에 0x40 더한 값 (UDS 긍정 응답 규칙)
	uint8_t expectedPosSid = m_uLastReqSid + 0x40;
	if (isotpData.size() < 2 || isotpData[0] != expectedPosSid) return;
	uint8_t numDtcs = isotpData[1];
	if (numDtcs == 0) return;

	// txId로 제어기 구분 → 해당 DTC DB와 ECU 라벨 선택
	const bool isMcu     = (txId == 0x7E3);
	const bool isLdc     = (txId == 0x7E6);
	const bool isKonaObc = (txId == 0x7E5);
	const DtcDef* pDb   = isMcu ? g_YfMcu : (isKonaObc ? g_Konaobc : (isLdc ? g_YfLdc : g_YfBms));
	int           dbCnt = isMcu ? (int)_countof(g_YfMcu) : (isKonaObc ? (int)_countof(g_Konaobc) : (isLdc ? (int)_countof(g_YfLdc) : (int)_countof(g_YfBms)));
	const wchar_t* ecuLabel = isMcu ? L"MCU" : (isKonaObc ? L"OBC" : (isLdc ? L"LDC" : L"BMS"));

	static const wchar_t kPrefixes[] = L"PCBU";

	struct ParsedDtc { CString code, name, status; bool inDb; };
	std::vector<ParsedDtc> matched, unmatched;

	for (int i = 0; i < numDtcs; i++)
	{
		size_t base = 2 + size_t(i) * 3;
		if (base + 2 >= isotpData.size()) break;

		uint8_t dtcHigh    = isotpData[base];
		uint8_t dtcLow     = isotpData[base + 1];
		uint8_t statusByte = isotpData[base + 2];
		if (dtcHigh == 0 && dtcLow == 0) continue;

		wchar_t code[8];
		swprintf_s(code, _countof(code), L"%c%X%X%02X",
			kPrefixes[(dtcHigh >> 6) & 0x03],
			(dtcHigh >> 4) & 0x03,
			dtcHigh & 0x0F,
			dtcLow);

		CString name = _T("-");
		bool found = false;
		for (int j = 0; j < dbCnt; j++)
		{
			if (wcscmp(pDb[j].code, code) == 0) { name = pDb[j].name; found = true; break; }
		}

		CString statusStr;
		if (!m_strQueryStatus.IsEmpty())
			statusStr = m_strQueryStatus;
		else if (statusByte & 0x01) statusStr = _T("현재");
		else if (statusByte & 0x04) statusStr = _T("임시");
		else                        statusStr = _T("과거");

		ParsedDtc d;
		d.code = code; d.name = name; d.status = statusStr; d.inDb = found;
		(found ? matched : unmatched).push_back(d);
	}

	for (const auto& d : matched)
	{
		DtcItem item;
		item.ecu = ecuLabel; item.dtcCode = d.code; item.name = d.name; item.status = d.status;
		prvAddDtc(item);
	}
	for (const auto& d : unmatched)
	{
		DtcItem item;
		item.ecu = ecuLabel; item.dtcCode = d.code; item.name = _T("-"); item.status = d.status;
		prvAddDtc(item);
	}
}

void CDtcDlg::prvParseBmsDtcResponse(const std::vector<uint8_t>& payload)
{
	if (payload.size() < 3) return;
	if (payload[1] != 0x58) return;

	// 02 58 00 → no DTC in this group
	if (payload[0] == 0x02 && payload[2] == 0x00) return;

	BYTE len = payload[0];
	if (len < 5 || payload.size() < static_cast<size_t>(len + 1)) return;

	int numRecords = (len - 2) / 3;
	for (int r = 0; r < numRecords; r++)
	{
		int base = 3 + r * 3;
		if (static_cast<size_t>(base + 2) >= payload.size()) break;

		BYTE dtcHigh   = payload[base];
		BYTE dtcLow    = payload[base + 1];
		BYTE statusByte = payload[base + 2];

		// Convert to SAE DTC string (e.g. 0x1B 0x03 → P1B03)
		static const wchar_t kPrefixes[] = L"PCBU";
		wchar_t code[8];
		wchar_t prefix = kPrefixes[(dtcHigh >> 6) & 0x03];
		int d1 = (dtcHigh >> 4) & 0x03;
		int d2 = dtcHigh & 0x0F;
		swprintf_s(code, _countof(code), L"%c%X%X%02X", prefix, d1, d2, dtcLow);

		CString name = _T("-");
		for (int i = 0; i < _countof(g_YfBms); i++)
		{
			if (wcscmp(g_YfBms[i].code, code) == 0)
			{
				name = g_YfBms[i].name;
				break;
			}
		}

		CString statusStr;
		if      (statusByte & 0x01) statusStr = _T("현재");
		else if (statusByte & 0x04) statusStr = _T("임시");
		else                        statusStr = _T("과거");

		DtcItem item;
		item.ecu     = _T("BMS");
		item.dtcCode = code;
		item.name    = name;
		item.status  = statusStr;
		prvAddDtc(item);
	}
}

// 배치 큐에서 다음 제어기를 꺼내 세션 요청을 보내고 상태 머신을 시작한다.
// Check All / Clear All 버튼 및 한 제어기 완료 후 자동 호출된다.
// 동작 전 TesterPresent 2회 확인 시작 (m_uClearTxId, m_bCheckOnly 설정 후 호출)
void CDtcDlg::prvStartTpPreVerify()
{
	m_isoTpBuffer.clear();
	m_isoTpTotalLength = 0;
	m_isoTpSequence = 0;
	m_isoTpBlockCount = 0;
	m_iTpCount = 1;
	m_iTpConfirmed = 0;
	prvUpdateProgress(0, m_bCheckOnly ? _T("DTC Checking...") : _T("DTC Clearing..."));

	std::vector<uint8_t> tp = { 0x02, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, tp);
	m_eDtcClearState = DtcClearState::WAIT_TP_PRE;
	m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 1000, nullptr);
}

// 동작 후 TesterPresent 2회 확인 시작 (연결 유지 확인용)
void CDtcDlg::prvStartTpPostVerify()
{
	m_iTpCount = 1;
	m_iTpConfirmed = 0;
	std::vector<uint8_t> tp = { 0x02, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	m_pMainDlg->SendCanFrameFromChild(m_uClearTxId, tp);
	m_eDtcClearState = DtcClearState::WAIT_TP_POST;
	m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 1000, nullptr);
}

bool CDtcDlg::IsIdle() const
{
	return m_eDtcClearState == DtcClearState::IDLE;
}

bool CDtcDlg::IsWaitingForTpResponse() const
{
	return m_eDtcClearState == DtcClearState::WAIT_TP_PRE ||
	       m_eDtcClearState == DtcClearState::WAIT_TP_POST;
}

void CDtcDlg::UpdateCheckboxAvailability(VehicleType bmsType, VehicleType obcType, VehicleType mcuType, VehicleType ldcType)
{
	struct { int id; bool enable; } checks[] = {
		{ IDC_CHECK_VCU, bmsType == VEHICLE_YF_SONATA },
		{ IDC_CHECK_BMS, bmsType != VEHICLE_NONE      },
		{ IDC_CHECK_OBC, obcType != VEHICLE_NONE      },
		{ IDC_CHECK_MCU, mcuType != VEHICLE_NONE      },
		{ IDC_CHECK_EWP, ldcType != VEHICLE_NONE      },
	};

	for (auto& c : checks)
	{
		GetDlgItem(c.id)->EnableWindow(c.enable ? TRUE : FALSE);
		if (!c.enable)
			CheckDlgButton(c.id, BST_UNCHECKED);
	}
}

void CDtcDlg::prvStartNextEcu()
{
	unsigned long txId = m_xPendingEcus.front();
	m_xPendingEcus.erase(m_xPendingEcus.begin());

	m_uClearTxId = txId;
	m_uLastReqSid = 0x10;        // DiagnosticSessionControl SID
	m_bCheckOnly = !m_bBatchClear;
	m_isoTpBuffer.clear();
	m_isoTpTotalLength = 0;
	m_isoTpSequence = 0;

	const wchar_t* ecu = (txId == 0x7E3) ? L"MCU" : (txId == 0x7E4) ? L"BMS" : L"LDC";
	CString status;
	status.Format(_T("DTC %s... (%s)"), m_bBatchClear ? _T("Clearing") : _T("Checking"), ecu);
	prvUpdateProgress(0, status);

	m_pMainDlg->m_xLog.PrintColor(RGB(0, 100, 200),
		_T("[Batch] Start %s for %s (0x%03lX)\r\n"),
		m_bBatchClear ? _T("Clear") : _T("Check"), ecu, txId);

	// 세션 전 TesterPresent 2회 연결 확인 먼저 수행
	prvStartTpPreVerify();
}

// 현재 제어기 시퀀스 완료 후 호출.
// 큐에 남은 제어기가 있으면 200ms 후 다음 제어기 시작, 없으면 IDLE.
void CDtcDlg::prvTryNextEcu()
{
	if (!m_xPendingEcus.empty())
	{
		m_eDtcClearState = DtcClearState::WAIT_BEFORE_NEXT_ECU;
		m_uDtcClearTimer = SetTimer(DTC_CLEAR_TIMER_ID, 200, nullptr);
	}
	else
	{
		m_eDtcClearState = DtcClearState::IDLE;
	}
}

// Clear 성공 후 DTC 목록을 삭제하지 않고 STATUS 컬럼만 "Cleared"로 변경.
// → 어떤 코드가 클리어됐는지 UI에서 확인 가능하도록 기록을 남긴다.
void CDtcDlg::prvMarkDtcsAsCleared()
{
	for (int i = 0; i < m_listDtc.GetItemCount(); i++)
		m_listDtc.SetItemText(i, 3, _T("Cleared"));
	for (auto& item : m_xDtcItemList)
		item.status = _T("Cleared");
}

// 진행률 표시줄과 상태 텍스트를 동시에 업데이트한다.
// percent: 0~100, statusText: "DTC Checking... (BMS)" 형태
void CDtcDlg::prvUpdateProgress(int percent, LPCTSTR statusText)
{
	auto* pBar = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS_DTC);
	if (pBar) pBar->SetPos(percent);
	SetDlgItemText(IDC_STATIC_STATUS, statusText);
}

// [Clear All] 버튼: 활성화된 ECU(Sonata 프로토콜, None 제외) MCU→BMS→LDC 순으로 배치 Clear
void CDtcDlg::OnBnClickedButtonClearAll()
{
	if (!m_pMainDlg) return;
	if (m_uDtcClearTimer != 0) { KillTimer(DTC_CLEAR_TIMER_ID); m_uDtcClearTimer = 0; }

	m_pMainDlg->ClearTpEcus();
	m_xPendingEcus.clear();

	if (m_pMainDlg->m_nMcuType != VEHICLE_NONE)
	{
		m_pMainDlg->SetTpEcuActive(0x7E3, 0x7EB);
		m_xPendingEcus.push_back(0x7E3);
	}
	if (m_pMainDlg->m_nBmsType == VEHICLE_YF_SONATA)
	{
		m_pMainDlg->SetTpEcuActive(0x7E4, 0x7EC);
		m_xPendingEcus.push_back(0x7E4);
	}
	if (m_pMainDlg->m_nLdcType != VEHICLE_NONE)
	{
		m_pMainDlg->SetTpEcuActive(0x7E6, 0x7EE);
		m_xPendingEcus.push_back(0x7E6);
	}

	if (m_xPendingEcus.empty()) return;

	prvClearDtcList();
	m_bBatchClear = true;
	prvStartNextEcu();
}
