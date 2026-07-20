#include "pch.h"
#include "CanComm.h"
#include <iostream>
#include <string>

CCanComm::CCanComm() :
    m_xDeviceType(DeviceType::Kvaser),
    m_hCan(canINVALID_HANDLE),
    m_pReceiveThread(nullptr),
    m_hSerial(INVALID_HANDLE_VALUE),
    m_bThreadRunning(false),
    m_hOwnerWnd(nullptr),
    m_uiRcvMsgId(WM_USER)
{
    m_hStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (m_hStopEvent) ResetEvent(m_hStopEvent);
    m_hAnswerEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (m_hAnswerEvent) ResetEvent(m_hAnswerEvent);
}

CCanComm::~CCanComm() {
    Close();

    if (m_hStopEvent)
        CloseHandle(m_hStopEvent);
    if (m_hAnswerEvent)
        CloseHandle(m_hAnswerEvent);
}

bool CCanComm::Init(DeviceType type, int channelOrPort, long bitrate)
{
    m_xDeviceType = type;

    if (m_xDeviceType == DeviceType::Kvaser)
        return prvInitKvaser(channelOrPort, bitrate);
    else
        return prvInitCDC(channelOrPort);
}

void CCanComm::Close() {
    prvStopSig();
    prvStopThread();

    if (m_pReceiveThread)
    {
        delete m_pReceiveThread;
        m_pReceiveThread = nullptr;
    }

    if (m_xDeviceType == DeviceType::Kvaser)
        prvCloseKvaser();
    else
        prvCloseCDC();
}

void CCanComm::SetResponseCallback(const ResponseCallback& callback) {
    prvResponseCallback = callback;
}

void CCanComm::SendFrame(const std::vector<uint8_t>& payload, unsigned long id) {
    if (m_xDeviceType == DeviceType::Kvaser)
        prvSendKvaser(payload, id);
    else
        prvSendCDC(payload, id);
}

void CCanComm::SendData(BYTE* pData, int size, unsigned long id) {
    std::vector<uint8_t> vec(pData, pData + size);
    SendFrame(vec, id);
}

int CCanComm::prvRecvTaskAddr(void* pvHandle, UINT uParam) 
{
    auto pThis = reinterpret_cast<CCanComm*>(pvHandle);

    if (uParam == static_cast<UINT>(CCanComm::DeviceType::Kvaser))
        pThis->prvRcvdKvaserTask();
    else
        pThis->prvRcvdCDCTask();
    return 0;
}

VOID CCanComm::prvRcvdKvaserTask() 
{
    if (m_xDeviceType != DeviceType::Kvaser) return;

    m_bThreadRunning = true;

    while (m_bThreadRunning) 
    {
        unsigned char data[8];
        long id;
        unsigned int dlc;
        unsigned int flags;
        unsigned long time;

        DWORD ret = WaitForSingleObject(m_hStopEvent, 1);
        if (ret == WAIT_OBJECT_0) 
        {
            SetEvent(m_hAnswerEvent);
            break;
        }

        if (canReadWait(m_hCan, &id, data, &dlc, &flags, &time, 1000) == canOK)
        {
            // 소프트웨어 2차 필터: 하드웨어 필터 통과 후에도 0x700~0x7FF 범위만 허용
            // (하드웨어 필터가 주 필터이며, 이 줄은 안전망 역할)
//DEL            if (id < 0x700 || id > 0x7FF)
//blee@260629 1V04
            if (!((id >= 0x700 && id <= 0x7FF) || id == 0x6C1))
                continue;

#if 0
            std::vector<uint8_t> packet(data, data + dlc);

            if (prvResponseCallback)
                prvResponseCallback(id, packet);
#else
            CString strLog;
            for (unsigned int i = 0; i < dlc; ++i)
            {
                CString byteStr;
                byteStr.Format(i == dlc - 1 ? _T("%02X") : _T("%02X "), data[i]);
                strLog += byteStr;
            }

            TRACE(_T("[RAW RX THREAD] tick=%lu ID=0x%03lX DLC=%u DATA=%s\n"),
                GetTickCount(), id, dlc, strLog.GetString());

            std::vector<uint8_t>* packet = new std::vector<uint8_t>(data, data + dlc);
            ::PostMessage(m_hOwnerWnd, m_uiRcvMsgId, id, (LPARAM)packet);
#endif
        }
    }
}

