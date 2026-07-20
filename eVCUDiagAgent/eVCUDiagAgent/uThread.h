#pragma once
class CuThread
{
public:
	typedef int (*pTreadFunc)(void*, UINT);

	CuThread(BOOL bAutoDel = FALSE);
	virtual ~CuThread();

	BOOL Create(pTreadFunc pxStartAddr = 0, void* pParam = 0, UINT uParam = 0, BOOL bSuspended = FALSE);
	void Resume(void) const;
	void Suspend(void) const;
	BOOL WaitForEnd(DWORD dwTimeout = 0);
	BOOL SetPriority(int iPriority) const;
	BOOL PostMessage(const UINT uMsg, const WPARAM xWParam = 0, const LPARAM xLParam = 0) const;
	
private:
	HANDLE m_hThread;
	HANDLE m_hStop;

protected:
	virtual int prtTaskFunc(void);

public:
	void* m_pParam;
	UINT m_uParam;

private:
	static unsigned __stdcall prvStdTaskFunc(void*);

	BOOL m_bAutoDelete;
	DWORD m_dwId;
	int m_iRetVal;
	pTreadFunc m_pStartAddr;
};


