#pragma once


// CMyRichEdit

class CMyRichEdit : public CRichEditCtrl
{
	DECLARE_DYNAMIC(CMyRichEdit)

public:
	CMyRichEdit();
	virtual ~CMyRichEdit();

    struct StreamContext
    {
        const char* data;
        int remaining;
    };

    void AppendText(const CString& text, COLORREF color)
    {
        SetSel(-1, -1);

        CHARFORMAT2W cf;
        ZeroMemory(&cf, sizeof(cf));

        cf.cbSize = sizeof(cf);
        cf.dwMask = CFM_COLOR;
        cf.crTextColor = color;

        SetSelectionCharFormat(cf);
        ReplaceSel(text, FALSE);
    }

    void AppendColored(const CString& text, COLORREF color)
    {
        CHARFORMAT2W cf{};
        cf.cbSize = sizeof(cf);
        cf.dwMask = CFM_COLOR;
        cf.crTextColor = color;

        SetSel(-1, -1);
        SetSelectionCharFormat(cf);
        ReplaceSel(text, FALSE);
    }

private:

    CString BuildRTF(const CString& text, COLORREF color);
    void StreamInText(const CString& rtf);

    static DWORD CALLBACK StreamCallback(
        DWORD_PTR cookie,
        LPBYTE pbBuff,
        LONG cb,
        LONG* pcb
    );

protected:
	DECLARE_MESSAGE_MAP()
};


