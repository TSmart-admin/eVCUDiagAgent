#pragma once
#include <afx.h>
#include <afxtempl.h>
#include <afxsock.h>
#include <vector>
#include <thread>
#include <functional>
#include "uThread.h"
#include "canlib.h"  // Kvaser CANlib SDK
#include <atomic>

/*#define WAIT_TIME		3000*/
#define WAIT_TIME		300

class CCanComm :
    public CObject
{
public:
    using ResponseCallback = std::function<void(long canId, const std::vector<uint8_t>&)>;

    enum class DeviceType {
        Kvaser = 0,
        xTM32_CDC = 1
    };

    CCanComm();
    ~CCanComm();

    HWND m_hOwnerWnd;
    UINT m_uiRcvMsgId;

    bool Init(DeviceType Type, int channelOrPort, long  bitrate = BAUD_500K);
    void Close();

    void SendFrame(const std::vector<uint8_t>& payload, unsigned long id);
    void SendData(BYTE* pData, int size, unsigned long id);
    void SetResponseCallback(const ResponseCallback& callback);

private:
    static int prvRecvTaskAddr(void* pvHandle, UINT uParam);
    void prvStopThread() { m_bThreadRunning = false; }
    void prvStopSig() {
        SetEvent(m_hStopEvent);
        WaitForSingleObject(m_hAnswerEvent, WAIT_TIME);
        ResetEvent(m_hStopEvent);
        ResetEvent(m_hAnswerEvent);
    }

private: // Kvaser
    bool prvInitKvaser(int channel, long bitrate);
    void prvCloseKvaser();
    void prvSendKvaser(const std::vector<uint8_t>& payload, unsigned long id);
    canStatus prvRcvdDataBlocking(BYTE* pData, unsigned int* dlc, unsigned int* flags, long* id);
    VOID prvRcvdKvaserTask();

private: // CDC
    bool prvInitCDC(int comPort);
    void prvCloseCDC();
    void prvSendCDC(const std::vector<uint8_t>& payload, unsigned long id);
    VOID prvRcvdCDCTask();

private:
    CuThread* m_pReceiveThread;
    DeviceType m_xDeviceType;
    std::atomic<bool> m_bThreadRunning{ false };
    HANDLE m_hStopEvent;
    HANDLE m_hAnswerEvent;

private:
    ResponseCallback prvResponseCallback;

private: // Kvaser
    canHandle m_hCan;

private: // CDC
    HANDLE m_hSerial;
};


