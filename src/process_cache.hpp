#pragma once
// Step 1: faster ETW delivery + remember every process when it starts.
#include <windows.h>
#include <winternl.h>
#include <evntrace.h>
#include <evntcons.h>
#include <tdh.h>

#include <atomic>
#include <chrono>
#include <cwctype>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace rw {

// ---------- 1. Force ETW to hand over partly filled buffers ----------
class TraceFlusher {
public:
    void Start(TRACEHANDLE session, DWORD intervalMs = 50) {
        Stop();
        running_ = true;
        worker_ = std::thread([this, session, intervalMs] {
            while (running_) {
                // ETW overwrites this struct, so build a fresh one each time.
                std::vector<BYTE> buf(sizeof(EVENT_TRACE_PROPERTIES) + 2048, 0);
                auto* p = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.data());
                p->Wnode.BufferSize = static_cast<ULONG>(buf.size());
                p->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
                p->LogFileNameOffset = sizeof(EVENT_TRACE_PROPERTIES) + 1024;
                ControlTraceW(session, nullptr, p, EVENT_TRACE_CONTROL_FLUSH);
                std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
            }
        });
    }
    void Stop() {   // call BEFORE stopping the trace session
        running_ = false;
        if (worker_.joinable()) worker_.join();
    }
    ~TraceFlusher() { Stop(); }

private:
    std::atomic<bool> running_{false};
    std::thread worker_;
};

// ---------- 2. Process cache ----------
struct ProcessInfo {
    DWORD pid = 0;
    DWORD parentPid = 0;
    std::wstring image;        // NT path, e.g. \Device\HarddiskVolume3\...
    std::wstring commandLine;  // may be empty if the process exited first
};

// The Kernel-Process start event has no command line, so ask the process.
inline std::wstring QueryCommandLine(DWORD pid) {
    using Fn = LONG(NTAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
    static const auto query = reinterpret_cast<Fn>(GetProcAddress(
        GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationProcess"));
    if (!query) return {};
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return {};
    std::vector<BYTE> buf(sizeof(UNICODE_STRING) + 65536);
    ULONG len = 0;
    std::wstring result;
    if (query(h, 60 /* ProcessCommandLineInformation */, buf.data(),
              static_cast<ULONG>(buf.size()), &len) >= 0) {
        auto* s = reinterpret_cast<UNICODE_STRING*>(buf.data());
        if (s->Buffer) result.assign(s->Buffer, s->Length / sizeof(wchar_t));
    }
    CloseHandle(h);
    return result;
}

inline bool GetProp(PEVENT_RECORD ev, const wchar_t* name, std::vector<BYTE>& out) {
    PROPERTY_DATA_DESCRIPTOR d{};
    d.PropertyName = reinterpret_cast<ULONGLONG>(name);
    d.ArrayIndex = ULONG_MAX;
    ULONG size = 0;
    if (TdhGetPropertySize(ev, 0, nullptr, 1, &d, &size) != ERROR_SUCCESS || !size)
        return false;
    out.resize(size);
    return TdhGetProperty(ev, 0, nullptr, 1, &d, size, out.data()) == ERROR_SUCCESS;
}

class ProcessCache {
public:
    // Call for Microsoft-Windows-Kernel-Process events with Id == 1.
    bool OnProcessStart(PEVENT_RECORD ev, ProcessInfo& out) {
        std::vector<BYTE> b;
        ProcessInfo info;
        if (!GetProp(ev, L"ProcessID", b) || b.size() < sizeof(DWORD)) return false;
        info.pid = *reinterpret_cast<DWORD*>(b.data());
        if (GetProp(ev, L"ParentProcessID", b) && b.size() >= sizeof(DWORD))
            info.parentPid = *reinterpret_cast<DWORD*>(b.data());
        if (GetProp(ev, L"ImageName", b))
            info.image.assign(reinterpret_cast<wchar_t*>(b.data()),
                              wcsnlen(reinterpret_cast<wchar_t*>(b.data()),
                                      b.size() / sizeof(wchar_t)));
        info.commandLine = QueryCommandLine(info.pid);
        out = info;
        std::lock_guard<std::mutex> lock(m_);
        map_[info.pid] = std::move(info);  // overwrites a reused PID
        return true;
    }

    // Prune exited processes so the cache does not grow unboundedly.
    void OnProcessStop(DWORD pid) {
        std::lock_guard<std::mutex> lock(m_);
        map_.erase(pid);
    }

    bool Find(DWORD pid, ProcessInfo& out) const {
        std::lock_guard<std::mutex> lock(m_);
        auto it = map_.find(pid);
        if (it == map_.end()) return false;
        out = it->second;
        return true;
    }

private:
    mutable std::mutex m_;
    std::unordered_map<DWORD, ProcessInfo> map_;
};

// ---------- 3. Shadow-copy / backup tampering tripwire ----------
inline bool IsBackupTampering(std::wstring c) {
    for (auto& ch : c) ch = static_cast<wchar_t>(std::towlower(ch));
    auto has = [&](const wchar_t* s) { return c.find(s) != std::wstring::npos; };
    return (has(L"vssadmin") && ((has(L"delete") && has(L"shadows")) ||
                                 (has(L"resize") && has(L"shadowstorage")))) ||
           (has(L"wmic") && has(L"shadowcopy") && has(L"delete")) ||
           (has(L"wbadmin") && has(L"delete")) ||
           (has(L"bcdedit") && ((has(L"recoveryenabled") && has(L"no")) ||
                                (has(L"bootstatuspolicy") && has(L"ignoreallfailures")))) ||
           (has(L"diskshadow") && (has(L"delete") || has(L"/s") || has(L"-s"))) ||
           (has(L"win32_shadowcopy") && (has(L"delete") ||
                                         has(L"remove-ciminstance") ||
                                         has(L"remove-wmiobject")));
}

}  // namespace rw
