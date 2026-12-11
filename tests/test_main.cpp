#include "canary_manager.hpp"
#include "detector.hpp"
#include "entropy.hpp"
#include "lru_cache.hpp"
#include "path_utils.hpp"
#include "process_cache.hpp"
#include "types.hpp"
#include "xgb_model.hpp"

#include <windows.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

int gFailures = 0;

#define RW_CHECK(cond)                                                              \
    do {                                                                            \
        if (!(cond)) {                                                              \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__                   \
                      << " condition failed: " << #cond << "\n";                    \
            ++gFailures;                                                            \
            return;                                                                 \
        }                                                                           \
    } while (false)

struct TempDirGuard {
    fs::path dir;
    explicit TempDirGuard(const std::wstring& suffix) {
        std::error_code ec;
        dir = fs::temp_directory_path(ec) /
              (L"rw_test_" + suffix + L"_" + std::to_wstring(GetCurrentProcessId()));
        fs::remove_all(dir, ec);
        fs::create_directories(dir, ec);
    }
    ~TempDirGuard() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

void WritePlaintextFile(const fs::path& p, size_t bytes) {
    std::string payload;
    payload.reserve(bytes + 128);
    int row = 0;
    while (payload.size() < bytes) {
        payload += "Quarter verification report row=" + std::to_string(row++) + ", dept=eng\n";
    }
    payload.resize(bytes);
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
}

void WriteRandomFile(const fs::path& p, size_t bytes, uint64_t seed) {
    std::mt19937_64 rng(seed);
    std::vector<uint8_t> buf(bytes);
    for (size_t i = 0; i < bytes; ++i) {
        buf[i] = static_cast<uint8_t>(rng() & 0xFF);
    }
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
}

void TestBoundedLruCache() {
    BoundedLruCache<int, std::string> cache(2);
    cache.Put(1, "one");
    cache.Put(2, "two");
    RW_CHECK(cache.Size() == 2);

    std::string val;
    RW_CHECK(cache.Get(1, val) && val == "one");  // Promotes 1; 2 is now LRU
    cache.Put(3, "three");                         // Should evict 2
    RW_CHECK(!cache.Get(2, val));
    RW_CHECK(cache.Get(1, val) && val == "one");
    RW_CHECK(cache.Get(3, val) && val == "three");

    cache.Erase(1);
    RW_CHECK(cache.Size() == 1);
    RW_CHECK(!cache.Get(1, val));

    BoundedLruSet<std::wstring> set(2);
    set.Insert(L"a");
    set.Insert(L"b");
    RW_CHECK(set.Contains(L"a"));
    set.Insert(L"c");
    RW_CHECK(!set.Contains(L"b"));
    RW_CHECK(set.Contains(L"a") && set.Contains(L"c"));
}

void TestEntropyCalculations() {
    std::vector<uint8_t> tiny(32, 0x41);
    RW_CHECK(ComputeBlockEntropy(tiny.data(), tiny.size()) < 0.0);

    std::vector<uint8_t> zeros(4096, 0x00);
    double hZero = ComputeBlockEntropy(zeros.data(), zeros.size());
    RW_CHECK(hZero >= 0.0 && hZero < 0.01);

    std::mt19937_64 rng(12345ULL);
    std::vector<uint8_t> randBuf(4096);
    for (auto& b : randBuf) b = static_cast<uint8_t>(rng() & 0xFF);
    double hRand = ComputeBlockEntropy(randBuf.data(), randBuf.size());
    RW_CHECK(hRand > 7.9);

    TempDirGuard tmp(L"entropy");
    fs::path plain = tmp.dir / L"plain.txt";
    fs::path enc = tmp.dir / L"enc.bin";
    fs::path sparse = tmp.dir / L"sparse.bin";

    WritePlaintextFile(plain, 16384);
    WriteRandomFile(enc, 16384, 777ULL);

    // 20 KB plaintext file with only middle 4 KB encrypted
    WritePlaintextFile(sparse, 20480);
    {
        std::fstream f(sparse, std::ios::binary | std::ios::in | std::ios::out);
        f.seekp(8192);
        f.write(reinterpret_cast<const char*>(randBuf.data()), static_cast<std::streamsize>(randBuf.size()));
    }

    RW_CHECK(ComputeFileEntropy(plain.wstring()) < 5.5);
    RW_CHECK(ComputeFileEntropy(enc.wstring()) > 7.8);
    RW_CHECK(ComputeFileEntropy(sparse.wstring()) > 7.8);
}

void TestPathUtilsAndBackupTampering() {
    RW_CHECK(PathMapper::ToLower(L"C:\\Users\\Test.TXT") == L"c:\\users\\test.txt");
    RW_CHECK(PathMapper::DirectoryOf(L"C:\\Users\\Test.TXT") == L"C:\\Users");
    RW_CHECK(PathMapper::ExtensionOf(L"C:\\Users\\file.LOCKED") == L".locked");
    RW_CHECK(PathMapper::ExtensionOf(L"C:\\dir.v1\\noext") == L"");
    RW_CHECK(PathMapper::WideToUtf8(L"ransom_watch.exe") == "ransom_watch.exe");

    wchar_t dev[MAX_PATH] = {};
    if (QueryDosDeviceW(L"C:", dev, MAX_PATH) > 0) {
        PathMapper mapper;
        std::wstring nt = std::wstring(dev) + L"\\RansomLab\\Target\\doc.txt";
        RW_CHECK(mapper.NtToWin32(nt) == L"C:\\RansomLab\\Target\\doc.txt");
    }

    RW_CHECK(rw::IsBackupTampering(L"vssadmin.exe delete shadows /all /quiet"));
    RW_CHECK(rw::IsBackupTampering(L"vssadmin resize shadowstorage /for=C: /on=C: /maxsize=401MB"));
    RW_CHECK(rw::IsBackupTampering(L"WMIC shadowcopy delete"));
    RW_CHECK(rw::IsBackupTampering(L"wbadmin delete systemstatebackup"));
    RW_CHECK(rw::IsBackupTampering(L"wbadmin delete catalog -quiet"));
    RW_CHECK(rw::IsBackupTampering(L"bcdedit /set {default} recoveryenabled No"));
    RW_CHECK(rw::IsBackupTampering(L"bcdedit.exe /set {default} bootstatuspolicy ignoreallfailures"));
    RW_CHECK(rw::IsBackupTampering(L"diskshadow.exe /s C:\\temp\\wipe_vss.txt"));
    RW_CHECK(rw::IsBackupTampering(L"powershell -c \"Get-CimInstance Win32_ShadowCopy | Remove-CimInstance\""));
    RW_CHECK(rw::IsBackupTampering(L"powershell -c \"(Get-WmiObject Win32_ShadowCopy).Delete()\""));
    RW_CHECK(!rw::IsBackupTampering(L"vssadmin list shadows"));
    RW_CHECK(!rw::IsBackupTampering(L"wbadmin get status"));
    RW_CHECK(!rw::IsBackupTampering(L"bcdedit /enum {current}"));
    RW_CHECK(!rw::IsBackupTampering(L"powershell -c \"Get-CimInstance Win32_ShadowCopy\""));
}

void TestCanaryManager() {
    TempDirGuard tmp(L"canary");
    std::wstring canaryPath;
    {
        CanaryManager mgr;
        mgr.Deploy({tmp.dir.wstring()});
        RW_CHECK(mgr.Count() == 2);

        fs::path c0 = tmp.dir / L".00_rw_canary.txt";
        RW_CHECK(fs::exists(c0));
        std::error_code ec;
        canaryPath = PathMapper::ToLower(fs::weakly_canonical(c0, ec).wstring());

        RW_CHECK(mgr.IsManagedPath(canaryPath));
        RW_CHECK(!mgr.IsManagedPath(PathMapper::ToLower((tmp.dir / L"other.ransom_canary.txt").wstring())));
        RW_CHECK(!mgr.IsTampered(canaryPath));

        // Zero-wipe overwrite (low entropy) must still register as tampered
        std::vector<char> zeros(1024, 0);
        {
            std::ofstream out(c0, std::ios::binary | std::ios::trunc);
            out.write(zeros.data(), static_cast<std::streamsize>(zeros.size()));
        }
        RW_CHECK(mgr.IsTampered(canaryPath));

        // Deletion must also register as tampered
        fs::remove(c0, ec);
        RW_CHECK(mgr.IsTampered(canaryPath));
    }
    RW_CHECK(!fs::exists(tmp.dir / L"zz_rw_canary.txt"));
}

void TestDetectorPlaintextAndLegacyCanary() {
    TempDirGuard tmp(L"det_plain");
    std::ostringstream alerts;
    DetectorConfig cfg;
    cfg.alertStream = &alerts;
    cfg.filterPrefix = tmp.dir.wstring();
    BehaviorDetector det(cfg);

    auto t0 = std::chrono::steady_clock::now();
    det.ProcessEvent({5001, FileAction::ProcessStart, L"C:\\tools\\setup_tool.exe", t0, 100, L""});

    fs::path canary = tmp.dir / L"00_doc.ransom_canary.txt";
    WritePlaintextFile(canary, 8192);
    det.ProcessEvent({5001, FileAction::Create, canary.wstring(), t0 + std::chrono::milliseconds(1)});
    det.ProcessEvent({5001, FileAction::Write, canary.wstring(), t0 + std::chrono::milliseconds(2)});

    for (int i = 0; i < 15; ++i) {
        fs::path f = tmp.dir / (L"note_" + std::to_wstring(i) + L".txt");
        WritePlaintextFile(f, 4096);
        det.ProcessEvent({5001, FileAction::Create, f.wstring(), t0 + std::chrono::milliseconds(3 + i)});
        det.ProcessEvent({5001, FileAction::Write, f.wstring(), t0 + std::chrono::milliseconds(4 + i)});
    }
    RW_CHECK(alerts.str().empty());

    // Renaming the legacy canary must trigger immediately
    fs::path locked = tmp.dir / L"00_doc.ransom_canary.txt.locked";
    std::error_code ec;
    fs::rename(canary, locked, ec);
    det.ProcessEvent({5001, FileAction::Rename, locked.wstring(), t0 + std::chrono::milliseconds(30)});
    RW_CHECK(alerts.str().find("\"reason\":\"canary\"") != std::string::npos);
}

void TestDetectorManagedCanaryZeroWipe() {
    TempDirGuard tmp(L"det_wipe");
    std::ostringstream alerts;
    DetectorConfig cfg;
    cfg.alertStream = &alerts;
    cfg.canaryDirs = {tmp.dir.wstring()};
    cfg.filterPrefix = tmp.dir.wstring();
    BehaviorDetector det(cfg);
    RW_CHECK(det.DeployedCanaryCount() == 2);

    fs::path c0 = tmp.dir / L".00_rw_canary.txt";
    {
        std::vector<char> zeros(2048, 0);
        std::ofstream out(c0, std::ios::binary | std::ios::trunc);
        out.write(zeros.data(), static_cast<std::streamsize>(zeros.size()));
    }
    auto t0 = std::chrono::steady_clock::now();
    det.ProcessEvent({6001, FileAction::ProcessStart, L"C:\\temp\\wiper.exe", t0, 100, L""});
    det.ProcessEvent({6001, FileAction::Write, c0.wstring(), t0 + std::chrono::milliseconds(5)});

    RW_CHECK(alerts.str().find("\"reason\":\"canary\"") != std::string::npos);
    RW_CHECK(alerts.str().find("\"canary_hit\":true") != std::string::npos);
}

void TestDetectorBackupTamperUnified() {
    std::ostringstream alerts;
    DetectorConfig cfg;
    cfg.alertStream = &alerts;
    BehaviorDetector det(cfg);

    auto t0 = std::chrono::steady_clock::now();
    det.ProcessEvent({
        7001, FileAction::ProcessStart, L"C:\\Windows\\System32\\vssadmin.exe", t0, 7000,
        L"vssadmin.exe delete shadows /all /quiet"
    });

    std::string out = alerts.str();
    RW_CHECK(out.find("\"alert\":\"ransomware_behavior\"") != std::string::npos);
    RW_CHECK(out.find("\"reason\":\"backup_tamper\"") != std::string::npos);
    RW_CHECK(out.find("\"backup_cmd\":\"vssadmin.exe delete shadows /all /quiet\"") != std::string::npos);
    // Ensure only a single unified alert line was emitted
    size_t firstNl = out.find('\n');
    RW_CHECK(firstNl != std::string::npos && out.find('\n', firstNl + 1) == std::string::npos);
}

void TestDetectorInPlaceResampling() {
    TempDirGuard tmp(L"det_resample");
    std::ostringstream alerts;
    DetectorConfig cfg;
    cfg.alertStream = &alerts;
    cfg.filterPrefix = tmp.dir.wstring();
    BehaviorDetector det(cfg);

    auto t0 = std::chrono::steady_clock::now();
    det.ProcessEvent({8001, FileAction::ProcessStart, L"C:\\temp\\encryptor.exe", t0, 100, L""});

    std::vector<fs::path> files;
    for (int d = 0; d < 3; ++d) {
        fs::path sub = tmp.dir / (L"sub_" + std::to_wstring(d));
        std::error_code ec;
        fs::create_directories(sub, ec);
        for (int f = 0; f < 5; ++f) {
            fs::path p = sub / (L"file_" + std::to_wstring(f) + L".txt");
            WritePlaintextFile(p, 8192);
            files.push_back(p);
            det.ProcessEvent({8001, FileAction::Write, p.wstring(), t0 + std::chrono::milliseconds(d * 5 + f)});
        }
    }
    RW_CHECK(alerts.str().empty());

    // 100 ms later, same process overwrites the same paths in-place (no rename) with random bytes
    auto t1 = t0 + std::chrono::milliseconds(100);
    for (size_t i = 0; i < files.size(); ++i) {
        WriteRandomFile(files[i], 8192, 900ULL + static_cast<uint64_t>(i));
        det.ProcessEvent({8001, FileAction::Write, files[i].wstring(), t1 + std::chrono::milliseconds(i)});
    }
    RW_CHECK(!alerts.str().empty());
    RW_CHECK(alerts.str().find("\"max_entropy\":7.9") != std::string::npos);
}

void TestDetectorProcessTreeShellBoundary() {
    TempDirGuard tmp(L"det_tree");
    std::ostringstream alerts;
    DetectorConfig cfg;
    cfg.alertStream = &alerts;
    cfg.filterPrefix = tmp.dir.wstring();
    BehaviorDetector det(cfg);

    auto t0 = std::chrono::steady_clock::now();
    // Chain 1: dropper.exe (1000) -> cmd.exe (1001) -> worker.exe (1002)
    det.ProcessEvent({1000, FileAction::ProcessStart, L"C:\\temp\\dropper.exe", t0, 4, L""});
    det.ProcessEvent({1001, FileAction::ProcessStart, L"C:\\Windows\\System32\\cmd.exe", t0, 1000, L""});
    det.ProcessEvent({1002, FileAction::ProcessStart, L"C:\\temp\\worker.exe", t0, 1001, L""});

    fs::path c1 = tmp.dir / L"a.ransom_canary.txt.locked";
    WriteRandomFile(c1, 4096, 11ULL);
    det.ProcessEvent({1002, FileAction::Rename, c1.wstring(), t0 + std::chrono::milliseconds(5)});
    RW_CHECK(alerts.str().find("\"root_pid\":1000") != std::string::npos);

    alerts.str("");
    alerts.clear();

    // Chain 2: explorer.exe (2000) -> cmd.exe (2001) -> isolated.exe (2002)
    det.ProcessEvent({2000, FileAction::ProcessStart, L"C:\\Windows\\explorer.exe", t0, 4, L""});
    det.ProcessEvent({2001, FileAction::ProcessStart, L"C:\\Windows\\System32\\cmd.exe", t0, 2000, L""});
    det.ProcessEvent({2002, FileAction::ProcessStart, L"C:\\temp\\isolated.exe", t0, 2001, L""});

    fs::path c2 = tmp.dir / L"b.ransom_canary.txt.locked";
    WriteRandomFile(c2, 4096, 22ULL);
    det.ProcessEvent({2002, FileAction::Rename, c2.wstring(), t0 + std::chrono::milliseconds(10)});
    RW_CHECK(alerts.str().find("\"root_pid\":2002") != std::string::npos);
}

void TestDetectorAllowlistAndEscaping() {
    TempDirGuard tmp(L"det_escape");
    fs::path csvPath = tmp.dir / L"events.csv";
    std::ostringstream alerts;

    DetectorConfig cfg;
    cfg.alertStream = &alerts;
    cfg.filterPrefix = tmp.dir.wstring();
    cfg.csvPath = csvPath.string();
    cfg.allowProcesses = {L"trusted_archiver.exe"};
    BehaviorDetector det(cfg);

    auto t0 = std::chrono::steady_clock::now();
    det.ProcessEvent({9001, FileAction::ProcessStart, L"C:\\tools\\trusted_archiver.exe", t0, 100, L""});
    for (int i = 0; i < 10; ++i) {
        fs::path p = tmp.dir / (L"arch_" + std::to_wstring(i) + L".zip");
        WriteRandomFile(p, 4096, 300ULL + static_cast<uint64_t>(i));
        det.ProcessEvent({9001, FileAction::Write, p.wstring(), t0 + std::chrono::milliseconds(i)});
    }
    RW_CHECK(alerts.str().empty());

    // Special characters in process name must be escaped in CSV and JSON
    det.ProcessEvent({
        9002, FileAction::ProcessStart, L"C:\\temp\\bad,\"app\"\\x.exe", t0, 100,
        L"vssadmin delete shadows /all"
    });
    RW_CHECK(alerts.str().find("\"process\":\"x.exe\"") != std::string::npos);

    det.ProcessEvent({
        9003, FileAction::ProcessStart, L"bad,\"app\".exe", t0, 100,
        L"vssadmin delete shadows /all"
    });
    RW_CHECK(alerts.str().find("\"process\":\"bad,\\\"app\\\".exe\"") != std::string::npos);

    std::ifstream csvIn(csvPath);
    std::string csvContent((std::istreambuf_iterator<char>(csvIn)), std::istreambuf_iterator<char>());
    RW_CHECK(csvContent.find("\"bad,\"\"app\"\".exe\"") != std::string::npos);
}

void TestDetectorRuleSuppressedByLowMl() {
    TempDirGuard tmp(L"det_lowml");
    std::ostringstream alerts;
    DetectorConfig cfg;
    cfg.alertStream = &alerts;
    cfg.filterPrefix = tmp.dir.wstring();
    BehaviorDetector det(cfg);

    auto t0 = std::chrono::steady_clock::now();
    det.ProcessEvent({9100, FileAction::ProcessStart, L"C:\\temp\\unsigned_cache_app.exe", t0, 100, L""});

    // Simulate cache/build activity across 26 files & 4 dirs (high rule score, low ML prob)
    for (int d = 0; d < 4; ++d) {
        fs::path sub = tmp.dir / (L"d" + std::to_wstring(d));
        std::error_code ec;
        fs::create_directories(sub, ec);
        for (int f = 0; f < 7; ++f) {
            fs::path p = sub / (L"cache_" + std::to_wstring(f) + L".dat");
            WritePlaintextFile(p, 4096);
            det.ProcessEvent({9100, FileAction::Create, p.wstring(), t0 + std::chrono::milliseconds(d * 10 + f)});
            det.ProcessEvent({9100, FileAction::Write, p.wstring(), t0 + std::chrono::milliseconds(d * 10 + f + 1)});
        }
    }
    RW_CHECK(alerts.str().empty());
}

void TestXgbModelSanity() {
    const float benign[xgb_model::kFeatureCount] = {
        3.0f, 2.0f, 0.0f, 0.0f, 2.0f, 1.0f, 0.0f, 4.3f, 0.0f, 20.0f, 0.0f, 0.0f, 1.5f, 2.0f
    };
    const float ransom[xgb_model::kFeatureCount] = {
        20.0f, 20.0f, 20.0f, 0.0f, 40.0f, 4.0f, 20.0f, 7.98f, 1.0f, 300.0f, 0.5f, 0.5f, 0.5f, 10.0f
    };
    RW_CHECK(xgb_model::PredictProbability(benign) < 0.20);
    RW_CHECK(xgb_model::PredictProbability(ransom) >= 0.80);
}

int RunMlEvalMode() {
    std::string line;
    std::cout << std::fixed << std::setprecision(10);
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string item;
        float features[xgb_model::kFeatureCount]{};
        int idx = 0;
        while (std::getline(ss, item, ',') && idx < xgb_model::kFeatureCount) {
            features[idx++] = std::stof(item);
        }
        if (idx != xgb_model::kFeatureCount) {
            std::cerr << "Expected " << xgb_model::kFeatureCount << " features, got " << idx << "\n";
            return 2;
        }
        std::cout << xgb_model::PredictProbability(features) << "\n";
    }
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc >= 2 && std::string(argv[1]) == "--ml-eval") {
        return RunMlEvalMode();
    }

    struct TestCase {
        const char* name;
        void (*fn)();
    };
    const TestCase cases[] = {
        {"BoundedLruCache", TestBoundedLruCache},
        {"EntropyCalculations", TestEntropyCalculations},
        {"PathUtilsAndBackupTampering", TestPathUtilsAndBackupTampering},
        {"CanaryManager", TestCanaryManager},
        {"DetectorPlaintextAndLegacyCanary", TestDetectorPlaintextAndLegacyCanary},
        {"DetectorManagedCanaryZeroWipe", TestDetectorManagedCanaryZeroWipe},
        {"DetectorBackupTamperUnified", TestDetectorBackupTamperUnified},
        {"DetectorInPlaceResampling", TestDetectorInPlaceResampling},
        {"DetectorProcessTreeShellBoundary", TestDetectorProcessTreeShellBoundary},
        {"DetectorAllowlistAndEscaping", TestDetectorAllowlistAndEscaping},
        {"DetectorRuleSuppressedByLowMl", TestDetectorRuleSuppressedByLowMl},
        {"XgbModelSanity", TestXgbModelSanity},
    };

    int passed = 0;
    for (const auto& tc : cases) {
        int before = gFailures;
        tc.fn();
        if (gFailures == before) {
            std::cout << "[PASS] " << tc.name << "\n";
            ++passed;
        } else {
            std::cerr << "[FAIL] " << tc.name << "\n";
        }
    }

    std::cout << "\nSummary: " << passed << "/" << std::size(cases) << " tests passed";
    if (gFailures > 0) {
        std::cout << " (" << gFailures << " assertion failures)";
    }
    std::cout << "\n";
    return (gFailures == 0) ? 0 : 1;
}
