[CmdletBinding()]
param(
    [int]$TimeoutSec = 15
)

$ErrorActionPreference = "Stop"

$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Error "Run this benchmark script from an Administrator PowerShell terminal (required for ETW)."
    exit 1
}

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
Set-Location $RepoRoot

$RansomWatchExe = Join-Path $RepoRoot "build\Release\ransom_watch.exe"
$DummyRansomExe = Join-Path $RepoRoot "build\Release\dummy_ransom.exe"

if (-not (Test-Path $RansomWatchExe) -or -not (Test-Path $DummyRansomExe)) {
    Write-Error "Release binaries not found in build\Release. Build the project first."
    exit 1
}

function Get-TargetSnapshot {
    $snap = @{}
    Get-ChildItem "C:\RansomLab\Target" -Recurse -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -ne ".ransomlab_ok" -and $_.Name -notlike "*_rw_canary.txt" } |
        ForEach-Object {
            $snap[$_.FullName] = (Get-FileHash -Path $_.FullName -Algorithm MD5).Hash
        }
    return $snap
}

function Count-ModifiedFiles {
    param([hashtable]$Baseline)
    $modified = 0
    foreach ($kv in $Baseline.GetEnumerator()) {
        if (-not (Test-Path $kv.Key)) {
            $modified++
            continue
        }
        $h = (Get-FileHash -Path $kv.Key -Algorithm MD5 -ErrorAction SilentlyContinue).Hash
        if ($h -ne $kv.Value) {
            $modified++
        }
    }
    return $modified
}

$scenarios = @(
    @{ Label = "slow (60ms)";         Mode = "slow";         Delay = 60 },
    @{ Label = "inplace (5ms)";       Mode = "inplace";      Delay = 5  },
    @{ Label = "norename (5ms)";      Mode = "norename";     Delay = 5  },
    @{ Label = "mmap (5ms)";          Mode = "mmap";         Delay = 5  },
    @{ Label = "intermittent (5ms)";  Mode = "intermittent"; Delay = 5  },
    @{ Label = "copydelete (5ms)";    Mode = "copydelete";   Delay = 5  },
    @{ Label = "multiprocess (10ms)"; Mode = "multiprocess"; Delay = 10 }
)

$results = @()

