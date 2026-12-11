#pragma once
#include <windows.h>
#include <winternl.h>
#include <wintrust.h>
#include <softpub.h>
#include <algorithm>
#include <chrono>
#include <cwctype>
#include <string>
#include <unordered_map>
#include <vector>

class PathMapper {
public:
    PathMapper() {
        Refresh();
    }

    void Refresh() {
        deviceToDrive_.clear();
        wchar_t drive[3] = L"A:";
        wchar_t target[MAX_PATH] = {};
        for (wchar_t c = L'A'; c <= L'Z'; ++c) {
            drive[0] = c;
            if (QueryDosDeviceW(drive, target, MAX_PATH) > 0) {
                deviceToDrive_[ToLower(target)] = std::wstring(drive);
            }
        }
        lastRefresh_ = std::chrono::steady_clock::now();
    }

    std::wstring NtToWin32(const std::wstring& ntPath) {
        if (ntPath.empty()) return {};
        std::wstring lower = ToLower(ntPath);
        auto match = [&]() -> std::wstring {
            for (const auto& [dev, drv] : deviceToDrive_) {
                if (lower.size() >= dev.size() &&
                    lower.compare(0, dev.size(), dev) == 0 &&
                    (lower.size() == dev.size() || lower[dev.size()] == L'\\')) {
                    return drv + ntPath.substr(dev.size());
                }
            }
            return {};
        };

        if (std::wstring resolved = match(); !resolved.empty()) {
            return resolved;
        }

        // Refresh drive mappings at most once every 5s when an unmapped \Device\ path appears.
        if (lower.rfind(L"\\device\\", 0) == 0) {
            auto now = std::chrono::steady_clock::now();
            if ((now - lastRefresh_) >= std::chrono::seconds(5)) {
                Refresh();
                if (std::wstring resolved = match(); !resolved.empty()) {
                    return resolved;
                }
            }
        }
        return ntPath;
    }

    static std::wstring ToLower(std::wstring s) {
        std::transform(s.begin(), s.end(), s.begin(), [](wchar_t ch) {
            return static_cast<wchar_t>(std::towlower(ch));
        });
        return s;
    }

    static std::wstring DirectoryOf(const std::wstring& path) {
        size_t pos = path.find_last_of(L"\\/");
        return (pos == std::wstring::npos) ? L"" : path.substr(0, pos);
    }

    static std::wstring ExtensionOf(const std::wstring& path) {
        size_t slash = path.find_last_of(L"\\/");
        size_t dot = path.find_last_of(L'.');
        if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) {
            return L"";
        }
        return ToLower(path.substr(dot));
    }

    static std::string WideToUtf8(const std::wstring& ws) {
        if (ws.empty()) return {};
        int needed = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
        if (needed <= 0) return {};
        std::string out(static_cast<size_t>(needed), '\0');
        WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), out.data(), needed, nullptr, nullptr);
        return out;
    }

    static std::wstring QueryProcessImagePath(uint32_t pid) {
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!h) return {};
        wchar_t buf[MAX_PATH * 2] = {};
        DWORD len = static_cast<DWORD>(std::size(buf));
        std::wstring result;
        if (QueryFullProcessImageNameW(h, 0, buf, &len)) {
            result.assign(buf, len);
        }
        CloseHandle(h);
        return result;
    }

    static std::wstring QueryProcessName(uint32_t pid) {
        std::wstring full = QueryProcessImagePath(pid);
        if (full.empty()) return L"<unknown>";
        size_t slash = full.find_last_of(L"\\/");
        return (slash != std::wstring::npos) ? full.substr(slash + 1) : full;
    }

    static uint32_t QueryParentPid(uint32_t pid) {
        using Fn = LONG(NTAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
        static const auto query = reinterpret_cast<Fn>(GetProcAddress(
            GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationProcess"));
        if (!query) return 0;

        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!h) return 0;
        PROCESS_BASIC_INFORMATION pbi{};
        ULONG retLen = 0;
        uint32_t parent = 0;
        if (query(h, 0 /* ProcessBasicInformation */, &pbi, sizeof(pbi), &retLen) >= 0) {
            parent = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pbi.Reserved3));  // InheritedFromUniqueProcessId
        }
        CloseHandle(h);
        return parent;
    }

    static bool IsAuthenticodeSigned(const std::wstring& path) {
        if (path.empty()) return false;
        WINTRUST_FILE_INFO fileInfo{};
        fileInfo.cbStruct = sizeof(fileInfo);
        fileInfo.pcwszFilePath = path.c_str();

        GUID policyGuid = WINTRUST_ACTION_GENERIC_VERIFY_V2;
        WINTRUST_DATA wt{};
        wt.cbStruct = sizeof(wt);
        wt.dwUIChoice = WTD_UI_NONE;
        wt.fdwRevocationChecks = WTD_REVOKE_NONE;
        wt.dwUnionChoice = WTD_CHOICE_FILE;
        wt.pFile = &fileInfo;
        wt.dwStateAction = WTD_STATEACTION_VERIFY;
        wt.dwProvFlags = WTD_REVOCATION_CHECK_NONE | WTD_CACHE_ONLY_URL_RETRIEVAL;

        LONG status = WinVerifyTrust(nullptr, &policyGuid, &wt);
        wt.dwStateAction = WTD_STATEACTION_CLOSE;
        WinVerifyTrust(nullptr, &policyGuid, &wt);
        return status == ERROR_SUCCESS;
    }

private:
    std::unordered_map<std::wstring, std::wstring> deviceToDrive_;
    std::chrono::steady_clock::time_point lastRefresh_{};
};