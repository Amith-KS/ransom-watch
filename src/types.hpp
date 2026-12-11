#pragma once
#include <windows.h>
#include <chrono>
#include <cstdint>
#include <string>

inline constexpr GUID kKernelFileGuid = {
    0xedd08927, 0x9cc4, 0x4e65, {0xb9, 0x70, 0xc2, 0x56, 0x0f, 0xb5, 0xc2, 0x89}
};

inline constexpr GUID kKernelProcessGuid = {
    0x22fb2cd6, 0x0e7b, 0x422b, {0xa0, 0xc7, 0x2f, 0xad, 0x1f, 0xd0, 0xe7, 0x16}
};

inline constexpr ULONGLONG kKernelFileKeywords =
    0x10ULL | 0x40ULL | 0x80ULL | 0x200ULL | 0x400ULL | 0x800ULL | 0x1000ULL;

inline constexpr ULONGLONG kKernelProcessKeywords = 0x10ULL;

enum class FileAction : uint8_t {
    Create,
    Write,
    Rename,
    Delete,
    ProcessStop,
    ProcessStart
};

struct TelemetryEvent {
    uint32_t pid = 0;
    FileAction action = FileAction::Write;
    std::wstring path;
    std::chrono::steady_clock::time_point timestamp;
    uint32_t parentPid = 0;      // ProcessStart only
    std::wstring commandLine;    // ProcessStart only
};