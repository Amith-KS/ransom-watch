#pragma once
#include "entropy.hpp"
#include "lru_cache.hpp"
#include "path_utils.hpp"
#include "process_cache.hpp"
#include "types.hpp"
#include "xgb_model.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>

struct DetectorConfig {
    int windowMs = 3000;
    int ruleThreshold = 65;   // <= 0 disables rule-score-only triggering
    double mlThreshold = 0.80;
    std::wstring canarySubstring = L".ransom_canary";
    std::wstring filterPrefix = L"";
    bool suspendOnAlert = false;
    std::string csvPath = "";
};

class BehaviorDetector {
public:
    explicit BehaviorDetector(DetectorConfig cfg) : cfg_(std::move(cfg)) {
        cfg_.canarySubstring = PathMapper::ToLower(cfg_.canarySubstring);
        cfg_.filterPrefix = PathMapper::ToLower(cfg_.filterPrefix);
        if (!cfg_.csvPath.empty()) {
            csv_.open(cfg_.csvPath, std::ios::out | std::ios::trunc);
            if (csv_.is_open()) {
                csv_ << "pid,root_pid,process,writes,creates,renames,deletes,"
                     << "unique_files,unique_dirs,high_entropy_files,max_entropy,"
                     << "rename_per_write,ops_per_sec,canary_hit,backup_tamper,score,ml_prob\n";
            }
        }
    }

    void ProcessEvent(const TelemetryEvent& ev) {
        if (ev.action == FileAction::ProcessStop) {
            auto rIt = rootOf_.find(ev.pid);
            if (rIt != rootOf_.end()) {
                auto tIt = treeStates_.find(rIt->second);
                if (tIt != treeStates_.end()) {
                    tIt->second.activePids.erase(ev.pid);
                    if (tIt->second.activePids.empty()) {
                        treeStates_.erase(tIt);
                    }
                }
                rootOf_.erase(rIt);
            }
            procNames_.erase(ev.pid);
            return;
        }

        if (ev.action == FileAction::ProcessStart) {
            auto slash = ev.path.find_last_of(L'\\');
            std::wstring name = (slash == std::wstring::npos) ? ev.path : ev.path.substr(slash + 1);
            procNames_[ev.pid] = name;

            uint32_t root = ev.pid;
            if (ev.parentPid != 0 && ev.parentPid != ev.pid) {
                auto pNameIt = procNames_.find(ev.parentPid);
                bool parentIsShell = (pNameIt != procNames_.end() && IsShellProcess(pNameIt->second));
                auto pRootIt = rootOf_.find(ev.parentPid);
                if (!parentIsShell && pRootIt != rootOf_.end()) {
                    root = pRootIt->second;
                }
            }
            rootOf_[ev.pid] = root;
            treeStates_[root].activePids.insert(ev.pid);

            if (rw::IsBackupTampering(ev.commandLine)) {
                auto& ts = treeStates_[root];
                ts.backupTamper = true;
                std::cout << "{\"alert\":\"backup_tampering\",\"pid\":" << ev.pid
                          << ",\"root_pid\":" << root
                          << ",\"parent_pid\":" << ev.parentPid << "}" << std::endl;
                Evaluate(ev.pid, root, ts, ev.timestamp);
            }
            return;
        }

        if (ev.path.empty()) return;

        std::wstring lowerPath = PathMapper::ToLower(ev.path);
        if (!cfg_.filterPrefix.empty() && lowerPath.find(cfg_.filterPrefix) != 0) {
            return;
        }

        if (procNames_.find(ev.pid) == procNames_.end()) {
            procNames_[ev.pid] = PathMapper::QueryProcessName(ev.pid);
        }
        uint32_t root = ResolveRoot(ev.pid);
        auto& st = treeStates_[root];
        st.activePids.insert(ev.pid);

        Record rec{};
        rec.ts = ev.timestamp;
        rec.action = ev.action;
        rec.path = lowerPath;
        rec.dir = PathMapper::DirectoryOf(lowerPath);
        rec.ext = PathMapper::ExtensionOf(lowerPath);

        // Trigger canary only when an existing canary file is modified, renamed, or deleted
        // (ignores creating harmless .bak/.tmp copies of canary files).
        rec.canaryHit = (!cfg_.canarySubstring.empty() &&
                         ev.action != FileAction::Create &&
                         rec.ext != L".bak" &&
                         rec.ext != L".tmp" &&
                         lowerPath.find(cfg_.canarySubstring) != std::wstring::npos);

        if ((ev.action == FileAction::Write || ev.action == FileAction::Rename) &&
            !st.sampledFiles.Contains(lowerPath)) {
            double h = ComputeFileEntropy(ev.path);
            if (h >= 0.0) {
                rec.entropy = h;
                st.sampledFiles.Insert(lowerPath);
            }
        }

        bool isCanary = rec.canaryHit;
        st.window.push_back(std::move(rec));
        ++st.totalEvents;
        EvictOld(st, ev.timestamp);

        if (st.totalEvents % 5 == 0 || isCanary) {
            Evaluate(ev.pid, root, st, ev.timestamp);
        }
    }

private:
    struct Record {
        std::chrono::steady_clock::time_point ts;
        FileAction action;
        std::wstring path;
        std::wstring dir;
        std::wstring ext;
        double entropy = -1.0;
        bool canaryHit = false;
    };

