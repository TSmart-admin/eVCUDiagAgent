#include "pch.h"
#include "util.h"
#include <windows.h>
#include <vector>
#include <Shlwapi.h>

#pragma comment(lib, "Shlwapi.lib")

namespace ToolUtil
{
    bool ConvertSrecToHex(const CString& inputPath, const CString& outputPath)
    {
        wchar_t modulePath[MAX_PATH];
        GetModuleFileNameW(nullptr, modulePath, MAX_PATH);

        CString exeDir(modulePath);

        int pos = exeDir.ReverseFind(L'\\');
        if (pos != -1)
            exeDir = exeDir.Left(pos);

        CString exePath = exeDir + L"\\tools\\srec_cat.exe";

        if (!PathFileExists(exePath))
            return false;

        CString cmdLine;
        cmdLine.Format(
            L"\"%s\" \"%s\" -Motorola -o \"%s\" -Intel",
            exePath,
            inputPath,
            outputPath
        );

        STARTUPINFO si = { 0 };
        PROCESS_INFORMATION pi = { 0 };
        si.cb = sizeof(si);

        std::vector<wchar_t> cmdBuffer(cmdLine.GetLength() + 1);
        wcscpy_s(cmdBuffer.data(), cmdBuffer.size(), cmdLine);

        BOOL result = CreateProcessW(
            nullptr,
            cmdBuffer.data(),
            nullptr,
            nullptr,
            FALSE,
            CREATE_NO_WINDOW,
            nullptr,
            nullptr,
            &si,
            &pi
        );

        if (!result)
            return false;

        WaitForSingleObject(pi.hProcess, INFINITE);

        DWORD exitCode = 0;
        GetExitCodeProcess(pi.hProcess, &exitCode);

        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);

        return (exitCode == 0);
    }

    bool DeleteFileSafe(const CString& path)
    {
        if (PathFileExists(path))
            return DeleteFile(path);
        return true;
    }

    CString FormatWithComma(const CString& numberStr)
    {
        CString input = numberStr;
        input.Trim();

        if (input.IsEmpty())
            return input;

        bool isNegative = false;

        if (input[0] == L'-')
        {
            isNegative = true;
            input = input.Mid(1);
        }

        int len = input.GetLength();
        CString result;

        int count = 0;

        for (int i = len - 1; i >= 0; --i)
        {
            result.Insert(0, input[i]);
            count++;

            if (count % 3 == 0 && i != 0)
            {
                result.Insert(0, L',');
            }
        }

        if (isNegative)
            result.Insert(0, L'-');

        return result;
    }
}