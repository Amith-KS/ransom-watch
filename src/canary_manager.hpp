#pragma once
#include "path_utils.hpp"
#include <windows.h>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

/// Deploys and tracks exact-path decoy files with baseline content hashes.
class CanaryManager {
public:
    CanaryManager() = default;
    ~CanaryManager() { Cleanup(); }

    CanaryManager(const CanaryManager&) = delete;
    CanaryManager& operator=(const CanaryManager&) = delete;

    void Deploy(const std::vector<std::wstring>& dirs) {
        const std::string payload = BuildCanaryPayload();
        const uint64_t expectedHash = Fnv1a64(
            reinterpret_cast<const uint8_t*>(payload.data()), payload.size());
        const uint64_t expectedSize = static_cast<uint64_t>(payload.size());

        std::error_code ec;
        for (const auto& dir : dirs) {
            if (dir.empty()) continue;
            std::filesystem::create_directories(dir, ec);
            for (const wchar_t* fname : kCanaryNames) {
                std::filesystem::path full = std::filesystem::path(dir) / fname;
                std::ofstream out(full, std::ios::binary | std::ios::trunc);
                if (!out.is_open()) continue;
                out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
                out.close();

                std::wstring canon = std::filesystem::weakly_canonical(full, ec).wstring();
                if (canon.empty()) canon = full.wstring();
                std::wstring lower = PathMapper::ToLower(canon);
                deployed_[lower] = Baseline{canon, expectedHash, expectedSize};
            }
        }
    }

    bool IsManagedPath(const std::wstring& lowerPath) const {
        return FindEntry(lowerPath) != deployed_.end();
    }

    /// Returns true if a managed canary's content hash or size no longer matches baseline.
    bool IsTampered(const std::wstring& lowerPath) const {
        auto it = FindEntry(lowerPath);
        if (it == deployed_.end()) return false;
        uint64_t actualHash = 0;
        uint64_t actualSize = 0;
        if (!HashFile(it->second.nativePath, actualHash, actualSize)) {
            return true;  // Deleted, locked exclusively, or inaccessible
        }
        return actualSize != it->second.size || actualHash != it->second.hash;
    }

    size_t Count() const noexcept { return deployed_.size(); }

    void Cleanup() {
        std::error_code ec;
        for (const auto& [_, info] : deployed_) {
            std::filesystem::remove(info.nativePath, ec);
        }
        deployed_.clear();
    }

private:
    static constexpr const wchar_t* kCanaryNames[2] = {
        L".00_rw_canary.txt",
        L"zz_rw_canary.txt"
    };

    struct Baseline {
        std::wstring nativePath;
        uint64_t hash = 0;
        uint64_t size = 0;
    };

    std::unordered_map<std::wstring, Baseline>::const_iterator FindEntry(const std::wstring& lowerPath) const {
        if (deployed_.empty()) return deployed_.end();
        auto it = deployed_.find(lowerPath);
        if (it != deployed_.end()) return it;

        // Only canonicalize (e.g. 8.3 short paths like RUNNER~1) when the filename matches a decoy.
        bool nameMatches = false;
        for (const wchar_t* name : kCanaryNames) {
            std::wstring suffix = std::wstring(L"\\") + name;
            if (lowerPath.size() >= suffix.size() &&
                lowerPath.compare(lowerPath.size() - suffix.size(), suffix.size(), suffix) == 0) {
                nameMatches = true;
                break;
            }
        }
        if (!nameMatches) return deployed_.end();

        std::error_code ec;
        std::wstring canon = std::filesystem::weakly_canonical(lowerPath, ec).wstring();
        if (canon.empty()) return deployed_.end();
        return deployed_.find(PathMapper::ToLower(canon));
    }

    static std::string BuildCanaryPayload() {
        std::string s;
        for (int i = 0; i < 64; ++i) {
            s += "Quarter ledger verification record id=" + std::to_string(i) +
                 " status=archived integrity=protected.\n";
        }
        return s;
    }

    static uint64_t Fnv1a64(const uint8_t* data, size_t len, uint64_t seed = 14695981039346656037ULL) {
        uint64_t h = seed;
        for (size_t i = 0; i < len; ++i) {
            h ^= data[i];
            h *= 1099511628211ULL;
        }
        return h;
    }

    static bool HashFile(const std::wstring& path, uint64_t& outHash, uint64_t& outSize) {
        HANDLE h = CreateFileW(
            path.c_str(),
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );
        if (h == INVALID_HANDLE_VALUE) return false;

        LARGE_INTEGER sz{};
        if (!GetFileSizeEx(h, &sz) || sz.QuadPart < 0) {
            CloseHandle(h);
            return false;
        }
        outSize = static_cast<uint64_t>(sz.QuadPart);

        uint64_t hash = 14695981039346656037ULL;
        uint8_t buf[4096];
        DWORD bytesRead = 0;
        while (ReadFile(h, buf, sizeof(buf), &bytesRead, nullptr) && bytesRead > 0) {
            hash = Fnv1a64(buf, bytesRead, hash);
        }
        CloseHandle(h);
        outHash = hash;
        return true;
    }

    std::unordered_map<std::wstring, Baseline> deployed_;
};
