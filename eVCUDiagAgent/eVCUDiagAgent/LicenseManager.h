#pragma once
#include <string>
#include <vector>
#include <cstdint>

class LicenseManager
{
public:
    enum class Result {
        OK,
        ExpiringSoon,       // valid but <= 30 days remaining
        Expired,            // past expiry date
        LimitExceeded,      // server: code 5 (quota exceeded)
        CompanyNotFound,    // server: code 3 (company_id unknown)
        MappingError,       // server: code 4 (license_id registered under different company)
        ServerUnreachable,
        InvalidLicense,     // file exists but PC ID mismatch or corrupted
    };

    enum class ServerResult { OK, Rejected, CompanyNotFound, MappingError, Unreachable, InvalidParam };

    static Result       CheckLicense();
    static Result       RenewLicense();
    static std::string  GetExpiryDateStr();
    static std::wstring GetPcId();
    static std::vector<uint8_t> Sha256(const std::vector<uint8_t>& data);

private:
    static std::string s_expiryDate;

    static std::wstring GetLicensePath();
    static bool         ReadLicenseFile(Result& outStatus);
    static void         WriteLicenseFile(const std::string& expiryDate);
    static ServerResult RegisterWithServer(std::string& outExpiry);
    static ServerResult RenewWithServer(std::string& outExpiry);
};
