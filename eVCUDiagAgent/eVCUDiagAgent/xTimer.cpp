
#include "pch.h"
#include "xTimer.h"

CXTimer::CXTimer()
{
	m_uiTimerID = 0;
	m_uiTimerRes = 1;
	m_uiTimerDelay = 1;
	m_bTimerSingle = false;
	m_xSlotTimeout = nullptr;
	m_pMember = 0;
}

CXTimer::~CXTimer()
{
	if (m_uiTimerID)
	{
		timeKillEvent(m_uiTimerID);
	}
}

void CXTimer::Connect(LPTIMECALLBACK pfun, ULONG_PTR dwUser)
{
	m_xSlotTimeout = pfun;
	m_pMember = dwUser;
}

void CXTimer::SetTimerResolution(UINT msec)
{
	m_uiTimerRes = std::max<UINT>(1, msec);
}

void CXTimer::SetSingleShot(bool Single)
{
	m_bTimerSingle = Single;
}

void CXTimer::SetInterval(int msec)
{
	m_uiTimerDelay = msec;
}

BOOL CXTimer::Start()
{
	Stop();

	if (m_xSlotTimeout && m_pMember)
	{
		m_uiTimerID = timeSetEvent(m_uiTimerDelay, m_uiTimerRes, m_xSlotTimeout, m_pMember, m_bTimerSingle?TIME_ONESHOT:TIME_PERIODIC);
		if (m_uiTimerID)
		{
			return true;
		}
	}
	return false;
}

void CXTimer::Stop()
{
	if (m_uiTimerID)
	{
		timeKillEvent(m_uiTimerID);
	}
	m_uiTimerID = 0;
}