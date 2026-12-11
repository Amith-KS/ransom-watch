#pragma once
#include "lru_cache.hpp"
#include "path_utils.hpp"
#include "process_cache.hpp"
#include "types.hpp"
#include <evntrace.h>
#include <evntcons.h>
#include <tdh.h>
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <iostream>
#include <mutex>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

class EtwCollector {
public:
    explicit EtwCollector(std::wstring sessionName)
        : sessionName_(std::move(sessionName)), selfPid_(GetCurrentProcessId()) {}

    ~EtwCollector() {
        Stop();
    }

    bool Start() {
        StopSessionByName();

        auto propsBuf = BuildPropertiesBuffer();
        auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(propsBuf.data());

        ULONG status = StartTraceW(&sessionHandle_, sessionName_.c_str(), props);
        if (status != ERROR_SUCCESS) {
            std::cerr << "StartTraceW failed: " << status << " (run as Administrator)\n";
            return false;
        }

        status = EnableTraceEx2(
            sessionHandle_,
            &kKernelFileGuid,
            EVENT_CONTROL_CODE_ENABLE_PROVIDER,
            TRACE_LEVEL_INFORMATION,
            kKernelFileKeywords,
            0,
            0,
            nullptr
        );
        if (status != ERROR_SUCCESS) {
            std::cerr << "EnableTraceEx2 (Kernel-File) failed: " << status << "\n";
            Stop();
            return false;
        }

        status = EnableTraceEx2(
            sessionHandle_,
            &kKernelProcessGuid,
            EVENT_CONTROL_CODE_ENABLE_PROVIDER,
            TRACE_LEVEL_INFORMATION,
            kKernelProcessKeywords,
            0,
            0,
            nullptr
        );
        if (status != ERROR_SUCCESS) {
            std::cerr << "EnableTraceEx2 (Kernel-Process) failed: " << status << "\n";
            Stop();
            return false;
        }

        EVENT_TRACE_LOGFILEW log{};
        log.LoggerName = const_cast<LPWSTR>(sessionName_.c_str());
        log.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
        log.EventRecordCallback = &EtwCollector::StaticEventCallback;
        log.Context = this;

        traceHandle_ = OpenTraceW(&log);
        if (traceHandle_ == INVALID_PROCESSTRACE_HANDLE) {
            std::cerr << "OpenTraceW failed: " << GetLastError() << "\n";
            Stop();
            return false;
        }

        running_.store(true);
        flusher_.Start(sessionHandle_);
        return true;
    }

    void RunTraceLoop() {
        if (traceHandle_ != INVALID_PROCESSTRACE_HANDLE) {
            ProcessTrace(&traceHandle_, 1, nullptr, nullptr);
        }
    }

    void Stop() {
        flusher_.Stop();
        bool expected = true;
        if (running_.compare_exchange_strong(expected, false)) {
            PrintSessionStats();
            if (traceHandle_ != INVALID_PROCESSTRACE_HANDLE) {
                CloseTrace(traceHandle_);
                traceHandle_ = INVALID_PROCESSTRACE_HANDLE;
            }
            StopSessionByName();
            sessionHandle_ = 0;
            cv_.notify_all();
        }
    }

