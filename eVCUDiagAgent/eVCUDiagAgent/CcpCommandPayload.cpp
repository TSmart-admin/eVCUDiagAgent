#include "pch.h"
#include "CcpCommandPayload.h"

CcpCommandPayload::CcpCommandPayload()
{
    m_ucCmd = UNINITIALIZED;
    m_xPayloadArray.SetSize(8); // CCP packet is fixed at 8 bytes
    for (int i = 0; i < 8; ++i) m_xPayloadArray[i] = 0x00;

    m_lRetryCnt = 0;
}

CcpCommandPayload::CcpCommandPayload(const CArray<BYTE, BYTE>& payload, uint8_t cmd)
{
    this->m_ucCmd = cmd;
    this->m_xPayloadArray.Copy(payload);
    m_lRetryCnt = 0;
}

CcpCommandPayload::CcpCommandPayload(const CcpCommandPayload& other)
    : m_ucCmd(other.m_ucCmd)
{
    this->m_xPayloadArray.Copy(other.m_xPayloadArray);
}

CcpCommandPayload& CcpCommandPayload::operator=(const CcpCommandPayload& other)
{
    if (this != &other) 
    {
        this->m_ucCmd = other.m_ucCmd;
        this->m_xPayloadArray.Copy(other.m_xPayloadArray);
    }
    return *this;
}

const CArray<BYTE, BYTE>& CcpCommandPayload::GetPayload() const 
{
    return m_xPayloadArray;
}

void CcpCommandPayload::SetPayload(const CArray<BYTE, BYTE>& value) 
{
    m_xPayloadArray.Copy(value);
}

uint8_t CcpCommandPayload::GetCmd() const 
{
    return m_ucCmd;
}

void CcpCommandPayload::SetCmd(const uint8_t& value) 
{
    m_ucCmd = value;
}