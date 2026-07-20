#include "pch.h"
#include "uThread.h"

CuThread::CuThread(BOOL bAutoDel/* = false*/) :
	m_hThread(nullptr),
	m_hStop(nullptr),
	m_bAutoDelete(bAutoDel),
	m_dwId(0),
	m_iRetVal(0),
	m_pParam(nullptr),
	m_uParam(0),
	m_pStartAddr(nullptr)
{
}

CuThread::~CuThread()
{
	if (m_hStop != nullptr) SetEvent(m_hStop);

	if (m_hThread != nullptr)
	{
		CloseHandle(m_hThread);
		m_hThread = nullptr;
	}
}

int CuThread::prtTaskFunc( /*VOID*/)
{
	return(0);
}

BOOL CuThread::Create(pTreadFunc pxStartAddr, void* pParam, UINT uParam, BOOL bSuspended)
{
	m_pStartAddr = pxStartAddr;
	m_pParam = pParam;
	m_uParam = uParam;

	m_hStop = CreateEvent(NULL, TRUE, FALSE, NULL);
	if (m_hStop != nullptr) ResetEvent(m_hStop);

	m_hThread = (HANDLE)_beginthreadex(NULL, 0, prvStdTaskFunc, this, ((bSuspended == TRUE) ? CREATE_SUSPENDED : 0), (unsigned int*)&m_dwId);

	return (m_hThread != NULL);
}

void CuThread::Resume( /*VOID*/) const
{
	ResumeThread(m_hThread);
}

void CuThread::Suspend( /*VOID*/) const
{
	SuspendThread(m_hThread);
}

BOOL CuThread::WaitForEnd(DWORD dwTiomeout)
{
	if (m_hThread == NULL)
	{
		return (TRUE);
	}

	if (WaitForSingleObject(m_hThread, ((dwTiomeout == 0) ? INFINITE : dwTiomeout)) == WAIT_TIMEOUT)
	{
		return (FALSE);
	}

	return (TRUE);
}

BOOL CuThread::SetPriority(int iPriority) const
{
	if (SetThreadPriority(m_hThread, iPriority) == TRUE)
	{
		return (TRUE);
	}

	return (FALSE);
}

BOOL CuThread::PostMessage(const UINT uMsg, const WPARAM xWParam, const LPARAM xLParam) const
{
	if (PostThreadMessage(m_dwId, uMsg, xWParam, xLParam) == TRUE)
	{
		return (TRUE);
	}

	return (FALSE);
}

unsigned __stdcall CuThread::prvStdTaskFunc(void* pParam)
{
	unsigned xRet;

	if (reinterpret_cast <CuThread*>(pParam)->m_pStartAddr == NULL)
	{
		xRet = reinterpret_cast<CuThread*>(pParam)->m_iRetVal = reinterpret_cast <CuThread*>(pParam)->prtTaskFunc();
	}
	else
	{
		xRet = reinterpret_cast <CuThread*>(pParam)->m_pStartAddr(reinterpret_cast <CuThread*>(pParam)->m_pParam, reinterpret_cast <CuThread*>(pParam)->m_uParam);
	}

	if (reinterpret_cast <CuThread*>(pParam)->m_bAutoDelete == TRUE)
	{
		delete reinterpret_cast <CuThread*>(pParam);
	}

	return (xRet);
}