bool CCanComm::prvInitKvaser(int channel, long bitrate) 
{
    // 공유 모드(0)로 열어 CANoe 등 다른 툴과 동시 사용 가능
    // canOPEN_EXCLUSIVE 사용 시 한 앱만 채널을 독점하므로 CANoe와 충돌함
    m_hCan = canOpenChannel(channel, 0);

    if (m_hCan < 0) return false;

    canSetBusParams(m_hCan, bitrate, 0, 0, 0, 0, 0);
    canSetBusOutputControl(m_hCan, canDRIVER_NORMAL);

    // ── 하드웨어 수용 필터 ──────────────────────────────────────────────────
    // Kvaser 하드웨어 단에서 0x700~0x7FF(진단 응답 ID)만 드라이버에 전달
    // code=0x700: 상위 3비트가 111인 패턴
    // mask=0x700: 해당 3비트만 검사, 나머지는 don't care
    // is_extended=0: 11비트 표준 프레임 대상
    // → 버스에 비진단 프레임이 아무리 많아도 수신 스레드가 깨어나지 않아 CPU 낭비 없음
//blee@260629 1V04
//DELcanSetAcceptanceFilter(m_hCan, 0x700, 0x700, 0);
    canSetAcceptanceFilter(m_hCan, 0x600, 0x600, 0);

    canBusOn(m_hCan);

    if (m_pReceiveThread != NULL)
    {
        prvStopSig();
        prvStopThread();
        delete m_pReceiveThread;
        m_pReceiveThread = NULL;
    }

    m_pReceiveThread = new CuThread;
    m_pReceiveThread->Create(prvRecvTaskAddr, this, static_cast<UINT>(DeviceType::Kvaser));
    return true;
}

void CCanComm::prvCloseKvaser() 
{
    if (m_hCan >= 0) 
    {
        canBusOff(m_hCan);
        canClose(m_hCan);
        m_hCan = canINVALID_HANDLE;
    }
}

void CCanComm::prvSendKvaser(const std::vector<uint8_t>& payload, unsigned long id)
{
    if (payload.empty() || m_hCan < 0)
        return;

    canWrite(m_hCan, id, const_cast<void*>(static_cast<const void*>(payload.data())), static_cast<unsigned int>(payload.size()), canMSG_STD);
}

canStatus CCanComm::prvRcvdDataBlocking(BYTE* pData, unsigned int* dlc, unsigned int* flags, long* id) {
    if (m_xDeviceType == DeviceType::Kvaser)
    {
        unsigned long time;
        return canRead(m_hCan, id, pData, dlc, flags, &time);
    }
    else
    {
        if (m_hSerial == INVALID_HANDLE_VALUE)
            return canERR_PARAM;

        DWORD bytesRead = 0;
        uint8_t buf[128];
        std::vector<uint8_t> frame;
        DWORD startTick = GetTickCount();

        while (true)
        {
            // Timeout (3sec)
            if (GetTickCount() - startTick > WAIT_TIME)
                return canERR_TIMEOUT;

            if (WaitForSingleObject(m_hStopEvent, 1) == WAIT_OBJECT_0)
                return canERR_INTERRUPTED;

            if (!ReadFile(m_hSerial, buf, sizeof(buf), &bytesRead, NULL))
            {
                Sleep(2);
                continue;
            }

            for (DWORD i = 0; i < bytesRead; i++)
            {
                frame.push_back(buf[i]);

                if (buf[i] == 0x55 && frame.size() >= 6)
                {
                    uint8_t bus = frame[1];
                    uint16_t cid = (frame[2] << 8) | frame[3];
                    uint8_t len = frame[4];

                    if (len <= 64 && frame.size() >= (6 + len))
                    {
                        *id = cid;
                        *dlc = len;
                        *flags = 0;

                        memcpy(pData, &frame[5], len);

                        frame.clear();
                        return canOK;
                    }
                    frame.clear();
                }
            }
        }
    }
}

