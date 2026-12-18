<#
.SYNOPSIS
    FARSIDE DRIFT - Single-Command Windows Master Pipeline (Inspect -> Sync -> Level -> Build -> 30m Soak -> Capture)
.DESCRIPTION
    Orchestrates all 6 Windows automation scripts in order on DESKTOP-CIOST8O without
    ever modifying the original F:\ graduation project:
      1. 00_inspect_rig_env.ps1                  (hardware, UE 5.5, MSVC, Android SDK/NDK, F:\ read-only check)
      2. 01_sync_and_configure_project.ps1       (robocopy to G:\PICO_Moon_2026\FarsideDrift, inject C++, isolate DLSS/Streamline)
      3. 03_build_win64_and_pico_apk.ps1         (UBT compile + 02_editor_setup_farside_level.py + RunUAT Win64 & Android APK)
      4. 04_run_30min_soak_test.ps1              (30-minute uninterrupted runtime test + telemetry + Windows captures)
      5. 05_capture_live_ue_and_terminal.ps1     (collect native UE 5.5 GPU screenshots, interactive capture, verbatim logs + SHA-256)
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\RUN_ALL_ON_WINDOWS.ps1
    powershell -ExecutionPolicy Bypass -File .\RUN_ALL_ON_WINDOWS.ps1 -BuildTarget Win64 -SoakMinutes 5
#>
[CmdletBinding()]
param(
    [ValidateSet("All", "Win64", "Android")]
    [string]$BuildTarget = "All",
    [ValidateSet("Development", "Shipping")]
    [string]$BuildConfig = "Development",
    [int]$SoakMinutes = 30,
    [switch]$SkipSoak,
    [switch]$SkipAndroidFallbackOnWin64Pass
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$auditDir = "G:\PICO_Moon_2026\audit"
New-Item -ItemType Directory -Path $auditDir -Force | Out-Null
$masterLog = Join-Path $auditDir ("master_pipeline_" + (Get-Date -Format "yyyyMMdd_HHmmss") + ".log")

Start-Transcript -Path $masterLog -Force | Out-Null
$stageResults = [ordered]@{}

try {
    Write-Host "============================================================" -ForegroundColor Cyan
    Write-Host " FARSIDE DRIFT - WINDOWS MASTER PIPELINE START ($(Get-Date -Format o))" -ForegroundColor Cyan
    Write-Host "============================================================" -ForegroundColor Cyan

    Write-Host "`n[STAGE 1/5] Environment Inspection (00_inspect_rig_env.ps1)..." -ForegroundColor Yellow
    & (Join-Path $scriptDir "00_inspect_rig_env.ps1")
    $stageResults["00_inspect_rig_env"] = "OK (exit=$LASTEXITCODE)"

    Write-Host "`n[STAGE 2/5] Project Sync, C++ Injection & OpenXR Config (01_sync_and_configure_project.ps1)..." -ForegroundColor Yellow
    & (Join-Path $scriptDir "01_sync_and_configure_project.ps1")
    $stageResults["01_sync_and_configure_project"] = "OK (exit=$LASTEXITCODE)"

    Write-Host "`n[STAGE 3/5] Level Assembly + Build/Package ($BuildTarget / $BuildConfig)..." -ForegroundColor Yellow
    if ($BuildTarget -eq "All") {
        # Always build Win64 first so playable desktop build & 30m soak are guaranteed even if Android SDK needs attention
        & (Join-Path $scriptDir "03_build_win64_and_pico_apk.ps1") -Target Win64 -Config $BuildConfig -RunLevelSetupBeforeCook
        $stageResults["03_build_win64"] = "OK (exit=$LASTEXITCODE)"
        try {
            & (Join-Path $scriptDir "03_build_win64_and_pico_apk.ps1") -Target Android -Config $BuildConfig
            $stageResults["03_build_android_apk"] = "OK (exit=$LASTEXITCODE)"
        } catch {
            $stageResults["03_build_android_apk"] = "FAILED: $($_.Exception.Message)"
            Write-Warning "Android APK build failed (Win64 succeeded): $($_.Exception.Message)"
            if (-not $SkipAndroidFallbackOnWin64Pass) {
                Write-Warning "Continuing to Win64 30-min soak test so desktop verification and UE screenshots are preserved."
            }
        }
    } else {
        & (Join-Path $scriptDir "03_build_win64_and_pico_apk.ps1") -Target $BuildTarget -Config $BuildConfig -RunLevelSetupBeforeCook
        $stageResults["03_build_$BuildTarget"] = "OK (exit=$LASTEXITCODE)"
    }

    if (-not $SkipSoak -and $BuildTarget -ne "Android") {
        Write-Host "`n[STAGE 4/5] Continuous Stability Soak Test (${SoakMinutes} min)..." -ForegroundColor Yellow
        & (Join-Path $scriptDir "04_run_30min_soak_test.ps1") -DurationMinutes $SoakMinutes
        $stageResults["04_soak_test"] = "OK (exit=$LASTEXITCODE)"
    } else {
        $stageResults["04_soak_test"] = "SKIPPED"
    }

    Write-Host "`n[STAGE 5/5] Real UE 5.5 Screenshots & Verbatim Terminal Evidence Staging..." -ForegroundColor Yellow
    & (Join-Path $scriptDir "05_capture_live_ue_and_terminal.ps1") -CaptureInteractiveDesktop
    $stageResults["05_capture_evidence"] = "OK (exit=$LASTEXITCODE)"
}
finally {
    $summaryPath = Join-Path $auditDir "master_pipeline_summary.json"
    [PSCustomObject]@{
        finished_utc = (Get-Date).ToUniversalTime().ToString("o")
        computer = $env:COMPUTERNAME
        master_log = $masterLog
        stages = $stageResults
    } | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $summaryPath -Encoding UTF8
    try { Stop-Transcript | Out-Null } catch {}
    Write-Host "`nSummary written to: $summaryPath" -ForegroundColor Green
}