    struct ProcessState {
        static constexpr size_t kMaxSampledFiles = 2048;
        std::deque<Record> window;
        BoundedLruSet<std::wstring> sampledFiles{kMaxSampledFiles};
        std::unordered_set<uint32_t> activePids;
        std::chrono::steady_clock::time_point lastAlert{};
        uint64_t totalEvents = 0;
        bool backupTamper = false;
        bool alerted = false;
    };

    uint32_t ResolveRoot(uint32_t pid) {
        auto it = rootOf_.find(pid);
        if (it != rootOf_.end()) return it->second;
        rootOf_[pid] = pid;
        return pid;
    }

    static bool IsShellProcess(const std::wstring& procName) {
        std::wstring p = PathMapper::ToLower(procName);
        return p == L"explorer.exe" || p == L"cmd.exe" || p == L"powershell.exe" ||
               p == L"pwsh.exe" || p == L"services.exe" || p == L"svchost.exe" ||
               p == L"winlogon.exe" || p == L"userinit.exe" || p == L"sihost.exe" ||
               p == L"runtimebroker.exe" || p == L"taskeng.exe" || p == L"system";
    }

    static bool IsProtectedProcess(const std::wstring& procName) {
        std::wstring p = PathMapper::ToLower(procName);
        return IsShellProcess(p) || p == L"lsass.exe" || p == L"csrss.exe" ||
               p == L"smss.exe" || p == L"wininit.exe" || p == L"dwm.exe" ||
               p == L"ransom_watch.exe";
    }

    static std::string EscapeCsv(const std::string& s) {
        if (s.find_first_of(",\"\r\n") == std::string::npos) {
            return s;
        }
        std::string out;
        out.reserve(s.size() + 4);
        out.push_back('"');
        for (char c : s) {
            if (c == '"') out.push_back('"');
            out.push_back(c);
        }
        out.push_back('"');
        return out;
    }

    static std::string EscapeJson(const std::string& s) {
        std::string out;
        out.reserve(s.size() + 8);
        for (unsigned char c : s) {
            switch (c) {
                case '\\': out += "\\\\"; break;
                case '"':  out += "\\\""; break;
                case '\b': out += "\\b"; break;
                case '\f': out += "\\f"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (c < 0x20) {
                        char buf[7];
                        std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                        out += buf;
                    } else {
                        out.push_back(static_cast<char>(c));
                    }
                    break;
            }
        }
        return out;
    }

    void EvictOld(ProcessState& st, std::chrono::steady_clock::time_point now) {
        auto cutoff = now - std::chrono::milliseconds(cfg_.windowMs);
        while (!st.window.empty() && st.window.front().ts < cutoff) {
            st.sampledFiles.Erase(st.window.front().path);
            st.window.pop_front();
        }
    }

