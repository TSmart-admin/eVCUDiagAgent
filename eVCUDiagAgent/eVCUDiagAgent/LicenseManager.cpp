#include "pch.h"
#include "LicenseManager.h"

#include <intrin.h>
#include <comdef.h>
#include <wbemidl.h>
#include <shlobj.h>
#include <wincrypt.h>
#include <winhttp.h>

#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>

#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "crypt32.lib")

// ── Server config (replace when server is ready) ──────────────────────────────
static const wchar_t* kServerHost      = L"34.47.65.35";
static const WORD     kServerPort      = 8080;
static const wchar_t* kServerPath      = L"/api/license/check";
static const wchar_t* kServerRenewPath = L"/api/license/renew";

// ── Company ID (change per customer build) ────────────────────────────────────
static const char* kCompanyId = "ROC";          //ROC 배포용

// ── Vendor secret key (DO NOT SHARE / DO NOT MODIFY) ─────────────────────────
static const uint8_t kVendorSecret[] = {
    0x4a, 0xec, 0x51, 0x4d, 0xda, 0x77, 0xea, 0x0b,
    0x60, 0x3b, 0x6f, 0xac, 0x97, 0xe4, 0x54, 0x88,
    0x19, 0x26, 0x2e, 0x23, 0xa9, 0xff, 0xac, 0xed,
    0x83, 0x08, 0x6f, 0x3a, 0xf1, 0xab, 0x38, 0x64
};

// Static member definition
std::string LicenseManager::s_expiryDate;

// ─────────────────────────────────────────────────────────────────────────────
// JSON response helpers
// ─────────────────────────────────────────────────────────────────────────────

static int ParseResultCode(const std::string& json)
{
    auto pos = json.find("\"result\"");
    if (pos != std::string::npos)
    {
        pos = json.find(':', pos + 8);
        if (pos != std::string::npos)
        {
            while (pos < json.size() && (json[pos] == ':' || json[pos] == ' ')) pos++;
            if (pos < json.size() && json[pos] >= '0' && json[pos] <= '9')
                return json[pos] - '0';
        }
    }
    // Fallback: bare digit
    for (char c : json)
        if (c >= '0' && c <= '5') return c - '0';
    return -1;
}

static std::string ParseExpireDate(const std::string& json)
{
    auto pos = json.find("\"expire\"");
    if (pos == std::string::npos) return "";
    pos = json.find('"', pos + 8);
    if (pos == std::string::npos) return "";
    pos++;
    auto end = json.find('"', pos);
    if (end == std::string::npos) return "";
    std::string date = json.substr(pos, end - pos);
    if (date.size() == 10 && date[4] == '-' && date[7] == '-') return date;
    return "";
}

