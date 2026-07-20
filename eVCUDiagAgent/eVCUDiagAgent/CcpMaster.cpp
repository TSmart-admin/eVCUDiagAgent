#include "pch.h"
#include "CcpMaster.h"
//blee@260629 1V04
#include "eVCUDiagAgentDlg.h"

//blee@260629 1V04
#ifdef Printf
#undef Printf
#define Printf(fmt, ...) m_pLog->PrintColor(RGB(40,40,40), _T(fmt), __VA_ARGS__)
#endif

//blee@260629 1V04
#ifdef CPrintf
#undef CPrintf
#define CPrintf(color, fmt, ...) m_pLog->PrintColor(color, _T(fmt), __VA_ARGS__)
#endif

CCcpMaster::CCcpMaster(CCanComm* can, CLogManager* log) :
	m_pCan(can),
	m_pLog(log),
	m_ucCtr(1),
	m_bIsSendingPossible(false),
	m_pxTimerResponseTimeout(nullptr),
	m_pxTimerTriggerSendNextCommandInQueue(nullptr)
{
}

CCcpMaster::~CCcpMaster()
{
	if (m_pxTimerResponseTimeout)
	{
		delete m_pxTimerResponseTimeout;
		m_pxTimerResponseTimeout = nullptr;
	}

	if (m_pxTimerTriggerSendNextCommandInQueue)
	{
		delete m_pxTimerTriggerSendNextCommandInQueue;
		m_pxTimerTriggerSendNextCommandInQueue = nullptr;
	}
}

void CCcpMaster::CreateTimerResponseTimeout(uint32_t timeout)
{
	m_pxTimerResponseTimeout = new CXTimer;
	m_pxTimerResponseTimeout->Connect(prvProcTimeout, reinterpret_cast<ULONG_PTR>(this));
	m_pxTimerResponseTimeout->SetTimerResolution(1);
	m_pxTimerResponseTimeout->SetInterval(timeout);
}

void CCcpMaster::CreateTimerTriggerSendNextCommandInQueue() {
	m_pxTimerTriggerSendNextCommandInQueue = new CXTimer;
	m_pxTimerTriggerSendNextCommandInQueue->Connect(prvProcTrigNextCmd, reinterpret_cast<ULONG_PTR>(this));
	m_pxTimerTriggerSendNextCommandInQueue->SetInterval(10);
}

void CALLBACK CCcpMaster::prvProcTimeout(UINT wTimerID, UINT msg, DWORD_PTR dwUser, DWORD_PTR dwl, DWORD_PTR dw2)
{
	CCcpMaster* pUser = reinterpret_cast<CCcpMaster*>(dwUser);
	if (pUser) pUser->SlotResponseTimeout();
}

void CALLBACK CCcpMaster::prvProcTrigNextCmd(UINT wTimerID, UINT msg, DWORD_PTR dwUser, DWORD_PTR dwl, DWORD_PTR dw2)
{
	CCcpMaster* pUser = reinterpret_cast<CCcpMaster*>(dwUser);
	if (pUser) pUser->SlotTriggerSendNextCommandInQueue();
}

void CCcpMaster::Connect()
{
	CcpCommandPayload payload = PayloadConnect();
	AddToCommandQueue(payload);
}

void CCcpMaster::Disconnct()
{
	CcpCommandPayload payload = PayloadDisconnect();
	AddToCommandQueue(payload);
}

//blee@260629 1V04
void CCcpMaster::ExchangeId(const CString& masterId)
{
	CcpCommandPayload payload = PayloadExchangeId(masterId);
	AddToCommandQueue(payload);
}

//blee@260629 1V04
void CCcpMaster::GetCCPVer()
{
	CcpCommandPayload payload = PayloadGetCcpVer();
	AddToCommandQueue(payload);
}

//blee@260629 1V04
void CCcpMaster::Program(const std::vector<uint8_t>& data)
{
	CcpCommandPayload payload = PayloadProgram(data);
	AddToCommandQueue(payload);
}

