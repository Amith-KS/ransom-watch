#include <windows.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

static const fs::path kTargetRoot = L"C:\\RansomLab\\Target";
static const fs::path kSentinelFile = kTargetRoot / L".ransomlab_ok";

bool IsInsideTargetRoot(const fs::path& p) {
    std::error_code ec;
    fs::path canonRoot = fs::weakly_canonical(kTargetRoot, ec);
    fs::path canonPath = fs::weakly_canonical(p, ec);
    auto rStr = canonRoot.wstring();
    auto pStr = canonPath.wstring();
    return pStr.size() >= rStr.size() && pStr.compare(0, rStr.size(), rStr) == 0;
}

std::string MakeStructuredPayload(size_t targetBytes, const std::string& header, int seedOffset) {
    std::string out = header;
    out.reserve(targetBytes + 256);
    int row = seedOffset;
    while (out.size() < targetBytes) {
        out += "{\"record_id\":" + std::to_string(row++) +
               ",\"dept\":\"engineering\",\"status\":\"verified\",\"quarter\":\"Q4\"}\n";
    }
    if (out.size() > targetBytes) out.resize(targetBytes);
    return out;
}

void CleanupLab() {
    if (!fs::exists(kSentinelFile)) {
        std::cerr << "[dummy_ransom] Aborted --cleanup: sentinel file missing.\n";
        return;
    }
    std::error_code ec;
    uintmax_t removed = fs::remove_all(kTargetRoot, ec);
    if (ec) {
        std::cerr << "[dummy_ransom] Cleanup error: " << ec.message() << "\n";
        return;
    }
    std::cout << "[dummy_ransom] Removed " << removed << " entries from " << kTargetRoot.string() << "\n";
}

void SetupLab(int dirCount, int filesPerDir) {
    std::error_code ec;
    fs::remove_all(kTargetRoot, ec);
    fs::create_directories(kTargetRoot);

    std::ofstream sentinel(kSentinelFile);
    sentinel << "SAFE_RANSOMLAB_TEST_DIRECTORY\n";
    sentinel.close();

    struct FileSpec {
        const wchar_t* ext;
        const char* header;
        size_t sizeBytes;
    };
    static constexpr FileSpec kSpecs[] = {
        {L".txt",  "Quarter report summary\n",                      16 * 1024},
        {L".csv",  "id,department,amount,status\n",                 24 * 1024},
        {L".json", "{\"dataset\":\"ledger\",\"rows\":[\n",          32 * 1024},
        {L".docx", "PK\x03\x04[Content_Types].xml\n",               48 * 1024},
        {L".xlsx", "PK\x03\x04xl/workbook.xml\n",                   40 * 1024},
        {L".pdf",  "%PDF-1.7\n%MockDocumentHeader\n",               64 * 1024},
    };

    uint64_t totalBytes = 0;
    for (int d = 0; d < dirCount; ++d) {
        fs::path sub = kTargetRoot / (L"folder_" + std::to_wstring(d));
        fs::create_directories(sub);

        if (d < 3) {
            std::string canaryData = MakeStructuredPayload(16 * 1024, "CONFIDENTIAL CANARY\n", d * 100);
            std::ofstream canary(sub / (L"00_doc" + std::to_wstring(d) + L".ransom_canary.txt"), std::ios::binary);
            canary.write(canaryData.data(), static_cast<std::streamsize>(canaryData.size()));
            totalBytes += canaryData.size();
        }

        for (int f = 0; f < filesPerDir; ++f) {
            const auto& spec = kSpecs[(d + f) % std::size(kSpecs)];
            size_t sz = (d == 0 && f == 0) ? (512 * 1024) : spec.sizeBytes;
            std::string payload = MakeStructuredPayload(sz, spec.header, d * 1000 + f * 17);
            fs::path file = sub / (L"doc_" + std::to_wstring(f) + spec.ext);
            std::ofstream out(file, std::ios::binary);
            out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
            totalBytes += payload.size();
        }
    }

    std::cout << "[dummy_ransom] Created " << (dirCount * filesPerDir)
              << " mixed files + 3 canaries (" << (totalBytes / (1024 * 1024))
              << " MB) in " << kTargetRoot.string() << "\n";
}

