#pragma once
#include "canary_manager.hpp"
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
#include <ostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct DetectorConfig {
    int windowMs = 3000;
    int ruleThreshold = 65;   // <= 0 disables rule-score-only triggering
    double mlThreshold = 0.80;
    std::wstring canarySubstring = L".ransom_canary";
    std::wstring filterPrefix = L"";
    bool suspendOnAlert = false;
    bool relaxSigned = true;
    std::string csvPath = "";
    std::ostream* alertStream = &std::cout;
    std::vector<std::wstring> canaryDirs;
    std::vector<std::wstring> allowProcesses;
};

class BehaviorDetector {
public:
    explicit BehaviorDetector(DetectorConfig cfg) : cfg_(std::move(cfg)) {
        cfg_.canarySubstring = PathMapper::ToLower(cfg_.canarySubstring);
        cfg_.filterPrefix = PathMapper::ToLower(cfg_.filterPrefix);
        for (const auto& p : cfg_.allowProcesses) {
            if (!p.empty()) allowProcesses_.insert(PathMapper::ToLower(p));
        }
        if (!cfg_.canaryDirs.empty()) {
            canaries_.Deploy(cfg_.canaryDirs);
        }
        if (!cfg_.csvPath.empty()) {
            csv_.open(cfg_.csvPath, std::ios::out | std::ios::trunc);
            if (csv_.is_open()) {
                csv_ << "pid,root_pid,process,writes,creates,renames,deletes,"
                     << "unique_files,unique_dirs,high_entropy_files,max_entropy,"
                     << "rename_per_write,ops_per_sec,canary_hit,backup_tamper,score,ml_prob\n";
            }
        }
    }

