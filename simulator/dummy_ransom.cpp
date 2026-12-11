#include <algorithm>
#include <chrono>
#include <cstdint>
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

void SetupLab(int dirCount, int filesPerDir) {
    std::error_code ec;
    fs::remove_all(kTargetRoot, ec);
    fs::create_directories(kTargetRoot);

    std::ofstream sentinel(kSentinelFile);
    sentinel << "SAFE_RANSOMLAB_TEST_DIRECTORY\n";
    sentinel.close();

    std::string sampleText;
    for (int i = 0; i < 260; ++i) {
        sampleText += "Quarter report record id=" + std::to_string(i) + ", status=verified, department=engineering.\n";
    }

    for (int d = 0; d < dirCount; ++d) {
        fs::path sub = kTargetRoot / (L"folder_" + std::to_wstring(d));
        fs::create_directories(sub);

        if (d < 3) {
            std::ofstream canary(sub / (L"00_doc" + std::to_wstring(d) + L".ransom_canary.txt"));
            canary << sampleText;
        }

        for (int f = 0; f < filesPerDir; ++f) {
            fs::path file = sub / (L"report_" + std::to_wstring(f) + L".txt");
            std::ofstream out(file, std::ios::binary);
            out.write(sampleText.data(), static_cast<std::streamsize>(sampleText.size()));
        }
    }

    std::cout << "[dummy_ransom] Created " << (dirCount * filesPerDir)
              << " dummy files + 3 canaries in " << kTargetRoot.string() << "\n";
}

void RunSimulation(const std::string& mode, int delayMs) {
    if (!fs::exists(kSentinelFile)) {
        std::cerr << "[dummy_ransom] Aborted: run --setup first.\n";
        return;
    }

    std::mt19937_64 rng(0xC0FFEE123456789ULL);
    std::vector<fs::path> targets;

    for (const auto& entry : fs::recursive_directory_iterator(kTargetRoot)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().filename() == L".ransomlab_ok") continue;
        auto ext = entry.path().extension();
        if (ext == L".locked" || ext == L".enc" || ext == L".part" || ext == L".bak") continue;
        if (!IsInsideTargetRoot(entry.path())) continue;
        targets.push_back(entry.path());
    }

    auto start = std::chrono::steady_clock::now();
    int touched = 0;

    for (const auto& file : targets) {
        std::ifstream in(file, std::ios::binary);
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        in.close();
        if (data.empty()) continue;

        std::error_code ec;
        if (mode == "benign") {
            fs::path copyPath = file;
            copyPath.replace_extension(L".bak");
            std::ofstream out(copyPath, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        } else if (mode == "copydelete") {
            for (size_t i = 0; i < data.size(); ++i) {
                data[i] ^= static_cast<uint8_t>(rng() & 0xFF);
            }
            fs::path encPath = file;
            encPath += L".enc";
            std::ofstream out(encPath, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
            out.close();
            fs::remove(file, ec);
        } else if (mode == "intermittent") {
            size_t mid = data.size() / 2;
            size_t startIdx = (mid > 2048) ? (mid - 2048) : 0;
            size_t endIdx = std::min(data.size(), startIdx + 4096);
            for (size_t i = startIdx; i < endIdx; ++i) {
                data[i] ^= static_cast<uint8_t>(rng() & 0xFF);
            }
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
            out.close();
            fs::path part = file;
            part += L".part";
            fs::rename(file, part, ec);
        } else {
            // "inplace" / "fast" / "slow"
            for (size_t i = 0; i < data.size(); ++i) {
                data[i] ^= static_cast<uint8_t>(rng() & 0xFF);
            }
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
            out.close();
            fs::path locked = file;
            locked += L".locked";
            fs::rename(file, locked, ec);
        }

        ++touched;
        if (delayMs > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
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
                  << "  dummy_ransom --mode <fast|slow|inplace|copydelete|intermittent|benign> [--delay ms]\n";
        return 0;
    }

    std::string mode;
    int delayMs = -1;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--setup") {
            SetupLab(10, 40);
            return 0;
        } else if (arg == "--mode" && i + 1 < argc) {
            mode = argv[++i];
        } else if (arg == "--delay" && i + 1 < argc) {
            delayMs = std::stoi(argv[++i]);
        }
    }

    if (mode.empty()) return 0;
    if (delayMs < 0) delayMs = (mode == "slow") ? 60 : 0;
    RunSimulation(mode, delayMs);
    return 0;
}