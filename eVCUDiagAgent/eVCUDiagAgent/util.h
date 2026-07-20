#pragma once
#include <afxstr.h>

namespace ToolUtil
{
    bool ConvertSrecToHex(const CString& inputPath, const CString& outputPath);
    bool DeleteFileSafe(const CString& path);
    CString FormatWithComma(const CString& numberStr);
}