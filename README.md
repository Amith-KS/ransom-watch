# ransom-watch

A real-time Windows behavioral ransomware detector built in **C++20** on **Event Tracing for Windows (ETW)**, combining process-tree telemetry, Shannon entropy sampling, hash-verified decoy canaries, anti-recovery tripwires, and zero-dependency compiled **XGBoost** inference.

---

## Architecture

```mermaid
flowchart LR
    ETW["Kernel ETW Providers<br/>(Kernel-File & Kernel-Process)"] --> Flusher["TraceFlusher (50ms) &<br/>TDH Property Parser"]
    Flusher --> Mapper["PathMapper &<br/>FileObject/Key LRU (50k)"]
    Mapper --> Queue["Bounded Event Queue<br/>(65k events)"]
    Queue --> Tree["Process-Tree Correlation<br/>(Shell-Boundary + Lazy Writer PID 4)"]
    Tree --> Window["3s Sliding Window &<br/>3x4KB Entropy Sampler"]
    Window --> Canary["Managed Canary Hash &<br/>Backup-Tamper Tripwires"]
    Window --> Rules["Heuristic Rule Score<br/>(0-100)"]
    Window --> XGB["Compiled XGBoost C++<br/>(60 trees, 14 features)"]
    Canary --> Policy["Authenticode & Allowlist<br/>Policy Engine"]
    Rules --> Policy
    XGB --> Policy
    Policy --> Action["JSON Alert / CSV Log &<br/>NtSuspendProcess"]
```

### Key Engineering Highlights
- **Real-Time Kernel ETW Telemetry**: Consumes `Microsoft-Windows-Kernel-File` and `Microsoft-Windows-Kernel-Process` via TDH (`StartTraceW` / `ProcessTrace`), backed by a 50 ms `TraceFlusher` and bounded `O(1)` LRU `FileObject` / `FileKey` caches (`50,000` entries).
- **Memory-Mapped I/O Attribution (`pid == 4`)**: Attributes Windows Lazy Writer flushes back to the opening user process when no direct `WriteFile` occurred on a `FileObject`, catching `CreateFileMapping` / `MapViewOfFile` encryption without double-counting buffered I/O.
- **Process-Tree & Shell-Boundary Correlation**: Preserves `non-shell -> cmd.exe/powershell.exe -> child worker` attack chains under one root tree while keeping interactive desktop shells isolated; falls back to `NtQueryInformationProcess` (`ProcessBasicInformation`) for pre-existing ancestors.
- **Zero-Dependency Compiled XGBoost Inference**: `ml/train_and_export.py` trains on 14 sliding-window behavioral features and exports the 60 boosted trees directly into inline C++ (`src/xgb_model.hpp`) for sub-microsecond inference with no Python or runtime library dependencies.
- **Hash-Verified Decoy Canaries & Tamper Tripwires**: `--canary-dir` deploys decoy files tracked by exact canonical path and FNV-1a 64-bit content hash (catching zero-wipers as well as encrypted overwrites/renames), paired with command-line detection for `vssadmin`, `wmic`, `wbadmin`, `bcdedit`, `diskshadow`, and PowerShell `Win32_ShadowCopy` deletion.
- **False-Positive Controls**: Caches Authenticode verification (`WinVerifyTrust`, offline/cache-only) to require both ML and rule agreement on signed binaries by default, plus repeatable `--allow-process` exclusions.

---

## Repository Layout

| Path | Purpose |
| --- | --- |
| [src/main.cpp](src/main.cpp) | CLI entrypoint and worker pipeline |
| [src/etw_collector.hpp](src/etw_collector.hpp) | Real-time ETW trace session, TDH parser, Lazy Writer attribution |
| [src/detector.hpp](src/detector.hpp) | Process-tree sliding window, entropy sampling, rules, ML inference, suspension |
| [src/canary_manager.hpp](src/canary_manager.hpp) | Exact-path decoy deployment and FNV-1a hash integrity checks |
| [src/process_cache.hpp](src/process_cache.hpp) | 50 ms `TraceFlusher`, command-line lookup, `IsBackupTampering` |
| [src/path_utils.hpp](src/path_utils.hpp) | Dynamic DOS-to-Win32 mapping, parent PID lookup, `WinVerifyTrust` |
| [src/entropy.hpp](src/entropy.hpp) | Shannon entropy sampling across start, middle, and end 4 KB blocks |
| [src/lru_cache.hpp](src/lru_cache.hpp) | Fixed-capacity `O(1)` LRU cache and set |
| [src/xgb_model.hpp](src/xgb_model.hpp) | Auto-generated C++20 XGBoost inference (60 trees, 14 features) |
| [simulator/dummy_ransom.cpp](simulator/dummy_ransom.cpp) | Safe lab simulator scoped to `C:\RansomLab\Target` |
| [ml/train_and_export.py](ml/train_and_export.py) | Leave-One-Workload-Out validation and C++ tree codegen |
| [ml/collect_and_train.ps1](ml/collect_and_train.ps1) | Automated elevated capture + retrain pipeline |
| [scripts/benchmark.ps1](scripts/benchmark.ps1) | Live `--suspend` detection latency and files-lost benchmark |
| [tests/test_main.cpp](tests/test_main.cpp) | C++ unit test suite (CTest) + `--ml-eval` parity harness |
| [tests/test_ml_parity.py](tests/test_ml_parity.py) | Python vs. C++ inference parity verification |

---

## Build & Test

### Prerequisites
- Windows 10/11 (x64) with MSVC (C++20) and CMake >= 3.20
- Python >= 3.10 with `pip install -r ml/requirements.txt` (for retraining / parity checks)
- Administrator privileges for live ETW sessions (`ransom_watch.exe`)