//blee@260629 1V04
void CCcpMaster::ResetCtr(uint8_t ctr)
{
	m_ucCtr = ctr;
}

//blee@260629 1V04
void CCcpMaster::Upload(uint8_t size)
{
	AddToCommandQueue(PayloadUpload(size));
}

//blee@260629 1V04
void CCcpMaster::GetActiveCalPage()
{
	AddToCommandQueue(PayloadGetActiveCalPage());
}

//blee@260629 1V04
void CCcpMaster::BuildChecksum(uint32_t size)
{
	AddToCommandQueue(PayloadBuildChecksum(size));
}

//blee@260629 1V04
void CCcpMaster::SelectCalPage()
{
	AddToCommandQueue(PayloadSelectCalPage());
}

//blee@260629 1V04
void CCcpMaster::GetSStatus()
{
	AddToCommandQueue(PayloadGetSStatus());
}

void CCcpMaster::SetMTA(uint8_t mta, uint8_t addrExt, uint32_t addr)
{
	CcpCommandPayload payload = PayloadSetMta(mta, addrExt, addr);
	AddToCommandQueue(payload);
}

void CCcpMaster::ClearMemory(uint32_t length)
{
	CcpCommandPayload payload = PayloadClearMemory(length);
	AddToCommandQueue(payload);
}

void CCcpMaster::Program6(const std::vector<uint8_t>& data)
{
	CcpCommandPayload payload = PayloadProgram6(data);
	AddToCommandQueue(payload);
}

void CCcpMaster::ProgramFlash()
{
	CcpCommandPayload payload = PayloadProgramTrigger();
	AddToCommandQueue(payload);
}

void CCcpMaster::AddToCommandQueue(const CcpCommandPayload& cmdPayload)
{
	CSingleLock locker(&m_xMutexCommandQueue, TRUE);
	if (locker.IsLocked())
	{
		m_xCommandQueue.push_back(cmdPayload);
	}
}

CcpCommandPayload CCcpMaster::RemoveHeadOfCommandQueue()
{
	CcpCommandPayload head;
	CSingleLock locker(&m_xMutexCommandQueue, TRUE);
	if (locker.IsLocked())
	{
		if (!m_xCommandQueue.empty())
		{
			head = m_xCommandQueue.front();
			m_xCommandQueue.pop_front();
		}
	}
	return head; // will be "empty" if not found
}

void CCcpMaster::SendNextCommandInQueue()
{
	CSingleLock locker(&m_xMutexSend, TRUE);
	if (locker.IsLocked())
	{
		if (m_xCommandQueue.empty())
		{
			return; // Exit if no more commands in queue
		}

		m_xLastCommandRequest = RemoveHeadOfCommandQueue();
		if (m_bIsSendingPossible && m_xLastCommandRequest.GetCmd() != CcpCommandPayload::UNINITIALIZED)
		{
			EnableCommandQueue(false);
			SendCcpCommand(m_xLastCommandRequest);
			m_pxTimerResponseTimeout->Start();
		}
	}
}

void CCcpMaster::ClearCommandQueue()
{
	CSingleLock locker(&m_xMutexCommandQueue, TRUE);
	if (locker.IsLocked())
		m_xCommandQueue.clear();
}