    size_t DeployedCanaryCount() const noexcept { return canaries_.Count(); }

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
            procImagePaths_.erase(ev.pid);
            return;
        }

        if (ev.action == FileAction::ProcessStart) {
            if (!ev.path.empty()) {
                procImagePaths_[ev.pid] = ev.path;
                procNames_[ev.pid] = BasenameOf(ev.path);
            } else {
                CacheProcessIdentity(ev.pid);
            }

            uint32_t root = ResolveParentRoot(ev.pid, ev.parentPid);
            if (root != ev.pid && treeStates_.find(ev.pid) != treeStates_.end()) {
                MergeTreeState(ev.pid, root);
            }
            rootOf_[ev.pid] = root;
            treeStates_[root].activePids.insert(ev.pid);

            if (rw::IsBackupTampering(ev.commandLine)) {
                auto& ts = treeStates_[root];
                ts.backupTamper = true;
                if (ts.backupCmd.empty()) {
                    ts.backupCmd = PathMapper::WideToUtf8(ev.commandLine);
                }
                Evaluate(ev.pid, root, ts, ev.timestamp);
            }
            return;
        }

        if (ev.path.empty()) return;

        std::wstring lowerPath = PathMapper::ToLower(ev.path);
        if (!cfg_.filterPrefix.empty() && lowerPath.find(cfg_.filterPrefix) != 0) {
            return;
        }

        CacheProcessIdentity(ev.pid);
        uint32_t root = ResolveRoot(ev.pid);
        auto& st = treeStates_[root];
        st.activePids.insert(ev.pid);

        Record rec{};
        rec.ts = ev.timestamp;
        rec.action = ev.action;
        rec.path = lowerPath;
        rec.dir = PathMapper::DirectoryOf(lowerPath);
        rec.ext = PathMapper::ExtensionOf(lowerPath);

        double sampledEntropy = -1.0;
        if (ev.action == FileAction::Write || ev.action == FileAction::Rename) {
            SampledFile prev{};
            bool wasSampled = st.sampledFiles.Get(lowerPath, prev);
            bool shouldSample =
                !wasSampled ||
                (ev.action == FileAction::Rename && prev.entropy < 6.5) ||
                (prev.entropy < 6.5 && (ev.timestamp - prev.ts) >= std::chrono::milliseconds(50));

            if (shouldSample) {
                double h = ComputeFileEntropy(ev.path);
                if (h >= 0.0) {
                    sampledEntropy = h;
                    rec.entropy = h;
                    st.sampledFiles.Put(lowerPath, SampledFile{ev.timestamp, h});
                }
            }
        }

        if (canaries_.IsManagedPath(lowerPath)) {
            if (ev.action == FileAction::Rename || ev.action == FileAction::Delete) {
                rec.canaryHit = true;
            } else if (ev.action == FileAction::Write) {
                rec.canaryHit = canaries_.IsTampered(lowerPath);
            }
        } else {
            // Legacy substring canary fallback: Rename/Delete or high-entropy Write only.
            const bool canaryPathMatch =
                !cfg_.canarySubstring.empty() &&
                rec.ext != L".bak" &&
                rec.ext != L".tmp" &&
                lowerPath.find(cfg_.canarySubstring) != std::wstring::npos;
            const bool canaryAction =
                (ev.action == FileAction::Rename || ev.action == FileAction::Delete) ||
                (ev.action == FileAction::Write && sampledEntropy >= 6.5);
            rec.canaryHit = canaryPathMatch && canaryAction;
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

    struct SampledFile {
        std::chrono::steady_clock::time_point ts{};
        double entropy = -1.0;
    };

    struct ProcessState {
        static constexpr size_t kMaxSampledFiles = 2048;
        std::deque<Record> window;
        BoundedLruCache<std::wstring, SampledFile> sampledFiles{kMaxSampledFiles};
        std::unordered_set<uint32_t> activePids;
        std::chrono::steady_clock::time_point lastAlert{};
        uint64_t totalEvents = 0;
        bool backupTamper = false;
        std::string backupCmd;
        bool alerted = false;
        bool alertedCanary = false;
        bool alertedBackup = false;
        bool alertedMl = false;
        bool alertedRule = false;
    };

    static std::wstring BasenameOf(const std::wstring& path) {
        size_t slash = path.find_last_of(L"\\/");
        return (slash == std::wstring::npos) ? path : path.substr(slash + 1);
    }

    void CacheProcessIdentity(uint32_t pid) {
        if (procNames_.find(pid) != procNames_.end()) return;
        std::wstring img = PathMapper::QueryProcessImagePath(pid);
        if (!img.empty()) {
            procImagePaths_[pid] = img;
            procNames_[pid] = BasenameOf(img);
        } else {
            procNames_[pid] = L"<unknown>";
        }
    }

    static bool IsSessionShell(const std::wstring& procName) {
        std::wstring p = PathMapper::ToLower(procName);
        return p == L"explorer.exe" || p == L"services.exe" || p == L"svchost.exe" ||
               p == L"winlogon.exe" || p == L"userinit.exe" || p == L"sihost.exe" ||
               p == L"runtimebroker.exe" || p == L"taskeng.exe" || p == L"system" ||
               p == L"wininit.exe";
    }

    static bool IsScriptShell(const std::wstring& procName) {
        std::wstring p = PathMapper::ToLower(procName);
        return p == L"cmd.exe" || p == L"powershell.exe" || p == L"pwsh.exe";
    }

    static bool IsProtectedProcess(const std::wstring& procName) {
        std::wstring p = PathMapper::ToLower(procName);
        return IsSessionShell(p) || IsScriptShell(p) || p == L"lsass.exe" ||
               p == L"csrss.exe" || p == L"smss.exe" || p == L"dwm.exe" ||
               p == L"ransom_watch.exe";
    }

    bool IsAllowlisted(const std::wstring& name, const std::wstring& imagePath) const {
        if (allowProcesses_.empty()) return false;
        if (!name.empty() && allowProcesses_.count(PathMapper::ToLower(name)) > 0) {
            return true;
        }
        if (!imagePath.empty() && allowProcesses_.count(PathMapper::ToLower(imagePath)) > 0) {
            return true;
        }
        return false;
    }

    bool IsImageSigned(const std::wstring& imagePath) {
        if (imagePath.empty()) return false;
        std::wstring key = PathMapper::ToLower(imagePath);
        auto it = signedCache_.find(key);
        if (it != signedCache_.end()) return it->second;
        bool signedOk = PathMapper::IsAuthenticodeSigned(imagePath);
        signedCache_[key] = signedOk;
        return signedOk;
    }

    uint32_t ResolveParentRoot(uint32_t pid, uint32_t parentPid) {
        if (parentPid == 0 || parentPid == pid) return pid;
        CacheProcessIdentity(parentPid);
        auto pNameIt = procNames_.find(parentPid);
        std::wstring parentName = (pNameIt != procNames_.end()) ? pNameIt->second : L"";
        if (IsSessionShell(parentName)) return pid;

        auto pRootIt = rootOf_.find(parentPid);
        if (pRootIt == rootOf_.end()) return pid;

        uint32_t parentRoot = pRootIt->second;
        // Isolate top-level interactive shells, but keep non-shell -> shell -> child chains together.
        if (IsScriptShell(parentName) && parentRoot == parentPid) {
            return pid;
        }
        return parentRoot;
    }

    uint32_t ResolveRoot(uint32_t pid) {
        auto it = rootOf_.find(pid);
        if (it != rootOf_.end()) return it->second;

        // Walk existing ancestors briefly in case processes started before ETW tracing began.
        std::vector<uint32_t> chain;
        uint32_t cur = pid;
        uint32_t resolved = pid;
        for (int depth = 0; depth < 8; ++depth) {
            chain.push_back(cur);
            uint32_t ppid = PathMapper::QueryParentPid(cur);
            if (ppid == 0 || ppid == cur) break;
            if (std::find(chain.begin(), chain.end(), ppid) != chain.end()) break;

            CacheProcessIdentity(ppid);
            auto pNameIt = procNames_.find(ppid);
            std::wstring parentName = (pNameIt != procNames_.end()) ? pNameIt->second : L"";
            if (IsSessionShell(parentName)) break;

            auto rIt = rootOf_.find(ppid);
            if (rIt != rootOf_.end()) {
                if (!(IsScriptShell(parentName) && rIt->second == ppid)) {
                    resolved = rIt->second;
                }
                break;
            }
            if (IsScriptShell(parentName)) {
                // Keep walking to see if a non-shell parent spawned this script shell.
                cur = ppid;
                continue;
            }
            resolved = ppid;
            cur = ppid;
        }
        rootOf_[pid] = resolved;
        return resolved;
    }

    void MergeTreeState(uint32_t fromPid, uint32_t toRoot) {
        auto fromIt = treeStates_.find(fromPid);
        if (fromIt == treeStates_.end()) return;
        auto& src = fromIt->second;
        auto& dst = treeStates_[toRoot];

        for (auto& rec : src.window) {
            dst.window.push_back(std::move(rec));
        }
        std::sort(dst.window.begin(), dst.window.end(),
                  [](const Record& a, const Record& b) { return a.ts < b.ts; });
        for (uint32_t p : src.activePids) {
            dst.activePids.insert(p);
        }
        dst.totalEvents += src.totalEvents;
        if (src.backupTamper) {
            dst.backupTamper = true;
            if (dst.backupCmd.empty()) dst.backupCmd = std::move(src.backupCmd);
        }
        treeStates_.erase(fromIt);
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
        std::unordered_set<std::wstring> highEntropyFilesSet;
        std::unordered_map<std::wstring, int> renameExts;

        for (const auto& r : st.window) {
            uniqueFiles.insert(r.path);
            uniqueDirs.insert(r.dir);
            if (r.canaryHit) canary = true;
            if (r.entropy > maxEntropy) maxEntropy = r.entropy;
            if (r.entropy >= 7.5) highEntropyFilesSet.insert(r.path);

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

        highEntropy = static_cast<int>(highEntropyFilesSet.size());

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

        const double uniqueFilesDenom = static_cast<double>(std::max<size_t>(1, uniqueFiles.size()));
        const double uniqueDirsDenom = static_cast<double>(std::max<size_t>(1, uniqueDirs.size()));
        const double highEntropyRatio = static_cast<double>(highEntropy) / uniqueFilesDenom;
        const double destructiveRatio = static_cast<double>(renames + deletes) / uniqueFilesDenom;
        const double writePerFile = static_cast<double>(writes) / uniqueFilesDenom;
        const double filesPerDir = static_cast<double>(uniqueFiles.size()) / uniqueDirsDenom;

        const float features[xgb_model::kFeatureCount] = {
            static_cast<float>(writes),
            static_cast<float>(creates),
            static_cast<float>(renames),
            static_cast<float>(deletes),
            static_cast<float>(uniqueFiles.size()),
            static_cast<float>(uniqueDirs.size()),
            static_cast<float>(highEntropy),
            static_cast<float>(maxEntropy),
            static_cast<float>(renamePerWrite),
            static_cast<float>(opsPerSec),
            static_cast<float>(highEntropyRatio),
            static_cast<float>(destructiveRatio),
            static_cast<float>(writePerFile),
            static_cast<float>(filesPerDir)
        };
        const double mlProb = xgb_model::PredictProbability(features);
        const bool mlHit = (mlProb >= cfg_.mlThreshold) && (uniqueFiles.size() >= 2);
        const bool ruleCorroborated = (mlProb >= 0.35) || (cfg_.mlThreshold >= 1.0);
        const bool ruleHit = (cfg_.ruleThreshold > 0) && (score >= cfg_.ruleThreshold) &&
                             (uniqueFiles.size() >= 2) && ruleCorroborated;

        std::wstring displayName = procNames_.count(rootPid) ? procNames_[rootPid] : procNames_[triggerPid];
        std::wstring imagePath = procImagePaths_.count(rootPid) ? procImagePaths_[rootPid] : procImagePaths_[triggerPid];
        const bool allowlisted = IsAllowlisted(displayName, imagePath);
        const bool isSigned = IsImageSigned(imagePath);

        bool behavioralHit = false;
        if (!allowlisted) {
            behavioralHit = (cfg_.relaxSigned && isSigned) ? (mlHit && ruleHit) : (mlHit || ruleHit);
        }

        const bool trigger = canary || st.backupTamper || behavioralHit;
        const char* reason = canary ? "canary"
                                    : (st.backupTamper ? "backup_tamper"
                                                       : (mlHit ? "ml" : "rule"));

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
            const bool newReason =
                (canary && !st.alertedCanary) ||
                (st.backupTamper && !st.alertedBackup) ||
                (behavioralHit && mlHit && !st.alertedMl) ||
                (behavioralHit && ruleHit && !st.alertedRule);
            const bool cooldownExpired = (now - st.lastAlert) >= std::chrono::seconds(5);

            if (!st.alerted || newReason || cooldownExpired) {
                const char* escalatedReason = reason;
                if (canary && !st.alertedCanary) {
                    escalatedReason = "canary";
                } else if (st.backupTamper && !st.alertedBackup) {
                    escalatedReason = "backup_tamper";
                } else if (behavioralHit && mlHit && !st.alertedMl) {
                    escalatedReason = "ml";
                } else if (behavioralHit && ruleHit && !st.alertedRule) {
                    escalatedReason = "rule";
                }

                st.alerted = true;
                st.lastAlert = now;
                if (canary) st.alertedCanary = true;
                if (st.backupTamper) st.alertedBackup = true;
                if (behavioralHit && mlHit) st.alertedMl = true;
                if (behavioralHit && ruleHit) st.alertedRule = true;

                bool suspended = false;
                if (cfg_.suspendOnAlert && !allowlisted) {
                    for (uint32_t memberPid : st.activePids) {
                        auto nIt = procNames_.find(memberPid);
                        auto iIt = procImagePaths_.find(memberPid);
                        std::wstring mName = (nIt != procNames_.end()) ? nIt->second : L"";
                        std::wstring mPath = (iIt != procImagePaths_.end()) ? iIt->second : L"";
                        if (!IsProtectedProcess(mName) && !IsAllowlisted(mName, mPath) &&
                            SuspendTargetProcess(memberPid)) {
                            suspended = true;
                        }
                    }
                }

                if (cfg_.alertStream) {
                    (*cfg_.alertStream)
                        << "{\"alert\":\"ransomware_behavior\""
                        << ",\"reason\":\"" << escalatedReason << "\""
                        << ",\"pid\":" << triggerPid
                        << ",\"root_pid\":" << rootPid
                        << ",\"process\":\"" << EscapeJson(procUtf8) << "\""
                        << ",\"signed\":" << (isSigned ? "true" : "false")
                        << ",\"ml_prob\":" << std::fixed << std::setprecision(4) << mlProb
                        << ",\"rule_score\":" << score
                        << ",\"unique_files\":" << uniqueFiles.size()
                        << ",\"unique_dirs\":" << uniqueDirs.size()
                        << ",\"renames\":" << renames
                        << ",\"high_entropy_files\":" << highEntropy
                        << ",\"max_entropy\":" << std::setprecision(2) << maxEntropy
                        << ",\"canary_hit\":" << (canary ? "true" : "false")
                        << ",\"backup_tamper\":" << (st.backupTamper ? "true" : "false")
                        << ",\"suspended\":" << (suspended ? "true" : "false");
                    if (!st.backupCmd.empty()) {
                        (*cfg_.alertStream) << ",\"backup_cmd\":\"" << EscapeJson(st.backupCmd) << "\"";
                    }
                    (*cfg_.alertStream) << "}" << std::endl;
                }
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
    CanaryManager canaries_;
    std::ofstream csv_;
    std::unordered_set<std::wstring> allowProcesses_;
    std::unordered_map<std::wstring, bool> signedCache_;
    std::unordered_map<uint32_t, ProcessState> treeStates_;
    std::unordered_map<uint32_t, uint32_t> rootOf_;
    std::unordered_map<uint32_t, std::wstring> procNames_;
    std::unordered_map<uint32_t, std::wstring> procImagePaths_;
};