void EncryptRange(uint8_t* data, size_t startIdx, size_t endIdx, std::mt19937_64& rng) {
    size_t i = startIdx;
    while (i + 8 <= endIdx) {
        uint64_t key = rng();
        uint64_t block = 0;
        std::memcpy(&block, data + i, sizeof(block));
        block ^= key;
        std::memcpy(data + i, &block, sizeof(block));
        i += 8;
    }
    while (i < endIdx) {
        data[i] ^= static_cast<uint8_t>(rng() & 0xFF);
        ++i;
    }
}

bool ProcessSingleFile(const fs::path& file, const std::string& mode, std::mt19937_64& rng) {
    if (!IsInsideTargetRoot(file)) return false;
    std::error_code ec;

    if (mode == "mmap") {
        HANDLE hFile = CreateFileW(
            file.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) return false;

        LARGE_INTEGER sz{};
        if (!GetFileSizeEx(hFile, &sz) || sz.QuadPart <= 0) {
            CloseHandle(hFile);
            return false;
        }
        HANDLE hMap = CreateFileMappingW(hFile, nullptr, PAGE_READWRITE, 0, 0, nullptr);
        if (!hMap) {
            CloseHandle(hFile);
            return false;
        }
        auto* view = static_cast<uint8_t*>(MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0));
        if (view) {
            EncryptRange(view, 0, static_cast<size_t>(sz.QuadPart), rng);
            FlushViewOfFile(view, 0);
            UnmapViewOfFile(view);
        }
        CloseHandle(hMap);
        CloseHandle(hFile);

        fs::path locked = file;
        locked += L".locked";
        fs::rename(file, locked, ec);
        return true;
    }

    std::ifstream in(file, std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    if (data.empty()) return false;

    if (mode == "benign") {
        fs::path copyPath = file;
        copyPath.replace_extension(L".bak");
        std::ofstream out(copyPath, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    } else if (mode == "copydelete") {
        EncryptRange(data.data(), 0, data.size(), rng);
        fs::path encPath = file;
        encPath += L".enc";
        std::ofstream out(encPath, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        out.close();
        fs::remove(file, ec);
    } else if (mode == "intermittent") {
        // Sparse encryption: header 4KB + middle 4KB + every 4th 4KB block.
        EncryptRange(data.data(), 0, std::min<size_t>(4096, data.size()), rng);
        size_t mid = data.size() / 2;
        size_t midStart = (mid > 2048) ? (mid - 2048) : 0;
        EncryptRange(data.data(), midStart, std::min(data.size(), midStart + 4096), rng);
        for (size_t off = 16384; off < data.size(); off += 16384) {
            EncryptRange(data.data(), off, std::min(data.size(), off + 4096), rng);
        }
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        out.close();
        fs::path part = file;
        part += L".part";
        fs::rename(file, part, ec);
    } else if (mode == "norename") {
        EncryptRange(data.data(), 0, data.size(), rng);
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    } else {
        // "inplace" / "fast" / "slow"
        EncryptRange(data.data(), 0, data.size(), rng);
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        out.close();
        fs::path locked = file;
        locked += L".locked";
        fs::rename(file, locked, ec);
    }
    return true;
}

std::vector<fs::path> CollectTargets() {
    std::vector<fs::path> targets;
    for (const auto& entry : fs::recursive_directory_iterator(kTargetRoot)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().filename() == L".ransomlab_ok") continue;
        auto ext = entry.path().extension();
        if (ext == L".locked" || ext == L".enc" || ext == L".part" || ext == L".bak") continue;
        if (!IsInsideTargetRoot(entry.path())) continue;
        targets.push_back(entry.path());
    }
    std::sort(targets.begin(), targets.end());
    return targets;
}

void RunMultiprocessSimulation(size_t totalTargets, int delayMs) {
    if (totalTargets == 0) return;
    wchar_t exeBuf[MAX_PATH * 2] = {};
    DWORD len = GetModuleFileNameW(nullptr, exeBuf, static_cast<DWORD>(std::size(exeBuf)));
    if (len == 0) return;
    std::wstring exePath(exeBuf, len);

    const size_t workers = 3;
    const size_t chunk = (totalTargets + workers - 1) / workers;
    std::vector<HANDLE> procs;

    for (size_t w = 0; w < workers; ++w) {
        size_t offset = w * chunk;
        if (offset >= totalTargets) break;
        size_t count = std::min(chunk, totalTargets - offset);

        std::wstring cmd = L"cmd.exe /c \"\"" + exePath + L"\" --mode inplace --offset " +
                           std::to_wstring(offset) + L" --count " + std::to_wstring(count) +
                           L" --delay " + std::to_wstring(delayMs) + L"\"";
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
        cmdBuf.push_back(L'\0');
        if (CreateProcessW(nullptr, cmdBuf.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread);
            procs.push_back(pi.hProcess);
        }
    }

    if (!procs.empty()) {
        WaitForMultipleObjects(static_cast<DWORD>(procs.size()), procs.data(), TRUE, INFINITE);
        for (HANDLE h : procs) CloseHandle(h);
    }
}

void RunSimulation(const std::string& mode, int delayMs, size_t offset, size_t count) {
    if (!fs::exists(kSentinelFile)) {
        std::cerr << "[dummy_ransom] Aborted: run --setup first.\n";
        return;
    }

    std::vector<fs::path> targets = CollectTargets();
    if (offset >= targets.size()) return;
    size_t endIdx = (count == 0) ? targets.size() : std::min(targets.size(), offset + count);

    auto start = std::chrono::steady_clock::now();
    int touched = 0;

    if (mode == "multiprocess") {
        RunMultiprocessSimulation(targets.size(), delayMs);
        touched = static_cast<int>(targets.size());
    } else if (mode == "multithread") {
        const size_t nThreads = 4;
        std::vector<std::thread> threads;
        std::atomic<int> atomicTouched{0};
        for (size_t t = 0; t < nThreads; ++t) {
            threads.emplace_back([&, t] {
                std::mt19937_64 rng(0xC0FFEE123456789ULL + t * 997);
                for (size_t i = offset + t; i < endIdx; i += nThreads) {
                    if (ProcessSingleFile(targets[i], "inplace", rng)) {
                        atomicTouched.fetch_add(1, std::memory_order_relaxed);
                    }
                    if (delayMs > 0) {
                        std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
                    }
                }
            });
        }
        for (auto& th : threads) th.join();
        touched = atomicTouched.load();
    } else {
        std::mt19937_64 rng(0xC0FFEE123456789ULL + offset);
        for (size_t i = offset; i < endIdx; ++i) {
            if (ProcessSingleFile(targets[i], mode, rng)) {
                ++touched;
            }
            if (delayMs > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
            }
        }
    }

    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start
    ).count();

    std::cout << "[dummy_ransom] Mode=" << mode << " delay=" << delayMs
              << "ms touched=" << touched << " files in " << elapsed << " ms\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage:\n"
                  << "  dummy_ransom --setup\n"
                  << "  dummy_ransom --cleanup\n"
                  << "  dummy_ransom --mode <fast|slow|inplace|copydelete|intermittent|mmap|norename|multithread|multiprocess|benign> [--delay ms]\n";
        return 0;
    }

    std::string mode;
    int delayMs = -1;
    size_t offset = 0;
    size_t count = 0;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--setup") {
            SetupLab(8, 25);
            return 0;
        } else if (arg == "--cleanup") {
            CleanupLab();
            return 0;
        } else if (arg == "--mode" && i + 1 < argc) {
            mode = argv[++i];
        } else if (arg == "--delay" && i + 1 < argc) {
            delayMs = std::stoi(argv[++i]);
        } else if (arg == "--offset" && i + 1 < argc) {
            offset = static_cast<size_t>(std::stoull(argv[++i]));
        } else if (arg == "--count" && i + 1 < argc) {
            count = static_cast<size_t>(std::stoull(argv[++i]));
        }
    }

    if (mode.empty()) return 0;
    if (delayMs < 0) delayMs = (mode == "slow") ? 60 : 0;
    RunSimulation(mode, delayMs, offset, count);
    return 0;
}
