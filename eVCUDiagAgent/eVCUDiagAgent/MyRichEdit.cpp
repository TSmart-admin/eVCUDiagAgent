// MyRichEdit.cpp : implementation file
//

#include "pch.h"
#include "eVCUDiagAgent.h"
#include "MyRichEdit.h"


// CMyRichEdit

IMPLEMENT_DYNAMIC(CMyRichEdit, CRichEditCtrl)

CMyRichEdit::CMyRichEdit()
{

}

CMyRichEdit::~CMyRichEdit()
{
}


BEGIN_MESSAGE_MAP(CMyRichEdit, CRichEditCtrl)
END_MESSAGE_MAP()



// CMyRichEdit message handlers
CString CMyRichEdit::BuildRTF(const CString& text, COLORREF color)
{
    int r = GetRValue(color);
    int g = GetGValue(color);
    int b = GetBValue(color);

    CStringA rtf;

    CStringA txt(text);

    rtf.Format(
        "{\\rtf1\\ansi{\\colortbl ;\\red%d\\green%d\\blue%d;}"
        "\\cf1 %s}"
        ,
        r, g, b,
        txt
    );

    return CString(rtf);
}

void CMyRichEdit::StreamInText(const CString& text)
{
    struct StreamContext
    {
        const wchar_t* data;
        LONG remaining;
    };

    StreamContext ctx;
    ctx.data = text.GetString();
    ctx.remaining = text.GetLength() * sizeof(wchar_t);

    EDITSTREAM es{};
    es.dwCookie = (DWORD_PTR)&ctx;
    es.pfnCallback = [](DWORD_PTR cookie, LPBYTE pbBuff, LONG cb, LONG* pcb)->DWORD
    {
        StreamContext* ctx = (StreamContext*)cookie;

        LONG copySize = (cb < ctx->remaining) ? cb : ctx->remaining;

        memcpy(pbBuff, ctx->data, copySize);

        ctx->data = (const wchar_t*)((const BYTE*)ctx->data + copySize);
        ctx->remaining -= copySize;

        *pcb = copySize;

        return 0;
    };

    SendMessage(EM_STREAMIN, SF_TEXT | SF_UNICODE | SFF_SELECTION, (LPARAM)&es);
}

DWORD CALLBACK CMyRichEdit::StreamCallback(
    DWORD_PTR cookie,
    LPBYTE pbBuff,
    LONG cb,
    LONG* pcb)
{
    StreamContext* ctx = (StreamContext*)cookie;

    int copySize = std::min((int)cb, ctx->remaining);

    memcpy(pbBuff, ctx->data, copySize);

    ctx->data += copySize;
    ctx->remaining -= copySize;

    *pcb = copySize;

    return 0;
}