static int DaysUntilExpiry(const std::string& dateStr)
{
    if (dateStr.size() != 10) return INT_MAX;
    int y = 0, m = 0, d = 0;
    if (sscanf_s(dateStr.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return INT_MAX;

    struct tm tmExp = {};
    tmExp.tm_year = y - 1900;
    tmExp.tm_mon  = m - 1;
    tmExp.tm_mday = d;
    time_t tExp = mktime(&tmExp);

    time_t tNow = time(nullptr);
    struct tm tmNow = {};
    localtime_s(&tmNow, &tNow);
    tmNow.tm_hour = 0; tmNow.tm_min = 0; tmNow.tm_sec = 0;
    time_t tNowMid = mktime(&tmNow);

    if (tExp == (time_t)-1 || tNowMid == (time_t)-1) return INT_MAX;
    return (int)((tExp - tNowMid) / 86400);
}

// ─────────────────────────────────────────────────────────────────────────────
// HTTP POST helper (WinHTTP)
// ─────────────────────────────────────────────────────────────────────────────

static LicenseManager::ServerResult DoPost(const wchar_t* path,
                                            const std::string& reqBody,
                                            std::string& respBody)
{
    respBody.clear();
    HINTERNET hSession = WinHttpOpen(L"TScanPlus/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return LicenseManager::ServerResult::Unreachable;

    DWORD dwTimeout = 10000;
    WinHttpSetOption(hSession, WINHTTP_OPTION_CONNECT_TIMEOUT, &dwTimeout, sizeof(dwTimeout));
    WinHttpSetOption(hSession, WINHTTP_OPTION_RECEIVE_TIMEOUT, &dwTimeout, sizeof(dwTimeout));

    HINTERNET hConnect = WinHttpConnect(hSession, kServerHost, kServerPort, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return LicenseManager::ServerResult::Unreachable; }

    HINTERNET hReq = WinHttpOpenRequest(hConnect, L"POST", path,
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
    if (!hReq)
    {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return LicenseManager::ServerResult::Unreachable;
    }

    WinHttpAddRequestHeaders(hReq, L"Content-Type: application/json\r\n",
        (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);

    BOOL sent = WinHttpSendRequest(hReq,
        WINHTTP_NO_ADDITIONAL_HEADERS, 0,
        (LPVOID)reqBody.c_str(), (DWORD)reqBody.size(), (DWORD)reqBody.size(), 0);

    LicenseManager::ServerResult result = LicenseManager::ServerResult::Unreachable;
    if (sent && WinHttpReceiveResponse(hReq, nullptr))
    {
        DWORD dwAvail = 0;
        while (WinHttpQueryDataAvailable(hReq, &dwAvail) && dwAvail > 0)
        {
            std::vector<char> tmp(dwAvail + 1, 0);
            DWORD dwRead = 0;
            WinHttpReadData(hReq, tmp.data(), dwAvail, &dwRead);
            respBody.append(tmp.data(), dwRead);
        }
        int code = ParseResultCode(respBody);
        if      (code == 0) result = LicenseManager::ServerResult::OK;
        else if (code == 1) result = LicenseManager::ServerResult::OK;
        else if (code == 2) result = LicenseManager::ServerResult::InvalidParam; // blank field
        else if (code == 3) result = LicenseManager::ServerResult::CompanyNotFound;
        else if (code == 4) result = LicenseManager::ServerResult::MappingError;
        else if (code == 5) result = LicenseManager::ServerResult::Rejected;
    }

    WinHttpCloseHandle(hReq);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// Hardware ID helpers
// ─────────────────────────────────────────────────────────────────────────────

static std::string prvGetCpuString()
{
    int info[4] = {};
    char vendor[13] = {};
    __cpuid(info, 0);
    memcpy(vendor,     &info[1], 4);
    memcpy(vendor + 4, &info[3], 4);
    memcpy(vendor + 8, &info[2], 4);
    vendor[12] = '\0';
    __cpuid(info, 1);
    std::ostringstream ss;
    ss << vendor << std::hex << std::setw(8) << std::setfill('0') << info[0];
    return ss.str();
}

static std::string prvGetMotherboardSerial()
{
    std::string result;

    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    IWbemLocator* pLoc = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_WbemLocator, nullptr,
        CLSCTX_INPROC_SERVER, IID_IWbemLocator, (LPVOID*)&pLoc)))
    {
        IWbemServices* pSvc = nullptr;
        if (SUCCEEDED(pLoc->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), nullptr, nullptr,
            nullptr, 0, nullptr, nullptr, &pSvc)))
        {
            CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);

            IEnumWbemClassObject* pEnum = nullptr;
            if (SUCCEEDED(pSvc->ExecQuery(_bstr_t(L"WQL"),
                _bstr_t(L"SELECT SerialNumber FROM Win32_BaseBoard"),
                WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &pEnum)))
            {
                IWbemClassObject* pObj = nullptr;
                ULONG uRet = 0;
                if (pEnum->Next(WBEM_INFINITE, 1, &pObj, &uRet) == S_OK)
                {
                    VARIANT vt;
                    VariantInit(&vt);
                    if (SUCCEEDED(pObj->Get(L"SerialNumber", 0, &vt, nullptr, nullptr))
                        && vt.vt == VT_BSTR && vt.bstrVal)
                    {
                        std::wstring ws(vt.bstrVal);
                        result = std::string(ws.begin(), ws.end());
                    }
                    VariantClear(&vt);
                    pObj->Release();
                }
                pEnum->Release();
            }
            pSvc->Release();
        }
        pLoc->Release();
    }

    if (hrCo == S_OK) CoUninitialize();

    // 메인보드 시리얼이 없거나 OEM 플레이스홀더인 경우 볼륨 시리얼로 대체
    static const char* kInvalidSerials[] = {
        "", "To Be Filled By O.E.M.", "Default string", "None", "0", "N/A"
    };
    for (auto s : kInvalidSerials)
    {
        if (result == s) { result.clear(); break; }
    }
    if (result.empty())
    {
        DWORD serial = 0;
        GetVolumeInformationW(L"C:\\", nullptr, 0, &serial, nullptr, nullptr, nullptr, 0);
        std::ostringstream ss;
        ss << "VOL" << std::hex << std::setw(8) << std::setfill('0') << serial;
        result = ss.str();
    }
    return result;
}