    void Evaluate(uint32_t triggerPid, uint32_t rootPid, ProcessState& st,
                  std::chrono::steady_clock::time_point now) {
        int writes = 0;
        int creates = 0;
        int renames = 0;
        int deletes = 0;
        int highEntropy = 0;
        double maxEntropy = 0.0;
        bool canary = false;

        std::unordered_set<std::wstring> uniqueFiles;
        std::unordered_set<std::wstring> uniqueDirs;
        std::unordered_map<std::wstring, int> renameExts;

        for (const auto& r : st.window) {
            uniqueFiles.insert(r.path);
            uniqueDirs.insert(r.dir);
            if (r.canaryHit) canary = true;
            if (r.entropy > maxEntropy) maxEntropy = r.entropy;
            if (r.entropy >= 7.5) ++highEntropy;

            switch (r.action) {
                case FileAction::Create: ++creates; break;
                case FileAction::Write: ++writes; break;
                case FileAction::Rename:
                    ++renames;
                    if (!r.ext.empty()) ++renameExts[r.ext];
                    break;
                case FileAction::Delete: ++deletes; break;
                default: break;
            }
        }

        double spanSec = 0.05;
        if (st.window.size() >= 2) {
            double dt = std::chrono::duration<double>(
                st.window.back().ts - st.window.front().ts).count();
            spanSec = std::max(0.05, dt);
        }
        double renamePerWrite = static_cast<double>(renames) / std::max(1, writes);
        double opsPerSec = static_cast<double>(st.window.size()) / spanSec;

        int maxSameRenameExt = 0;
        for (const auto& [ext, cnt] : renameExts) {
            if (cnt > maxSameRenameExt) maxSameRenameExt = cnt;
        }

        int score = 0;
        if (canary) score += 70;
        if (st.backupTamper) score += 50;
        if (uniqueFiles.size() >= 10) score += 20;
        if (uniqueFiles.size() >= 25) score += 15;
        if (uniqueDirs.size() >= 3) score += 10;
        if (highEntropy >= 5) score += 30;
        if (highEntropy >= 15) score += 15;
        if (renames >= 8) score += 20;
        if (maxSameRenameExt >= 8) score += 15;
        if (deletes >= 8) score += 10;
        if (score > 100) score = 100;

        const float features[10] = {
            static_cast<float>(writes),
            static_cast<float>(creates),
            static_cast<float>(renames),
            static_cast<float>(deletes),
            static_cast<float>(uniqueFiles.size()),
            static_cast<float>(uniqueDirs.size()),
            static_cast<float>(highEntropy),
            static_cast<float>(maxEntropy),
            static_cast<float>(renamePerWrite),
            static_cast<float>(opsPerSec)
        };
        const double mlProb = xgb_model::PredictProbability(features);
        const bool mlHit = (mlProb >= cfg_.mlThreshold) && (uniqueFiles.size() >= 2);
        const bool ruleHit = (cfg_.ruleThreshold > 0) && (score >= cfg_.ruleThreshold) && (uniqueFiles.size() >= 2);
        const bool trigger = canary || st.backupTamper || mlHit || ruleHit;

        const char* reason = canary ? "canary"
                                    : (st.backupTamper ? "backup_tamper"
                                                       : (mlHit ? "ml" : "rule"));

        std::wstring displayName = procNames_.count(rootPid) ? procNames_[rootPid] : procNames_[triggerPid];
        std::string procUtf8 = PathMapper::WideToUtf8(displayName);

        if (csv_.is_open()) {
            csv_ << triggerPid << "," << rootPid << "," << EscapeCsv(procUtf8) << ","
                 << writes << "," << creates << "," << renames << "," << deletes << ","
                 << uniqueFiles.size() << "," << uniqueDirs.size() << ","
                 << highEntropy << "," << std::fixed << std::setprecision(3) << maxEntropy << ","
                 << std::setprecision(3) << renamePerWrite << ","
                 << std::setprecision(2) << opsPerSec << ","
                 << (canary ? 1 : 0) << "," << (st.backupTamper ? 1 : 0) << ","
                 << score << "," << std::setprecision(4) << mlProb << "\n";
            csv_.flush();
        }

        if (trigger) {
            if (!st.alerted || (now - st.lastAlert) >= std::chrono::seconds(5)) {
                st.alerted = true;
                st.lastAlert = now;

                bool suspended = false;
                if (cfg_.suspendOnAlert) {
                    for (uint32_t memberPid : st.activePids) {
                        auto nIt = procNames_.find(memberPid);
                        std::wstring mName = (nIt != procNames_.end()) ? nIt->second : L"";
                        if (!IsProtectedProcess(mName) && SuspendTargetProcess(memberPid)) {
                            suspended = true;
                        }
                    }
                }

                std::cout << "{\"alert\":\"ransomware_behavior\""
                          << ",\"reason\":\"" << reason << "\""
                          << ",\"pid\":" << triggerPid
                          << ",\"root_pid\":" << rootPid
                          << ",\"process\":\"" << EscapeJson(procUtf8) << "\""
                          << ",\"ml_prob\":" << std::fixed << std::setprecision(4) << mlProb
                          << ",\"rule_score\":" << score
                          << ",\"unique_files\":" << uniqueFiles.size()
                          << ",\"unique_dirs\":" << uniqueDirs.size()
                          << ",\"renames\":" << renames
                          << ",\"high_entropy_files\":" << highEntropy
                          << ",\"max_entropy\":" << std::setprecision(2) << maxEntropy
                          << ",\"canary_hit\":" << (canary ? "true" : "false")
                          << ",\"backup_tamper\":" << (st.backupTamper ? "true" : "false")
                          << ",\"suspended\":" << (suspended ? "true" : "false")
                          << "}" << std::endl;
            }
        }
    }

    static bool SuspendTargetProcess(uint32_t pid) {
        using NtSuspendProcessFn = LONG(NTAPI*)(HANDLE);
        HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        if (!ntdll) return false;
        auto fn = reinterpret_cast<NtSuspendProcessFn>(GetProcAddress(ntdll, "NtSuspendProcess"));
        if (!fn) return false;

        HANDLE h = OpenProcess(PROCESS_SUSPEND_RESUME, FALSE, pid);
        if (!h) return false;
        LONG status = fn(h);
        CloseHandle(h);
        return status == 0;
    }

    DetectorConfig cfg_;
    std::ofstream csv_;
    std::unordered_map<uint32_t, ProcessState> treeStates_;
    std::unordered_map<uint32_t, uint32_t> rootOf_;
    std::unordered_map<uint32_t, std::wstring> procNames_;
};