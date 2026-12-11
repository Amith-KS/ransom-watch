[CmdletBinding()]
param(
    [switch]$SkipBuild,
    [switch]$SkipRetrain
)

$ErrorActionPreference = "Stop"

# Require Administrator privileges for Kernel ETW sessions.
$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Error "Run this script from an Administrator PowerShell terminal (required for ETW)."
    exit 1
}

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
Set-Location $RepoRoot

$RansomWatchExe = Join-Path $RepoRoot "build\Release\ransom_watch.exe"
$DummyRansomExe = Join-Path $RepoRoot "build\Release\dummy_ransom.exe"
$VcxprojPath    = Join-Path $RepoRoot "build\ransom_watch.vcxproj"

if (-not (Test-Path $RansomWatchExe) -or -not (Test-Path $DummyRansomExe)) {
    Write-Error "Release binaries not found in build\Release. Build the project first."
    exit 1
}

function Find-PythonExe {
    $cmd = Get-Command python -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $candidates = Get-ChildItem "$env:LOCALAPPDATA\Programs\Python\Python*\python.exe" -ErrorAction SilentlyContinue |
                  Sort-Object FullName -Descending
    if ($candidates) { return $candidates[0].FullName }
    return $null
}

$PythonExe = Find-PythonExe
if (-not $SkipRetrain -and -not $PythonExe) {
    Write-Error "Python interpreter not found. Install Python or pass -SkipRetrain."
    exit 1
}

function Invoke-EtwCapture {
    param(
        [Parameter(Mandatory = $true)][string]$CsvPath,
        [Parameter(Mandatory = $true)][scriptblock]$Workload
    )

    $csvDir = Split-Path -Parent $CsvPath
    if (-not (Test-Path $csvDir)) {
        New-Item -ItemType Directory -Path $csvDir -Force | Out-Null
    }
    if (Test-Path $CsvPath) {
        Remove-Item $CsvPath -Force
    }

    Write-Host "`n[collect] Recording -> $CsvPath" -ForegroundColor Cyan
    $proc = Start-Process -FilePath $RansomWatchExe `
        -ArgumentList @("--filter", "C:\RansomLab\Target", "--csv", $CsvPath, "--rule-threshold", "0", "--ml-threshold", "1.0") `
        -PassThru -WindowStyle Hidden

    try {
        # Give StartTraceW / OpenTraceW time to attach before workload starts.
        Start-Sleep -Milliseconds 900
        if ($proc.HasExited) {
            throw "ransom_watch.exe exited prematurely with code $($proc.ExitCode)."
        }

        & $Workload

        # Allow TraceFlusher (50ms) and worker thread to flush final window rows to CSV.
        Start-Sleep -Milliseconds 1200
    }
    finally {
        if ($proc -and -not $proc.HasExited) {
            Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
            $proc.WaitForExit(3000) | Out-Null
        }
        # Ensure kernel ETW session does not linger after process termination.
        & logman.exe stop RansomWatchETWSession -ets 2>$null | Out-Null
    }

    if (-not (Test-Path $CsvPath)) {
        throw "Expected CSV was not created: $CsvPath"
    }
    $lineCount = (Get-Content $CsvPath).Count
    Write-Host "[collect] Captured $($lineCount - 1) feature rows in $CsvPath" -ForegroundColor Green
    if ($lineCount -le 1) {
        Write-Warning "No feature rows recorded for $CsvPath; removing empty file."
        Remove-Item $CsvPath -Force
    }
}

try {
    # 1. Record realistic attack behaviors
    $ransomModes = @(
        @{ Name = "mmap";         Mode = "mmap";         Delay = 0 },
        @{ Name = "norename";     Mode = "norename";     Delay = 0 },
        @{ Name = "intermittent_sparse"; Mode = "intermittent"; Delay = 0 },
        @{ Name = "multithread";  Mode = "multithread";  Delay = 0 },
        @{ Name = "multiprocess"; Mode = "multiprocess"; Delay = 0 }
    )

    foreach ($item in $ransomModes) {
        & $DummyRansomExe --setup | Out-Null
        $outCsv = Join-Path $RepoRoot "ml\data\ransom\$($item.Name).csv"
        Invoke-EtwCapture -CsvPath $outCsv -Workload {
            & $DummyRansomExe --mode $item.Mode --delay $item.Delay
        }
    }

    # 2. Record high-entropy benign compression workload (multiple .zip archives)
    & $DummyRansomExe --setup | Out-Null
    $zipDir = "C:\RansomLab\Target\zips"
    New-Item -ItemType Directory -Path $zipDir -Force | Out-Null
    $benignZipCsv = Join-Path $RepoRoot "ml\data\benign\archive_compress.csv"
    Invoke-EtwCapture -CsvPath $benignZipCsv -Workload {
        foreach ($folder in (Get-ChildItem "C:\RansomLab\Target\folder_*" -Directory)) {
            $zipOut = Join-Path $zipDir "$($folder.Name).zip"
            Compress-Archive -Path (Join-Path $folder.FullName "*") -DestinationPath $zipOut -Force
        }
    }

    # 3. Record benign backup-copy workload (.bak)
    & $DummyRansomExe --setup | Out-Null
    $benignModeCsv = Join-Path $RepoRoot "ml\data\benign\benign_backup_copy.csv"
    Invoke-EtwCapture -CsvPath $benignModeCsv -Workload {
        & $DummyRansomExe --mode benign
    }
}
finally {
    Write-Host "`n[collect] Cleaning up C:\RansomLab\Target..." -ForegroundColor Yellow
    & $DummyRansomExe --cleanup | Out-Null
}

if (-not $SkipRetrain) {
    Write-Host "`n[train] Retraining XGBoost model and exporting src\xgb_model.hpp..." -ForegroundColor Cyan
    & $PythonExe (Join-Path $RepoRoot "ml\train_and_export.py")
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }

    if (-not $SkipBuild) {
        Write-Host "`n[build] Rebuilding ransom_watch.exe with updated model..." -ForegroundColor Cyan
        $msbuild = Get-Command MSBuild.exe -ErrorAction SilentlyContinue
        if ($msbuild) {
            & $msbuild.Source $VcxprojPath /p:Configuration=Release /p:Platform=x64 /p:TrackFileAccess=false /nologo
            if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        } else {
            $cmake = "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
            & $cmake --build (Join-Path $RepoRoot "build") --config Release --target ransom_watch -- /nologo
            if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
        }
    }
}

Write-Host "`n[done] Dataset collection, retraining, and build complete." -ForegroundColor Green
