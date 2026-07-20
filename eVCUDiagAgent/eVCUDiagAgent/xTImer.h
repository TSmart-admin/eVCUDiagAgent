#pragma once

#include "mmsystem.h"
#pragma comment(lib,"winmm.lib")

class CXTimer
{
public:
	CXTimer();
	virtual ~CXTimer();

	void SetSingleShot(bool Single);
	void SetInterval(int msec);
	void SetTimerResolution(UINT msec);
	void Connect(LPTIMECALLBACK pfun, ULONG_PTR dwUser);
	BOOL Start();
	void Stop();

private:
	UINT m_uiTimerID;
	UINT m_uiTimerRes;
	UINT m_uiTimerDelay;
	UINT m_bTimerSingle;

private:
	LPTIMECALLBACK m_xSlotTimeout;
	ULONG_PTR m_pMember;
};

