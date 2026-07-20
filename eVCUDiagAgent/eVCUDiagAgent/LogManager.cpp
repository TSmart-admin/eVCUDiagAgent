#include "pch.h"
#include "LogManager.h"

void CLogManager::AttachRichEdit(CMyRichEdit* edit)
{
	m_pEdit = edit;
}

int CLogManager::PrintColor(COLORREF color, LPCTSTR fmt, ...)
{
	va_list args;
	va_start(args, fmt);

	CString str;
	str.FormatV(fmt, args);

	va_end(args);

	AppendLogAsync(str, color);

	return str.GetLength();
}

void CLogManager::AppendLogAsync(const CString& text, COLORREF color)
{
	CSingleLock lock(&m_xLock, TRUE);

	m_xQueue.push_back({ text, color });

	// 큐 오버플로 시 오래된 것부터 절반 제거 (통째 삭제 방지)
	while (m_xQueue.size() > 2000)
		m_xQueue.pop_front();
}

void CLogManager::FlushLogQueue()
{
	if (!m_pEdit)
		return;

	std::deque<LogItem> tempQueue;

	{
		CSingleLock lock(&m_xLock, TRUE);
		// 50ms 사이클당 최대 20개만 렌더링 — 나머지는 다음 사이클에
		const size_t MAX_PER_FLUSH = 20;
		while (!m_xQueue.empty() && tempQueue.size() < MAX_PER_FLUSH)
		{
			tempQueue.push_back(std::move(m_xQueue.front()));
			m_xQueue.pop_front();
		}
	}

	if (tempQueue.empty())
		return;

#if 0
	for (auto& item : tempQueue)
	{
		// set color
		CHARFORMAT cf{};
		cf.cbSize = sizeof(cf);
		cf.dwMask = CFM_COLOR;
		cf.crTextColor = item.color;

		m_pEdit->SetSel(-1, -1);               // move caret to end
		m_pEdit->SetSelectionCharFormat(cf);   // apply color
		m_pEdit->ReplaceSel(item.text);        // append text
	}
#else
	m_pEdit->SetRedraw(FALSE);

	for (auto& item : tempQueue)
		m_pEdit->AppendColored(item.text, item.color);

	m_pEdit->SetRedraw(TRUE);
	m_pEdit->Invalidate();
#endif

	// auto scroll
	m_pEdit->PostMessage(WM_VSCROLL, SB_BOTTOM, 0);

	// Log size limit
	const int MAX_LOG_SIZE = 5 * 1024 * 1024;
	const int TRIM_SIZE = 1 * 1024 * 1024;

	if (m_pEdit->GetTextLength() > MAX_LOG_SIZE)
	{
		m_pEdit->SetSel(0, TRIM_SIZE);
		m_pEdit->ReplaceSel(L"");
	}
}

