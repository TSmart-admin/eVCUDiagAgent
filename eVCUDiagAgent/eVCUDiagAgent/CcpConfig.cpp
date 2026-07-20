#include "pch.h"
#include "ccpConfig.h"

#include <iostream>
#include <sstream>
#include <string>
#include <iomanip>
#include <algorithm>

CCcpConfig::CCcpConfig(long timeout) :
    m_lTimeout(timeout) 
{
}

long CCcpConfig::GetTimeout() const {
    return m_lTimeout;
}

void CCcpConfig::SetTimeout(long value) {
    m_lTimeout = value;
}