#pragma once
#include <afx.h>
#include <afxtempl.h> // CArray

class CcpCommandPayload :
    public CObject
{
public:
    static const uint8_t UNINITIALIZED = 0xFF;

    CcpCommandPayload();
    CcpCommandPayload(const CArray<BYTE, BYTE>& payload, uint8_t cmd);

    // Copy constructor
    CcpCommandPayload(const CcpCommandPayload& other);

    // Copy assignment operator
    CcpCommandPayload& operator=(const CcpCommandPayload& other);

    const CArray<BYTE, BYTE>& GetPayload() const;
    void SetPayload(const CArray<BYTE, BYTE>& value);

    uint8_t GetCmd() const;
    void SetCmd(const uint8_t& value);

public:
    LONG m_lRetryCnt;

private:
    CArray<BYTE, BYTE> m_xPayloadArray; // 8-byte CAN data
    uint8_t m_ucCmd;                // CCP command code
};


