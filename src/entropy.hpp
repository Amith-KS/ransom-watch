#pragma once
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

inline double ComputeBlockEntropy(const uint8_t* data, size_t len) {
    if (len < 64) return -1.0;
    std::array<size_t, 256> freq{};
    for (size_t i = 0; i < len; ++i) {
        ++freq[data[i]];
    }
    double entropy = 0.0;
    const double total = static_cast<double>(len);
    for (size_t count : freq) {
        if (count == 0) continue;
        double p = static_cast<double>(count) / total;
        entropy -= p * std::log2(p);
    }
    return entropy;
}

// Samples start, middle, and end blocks (up to 4 KB each) to catch intermittent encryption.
inline double ComputeFileEntropy(const std::wstring& path, size_t blockBytes = 4096) {
    HANDLE h = CreateFileW(
        path.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (h == INVALID_HANDLE_VALUE) return -1.0;

    LARGE_INTEGER fileSize{};
    if (!GetFileSizeEx(h, &fileSize) || fileSize.QuadPart < 64) {
        CloseHandle(h);
        return -1.0;
    }

    const uint64_t size = static_cast<uint64_t>(fileSize.QuadPart);
    std::vector<uint64_t> offsets;
    if (size <= blockBytes * 3) {
        offsets.push_back(0);
    } else {
        offsets.push_back(0);
        offsets.push_back((size / 2) - (blockBytes / 2));
        offsets.push_back(size - blockBytes);
    }

    const size_t readCap = (size <= blockBytes * 3) ? static_cast<size_t>(size) : blockBytes;
    std::vector<uint8_t> buffer(readCap);
    double maxEntropy = -1.0;

    for (uint64_t off : offsets) {
        LARGE_INTEGER pos{};
        pos.QuadPart = static_cast<LONGLONG>(off);
        if (!SetFilePointerEx(h, pos, nullptr, FILE_BEGIN)) continue;

        DWORD bytesRead = 0;
        if (ReadFile(h, buffer.data(), static_cast<DWORD>(readCap), &bytesRead, nullptr) &&
            bytesRead >= 64) {
            double hBlock = ComputeBlockEntropy(buffer.data(), bytesRead);
            maxEntropy = std::max(maxEntropy, hBlock);
        }
    }

    CloseHandle(h);
    return maxEntropy;
}