void CCcpMaster::SlotResponseTimeout()
{
//blee@260629 1V04
//DEL	CPrintf(LOG_COLOR_WARN, "Response timeout. Add last command to end of queue.\r\n");
	if (m_pxTimerResponseTimeout) m_pxTimerResponseTimeout->Stop();
//End of (blee@260629 1V04)

	BYTE cmd = m_xLastCommandRequest.GetCmd();
	if (cmd != CcpCommandPayload::UNINITIALIZED && cmd != CCP_CMD::DISCONNECT)
	{
//blee@260629 1V04
//DEL		if (m_xLastCommandRequest.m_lRetryCnt < 3)
//DEL		{
//DEL			m_xLastCommandRequest.m_lRetryCnt++;
//DEL			AddToCommandQueue(m_xLastCommandRequest);
//DEL		}
//DEL		else
//DEL		{
//DEL			CPrintf(LOG_COLOR_ERROR, "Command retry limit reached.\r\n");
//DEL		}
		ClearCommandQueue();
		EnableCommandQueue(false);

		{
			CString stat;
			stat.Format(_T(STRING_RESPONSE_TIMEOUT));
			PostDownloadStat(stat);
			CPrintf(LOG_COLOR_ERROR, "응답 타임아웃 (시퀀스) 종료\r\n");
		}
//End of (blee@260629 1V04)
	}
	else
	{
//blee@260629 1V04
//DEL		CPrintf(LOG_COLOR_INFO, "Command 0x%02X will not be retried\r\n", cmd);
		EnableCommandQueue(true);
		SendNextCommandInQueue();
//End of (blee@260629 1V04)
	}

//blee@260629 1V04
//DEL	EnableCommandQueue(true);
//DEL	SendNextCommandInQueue();
}

void CCcpMaster::SlotTriggerSendNextCommandInQueue()
{
	if (m_bIsSendingPossible) 
		SendNextCommandInQueue();
}

void CCcpMaster::EnableCommandQueue(bool enable)
{
	m_bIsSendingPossible = enable;
}

void CCcpMaster::SendCcpCommand(const CcpCommandPayload& cmdPayload) 
{
	// Convert CArray<BYTE, BYTE> to std::vector<uint8_t>
	const CArray<BYTE, BYTE>& cArrayPayload = cmdPayload.GetPayload();
	std::vector<uint8_t> vectorPayload(cArrayPayload.GetData(), cArrayPayload.GetData() + cArrayPayload.GetSize());

#if SHOW_RAW_LOG
	CPrintf(LOG_COLOR_DEBUG, "TX →");

	CString strLog;
	for (size_t i = 0; i < vectorPayload.size(); ++i)
	{
		CString byteStr;
		byteStr.Format(_T(" 0x%02X"), vectorPayload[i]);
		strLog += byteStr;
	}
	Printf("%s\r\n", strLog);
#endif

	//blee@260629 1V04
#ifdef DEBUG_PACKET
	{
		CString strText;
		for (size_t i = 0; i < vectorPayload.size(); ++i)
		{
			CString byteStr;
			byteStr.Format(_T(" 0x%02X"), vectorPayload[i]);
			strText += byteStr;
		}

		WRITE_PAK_LOG(m_pLog, "[%010u] ", ::GetTickCount());
		WRITE_PAK_LOG(m_pLog, "TX: % 03X ", m_dwTxId);
		WRITE_PAK_LOG(m_pLog, "%s\r\n", strText);
	}
#endif

	m_pCan->SendFrame(vectorPayload, m_dwTxId);
}

//blee@260629 1V04
void CCcpMaster::PostDownloadStat(const CString& text)
{
	if (m_hOwnerWnd && ::IsWindow(m_hOwnerWnd))
	{
		::PostMessage(m_hOwnerWnd, WM_UPDATE_DOWNLOAD_STAT, 0, reinterpret_cast<LPARAM>(new CString(text)));
	}
}

CcpCommandPayload CCcpMaster::PayloadConnect()
{
	CArray<BYTE, BYTE> payload;
	payload.Add(CCP_CMD::CONNECT);  // CMD
	payload.Add(m_ucCtr++);      // Counter
	payload.Add(0x00);     // StationAddr L
	payload.Add(0x00);     // StationAddr H

	// padding
	while (payload.GetSize() < 8)
		payload.Add(0x00);

	return CcpCommandPayload(payload, CCP_CMD::CONNECT);
}