### Build Release Binaries & Tests
```powershell
cmake -S . -B build
cmake --build build --config Release
```

### Run Unit Tests & ML Parity Checks (No Admin Required)
```powershell
ctest --test-dir build -C Release --output-on-failure
python tests/test_ml_parity.py --exe build/Release/ransom_watch_tests.exe
```

---

## Usage

### CLI Options (`ransom_watch.exe`)
```text
--window-ms <ms>           Sliding window duration in ms (default: 3000)
--rule-threshold <0-100>   Rule score alert threshold; 0 disables rule-only alerts (default: 65)
--ml-threshold <0.0-1.0>   XGBoost probability threshold (default: 0.80)
--filter <path-prefix>     Only monitor paths starting with prefix
--canary-dir <dir>         Deploy hash-verified decoy canaries in dir (repeatable)
--allow-process <name>     Allowlist process name or full path (repeatable)
--strict-signed            Do not require both ML and rule hits for signed binaries
--csv <file>               Write evaluated window features to CSV
--suspend                  Suspend non-protected process trees on alert
-h, --help                 Show help message
```

### Lab Demo (`C:\RansomLab\Target`)
1. Initialize the isolated test directory (200 mixed `.txt`/`.csv`/`.json`/`.docx`/`.xlsx`/`.pdf` files + 3 canaries, ~7 MB):
```powershell
.\build\Release\dummy_ransom.exe --setup
```
2. Start the detector in an **Administrator** terminal:
```powershell
.\build\Release\ransom_watch.exe --filter C:\RansomLab\Target --canary-dir C:\RansomLab\Target --rule-threshold 65 --ml-threshold 0.80 --suspend
```
3. Run a simulated attack in a second terminal (`inplace`, `slow`, `copydelete`, `intermittent`, `mmap`, `norename`, `multithread`, `multiprocess`, or `benign`):
```powershell
.\build\Release\dummy_ransom.exe --mode multiprocess --delay 10
```
4. Clean up suspended simulator processes and reclaim lab disk space:
```powershell
Stop-Process -Name dummy_ransom -Force -ErrorAction SilentlyContinue
.\build\Release\dummy_ransom.exe --cleanup
```

---

## Validation & Benchmarks

### Leave-One-Workload-Out (LOWO) ML Validation (`threshold=0.80`)
Evaluated across **9,313 benign windows** (6 workloads including multi-archive `.zip` compression, build tools, file copies, and normal desktop use) and **2,089 simulated attack windows** (9 workloads including `mmap`, `norename`, `intermittent_sparse`, `multithread`, and `multiprocess`):
- **OOF PR-AUC**: `1.0000`
- **Benign False-Positive Rate**: `0.0000` across all 6 benign workloads (`archive_compress.csv`: `max_p=0.005`, `benign_backup_copy.csv`: `max_p=0.013`, `zip_compress.csv`: `max_p=0.014`, `copies.csv`: `max_p=0.022`, `dev_build.csv`: `max_p=0.103`, `normal_use.csv`: `max_p=0.796`)
- **Attack Recall**: `1.000` on 8/9 attack workloads (`0.995` on `intermittent.csv`)
- **Python vs. C++ Tree Parity**: `max_diff = 1.07e-07` (export) / `7.34e-08` across 375 sampled rows (`tests/test_ml_parity.py`)

### Live Suspension Benchmark (`scripts\benchmark.ps1`)
Measured on Windows 10/11 x64 (`ransom_watch.exe --filter C:\RansomLab\Target --canary-dir C:\RansomLab\Target --rule-threshold 65 --ml-threshold 0.80 --suspend`) against `dummy_ransom.exe` across 203 mixed files (~7 MB corpus, verified via post-run MD5 hashes):

| Scenario | Trigger | Suspended | Detection Latency | Files Modified | Files Saved |
| --- | --- | --- | --- | --- | --- |
| `slow` (60 ms) | `canary` | `true` | 259 ms | 1 / 203 | 99.5% |
| `inplace` (5 ms) | `canary` | `true` | 199 ms | 7 / 203 | 96.6% |
| `norename` (5 ms) | `canary` | `true` | 175 ms | 5 / 203 | 97.5% |
| `mmap` (5 ms) | `canary` | `true` | 253 ms | 10 / 203 | 95.1% |
| `intermittent` (5 ms) | `canary` | `true` | 189 ms | 7 / 203 | 96.6% |
| `copydelete` (5 ms) | `canary` | `true` | 177 ms | 6 / 203 | 97.0% |
| `multiprocess` (10 ms) | `canary` | `true` | 188 ms | 23 / 203 | 88.7% |

Re-run anytime from an **Administrator** PowerShell terminal:
```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\benchmark.ps1
```

---

## Threat Model & Limitations

`ransom-watch` is a **user-mode behavioral detection prototype** intended for defensive research and endpoint telemetry engineering—not a replacement for kernel-mode EDR/AV:
- **Asynchronous Telemetry**: ETW delivers file events after the I/O operation completes, so a fast attacker can modify the first few files before `NtSuspendProcess` halts the tree, and there is no kernel pre-write blocking or automatic file rollback.
- **Privilege Boundary**: Running in user mode without Protected Process Light (PPL) or an ELAM/minifilter driver means malware running as `SYSTEM` or using vulnerable drivers (BYOVD) can terminate `ransom_watch.exe` or stop its ETW session.
- **Evasion Surface**: Ultra-low-rate pacing slower than `--window-ms`, injection into protected system processes (`svchost.exe`, `explorer.exe`), and pure data exfiltration without disk encryption fall outside the current sliding-window model.

---

## Safety Disclaimer
`dummy_ransom.cpp` is strictly constrained to `C:\RansomLab\Target` (enforced by `.ransomlab_ok` sentinel and canonical path checks) for safe local testing only.