    bool PopEvent(TelemetryEvent& out) {
        std::unique_lock<std::mutex> lock(queueMtx_);
        cv_.wait(lock, [&] { return !queue_.empty() || !running_.load(); });
        if (queue_.empty()) return false;
        out = std::move(queue_.front());
        queue_.pop();
        return true;
    }

private:
    std::vector<uint8_t> BuildPropertiesBuffer() const {
        size_t nameBytes = (sessionName_.size() + 1) * sizeof(wchar_t);
        size_t total = sizeof(EVENT_TRACE_PROPERTIES) + nameBytes;
        std::vector<uint8_t> buf(total, 0);
        auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.data());
        props->Wnode.BufferSize = static_cast<ULONG>(total);
        props->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
        props->Wnode.ClientContext = 1;
        props->BufferSize = 64;
        props->MinimumBuffers = 8;
        props->MaximumBuffers = 64;
        props->FlushTimer = 1;
        props->LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
        props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
        std::memcpy(buf.data() + sizeof(EVENT_TRACE_PROPERTIES), sessionName_.c_str(), nameBytes);
        return buf;
    }

    void PrintSessionStats() const {
        if (sessionHandle_ == 0) return;
        auto buf = BuildPropertiesBuffer();
        auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.data());
        if (ControlTraceW(sessionHandle_, nullptr, props, EVENT_TRACE_CONTROL_QUERY) == ERROR_SUCCESS) {
            std::cout << "[ransom_watch] ETW stats: events_lost=" << props->EventsLost
                      << ", rt_buffers_lost=" << props->RealTimeBuffersLost
                      << ", queue_dropped=" << droppedQueueEvents_.load() << "\n";
        }
    }

    void StopSessionByName() {
        auto buf = BuildPropertiesBuffer();
        auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(buf.data());
        ControlTraceW(0, sessionName_.c_str(), props, EVENT_TRACE_CONTROL_STOP);
    }

    static void WINAPI StaticEventCallback(PEVENT_RECORD record) {
        if (!record || !record->UserContext) return;
        static_cast<EtwCollector*>(record->UserContext)->HandleEvent(record);
    }

    static bool ReadUint64Prop(PEVENT_RECORD record, const wchar_t* name, uint64_t& value) {
        PROPERTY_DATA_DESCRIPTOR desc{};
        desc.PropertyName = reinterpret_cast<ULONGLONG>(name);
        desc.ArrayIndex = ULONG_MAX;
        ULONG size = 0;
        if (TdhGetPropertySize(record, 0, nullptr, 1, &desc, &size) != ERROR_SUCCESS || size == 0) {
            return false;
        }
        if (size == sizeof(uint64_t)) {
            return TdhGetProperty(record, 0, nullptr, 1, &desc, size, reinterpret_cast<PBYTE>(&value)) == ERROR_SUCCESS;
        }
        if (size == sizeof(uint32_t)) {
            uint32_t v32 = 0;
            if (TdhGetProperty(record, 0, nullptr, 1, &desc, size, reinterpret_cast<PBYTE>(&v32)) == ERROR_SUCCESS) {
                value = v32;
                return true;
            }
        }
        return false;
    }

    static std::wstring ReadStringProp(PEVENT_RECORD record, const wchar_t* name) {
        std::vector<BYTE> raw;
        if (!rw::GetProp(record, name, raw) || raw.size() < sizeof(wchar_t)) {
            return {};
        }
        size_t wlen = raw.size() / sizeof(wchar_t);
        std::wstring result(reinterpret_cast<const wchar_t*>(raw.data()), wlen);
        while (!result.empty() && result.back() == L'\0') {
            result.pop_back();
        }
        return result;
    }

    void CachePath(uint64_t fileObj, uint64_t fileKey, const std::wstring& winPath) {
        if (winPath.empty()) return;
        if (fileObj != 0) fileObjMap_.Put(fileObj, winPath);
        if (fileKey != 0) fileKeyMap_.Put(fileKey, winPath);
    }

    std::wstring LookupPath(uint64_t fileObj, uint64_t fileKey) {
        std::wstring out;
        if (fileObj != 0 && fileObjMap_.Get(fileObj, out)) {
            return out;
        }
        if (fileKey != 0 && fileKeyMap_.Get(fileKey, out)) {
            return out;
        }
        return {};
    }

    void Enqueue(TelemetryEvent&& ev) {
        {
            std::lock_guard<std::mutex> lock(queueMtx_);
            if (queue_.size() < 65536) {
                queue_.push(std::move(ev));
            } else {
                droppedQueueEvents_.fetch_add(1, std::memory_order_relaxed);
            }
        }
        cv_.notify_one();
    }

    void HandleEvent(PEVENT_RECORD record) {
        const GUID& prov = record->EventHeader.ProviderId;
        USHORT id = record->EventHeader.EventDescriptor.Id;

        if (IsEqualGUID(prov, kKernelProcessGuid)) {
            if (id == 1) {
                rw::ProcessInfo info;
                if (processes_.OnProcessStart(record, info) && info.pid != selfPid_) {
                    TelemetryEvent ev{};
                    ev.pid = info.pid;
                    ev.action = FileAction::ProcessStart;
                    ev.path = mapper_.NtToWin32(info.image);
                    ev.timestamp = std::chrono::steady_clock::now();
                    ev.parentPid = info.parentPid;
                    ev.commandLine = info.commandLine;
                    Enqueue(std::move(ev));
                }
            }
            if (id == 2) {
                uint64_t stoppedPid = 0;
                if (ReadUint64Prop(record, L"ProcessID", stoppedPid) && stoppedPid != selfPid_) {
                    processes_.OnProcessStop(static_cast<DWORD>(stoppedPid));
                    TelemetryEvent ev{};
                    ev.pid = static_cast<uint32_t>(stoppedPid);
                    ev.action = FileAction::ProcessStop;
                    ev.timestamp = std::chrono::steady_clock::now();
                    Enqueue(std::move(ev));
                }
            }
            return;
        }

        if (!IsEqualGUID(prov, kKernelFileGuid)) return;

        uint32_t pid = record->EventHeader.ProcessId;
        if (pid == 0 || pid == 0xFFFFFFFF || pid == selfPid_) return;

        uint64_t fileObj = 0;
        uint64_t fileKey = 0;
        ReadUint64Prop(record, L"FileObject", fileObj);
        ReadUint64Prop(record, L"FileKey", fileKey);

        // Attribute System (pid == 4) Lazy Writer flushes back to the opening user PID
        // only when no direct WriteFile was observed on that FileObject (e.g. MapViewOfFile).
        if (pid == 4) {
            if (id == 16 && fileObj != 0) {
                FileOwnerInfo owner{};
                if (fileOwnerMap_.Get(fileObj, owner) && !owner.hasDirectWrite &&
                    owner.pid != 0 && owner.pid != 4 && owner.pid != selfPid_) {
                    std::wstring mappedPath = LookupPath(fileObj, fileKey);
                    if (!mappedPath.empty()) {
                        owner.hasDirectWrite = true;
                        fileOwnerMap_.Put(fileObj, owner);
                        Enqueue({owner.pid, FileAction::Write, std::move(mappedPath), std::chrono::steady_clock::now()});
                    }
                }
            } else if (id == 14 && fileObj != 0) {
                fileObjMap_.Erase(fileObj);
                fileOwnerMap_.Erase(fileObj);
            }
            return;
        }

        if (id == 10) {
            std::wstring raw = ReadStringProp(record, L"FileName");
            if (!raw.empty()) CachePath(fileObj, fileKey, mapper_.NtToWin32(raw));
            return;
        }

        if (id == 11) {
            if (fileKey != 0) fileKeyMap_.Erase(fileKey);
            return;
        }

        if (id == 14) {
            if (fileObj != 0) {
                fileObjMap_.Erase(fileObj);
                fileOwnerMap_.Erase(fileObj);
            }
            return;
        }

        std::wstring path;
        if (id == 12 || id == 30) {
            std::wstring raw = ReadStringProp(record, L"FileName");
            if (raw.empty()) raw = ReadStringProp(record, L"OpenPath");
            path = mapper_.NtToWin32(raw);
            CachePath(fileObj, fileKey, path);
            if (fileObj != 0 && !path.empty()) {
                fileOwnerMap_.Put(fileObj, FileOwnerInfo{pid, false});
            }
            if (id == 30 && !path.empty()) {
                Enqueue({pid, FileAction::Create, std::move(path), std::chrono::steady_clock::now()});
            }
            return;
        }

        if (id == 16) {
            path = LookupPath(fileObj, fileKey);
            if (fileObj != 0) {
                FileOwnerInfo owner{};
                if (fileOwnerMap_.Get(fileObj, owner) && !owner.hasDirectWrite) {
                    owner.hasDirectWrite = true;
                    fileOwnerMap_.Put(fileObj, owner);
                }
            }
            if (!path.empty()) {
                Enqueue({pid, FileAction::Write, std::move(path), std::chrono::steady_clock::now()});
            }
            return;
        }

        if (id == 26 || id == 18) {
            std::wstring raw = ReadStringProp(record, L"FilePath");
            if (raw.empty()) raw = ReadStringProp(record, L"FileName");
            path = raw.empty() ? LookupPath(fileObj, fileKey) : mapper_.NtToWin32(raw);
            if (!path.empty()) {
                Enqueue({pid, FileAction::Delete, std::move(path), std::chrono::steady_clock::now()});
            }
            return;
        }

        if (id == 27 || id == 19) {
            std::wstring raw = ReadStringProp(record, L"FilePath");
            if (raw.empty()) raw = ReadStringProp(record, L"FileName");
            path = raw.empty() ? LookupPath(fileObj, fileKey) : mapper_.NtToWin32(raw);
            if (!path.empty()) {
                CachePath(fileObj, fileKey, path);
                Enqueue({pid, FileAction::Rename, std::move(path), std::chrono::steady_clock::now()});
            }
            return;
        }
    }

    std::wstring sessionName_;
    uint32_t selfPid_ = 0;
    TRACEHANDLE sessionHandle_ = 0;
    TRACEHANDLE traceHandle_ = INVALID_PROCESSTRACE_HANDLE;
    std::atomic<bool> running_{false};
    std::atomic<uint64_t> droppedQueueEvents_{0};

    PathMapper mapper_;
    rw::TraceFlusher flusher_;
    rw::ProcessCache processes_;
    struct FileOwnerInfo {
        uint32_t pid = 0;
        bool hasDirectWrite = false;
    };

    static constexpr size_t kMaxCachedPaths = 50000;
    BoundedLruCache<uint64_t, std::wstring> fileObjMap_{kMaxCachedPaths};
    BoundedLruCache<uint64_t, std::wstring> fileKeyMap_{kMaxCachedPaths};
    BoundedLruCache<uint64_t, FileOwnerInfo> fileOwnerMap_{kMaxCachedPaths};

    std::mutex queueMtx_;
    std::condition_variable cv_;
    std::queue<TelemetryEvent> queue_;
};