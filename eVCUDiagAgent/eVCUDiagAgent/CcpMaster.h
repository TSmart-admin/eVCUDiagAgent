#pragma once

#include <deque>

#include "CanComm.h"
#include "xTImer.h"
#include "CcpProtocolDefinitions.h"
#include "CcpCommandPayload.h"
#include "Model.h"

#include "LogManager.h"

class CCcpMaster
{
public:
    CCcpMaster(CCanComm* can, CLogManager* log);
    ~CCcpMaster();

    std::deque<CcpCommandPayload> m_xCommandQueue;
    CcpCommandPayload m_xLastCommandRequest;

    DWORD m_dwTxId;
    DWORD m_dwRxId;
    DWORD m_dwStationId;
//blee@260629 1V04
    HWND m_hOwnerWnd = nullptr;

    void Connect();
    void Disconnct();
//blee@260629 1V04
//DEL    void ExchangeId();
    void ExchangeId(const CString& masterId = _T("ProF"));
    void SetMTA(uint8_t mta, uint8_t addrExt, uint32_t addr);
    void ClearMemory(uint32_t length);
    void Program6(const std::vector<uint8_t>& data);
    void ProgramFlash();
//blee@260629 1V04
    void GetCCPVer();
    void Program(const std::vector<uint8_t>& data);
    void ResetCtr(uint8_t ctr = 0);
    void Upload(uint8_t size);
    void GetActiveCalPage();
    void BuildChecksum(uint32_t size);
    void SelectCalPage();
    void GetSStatus();
 //End of (blee@260629 1V04)
    void AddToCommandQueue(const CcpCommandPayload& cmdPayload);

    void SendNextCommandInQueue();
    void SlotResponseTimeout();
    void SlotTriggerSendNextCommandInQueue();
    CcpCommandPayload RemoveHeadOfCommandQueue();
    void ClearCommandQueue();
    void EnableCommandQueue(bool enable);

    //	void StartTimerAddQueuePollingCommand(const uint64_t key, const int msec);
    //	void StopAllPollingTimers();
    //	void SlotPollingForRecordElementTimer(uint64_t key);
    void CreateTimerResponseTimeout(uint32_t timeout);
    void CreateTimerTriggerSendNextCommandInQueue();

//blee@260629 1V04
    void PostDownloadStat(const CString& text);

    CXTimer* m_pxTimerResponseTimeout;
    CXTimer* m_pxTimerTriggerSendNextCommandInQueue;

private:
    static void CALLBACK prvProcTimeout(UINT wTimerID, UINT msg, DWORD_PTR dwUser, DWORD_PTR dwl, DWORD_PTR dw2);
    static void CALLBACK prvProcTrigNextCmd(UINT wTimerID, UINT msg, DWORD_PTR dwUser, DWORD_PTR dwl, DWORD_PTR dw2);

private:
    CCanComm* m_pCan;
    CLogManager*m_pLog;

    BYTE m_ucCtr;

    bool m_bIsSendingPossible;
    CMutex m_xMutexSend;
    CMutex m_xMutexCommandQueue;

    CcpCommandPayload PayloadDisconnect();
    CcpCommandPayload PayloadConnect();
//blee@260629 1V04
//DEL    CcpCommandPayload PayloadExchageId();
    CcpCommandPayload PayloadExchangeId(const CString& masterId);
    CcpCommandPayload PayloadSetMta(uint8_t mtaNumber, uint8_t addrExt, uint32_t address);
    CcpCommandPayload PayloadProgram6(const std::vector<uint8_t>& data);
    CcpCommandPayload PayloadProgramTrigger();
    CcpCommandPayload PayloadClearMemory(uint32_t length);
//blee@260629 1V04
    CcpCommandPayload PayloadGetCcpVer();
    CcpCommandPayload PayloadProgram(const std::vector<uint8_t>& data);
    CcpCommandPayload PayloadUpload(uint8_t size);
    CcpCommandPayload PayloadGetActiveCalPage();
    CcpCommandPayload PayloadBuildChecksum(uint32_t size);
    CcpCommandPayload PayloadSelectCalPage();
    CcpCommandPayload PayloadGetSStatus();
 //End of (blee@260629 1V04)
    void SendCcpCommand(const CcpCommandPayload& cmdPayload);  
};