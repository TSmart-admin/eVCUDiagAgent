#ifndef CCPCONFIG_H
#define CCPCONFIG_H

#pragma once

#include <string>
#include <vector>
#include <map>

using std::vector;

class CCcpConfig {
public:
    CCcpConfig(long timeout);

    long GetTimeout() const;
    void SetTimeout(long value);

private:
    long m_lTimeout;
    long m_lMaxCto;
    long m_lMaxDto;
    //    vector<XcpEvent> events;
};

#endif // CCPCONFIG_H
