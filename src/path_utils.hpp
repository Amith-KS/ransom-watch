#pragma once
#include <windows.h>
#include <algorithm>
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
    }

    std::wstring NtToWin32(const std::wstring& ntPath) const {
        if (ntPath.empty()) return {};
        std::wstring lower = ToLower(ntPath);
        for (const auto& [dev, drv] : deviceToDrive_) {
            if (lower.size() >= dev.size() &&
                lower.compare(0, dev.size(), dev) == 0 &&
                (lower.size() == dev.size() || lower[dev.size()] == L'\\')) {
                return drv + ntPath.substr(dev.size());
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

    static std::wstring QueryProcessName(uint32_t pid) {
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!h) return L"<unknown>";
        wchar_t buf[MAX_PATH * 2] = {};
        DWORD len = static_cast<DWORD>(std::size(buf));
        std::wstring result = L"<unknown>";
        if (QueryFullProcessImageNameW(h, 0, buf, &len)) {
            result.assign(buf, len);
            size_t slash = result.find_last_of(L"\\/");
            if (slash != std::wstring::npos) {
                result = result.substr(slash + 1);
            }
        }
        CloseHandle(h);
        return result;
    }

private:
    std::unordered_map<std::wstring, std::wstring> deviceToDrive_;
};