CcpCommandPayload CCcpMaster::PayloadDisconnect()
{
	CArray<BYTE, BYTE> payload;
	payload.Add(CCP_CMD::DISCONNECT); // CC_DISCONNECT
	payload.Add(m_ucCtr++); // Increment counter

//blee@260629 1V04
	payload.Add(0x01);

	// padding
	while (payload.GetSize() < 8)
		payload.Add(0x00);

	return CcpCommandPayload(payload, CCP_CMD::DISCONNECT);
}

//blee@260629 1V04
//DELCcpCommandPayload CCcpMaster::PayloadExchageId()
CcpCommandPayload CCcpMaster::PayloadExchangeId(const CString& masterId)
{
	CArray<BYTE, BYTE> payload;
	payload.Add(CCP_CMD::EXCHANGE_ID);
	payload.Add(m_ucCtr++);

	// CCP EXCHANGE_ID payload는 command + ctr 이후 최대 6바이트
	// INCA 로그 기준 "ProF"면 50 72 6F 46 00 00
	CT2A ascii(masterId);

	const char* p = ascii;
	for (int i = 0; i < 6; ++i)
	{
		if (p && p[i] != '\0')
			payload.Add(static_cast<BYTE>(p[i]));
		else
			payload.Add(0x00);
	}

	return CcpCommandPayload(payload, CCP_CMD::EXCHANGE_ID);
}

//blee@260629 1V04
CcpCommandPayload CCcpMaster::PayloadGetCcpVer()
{
	CArray<BYTE, BYTE> payload;
	payload.Add(CCP_CMD::GET_CCP_VERSION);
	payload.Add(m_ucCtr++); // 전역 counter 사용

	payload.Add(0x02); //CCP VERSION 2.1
	payload.Add(0x01);

	// padding
	while (payload.GetSize() < 8)
		payload.Add(0x00);

	return CcpCommandPayload(payload, CCP_CMD::GET_CCP_VERSION);
}

//blee@260629 1V04
CcpCommandPayload CCcpMaster::PayloadProgram(const std::vector<uint8_t>& data)
{
	CArray<BYTE, BYTE> payload;

	payload.Add(CCP_CMD::PROGRAM);  // 0x18
	payload.Add(m_ucCtr++);         // Counter

	BYTE size = static_cast<BYTE>(data.size());

	// CCP PROGRAM은 한 프레임에 최대 5바이트 데이터 가능
	if (size > 5)
		size = 5;

	payload.Add(size);              // SIZE

	for (int i = 0; i < 5; ++i)
	{
		if (i < size)
			payload.Add(data[i]);
		else
			payload.Add(0x00);      // size 밖 padding
	}

	return CcpCommandPayload(payload, CCP_CMD::PROGRAM);
}

//blee@260629 1V04
CcpCommandPayload CCcpMaster::PayloadUpload(uint8_t size)
{
	CArray<BYTE, BYTE> payload;

	payload.Add(CCP_CMD::UPLOAD);
	payload.Add(m_ucCtr++);
	payload.Add(size);

	while (payload.GetSize() < 8)
		payload.Add(0x00);

	return CcpCommandPayload(payload, CCP_CMD::UPLOAD);
}

//blee@260629 1V04
CcpCommandPayload CCcpMaster::PayloadGetActiveCalPage()
{
	CArray<BYTE, BYTE> payload;

	payload.Add(CCP_CMD::GET_ACTIVE_CAL_PAGE);
	payload.Add(m_ucCtr++);

	while (payload.GetSize() < 8)
		payload.Add(0x00);

	return CcpCommandPayload(payload, CCP_CMD::GET_ACTIVE_CAL_PAGE);
}

//blee@260629 1V04
CcpCommandPayload CCcpMaster::PayloadBuildChecksum(uint32_t size)
{
	CArray<BYTE, BYTE> payload;

	payload.Add(CCP_CMD::BUILD_CHKSUM);
	payload.Add(m_ucCtr++);

	// INCA log:
	// 0E xx 00 40 00 00 00 00 == 0x00004000
	payload.Add(size & 0xFF);
	payload.Add((size >> 8) & 0xFF);
	payload.Add((size >> 16) & 0xFF);
	payload.Add((size >> 24) & 0xFF);

	while (payload.GetSize() < 8)
		payload.Add(0x00);

	return CcpCommandPayload(payload, CCP_CMD::BUILD_CHKSUM);
}

