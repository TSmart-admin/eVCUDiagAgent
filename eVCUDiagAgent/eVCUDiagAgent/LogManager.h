#pragma once

#include <afx.h>
#include <afxtempl.h>
#include <afxsock.h>
#include <vector>
#include <functional>
#include <deque>

#include "MyRichEdit.h"

//blee@260629 1V04
#define DEBUG_PACKET

#define LOG_COLOR_DEFAULT   RGB(40, 40, 40)      // Soft Black
#define LOG_COLOR_INFO      RGB(25, 85, 140)
#define LOG_COLOR_WARN      RGB(128, 32, 32)
#define LOG_COLOR_ERROR     RGB(180, 0, 0)
#define LOG_COLOR_SUCCESS   RGB(0, 110, 0)
#define LOG_COLOR_DEBUG     RGB(120, 120, 120)

#define STRING_DOWNLOAD_INIT	"다운로드 준비 중입니다."
#define STRING_DOWNLOAD_READY	"다운로드 준비 완료"
#define STRING_DOWNLOAD_START	"다운로드를 시작합니다."
#define STRING_RESPONSE_TIMEOUT	"응답 타임아웃 발생, 다시 시도하세요."
#define STRING_DOWNLOADING		"다운로드 중..."
#define STRING_DOWNLOAD_COMPLETE	"다운로드 완료!"

//blee@260629 1V04
#ifdef DEBUG_PACKET
#define WRITE_PAK_LOG(c, fmt, ...)                                      \
do {                                                                 \
    if ((c)->bDebugLogOpen) {                                          \
        (c)->strDebugOutputMessage.Format(_T(fmt), ##__VA_ARGS__);         \
        CStringA strA((c)->strDebugOutputMessage);                         \
        (c)->xDebugLogFile.Write(strA, strA.GetLength());                  \
    }                                                                   \
} while (0)
#endif

class CLogManager
{
public:
	CLogManager()
	{
//blee@260629 1V04
#ifdef DEBUG_PACKET
		TCHAR szPath[MAX_PATH] = { 0 };
		::GetModuleFileName(NULL, szPath, MAX_PATH);
		CString strLogPath(szPath);
		int nPos = strLogPath.ReverseFind(_T('\\'));
		if (nPos != -1)
			strLogPath = strLogPath.Left(nPos + 1);
		else
			strLogPath.Empty();
		strLogPath += _T("PAK_Trace.Log");

		bDebugLogOpen = xDebugLogFile.Open(strLogPath, CFile::modeCreate | CFile::modeWrite | CFile::shareDenyNone, &eDebugFile) ? true : false;
#endif

	}
	virtual ~CLogManager()
	{
//blee@260629 1V04
#ifdef DEBUG_PACKET
		xDebugLogFile.Close();
#endif
	}

	void AttachRichEdit(CMyRichEdit* edit);

	int PrintColor(COLORREF color, LPCTSTR fmt, ...);
	void AppendLogAsync(const CString& text, COLORREF color = RGB(40, 40, 40));
	void FlushLogQueue();
	
//blee@260629 1V04
#ifdef DEBUG_PACKET
	CFile xDebugLogFile;
	CFileException eDebugFile;
	CString strDebugOutputMessage;
	bool bDebugLogOpen = false;
#endif

private:
	struct LogItem
	{
		CString text;
		COLORREF color;
	};

	std::deque<LogItem> m_xQueue;
	CCriticalSection m_xLock;

	CMyRichEdit* m_pEdit = nullptr;
};