bool CCanComm::prvInitCDC(int comPort)
{
    std::wstring portName = L"\\\\.\\COM" + std::to_wstring(comPort);
    m_hSerial = CreateFileW(portName.c_str(), GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, 0, 0);
    if (m_hSerial == INVALID_HANDLE_VALUE)
    {
        MessageBox(NULL, TEXT("Failed to open COM port!"), TEXT("Error"), MB_OK);
        return false;
    }

    DCB dcb = { 0 };
    dcb.DCBlength = sizeof(DCB);
    GetCommState(m_hSerial, &dcb);
    dcb.BaudRate = CBR_115200;
    dcb.ByteSize = 8;
    dcb.StopBits = ONESTOPBIT;
    dcb.Parity = NOPARITY;
    SetCommState(m_hSerial, &dcb);

    COMMTIMEOUTS timeouts = { 50, 0, 50, 0, 0 };
    SetCommTimeouts(m_hSerial, &timeouts);

    if (m_pReceiveThread != NULL) 
    {
        prvStopSig();
        prvStopThread();
        delete m_pReceiveThread;
        m_pReceiveThread = NULL;
    }

    m_pReceiveThread = new CuThread;
    m_pReceiveThread->Create(prvRecvTaskAddr, this, static_cast<UINT>(DeviceType::xTM32_CDC));
    return true;
}

void CCanComm::prvCloseCDC() 
{
    if (m_hSerial != INVALID_HANDLE_VALUE) 
    {
        CloseHandle(m_hSerial);
        m_hSerial = INVALID_HANDLE_VALUE;
    }
}

void CCanComm::prvSendCDC(const std::vector<uint8_t>& payload, unsigned long id) 
{
    if (m_hSerial == INVALID_HANDLE_VALUE) return;

    uint8_t busType = 0x00; // CAN
    uint8_t len = static_cast<uint8_t>(payload.size());

    std::vector<uint8_t> frame;
    frame.push_back(0xAA);
    frame.push_back(busType);
    frame.push_back((id >> 8) & 0xFF);
    frame.push_back(id & 0xFF);
    frame.push_back(len);
    frame.insert(frame.end(), payload.begin(), payload.end());
    frame.push_back(0x55);

    DWORD written = 0;

    WriteFile(m_hSerial, frame.data(), static_cast<DWORD>(frame.size()), &written, NULL);
}

void CCanComm::prvRcvdCDCTask()
{
    uint8_t buf[128];
    DWORD bytesRead;

    std::vector<uint8_t> frame;

    m_bThreadRunning = true;

    //CString strText;

    while (m_bThreadRunning) {

        DWORD ret = WaitForSingleObject(m_hStopEvent, 1);
        if (ret == WAIT_OBJECT_0) {
            SetEvent(m_hAnswerEvent);
            break;
        }

        if (!ReadFile(m_hSerial, buf, sizeof(buf), &bytesRead, NULL))
            continue;

        for (DWORD i = 0; i < bytesRead; i++) {
            frame.push_back(buf[i]);

            //strText.Format("%02X ", buf[i]);
           //OutputDebugString(strText);

            if (buf[i] == 0x55 && frame.size() >= 6) 
            {
                uint8_t bus = frame[1];
                uint16_t id = (frame[2] << 8) | frame[3];
                uint8_t len = frame[4];

                if (len <= 64 && frame.size() >= (6 + len))
                {
                    // CDC 소프트웨어 필터: 0x700~0x7FF(진단 응답 ID)만 UI로 전달
                    // Kvaser와 달리 CDC는 하드웨어 필터가 없어 소프트웨어로만 필터링
//blee@260629 1V04
                    if ((id >= 0x700 && id <= 0x7FF) ||
                        id == 0x6C1)
                    {
                        std::vector<uint8_t> payload(frame.begin() + 5, frame.begin() + 5 + len);
#if 0
                        if (prvResponseCallback)
                            prvResponseCallback(id, payload);
#else
                        std::vector<uint8_t>* pData = new std::vector<uint8_t>(payload);
                        ::PostMessage(m_hOwnerWnd, m_uiRcvMsgId, id, (LPARAM)pData);
#endif
                    }
                }
                frame.clear();
            }
        }
    }
}