//blee@260629 1V04
CcpCommandPayload CCcpMaster::PayloadSelectCalPage()
{
	CArray<BYTE, BYTE> payload;

	payload.Add(CCP_CMD::SELECT_CAL_PAGE);
	payload.Add(m_ucCtr++);

	while (payload.GetSize() < 8)
		payload.Add(0x00);

	return CcpCommandPayload(payload, CCP_CMD::SELECT_CAL_PAGE);
}

//blee@260629 1V04
CcpCommandPayload CCcpMaster::PayloadGetSStatus()
{
	CArray<BYTE, BYTE> payload;

	payload.Add(CCP_CMD::GET_S_STATUS);
	payload.Add(m_ucCtr++);

	while (payload.GetSize() < 8)
		payload.Add(0x00);

	return CcpCommandPayload(payload, CCP_CMD::GET_S_STATUS);
}

CcpCommandPayload CCcpMaster::PayloadSetMta(uint8_t mtaNumber, uint8_t addrExt, uint32_t address)
{
	CArray<BYTE, BYTE> payload;
	payload.Add(CCP_CMD::SET_MTA); // CC_SET_MTA
	payload.Add(m_ucCtr++);  // Increment counter
	payload.Add(mtaNumber);
	payload.Add(addrExt);
	payload.Add(address & 0xFF);
	payload.Add((address >> 8) & 0xFF);
	payload.Add((address >> 16) & 0xFF);
	payload.Add((address >> 24) & 0xFF);
	return CcpCommandPayload(payload, CCP_CMD::SET_MTA);
}

CcpCommandPayload CCcpMaster::PayloadProgram6(const std::vector<uint8_t>& data)
{
	CArray<BYTE, BYTE> payload;
	payload.Add(CCP_CMD::PROGRAM6);                 // CC_PROGRAM6
	payload.Add(m_ucCtr++);       // Increment counter

	// Must fill exactly 6 bytes
	for (int i = 0; i < 6; ++i) {
		if (i < data.size()) {
			payload.Add(data[i]);
		}
		else {
			payload.Add(0xFF);  // Flash write: pad unwritten bytes with 0xFF
		}
	}

	return CcpCommandPayload(payload, CCP_CMD::PROGRAM6);
}

CcpCommandPayload CCcpMaster::PayloadProgramTrigger()
{
	CArray<BYTE, BYTE> payload;
	payload.Add(CCP_CMD::PROGRAM);                 // CC_PROGRAM
	payload.Add(m_ucCtr++);
	payload.Add(0x00);                 // Length = 0 → Flash commit trigger

	// Pad to reach 8 total bytes
	while (payload.GetSize() < 8) {
		payload.Add(0x00);
	}
	return CcpCommandPayload(payload, CCP_CMD::PROGRAM);
}

CcpCommandPayload CCcpMaster::PayloadClearMemory(uint32_t length)
{
	CArray<BYTE, BYTE> payload;
	payload.Add(CCP_CMD::CLEAR_MEMORY); // CC_CLEAR_MEMORY
	payload.Add(m_ucCtr++);  // Increment counter

	// Erase length in bytes (4 bytes, Big Endian)
	payload.Add(length & 0xFF);
	payload.Add((length >> 8) & 0xFF);
	payload.Add((length >> 16) & 0xFF);
	payload.Add((length >> 24) & 0xFF);

	// Pad to reach 8 total bytes
	while (payload.GetSize() < 8) {
		payload.Add(0x00);
	}

	return CcpCommandPayload(payload, CCP_CMD::CLEAR_MEMORY);
}