static std::string prvGetVolumeSerial()
{
    DWORD serial = 0;
    GetVolumeInformationW(L"C:\\", nullptr, 0, &serial, nullptr, nullptr, nullptr, 0);
    std::ostringstream ss;
    ss << std::hex << std::setw(8) << std::setfill('0') << serial;
    return ss.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// SHA-256 (CryptoAPI)
// ─────────────────────────────────────────────────────────────────────────────

std::vector<uint8_t> LicenseManager::Sha256(const std::vector<uint8_t>& data)
{
    std::vector<uint8_t> result(32, 0);
    HCRYPTPROV hProv = 0;
    if (!CryptAcquireContext(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return result;
    HCRYPTHASH hHash = 0;
    if (CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash))
    {
        CryptHashData(hHash, data.data(), (DWORD)data.size(), 0);
        DWORD cb = 32;
        CryptGetHashParam(hHash, HP_HASHVAL, result.data(), &cb, 0);
        CryptDestroyHash(hHash);
    }
    CryptReleaseContext(hProv, 0);
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// Base64 (CryptoAPI)
// ─────────────────────────────────────────────────────────────────────────────

static std::string Base64Enc(const std::vector<uint8_t>& data)
{
    DWORD needed = 0;
    CryptBinaryToStringA(data.data(), (DWORD)data.size(),
        CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, nullptr, &needed);
    std::string result(needed, '\0');
    CryptBinaryToStringA(data.data(), (DWORD)data.size(),
        CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF, &result[0], &needed);
    while (!result.empty() && result.back() == '\0') result.pop_back();
    return result;
}

static std::vector<uint8_t> Base64Dec(const std::string& b64)
{
    DWORD needed = 0;
    CryptStringToBinaryA(b64.c_str(), (DWORD)b64.size(),
        CRYPT_STRING_BASE64, nullptr, &needed, nullptr, nullptr);
    std::vector<uint8_t> result(needed);
    CryptStringToBinaryA(b64.c_str(), (DWORD)b64.size(),
        CRYPT_STRING_BASE64, result.data(), &needed, nullptr, nullptr);
    result.resize(needed);
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// AES-256-CBC encrypt / decrypt (CryptoAPI)
// Key  = SHA-256(pcIdBytes)
// IV   = first 16 bytes of SHA-256(key + "TScanPlusIV")
// ─────────────────────────────────────────────────────────────────────────────

static bool prvDeriveAesKey(HCRYPTPROV hProv,
                             const std::vector<uint8_t>& keyBytes,
                             HCRYPTKEY& outKey)
{
#pragma pack(push, 1)
    struct AesBlob {
        BLOBHEADER bh;
        DWORD      cbKey;
        BYTE       key[32];
    } blob;
#pragma pack(pop)

    blob.bh.bType    = PLAINTEXTKEYBLOB;
    blob.bh.bVersion = CUR_BLOB_VERSION;
    blob.bh.reserved = 0;
    blob.bh.aiKeyAlg = CALG_AES_256;
    blob.cbKey       = 32;
    memcpy(blob.key, keyBytes.data(), 32);

    if (!CryptImportKey(hProv, reinterpret_cast<BYTE*>(&blob), sizeof(blob),
                        0, CRYPT_EXPORTABLE, &outKey))
        return false;

    DWORD mode = CRYPT_MODE_CBC;
    CryptSetKeyParam(outKey, KP_MODE, reinterpret_cast<BYTE*>(&mode), 0);

    // IV = first 16 bytes of SHA-256(key | "TScanPlusIV")
    std::vector<uint8_t> ivInput = keyBytes;
    const char salt[] = "TScanPlusIV";
    ivInput.insert(ivInput.end(), salt, salt + sizeof(salt) - 1);
    std::vector<uint8_t> iv = LicenseManager::Sha256(ivInput);
    iv.resize(16);
    CryptSetKeyParam(outKey, KP_IV, iv.data(), 0);

    return true;
}

static std::vector<uint8_t> AesEncrypt(const std::vector<uint8_t>& keyBytes,
                                        const std::string& plaintext)
{
    HCRYPTPROV hProv = 0;
    std::vector<uint8_t> result;
    if (!CryptAcquireContext(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return result;

    HCRYPTKEY hKey = 0;
    if (prvDeriveAesKey(hProv, keyBytes, hKey))
    {
        // CryptEncrypt pads in-place; needs buffer with extra room for padding
        DWORD dataLen = (DWORD)plaintext.size();
        DWORD bufLen  = dataLen + 16; // AES block = 16 bytes
        std::vector<uint8_t> buf(bufLen);
        memcpy(buf.data(), plaintext.data(), dataLen);

        if (CryptEncrypt(hKey, 0, TRUE, 0, buf.data(), &dataLen, bufLen))
        {
            buf.resize(dataLen);
            result = buf;
        }
        CryptDestroyKey(hKey);
    }
    CryptReleaseContext(hProv, 0);
    return result;
}

static std::string AesDecrypt(const std::vector<uint8_t>& keyBytes,
                               std::vector<uint8_t> ciphertext)  // by value (modified in-place)
{
    HCRYPTPROV hProv = 0;
    std::string result;
    if (!CryptAcquireContext(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return result;

    HCRYPTKEY hKey = 0;
    if (prvDeriveAesKey(hProv, keyBytes, hKey))
    {
        DWORD dataLen = (DWORD)ciphertext.size();
        if (CryptDecrypt(hKey, 0, TRUE, 0, ciphertext.data(), &dataLen))
            result.assign(reinterpret_cast<char*>(ciphertext.data()), dataLen);
        CryptDestroyKey(hKey);
    }
    CryptReleaseContext(hProv, 0);
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// PC unique ID
// ─────────────────────────────────────────────────────────────────────────────

std::wstring LicenseManager::GetPcId()
{
    std::string raw = prvGetCpuString() + "|" + prvGetMotherboardSerial();
    std::vector<uint8_t> rawBytes(raw.begin(), raw.end());
    std::vector<uint8_t> hash = Sha256(rawBytes);

    std::wostringstream ss;
    for (uint8_t b : hash)
        ss << std::hex << std::setw(2) << std::setfill(L'0') << (int)b;
    return ss.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// License file path  (.license.dat, hidden, next to exe)
// ─────────────────────────────────────────────────────────────────────────────

std::wstring LicenseManager::GetLicensePath()
{
    wchar_t exePath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring p(exePath);
    size_t slash = p.rfind(L'\\');
    if (slash != std::wstring::npos) p = p.substr(0, slash + 1);
    return p + L".license.dat";
}

// ─────────────────────────────────────────────────────────────────────────────
// Read license file
//   Decrypts with current PC's key, verifies magic + PC ID match
// ─────────────────────────────────────────────────────────────────────────────

bool LicenseManager::ReadLicenseFile(Result& outStatus)
{
    std::wstring path = GetLicensePath();
    std::ifstream f(path, std::ios::binary);
    if (!f.is_open()) return false;

    std::string b64((std::istreambuf_iterator<char>(f)),
                     std::istreambuf_iterator<char>());
    if (b64.empty()) return false;

    std::wstring pcId     = GetPcId();
    std::string  pcIdUtf8(pcId.begin(), pcId.end());

    std::vector<uint8_t> keyMaterial(pcIdUtf8.begin(), pcIdUtf8.end());
    keyMaterial.insert(keyMaterial.end(), kVendorSecret, kVendorSecret + sizeof(kVendorSecret));
    keyMaterial.insert(keyMaterial.end(), kCompanyId, kCompanyId + strlen(kCompanyId));
    std::vector<uint8_t> keyBytes = Sha256(keyMaterial);

    std::vector<uint8_t> cipher = Base64Dec(b64);
    if (cipher.empty()) return false;

    std::string plain = AesDecrypt(keyBytes, cipher);

    // Expected: "TSCAN|<pcId>|<companyId>|<YYYY-MM-DD>"
    std::string prefix = "TSCAN|" + pcIdUtf8 + "|" + kCompanyId + "|";
    if (plain.size() <= prefix.size() || plain.substr(0, prefix.size()) != prefix)
        return false;

    std::string expiry = plain.substr(prefix.size());
    s_expiryDate = expiry;

    int days = DaysUntilExpiry(expiry);
    if      (days < 0)   outStatus = Result::Expired;
    else if (days <= 30) outStatus = Result::ExpiringSoon;
    else                 outStatus = Result::OK;

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Write license file
//   Encrypts "TSCAN|<pcId>" with PC-derived AES key, saves as base64
// ─────────────────────────────────────────────────────────────────────────────

void LicenseManager::WriteLicenseFile(const std::string& expiryDate)
{
    std::wstring pcId     = GetPcId();
    std::string  pcIdUtf8(pcId.begin(), pcId.end());

    std::vector<uint8_t> keyMaterial(pcIdUtf8.begin(), pcIdUtf8.end());
    keyMaterial.insert(keyMaterial.end(), kVendorSecret, kVendorSecret + sizeof(kVendorSecret));
    keyMaterial.insert(keyMaterial.end(), kCompanyId, kCompanyId + strlen(kCompanyId));
    std::vector<uint8_t> keyBytes = Sha256(keyMaterial);

    std::string plaintext = "TSCAN|" + pcIdUtf8 + "|" + kCompanyId + "|" + expiryDate;
    std::vector<uint8_t> cipher = AesEncrypt(keyBytes, plaintext);
    if (cipher.empty()) return;

    std::wstring path = GetLicensePath();
    std::ofstream f(path, std::ios::binary);
    if (!f.is_open()) return;
    f << Base64Enc(cipher);
    f.close();

    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_HIDDEN);
}

// ─────────────────────────────────────────────────────────────────────────────
// Server: register / renew license (WinHTTP)
//   POST body: {"company_id":"TSMART","pc_id":"<hex>"}
//   Response: {"result":1,"expire":"YYYY-MM-DD"}
// ─────────────────────────────────────────────────────────────────────────────

static std::string WstrToUtf8(const std::wstring& ws)
{
    if (ws.empty()) return {};
    int sz = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(sz - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &s[0], sz, nullptr, nullptr);
    return s;
}

static std::string BuildCheckBody()
{
    std::string pcId = WstrToUtf8(LicenseManager::GetPcId());
    std::string body = "{\"company_id\":\"";
    body += kCompanyId;
    body += "\",\"license_id\":\"";
    body += pcId;
    body += "\"}";
    return body;
}

static std::string BuildRenewBody(const std::string& newExpiry)
{
    std::string pcId = WstrToUtf8(LicenseManager::GetPcId());
    std::string body = "{\"company_id\":\"";
    body += kCompanyId;
    body += "\",\"license_id\":\"";
    body += pcId;
    body += "\",\"date\":\"";
    body += newExpiry;
    body += "\"}";
    return body;
}

// 기존 만료일의 월/일을 유지하면서 만료 년도 기준 +1년씩 올려 미래 날짜 계산
static std::string CalcAnniversaryExpiry(const std::string& currentExpiry)
{
    if (currentExpiry.size() != 10) return "";
    int expiryYear = std::stoi(currentExpiry.substr(0, 4));
    std::string mmdd = currentExpiry.substr(4); // "-MM-DD"

    std::string candidate = std::to_string(expiryYear + 1) + mmdd;
    while (DaysUntilExpiry(candidate) <= 0)
        candidate = std::to_string(++expiryYear + 1) + mmdd;

    return candidate;
}

LicenseManager::ServerResult LicenseManager::RegisterWithServer(std::string& outExpiry)
{
    std::string respBody;
    ServerResult sr = DoPost(kServerPath, BuildCheckBody(), respBody);
    if (sr == ServerResult::OK)
        outExpiry = ParseExpireDate(respBody);
    return sr;
}

LicenseManager::ServerResult LicenseManager::RenewWithServer(std::string& outExpiry)
{
    std::string newExpiry = CalcAnniversaryExpiry(s_expiryDate);
    std::string respBody;
    ServerResult sr = DoPost(kServerRenewPath, BuildRenewBody(newExpiry), respBody);
    if (sr == ServerResult::OK)
        outExpiry = ParseExpireDate(respBody);
    return sr;
}

// ─────────────────────────────────────────────────────────────────────────────
// Main entry point
// ─────────────────────────────────────────────────────────────────────────────

LicenseManager::Result LicenseManager::CheckLicense()
{
    Result fileStatus;
    if (ReadLicenseFile(fileStatus))
        return fileStatus;

    // 파일이 존재하지만 읽기 실패 → 다른 PC 파일이거나 손상됨, 서버 등록 금지
    if (GetFileAttributesW(GetLicensePath().c_str()) != INVALID_FILE_ATTRIBUTES)
        return Result::InvalidLicense;

    std::string expiry;
    ServerResult sr = RegisterWithServer(expiry);
    if (sr == ServerResult::Rejected)        return Result::LimitExceeded;
    if (sr == ServerResult::CompanyNotFound) return Result::CompanyNotFound;
    if (sr == ServerResult::MappingError)    return Result::MappingError;
    if (sr == ServerResult::Unreachable)     return Result::ServerUnreachable;

    s_expiryDate = expiry;
    WriteLicenseFile(expiry);
    return Result::OK;
}

LicenseManager::Result LicenseManager::RenewLicense()
{
    std::string newExpiry;
    ServerResult sr = RenewWithServer(newExpiry);
    if (sr != ServerResult::OK) return Result::ServerUnreachable;

    s_expiryDate = newExpiry;
    WriteLicenseFile(newExpiry);
    return Result::OK;
}

std::string LicenseManager::GetExpiryDateStr()
{
    return s_expiryDate;
}