try {
    foreach ($sc in $scenarios) {
        Stop-Process -Name dummy_ransom -Force -ErrorAction SilentlyContinue
        Stop-Process -Name ransom_watch -Force -ErrorAction SilentlyContinue
        & logman.exe stop RansomWatchETWSession -ets 2>$null | Out-Null

        & $DummyRansomExe --setup | Out-Null
        $baseline = Get-TargetSnapshot
        $totalFiles = $baseline.Count

        $logFile = [System.IO.Path]::GetTempFileName()
        $errFile = [System.IO.Path]::GetTempFileName()
        $watchProc = $null
        $simProc = $null

        try {
            $watchProc = Start-Process -FilePath $RansomWatchExe `
                -ArgumentList @("--filter", "C:\RansomLab\Target", "--canary-dir", "C:\RansomLab\Target", "--rule-threshold", "65", "--ml-threshold", "0.80", "--suspend") `
                -RedirectStandardOutput $logFile -RedirectStandardError $errFile -PassThru -WindowStyle Hidden

            # Wait for ETW session to report active
            $readyDeadline = (Get-Date).AddSeconds(5)
            $ready = $false
            while ((Get-Date) -lt $readyDeadline) {
                if ($watchProc.HasExited) {
                    $errText = Get-Content $errFile -Raw -ErrorAction SilentlyContinue
                    throw "ransom_watch.exe exited early ($($watchProc.ExitCode)): $errText"
                }
                $txt = Get-Content $logFile -Raw -ErrorAction SilentlyContinue
                if ($txt -and $txt.Contains("ETW session active")) {
                    $ready = $true
                    break
                }
                Start-Sleep -Milliseconds 50
            }
            if (-not $ready) {
                throw "Timed out waiting for ETW session to start."
            }

            $sw = [System.Diagnostics.Stopwatch]::StartNew()
            $simProc = Start-Process -FilePath $DummyRansomExe `
                -ArgumentList @("--mode", $sc.Mode, "--delay", "$($sc.Delay)") `
                -PassThru -WindowStyle Hidden

            $alertLine = $null
            $alertMs = $null
            $deadline = (Get-Date).AddSeconds($TimeoutSec)
            while ((Get-Date) -lt $deadline) {
                $lines = Get-Content $logFile -ErrorAction SilentlyContinue
                if ($lines) {
                    $hit = $lines | Where-Object { $_ -like '*"alert":"ransomware_behavior"*' } | Select-Object -First 1
                    if ($hit) {
                        $alertMs = [math]::Round($sw.Elapsed.TotalMilliseconds, 0)
                        $alertLine = $hit
                        break
                    }
                }
                if ($simProc.HasExited) {
                    # Give ETW 300ms to flush after fast exit
                    Start-Sleep -Milliseconds 300
                    $lines = Get-Content $logFile -ErrorAction SilentlyContinue
                    $hit = $lines | Where-Object { $_ -like '*"alert":"ransomware_behavior"*' } | Select-Object -First 1
                    if ($hit) {
                        $alertMs = [math]::Round($sw.Elapsed.TotalMilliseconds, 0)
                        $alertLine = $hit
                    }
                    break
                }
                Start-Sleep -Milliseconds 15
            }

            # Allow NtSuspendProcess to take effect before inspecting disk
            Start-Sleep -Milliseconds 150
            Stop-Process -Name dummy_ransom -Force -ErrorAction SilentlyContinue
            if ($simProc -and -not $simProc.HasExited) {
                $simProc.WaitForExit(2000) | Out-Null
            }

            $touched = Count-ModifiedFiles -Baseline $baseline
            $savedPct = if ($totalFiles -gt 0) { [math]::Round((($totalFiles - $touched) / $totalFiles) * 100.0, 1) } else { 0 }

            $reason = "-"
            $suspended = $false
            $mlProb = "-"
            if ($alertLine) {
                $obj = $alertLine | ConvertFrom-Json
                $reason = $obj.reason
                $suspended = [bool]$obj.suspended
                $mlProb = "{0:N4}" -f [double]$obj.ml_prob
            }

            $results += [PSCustomObject]@{
                Scenario   = $sc.Label
                Detected   = [bool]($null -ne $alertLine)
                Reason     = $reason
                Suspended  = $suspended
                LatencyMs  = if ($null -ne $alertMs) { $alertMs } else { -1 }
                FilesLost  = "$touched / $totalFiles"
                SavedPct   = "$savedPct%"
                MlProb     = $mlProb
            }
        }
        finally {
            Stop-Process -Name dummy_ransom -Force -ErrorAction SilentlyContinue
            if ($watchProc -and -not $watchProc.HasExited) {
                Stop-Process -Id $watchProc.Id -Force -ErrorAction SilentlyContinue
                $watchProc.WaitForExit(2000) | Out-Null
            }
            & logman.exe stop RansomWatchETWSession -ets 2>$null | Out-Null
            Remove-Item $logFile, $errFile -Force -ErrorAction SilentlyContinue
        }
    }
}
finally {
    Stop-Process -Name dummy_ransom -Force -ErrorAction SilentlyContinue
    & $DummyRansomExe --cleanup | Out-Null
}

Write-Host "`n=== Ransom-Watch Suspension Benchmark ===" -ForegroundColor Cyan
$results | Format-Table -AutoSize

Write-Host "`nMarkdown table for README.md:" -ForegroundColor Yellow
Write-Host "| Scenario | Reason | Suspended | Detection Latency | Files Modified | Files Saved |"
Write-Host "| --- | --- | --- | --- | --- | --- |"
foreach ($r in $results) {
    $lat = if ($r.LatencyMs -ge 0) { "$($r.LatencyMs) ms" } else { "timeout" }
    Write-Host "| $($r.Scenario) | ``$($r.Reason)`` | $($r.Suspended) | $lat | $($r.FilesLost) | $($r.SavedPct) |"
}
