#include "detector.hpp"
#include "etw_collector.hpp"
#include <atomic>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

namespace {
EtwCollector* gCollector = nullptr;

BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType) {
    if (ctrlType == CTRL_C_EVENT || ctrlType == CTRL_BREAK_EVENT || ctrlType == CTRL_CLOSE_EVENT) {
        if (gCollector) gCollector->Stop();
        return TRUE;
    }
    return FALSE;
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

void PrintUsage() {
    std::cout << "Usage: ransom_watch [options]\n"
              << "  --window-ms <ms>           Sliding window duration in ms (default: 3000)\n"
              << "  --rule-threshold <0-100>   Rule score alert threshold; 0 disables rule-only alerts (default: 65)\n"
              << "  --ml-threshold <0.0-1.0>   XGBoost probability threshold (default: 0.80)\n"
              << "  --filter <path-prefix>     Only monitor paths starting with prefix\n"
              << "  --canary-dir <dir>         Deploy hash-verified decoy canaries in dir (repeatable)\n"
              << "  --allow-process <name>     Allowlist process name or full path (repeatable)\n"
              << "  --strict-signed            Do not require both ML and rule hits for signed binaries\n"
              << "  --csv <file>               Write evaluated window features to CSV\n"
              << "  --suspend                  Suspend non-protected process trees on alert\n"
              << "  -h, --help                 Show this help message\n";
}

bool ParseIntArg(const char* raw, int& out) {
    try {
        size_t idx = 0;
        int val = std::stoi(raw, &idx);
        if (raw[idx] != '\0') return false;
        out = val;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool ParseDoubleArg(const char* raw, double& out) {
    try {
        size_t idx = 0;
        double val = std::stod(raw, &idx);
        if (raw[idx] != '\0') return false;
        out = val;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
}

int main(int argc, char* argv[]) {
    DetectorConfig cfg;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            PrintUsage();
            return 0;
        } else if (arg == "--window-ms" && i + 1 < argc) {
            if (!ParseIntArg(argv[++i], cfg.windowMs) || cfg.windowMs <= 0) {
                std::cerr << "Invalid --window-ms value (must be > 0)\n";
                return 1;
            }
        } else if (arg == "--rule-threshold" && i + 1 < argc) {
            if (!ParseIntArg(argv[++i], cfg.ruleThreshold) || cfg.ruleThreshold < 0 || cfg.ruleThreshold > 100) {
                std::cerr << "Invalid --rule-threshold value (must be 0..100)\n";
                return 1;
            }
        } else if (arg == "--ml-threshold" && i + 1 < argc) {
            if (!ParseDoubleArg(argv[++i], cfg.mlThreshold) || cfg.mlThreshold < 0.0 || cfg.mlThreshold > 1.0) {
                std::cerr << "Invalid --ml-threshold value (must be 0.0..1.0)\n";
                return 1;
            }
        } else if (arg == "--filter" && i + 1 < argc) {
            cfg.filterPrefix = Utf8ToWide(argv[++i]);
        } else if (arg == "--canary-dir" && i + 1 < argc) {
            cfg.canaryDirs.push_back(Utf8ToWide(argv[++i]));
        } else if (arg == "--allow-process" && i + 1 < argc) {
            cfg.allowProcesses.push_back(Utf8ToWide(argv[++i]));
        } else if (arg == "--strict-signed") {
            cfg.relaxSigned = false;
        } else if (arg == "--csv" && i + 1 < argc) {
            cfg.csvPath = argv[++i];
        } else if (arg == "--suspend") {
            cfg.suspendOnAlert = true;
        } else {
            std::cerr << "Unknown or incomplete argument: " << arg << "\n";
            PrintUsage();
            return 1;
        }
    }

    BehaviorDetector detector(cfg);

    EtwCollector collector(L"RansomWatchETWSession");
    gCollector = &collector;
    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);

    if (!collector.Start()) {
        return 1;
    }

    std::cout << "[ransom_watch] ETW session active (window=" << cfg.windowMs
              << "ms, rule_threshold=" << cfg.ruleThreshold
              << ", ml_threshold=" << cfg.mlThreshold
              << ", canaries=" << detector.DeployedCanaryCount()
              << ", relax_signed=" << (cfg.relaxSigned ? "on" : "off")
              << ", suspend=" << (cfg.suspendOnAlert ? "on" : "off")
              << "). Press Ctrl+C to stop." << std::endl;

    std::thread worker([&] {
        TelemetryEvent ev;
        while (collector.PopEvent(ev)) {
            detector.ProcessEvent(ev);
        }
    });

    collector.RunTraceLoop();
    collector.Stop();
    worker.join();

    std::cout << "[ransom_watch] Stopped cleanly." << std::endl;
    return 0;
}