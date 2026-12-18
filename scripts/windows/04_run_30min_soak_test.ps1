<#
.SYNOPSIS
    FARSIDE DRIFT - 30-Minute Continuous Runtime Soak Test & Forensic Capture Runner
.DESCRIPTION
    Executes the official PICO Space Program 2026 30-minute continuous stability gate
    on the packaged Win64 build:
      1. Launches packaged Win64 build with:
           -windowed -ResX=1920 -ResY=1080 -nohmd -FarsideSoakTest -SoakMinutes=30 -log
      2. Resolves and monitors the real UE game process PID every 15 seconds:
           Responding, WorkingSet64 MB, PrivateMemorySize64 MB, TotalProcessorTime,
           thread/handle counts, and memory drift slope (MB/min).
      3. Captures real Windows desktop/game-window PNG screenshots at T+1m, T+10m,
           T+20m, and T+29m using .NET System.Drawing CopyFromScreen (with SHA-256).
      4. Gracefully terminates after completion, reads Saved/SoakTest/soak_summary.json,
           audits UE logs and Saved/Crashes for Fatal error / Ensure / Crash / GPU hang.
      5. Emits structured soak_verdict.json and human-readable SOAK_TEST_REPORT.md.
.NOTES
    Competition : PICO Space Program 2026 (China Region) - FARSIDE DRIFT
    Honesty Rule: Reports ONLY real observed runtime telemetry. Win64 -nohmd soak
                  validates engine/C++/memory/loop stability; standalone headset run
                  remains [PENDING HEADSET TEST] until executed on PICO 4 Ultra.
    Compatibility: Windows PowerShell 5.1 & PowerShell 7+
#>

[CmdletBinding()]
param(
    [string]$ExePath = "",
    [string]$BuildsRoot = "G:\PICO_Moon_2026\builds",
    [string]$WorkingProjectDir = "G:\PICO_Moon_2026\FarsideDrift",
    [string]$AuditRoot = "G:\PICO_Moon_2026\audit",
    [int]$DurationMinutes = 30,
    [int]$SampleIntervalSeconds = 15,
    [int]$ResX = 1920,
    [int]$ResY = 1080,
    [double[]]$ScreenshotMinutes = @(),
    [int]$SoakCompletionGraceSeconds = 90,
    [int]$GracefulExitTimeoutSeconds = 30,
    [int]$MaxConsecutiveUnresponsive = 3
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

try {
    [Console]::InputEncoding  = [System.Text.UTF8Encoding]::new($false)
    [Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
    $OutputEncoding           = [System.Text.UTF8Encoding]::new($false)
} catch {}

# ----------------------------------------------------------------------------
# Load .NET Drawing / Forms & Win32 Window Rect Helper
# ----------------------------------------------------------------------------
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms

if (-not ("FarsideWin32Capture" -as [type])) {
    Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;

public static class FarsideWin32Capture
{
    [StructLayout(LayoutKind.Sequential)]
    public struct RECT
    {
        public int Left;
        public int Top;
        public int Right;
        public int Bottom;
    }

    [DllImport("user32.dll")]
    public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);

    [DllImport("user32.dll")]
    public static extern bool IsIconic(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);

    [DllImport("user32.dll")]
    public static extern bool SetForegroundWindow(IntPtr hWnd);
}
"@
}

# ----------------------------------------------------------------------------
# Helpers
# ----------------------------------------------------------------------------
function Write-Utf8NoBom {
    param(
        [Parameter(Mandatory = $true)][string]$Path,
        [Parameter(Mandatory = $true)][string]$Content
    )
    $parent = Split-Path -Path $Path -Parent
    if (-not [string]::IsNullOrWhiteSpace($parent) -and -not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    $enc = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($Path, $Content, $enc)
}

function Resolve-PackagedWin64Exe {
    param(
        [string]$ExplicitExe,
        [string]$BuildsDir
    )
    if (-not [string]::IsNullOrWhiteSpace($ExplicitExe)) {
        if (-not (Test-Path -LiteralPath $ExplicitExe)) {
            throw "Specified -ExePath does not exist: $ExplicitExe"
        }
        return (Resolve-Path -LiteralPath $ExplicitExe).Path
    }

    $manifestPath = Join-Path $BuildsDir "build_manifest.json"
    if (Test-Path -LiteralPath $manifestPath) {
        try {
            $m = Get-Content -LiteralPath $manifestPath -Raw -Encoding UTF8 | ConvertFrom-Json
            if ($null -ne $m.artifacts -and $null -ne $m.artifacts.win64) {
                $gameBin = $m.artifacts.win64 | Where-Object { $_.role -eq "win64_game_binary" -and (Test-Path -LiteralPath $_.path) } | Select-Object -First 1
                if ($null -ne $gameBin) { return $gameBin.path }
                $launcher = $m.artifacts.win64 | Where-Object { $_.role -eq "win64_launcher_exe" -and (Test-Path -LiteralPath $_.path) } | Select-Object -First 1
                if ($null -ne $launcher) { return $launcher.path }
            }
        } catch {}
    }

    foreach ($sub in @("Win64_Development", "Win64_Shipping")) {
        $candDir = Join-Path $BuildsDir $sub
        if (Test-Path -LiteralPath $candDir) {
            $innerBin = Get-ChildItem -LiteralPath $candDir -Filter "*.exe" -Recurse -ErrorAction SilentlyContinue |
                Where-Object { $_.FullName -match '\\Binaries\\Win64\\' -and $_.Name -notmatch 'CrashReportClient|UnrealCEFSubProcess|EpicWebHelper' } |
                Sort-Object LastWriteTime -Descending | Select-Object -First 1
            if ($null -ne $innerBin) { return $innerBin.FullName }

            $rootBin = Get-ChildItem -LiteralPath $candDir -Filter "*.exe" -Recurse -ErrorAction SilentlyContinue |
                Where-Object { $_.Name -notmatch 'CrashReportClient|UnrealCEFSubProcess|EpicWebHelper' } |
                Sort-Object LastWriteTime -Descending | Select-Object -First 1
            if ($null -ne $rootBin) { return $rootBin.FullName }
        }
    }

    throw "Could not auto-locate packaged Win64 .exe in $BuildsDir. Pass -ExePath explicitly or run 03_build_win64_and_pico_apk.ps1 -Target Win64 first."
}

function Resolve-RealGameProcess {
    param(
        [Parameter(Mandatory = $true)][System.Diagnostics.Process]$LaunchedProc,
        [int]$WaitSeconds = 12
    )
    # UE packaged root launcher (.exe) spawns a child binary under Binaries\Win64\.
    # Wait briefly to see if a child UE process appears; otherwise monitor LaunchedProc directly.
    $deadline = (Get-Date).AddSeconds($WaitSeconds)
    while ((Get-Date) -lt $deadline) {
        try {
            $children = @(Get-CimInstance -ClassName Win32_Process -Filter ("ParentProcessId = {0}" -f $LaunchedProc.Id) -ErrorAction SilentlyContinue |
                Where-Object { $_.Name -notmatch 'CrashReportClient|conhost' })
            if ($children.Count -gt 0) {
                $childPid = [int]$children[0].ProcessId
                $childProc = Get-Process -Id $childPid -ErrorAction SilentlyContinue
                if ($null -ne $childProc) {
                    return $childProc
                }
            }
        } catch {}

        try {
            $LaunchedProc.Refresh()
            if ($LaunchedProc.HasExited) { break }
            if ($LaunchedProc.MainWindowHandle -ne [IntPtr]::Zero -and $LaunchedProc.WorkingSet64 -gt 150MB) {
                return $LaunchedProc
            }
        } catch {}

        Start-Sleep -Milliseconds 500
    }
    return $LaunchedProc
}

function Capture-SoakScreenshot {
    param(
        [Parameter(Mandatory = $true)][System.Diagnostics.Process]$Process,
        [Parameter(Mandatory = $true)][string]$OutPngPath,
        [Parameter(Mandatory = $true)][string]$Label
    )
    $meta = [ordered]@{
        label      = $Label
        timestamp  = (Get-Date).ToString("yyyy-MM-ddTHH:mm:ssK")
        path       = $OutPngPath
        captured   = $false
        mode       = $null
        width      = 0
        height     = 0
        size_bytes = 0
        sha256     = $null
        error      = $null
    }

    try {
        $parent = Split-Path -Path $OutPngPath -Parent
        if (-not (Test-Path -LiteralPath $parent)) {
            New-Item -ItemType Directory -Path $parent -Force | Out-Null
        }

        $captureRect = [System.Drawing.Rectangle]::Empty
        $mode = "primary_screen_fallback"

        try {
            $Process.Refresh()
            $hwnd = $Process.MainWindowHandle
            if ($hwnd -ne [IntPtr]::Zero) {
                if ([FarsideWin32Capture]::IsIconic($hwnd)) {
                    [void][FarsideWin32Capture]::ShowWindow($hwnd, 9) # SW_RESTORE
                    Start-Sleep -Milliseconds 250
                }
                [void][FarsideWin32Capture]::SetForegroundWindow($hwnd)
                Start-Sleep -Milliseconds 150

                $winRect = New-Object FarsideWin32Capture+RECT
                if ([FarsideWin32Capture]::GetWindowRect($hwnd, [ref]$winRect)) {
                    $w = $winRect.Right - $winRect.Left
                    $h = $winRect.Bottom - $winRect.Top
                    if ($w -ge 320 -and $h -ge 200) {
                        $captureRect = New-Object System.Drawing.Rectangle($winRect.Left, $winRect.Top, $w, $h)
                        $mode = "game_window_rect"
                    }
                }
            }
        } catch {}

        if ($captureRect.IsEmpty) {
            $screenBounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
            $captureRect = $screenBounds
            $mode = "primary_screen_fallback"
        }

        $bitmap = New-Object System.Drawing.Bitmap($captureRect.Width, $captureRect.Height, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        try {
            $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
            try {
                $graphics.CopyFromScreen(
                    $captureRect.Left,
                    $captureRect.Top,
                    0,
                    0,
                    $captureRect.Size,
                    [System.Drawing.CopyPixelOperation]::SourceCopy
                )
            } finally {
                $graphics.Dispose()
            }
            $bitmap.Save($OutPngPath, [System.Drawing.Imaging.ImageFormat]::Png)
        } finally {
            $bitmap.Dispose()
        }

        $fi = Get-Item -LiteralPath $OutPngPath
        $hash = (Get-FileHash -LiteralPath $OutPngPath -Algorithm SHA256).Hash.ToLowerInvariant()
        $meta.captured   = $true
        $meta.mode       = $mode
        $meta.width      = $captureRect.Width
        $meta.height     = $captureRect.Height
        $meta.size_bytes = $fi.Length
        $meta.sha256     = $hash
    } catch {
        $meta.error = $_.Exception.Message
    }

    return $meta
}

function Find-NewestFileAfter {
    param(
        [string[]]$CandidatePaths,
        [datetime]$NotBefore
    )
    $hits = @()
    foreach ($p in $CandidatePaths) {
        if (-not [string]::IsNullOrWhiteSpace($p) -and (Test-Path -LiteralPath $p)) {
            $fi = Get-Item -LiteralPath $p
            if ($fi.LastWriteTime -ge $NotBefore.AddSeconds(-5)) {
                $hits += $fi
            }
        }
    }
    if ($hits.Count -gt 0) {
        return ($hits | Sort-Object LastWriteTime -Descending | Select-Object -First 1).FullName
    }
    return $null
}

# ============================================================================
# Setup Run Directory & Capture Schedule
# ============================================================================
$resolvedExe = Resolve-PackagedWin64Exe -ExplicitExe $ExePath -BuildsDir $BuildsRoot
$exeHash = (Get-FileHash -LiteralPath $resolvedExe -Algorithm SHA256).Hash.ToLowerInvariant()
$exeDir = Split-Path -Path $resolvedExe -Parent

$runStamp = (Get-Date).ToString("yyyyMMdd_HHmmss")
$runDir = Join-Path $AuditRoot ("soak_runs\" + $runStamp)
$shotsDir = Join-Path $runDir "screenshots"
New-Item -ItemType Directory -Path $shotsDir -Force | Out-Null

$ueLogPath = Join-Path $runDir "ue_soak_runtime.log"
$telemetryCsvPath = Join-Path $runDir "telemetry_samples.csv"

# Default official screenshot schedule: T+1m, T+10m, T+20m, T+29m for 30m soak
if ($ScreenshotMinutes.Count -eq 0) {
    if ($DurationMinutes -ge 30) {
        $ScreenshotMinutes = @(1, 10, 20, 29)
    } else {
        $ScreenshotMinutes = @(
            [math]::Max(0.25, [math]::Round($DurationMinutes * 0.10, 2)),
            [math]::Round($DurationMinutes * 0.35, 2),
            [math]::Round($DurationMinutes * 0.65, 2),
            [math]::Max(0.50, [math]::Round($DurationMinutes * 0.92, 2))
        )
    }
}

$targetSeconds = $DurationMinutes * 60.0

Write-Host ""
Write-Host ("=" * 76) -ForegroundColor Cyan
Write-Host ("  FARSIDE DRIFT - {0}-Minute Continuous Soak Test" -f $DurationMinutes) -ForegroundColor Cyan
Write-Host ("=" * 76) -ForegroundColor Cyan
Write-Host ("Executable   : {0}" -f $resolvedExe) -ForegroundColor White
Write-Host ("EXE SHA-256  : {0}" -f $exeHash) -ForegroundColor Gray
Write-Host ("Resolution   : {0}x{1} (windowed, -nohmd)" -f $ResX, $ResY) -ForegroundColor Gray
Write-Host ("Sample Rate  : every {0}s | Shots at T+[{1}]m" -f $SampleIntervalSeconds, ($ScreenshotMinutes -join ", ")) -ForegroundColor Gray
Write-Host ("Run Output   : {0}" -f $runDir) -ForegroundColor Gray

# ============================================================================
# Launch Packaged Win64 Build
# ============================================================================
$launchArgs = @(
    "-windowed",
    "-ResX=$ResX",
    "-ResY=$ResY",
    "-nohmd",
    "-FarsideSoakTest",
    "-SoakMinutes=$DurationMinutes",
    "-SoakQuitOnComplete",
    "-log",
    "-abslog=`"$ueLogPath`""
)

$runStartTime = Get-Date
$runStartUtc  = [DateTime]::UtcNow
Write-Host ("[LAUNCH] Starting process at {0}..." -f $runStartTime.ToString("yyyy-MM-dd HH:mm:ss")) -ForegroundColor Green

$launchedProc = Start-Process -FilePath $resolvedExe -ArgumentList ($launchArgs -join " ") -WorkingDirectory $exeDir -PassThru
$gameProc = Resolve-RealGameProcess -LaunchedProc $launchedProc -WaitSeconds 12
Write-Host ("[TRACK ] Monitoring UE Game PID={0} ({1})" -f $gameProc.Id, $gameProc.ProcessName) -ForegroundColor Green

# Initialize CSV header
$csvHeader = "timestamp_iso,elapsed_sec,pid,alive,responding,working_set_mb,private_mb,cpu_total_sec,thread_count,handle_count,window_title"
Write-Utf8NoBom -Path $telemetryCsvPath -Content ($csvHeader + "`r`n")

$samples = New-Object System.Collections.ArrayList
$screenshots = New-Object System.Collections.ArrayList
$shotTaken = @{}
foreach ($m in $ScreenshotMinutes) { $shotTaken[$m] = $false }

$consecutiveUnresponsive = 0
$maxConsecutiveUnresponsiveObserved = 0
$unresponsiveSampleCount = 0
$prematureExit = $false
$prematureExitCode = $null
$sw = [System.Diagnostics.Stopwatch]::StartNew()

# ============================================================================
# Continuous Telemetry & Screenshot Loop
# ============================================================================
while ($sw.Elapsed.TotalSeconds -lt $targetSeconds) {
    $elapsedSec = [math]::Round($sw.Elapsed.TotalSeconds, 1)
    $nowIso = (Get-Date).ToString("yyyy-MM-ddTHH:mm:ssK")

    $alive = $false
    $responding = $false
    $wsMb = 0.0
    $privMb = 0.0
    $cpuSec = 0.0
    $threads = 0
    $handles = 0
    $winTitle = ""

    try {
        $gameProc.Refresh()
        $alive = -not $gameProc.HasExited
        if ($alive) {
            $responding = [bool]$gameProc.Responding
            $wsMb       = [math]::Round(($gameProc.WorkingSet64 / 1MB), 2)
            $privMb     = [math]::Round(($gameProc.PrivateMemorySize64 / 1MB), 2)
            $cpuSec     = [math]::Round($gameProc.TotalProcessorTime.TotalSeconds, 2)
            $threads    = $gameProc.Threads.Count
            $handles    = $gameProc.HandleCount
            $winTitle   = ($gameProc.MainWindowTitle -replace '[\r\n,"]', ' ').Trim()
        } else {
            $prematureExitCode = $gameProc.ExitCode
        }
    } catch {
        $alive = $false
    }

    $sample = [ordered]@{
        timestamp_iso  = $nowIso
        elapsed_sec    = $elapsedSec
        pid            = $gameProc.Id
        alive          = $alive
        responding     = $responding
        working_set_mb = $wsMb
        private_mb     = $privMb
        cpu_total_sec  = $cpuSec
        thread_count   = $threads
        handle_count   = $handles
        window_title   = $winTitle
    }
    [void]$samples.Add($sample)

    $csvLine = '{0},{1},{2},{3},{4},{5},{6},{7},{8},{9},"{10}"' -f `
        $nowIso, $elapsedSec, $gameProc.Id, $alive, $responding, $wsMb, $privMb, $cpuSec, $threads, $handles, $winTitle
    [System.IO.File]::AppendAllText($telemetryCsvPath, $csvLine + "`r`n", (New-Object System.Text.UTF8Encoding($false)))

    if (-not $alive) {
        # Allow self-exit within final 15 seconds if C++ soak timer ended slightly early
        if ($elapsedSec -lt ($targetSeconds - 15.0)) {
            $prematureExit = $true
            Write-Host ("[FAIL] Process exited prematurely at T+{0:N1}s (exit code={1})!" -f $elapsedSec, $prematureExitCode) -ForegroundColor Red
        } else {
            Write-Host ("[INFO] Process completed cleanly near target duration at T+{0:N1}s (exit code={1})." -f $elapsedSec, $prematureExitCode) -ForegroundColor Green
        }
        break
    }

    if (-not $responding) {
        $consecutiveUnresponsive++
        $unresponsiveSampleCount++
        if ($consecutiveUnresponsive -gt $maxConsecutiveUnresponsiveObserved) {
            $maxConsecutiveUnresponsiveObserved = $consecutiveUnresponsive
        }
        Write-Host ("[WARN] T+{0,6:N1}s | NOT RESPONDING (streak={1}) | WS={2:N1}MB | CPU={3:N1}s" -f $elapsedSec, $consecutiveUnresponsive, $wsMb, $cpuSec) -ForegroundColor Yellow
    } else {
        $consecutiveUnresponsive = 0
        Write-Host ("[OK  ] T+{0,6:N1}s | Responding=True | WS={1:N1}MB | Priv={2:N1}MB | CPU={3:N1}s | Thr={4}" -f $elapsedSec, $wsMb, $privMb, $cpuSec, $threads) -ForegroundColor Gray
    }

    # Scheduled Screenshot Captures (T+1m, T+10m, T+20m, T+29m)
    foreach ($shotMin in $ScreenshotMinutes) {
        if (-not $shotTaken[$shotMin] -and $elapsedSec -ge ($shotMin * 60.0)) {
            $shotTaken[$shotMin] = $true
            $tag = ("T{0:00}m" -f [int][math]::Round($shotMin))
            if ($shotMin -ne [math]::Floor($shotMin)) {
                $tag = ("T{0}m" -f ($shotMin.ToString().Replace(".", "_")))
            }
            $pngPath = Join-Path $shotsDir ("soak_" + $tag + ".png")
            $shotMeta = Capture-SoakScreenshot -Process $gameProc -OutPngPath $pngPath -Label $tag
            [void]$screenshots.Add($shotMeta)
            if ($shotMeta.captured) {
                Write-Host ("[SHOT] Captured {0} ({1}x{2}, {3}) -> {4}" -f $tag, $shotMeta.width, $shotMeta.height, $shotMeta.mode, $pngPath) -ForegroundColor Cyan
            } else {
                Write-Host ("[WARN] Screenshot {0} failed: {1}" -f $tag, $shotMeta.error) -ForegroundColor Yellow
            }
        }
    }

    $remainingSec = $targetSeconds - $sw.Elapsed.TotalSeconds
    if ($remainingSec -le 0) { break }
    $sleepSec = [math]::Min($SampleIntervalSeconds, [math]::Ceiling($remainingSec))
    Start-Sleep -Seconds $sleepSec
}

$sw.Stop()
$totalElapsedSec = [math]::Round($sw.Elapsed.TotalSeconds, 2)

# ============================================================================
# Graceful Shutdown (Allow UFarsideSoakTestSubsystem to Complete & Self-Exit)
# ============================================================================
$shutdownMode = "already_exited"
$finalExitCode = $prematureExitCode

try {
    $gameProc.Refresh()
    if (-not $gameProc.HasExited) {
        Write-Host ("[STOP] Wall-clock target reached ({0:N1}s). Allowing up to {1}s for UFarsideSoakTestSubsystem (-SoakQuitOnComplete) to finish flush & self-exit..." -f $totalElapsedSec, $SoakCompletionGraceSeconds) -ForegroundColor Cyan
        if ($gameProc.WaitForExit($SoakCompletionGraceSeconds * 1000)) {
            $shutdownMode = "self_exit"
            $finalExitCode = $gameProc.ExitCode
        } else {
            Write-Host "[STOP] Requesting graceful window close (CloseMainWindow)..." -ForegroundColor Cyan
            [void]$gameProc.CloseMainWindow()
            if ($gameProc.WaitForExit($GracefulExitTimeoutSeconds * 1000)) {
                $shutdownMode = "graceful_wm_close"
                $finalExitCode = $gameProc.ExitCode
            } else {
                Write-Host "[WARN] Process did not exit within timeout; terminating with Stop-Process -Force." -ForegroundColor Yellow
                Stop-Process -Id $gameProc.Id -Force -ErrorAction SilentlyContinue
                $shutdownMode = "forced_kill"
                $finalExitCode = -1
            }
        }
    } else {
        $shutdownMode = if ($prematureExit) { "premature_exit" } else { "self_exit" }
        $finalExitCode = $gameProc.ExitCode
    }
} catch {}

# Ensure launcher process is also cleaned up if separate
if ($launchedProc.Id -ne $gameProc.Id) {
    try {
        $launchedProc.Refresh()
        if (-not $launchedProc.HasExited) {
            Stop-Process -Id $launchedProc.Id -Force -ErrorAction SilentlyContinue
        }
    } catch {}
}

# ============================================================================
# Post-Run Forensic Audit: soak_summary.json + UE Logs + Crash Dumps
# ============================================================================
Write-Host ""
Write-Host "==> Running Post-Soak Forensic Audit..." -ForegroundColor Cyan

# 1. Locate Saved/SoakTest/soak_summary.json across packaged / LocalAppData / working dir
$packagedRoot = Split-Path -Path $exeDir -Parent
if ($exeDir -match '\\Binaries\\Win64$') {
    $packagedRoot = Split-Path -Path (Split-Path -Path $exeDir -Parent) -Parent
}
$projGuess = [System.IO.Path]::GetFileNameWithoutExtension($resolvedExe) -replace '-Win64-(Shipping|Development)$', ''

$soakSummaryCandidates = @(
    (Join-Path $packagedRoot "Saved\SoakTest\soak_summary.json"),
    (Join-Path $exeDir "Saved\SoakTest\soak_summary.json"),
    (Join-Path $exeDir "$projGuess\Saved\SoakTest\soak_summary.json"),
    (Join-Path $exeDir "SpaceVR\Saved\SoakTest\soak_summary.json"),
    (Join-Path $env:LOCALAPPDATA "$projGuess\Saved\SoakTest\soak_summary.json"),
    (Join-Path $env:LOCALAPPDATA "SpaceVR\Saved\SoakTest\soak_summary.json"),
    (Join-Path $env:LOCALAPPDATA "FarsideDrift\Saved\SoakTest\soak_summary.json"),
    (Join-Path $WorkingProjectDir "Saved\SoakTest\soak_summary.json")
)

$soakSummaryPath = Find-NewestFileAfter -CandidatePaths $soakSummaryCandidates -NotBefore $runStartTime
$soakSummaryObj = $null
$soakTelemetryJsonlCopied = $null
if ($null -ne $soakSummaryPath) {
    try {
        $rawSummary = Get-Content -LiteralPath $soakSummaryPath -Raw -Encoding UTF8
        $soakSummaryObj = $rawSummary | ConvertFrom-Json
        Copy-Item -LiteralPath $soakSummaryPath -Destination (Join-Path $runDir "soak_summary_from_ue.json") -Force
        Write-Host ("[OK  ] Parsed UE soak_summary.json: {0} (status={1})" -f $soakSummaryPath, $soakSummaryObj.status) -ForegroundColor Green

        $siblingJsonl = Join-Path (Split-Path -Path $soakSummaryPath -Parent) "soak_telemetry.jsonl"
        if (Test-Path -LiteralPath $siblingJsonl) {
            $soakTelemetryJsonlCopied = Join-Path $runDir "soak_telemetry_from_ue.jsonl"
            Copy-Item -LiteralPath $siblingJsonl -Destination $soakTelemetryJsonlCopied -Force
        }
    } catch {
        Write-Host ("[WARN] Found soak_summary.json but failed to parse JSON: {0}" -f $_.Exception.Message) -ForegroundColor Yellow
    }
} else {
    Write-Host "[WARN] Saved/SoakTest/soak_summary.json was NOT generated during this run." -ForegroundColor Yellow
}

# 2. Scan UE log file for Fatal error / Ensure / Crash / GPU hang
$logPatterns = [ordered]@{
    fatal_errors       = 'Fatal error|LowLevelFatalError'
    assertion_failures = 'Assertion failed:'
    ensure_failures    = 'Ensure condition failed:'
    crash_markers      = '=== Critical error: ===|Unhandled Exception|LogCrash|CrashReportClient'
    gpu_or_oom_errors  = 'D3D device lost|GPU Crash|Ran out of memory|Out of video memory'
}
$logAudit = [ordered]@{
    log_path      = $ueLogPath
    log_exists    = Test-Path -LiteralPath $ueLogPath
    total_lines   = 0
    counts        = [ordered]@{}
    sample_hits   = [ordered]@{}
}
foreach ($k in $logPatterns.Keys) {
    $logAudit.counts[$k] = 0
    $logAudit.sample_hits[$k] = @()
}

if ($logAudit.log_exists) {
    $allLogLines = [System.IO.File]::ReadAllLines($ueLogPath, [System.Text.Encoding]::UTF8)
    $logAudit.total_lines = $allLogLines.Length
    foreach ($k in $logPatterns.Keys) {
        $rx = $logPatterns[$k]
        $hits = @($allLogLines | Where-Object { $_ -match $rx })
        $logAudit.counts[$k] = $hits.Count
        $logAudit.sample_hits[$k] = @($hits | Select-Object -First 10)
    }
}

# 3. Check Saved/Crashes directories for new crash dumps
$crashDirsToCheck = @(
    (Join-Path $packagedRoot "Saved\Crashes"),
    (Join-Path $env:LOCALAPPDATA "$projGuess\Saved\Crashes"),
    (Join-Path $env:LOCALAPPDATA "SpaceVR\Saved\Crashes")
)
$newCrashDumps = @()
foreach ($cd in $crashDirsToCheck) {
    if (Test-Path -LiteralPath $cd) {
        $dumps = Get-ChildItem -LiteralPath $cd -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.LastWriteTime -ge $runStartTime }
        foreach ($d in $dumps) { $newCrashDumps += $d.FullName }
    }
}

# 4. Compute Memory Statistics & Drift Slope
$aliveSamples = @($samples | Where-Object { $_.alive -eq $true })
$wsValues = @($aliveSamples | ForEach-Object { [double]$_.working_set_mb })
$memStats = [ordered]@{
    sample_count         = $samples.Count
    alive_sample_count   = $aliveSamples.Count
    warmup_ws_mb         = $null
    min_ws_mb            = $null
    max_ws_mb            = $null
    final_ws_mb          = $null
    net_delta_mb         = $null
    drift_mb_per_min     = $null
}

if ($wsValues.Count -gt 0) {
    $warmupSample = $aliveSamples | Where-Object { $_.elapsed_sec -ge 60 } | Select-Object -First 1
    if ($null -eq $warmupSample) { $warmupSample = $aliveSamples[0] }
    $lastSample = $aliveSamples[$aliveSamples.Count - 1]

    $memStats.warmup_ws_mb = [double]$warmupSample.working_set_mb
    $memStats.min_ws_mb    = [math]::Round((($wsValues | Measure-Object -Minimum).Minimum), 2)
    $memStats.max_ws_mb    = [math]::Round((($wsValues | Measure-Object -Maximum).Maximum), 2)
    $memStats.final_ws_mb  = [double]$lastSample.working_set_mb
    $memStats.net_delta_mb = [math]::Round(($memStats.final_ws_mb - $memStats.warmup_ws_mb), 2)

    $dtMin = ($lastSample.elapsed_sec - $warmupSample.elapsed_sec) / 60.0
    if ($dtMin -gt 0.25) {
        $memStats.drift_mb_per_min = [math]::Round(($memStats.net_delta_mb / $dtMin), 3)
    }
}

# ============================================================================
# Verdict Evaluation (Strict, Honest Criteria)
# ============================================================================
$survivedFullDuration = (-not $prematureExit) -and ($totalElapsedSec -ge ($targetSeconds - 15.0))
$zeroFatalOrCrash = ($logAudit.counts.fatal_errors -eq 0) -and ($logAudit.counts.assertion_failures -eq 0) -and ($logAudit.counts.crash_markers -eq 0) -and ($logAudit.counts.gpu_or_oom_errors -eq 0) -and ($newCrashDumps.Count -eq 0)
$zeroEnsures = ($logAudit.counts.ensure_failures -eq 0)
$zeroFreezes = ($maxConsecutiveUnresponsiveObserved -lt $MaxConsecutiveUnresponsive)
$cleanShutdown = ($shutdownMode -in @("self_exit", "graceful_wm_close"))
$capturedShotsCount = ($screenshots | Where-Object { $_.captured -eq $true } | Measure-Object).Count

# Strict honesty gate: soak_summary.json MUST exist and report status=PASS with error_count=0
$soakSummaryPassed = $false
if ($null -ne $soakSummaryObj) {
    $ueStatusOk = ($null -ne $soakSummaryObj.PSObject.Properties["status"]) -and ($soakSummaryObj.status -eq "PASS")
    $ueErrorsZero = ($null -eq $soakSummaryObj.PSObject.Properties["error_count"]) -or ([int]$soakSummaryObj.error_count -eq 0)
    $soakSummaryPassed = ($ueStatusOk -and $ueErrorsZero)
}
$passedAllHardGates = ($survivedFullDuration -and $zeroFatalOrCrash -and $zeroEnsures -and $zeroFreezes -and $soakSummaryPassed)
$verdictLabel = if ($passedAllHardGates) { "PASS" } else { "FAIL" }

$verdict = [ordered]@{
    schema_version  = "1.0.0"
    project         = "FARSIDE DRIFT (PICO Space Program 2026)"
    verdict         = $verdictLabel
    test_scope      = "Win64 Packaged Desktop Soak (-nohmd); PICO 4 Ultra Standalone remains [PENDING HEADSET TEST]"
    host            = $env:COMPUTERNAME
    started_at      = $runStartTime.ToString("yyyy-MM-ddTHH:mm:ssK")
    finished_at     = (Get-Date).ToString("yyyy-MM-ddTHH:mm:ssK")
    target_minutes  = $DurationMinutes
    elapsed_seconds = $totalElapsedSec
    executable      = [ordered]@{
        path   = $resolvedExe
        sha256 = $exeHash
        args   = $launchArgs
    }
    shutdown        = [ordered]@{
        mode            = $shutdownMode
        exit_code       = $finalExitCode
        premature_exit  = $prematureExit
        clean_shutdown  = $cleanShutdown
    }
    gates           = [ordered]@{
        survived_full_duration = $survivedFullDuration
        zero_fatal_or_crash    = $zeroFatalOrCrash
        zero_ensures           = $zeroEnsures
        zero_freezes           = $zeroFreezes
        soak_summary_found     = ($null -ne $soakSummaryObj)
        soak_summary_passed    = $soakSummaryPassed
        screenshots_captured   = $capturedShotsCount
    }
    responsiveness  = [ordered]@{
        unresponsive_samples              = $unresponsiveSampleCount
        max_consecutive_unresponsive      = $maxConsecutiveUnresponsiveObserved
        freeze_threshold_consecutive      = $MaxConsecutiveUnresponsive
    }
    memory_stats    = $memStats
    log_audit       = $logAudit
    new_crash_dumps = $newCrashDumps
    ue_soak_summary_path = $soakSummaryPath
    ue_soak_telemetry_jsonl = $soakTelemetryJsonlCopied
    ue_soak_summary = $soakSummaryObj
    screenshots     = $screenshots
    telemetry_csv   = $telemetryCsvPath
}

$verdictJson = $verdict | ConvertTo-Json -Depth 10
$runVerdictPath    = Join-Path $runDir "soak_verdict.json"
$latestVerdictPath = Join-Path $AuditRoot "soak_verdict.json"
Write-Utf8NoBom -Path $runVerdictPath -Content $verdictJson
Write-Utf8NoBom -Path $latestVerdictPath -Content $verdictJson

# ============================================================================
# Generate Human-Readable SOAK_TEST_REPORT.md
# ============================================================================
$shotRows = if ($screenshots.Count -gt 0) {
    ($screenshots | ForEach-Object {
        "| $($_.label) | $($_.captured) | $($_.width)x$($_.height) | $($_.mode) | ``$($_.path)`` | ``$($_.sha256)`` |"
    }) -join "`r`n"
} else {
    "| (none) | False | - | - | - | - |"
}

$ueSummarySection = if ($null -ne $soakSummaryObj) {
    "Found at ``$soakSummaryPath``:`r`n`r`n``````json`r`n" + ($soakSummaryObj | ConvertTo-Json -Depth 8) + "`r`n``````"
} else {
    "_Not found during this run (`Saved/SoakTest/soak_summary.json` absent). Verify `-FarsideSoakTest` hook in `FarsideDriftCore`._"
}

$mdReport = @"
# FARSIDE DRIFT - 30-Minute Continuous Soak Test Report

> **Verdict**: **$verdictLabel**
> **Test Scope**: Win64 Packaged Build (`-windowed -ResX=$ResX -ResY=$ResY -nohmd -FarsideSoakTest -SoakMinutes=$DurationMinutes`)
> **Headset Note**: Standalone PICO 4 Ultra / PICO OS 6 hardware soak remains **[PENDING HEADSET TEST]** until executed on physical PICO hardware.

## 1. Execution Summary

| Metric | Value |
|---|---|
| Host | ``$($env:COMPUTERNAME)`` |
| Start Time | ``$($verdict.started_at)`` |
| Finish Time | ``$($verdict.finished_at)`` |
| Target Duration | **$DurationMinutes min** ($targetSeconds s) |
| Actual Elapsed | **$totalElapsedSec s** |
| Packaged Executable | ``$resolvedExe`` |
| Executable SHA-256 | ``$exeHash`` |
| Shutdown Mode / Exit Code | ``$shutdownMode`` (Exit Code: ``$finalExitCode``) |

## 2. Hard Admission Gates

| Gate | Status | Detail |
|---|---|---|
| Survived Full Duration | **$survivedFullDuration** | Elapsed $totalElapsedSec s / $targetSeconds s |
| Zero Fatal / Crash / GPU Hang | **$zeroFatalOrCrash** | Fatal=$($logAudit.counts.fatal_errors), Assert=$($logAudit.counts.assertion_failures), Crash=$($logAudit.counts.crash_markers), GPU/OOM=$($logAudit.counts.gpu_or_oom_errors), Dumps=$($newCrashDumps.Count) |
| Zero Ensure Failures | **$zeroEnsures** | Ensure hits=$($logAudit.counts.ensure_failures) |
| Zero UI Freezes | **$zeroFreezes** | Max consecutive unresponsive=$maxConsecutiveUnresponsiveObserved (threshold=$MaxConsecutiveUnresponsive) |
| UE `soak_summary.json` Found | **$($null -ne $soakSummaryObj)** | ``$soakSummaryPath`` |
| Screenshots Captured | **$capturedShotsCount / $($ScreenshotMinutes.Count)** | Saved in ``$shotsDir`` |

## 3. Process Memory & Telemetry (`$($memStats.sample_count)` samples @ ${SampleIntervalSeconds}s)

| Metric | Value |
|---|---|
| Warmup WorkingSet64 (~T+1m) | $($memStats.warmup_ws_mb) MB |
| Minimum WorkingSet64 | $($memStats.min_ws_mb) MB |
| Peak WorkingSet64 | $($memStats.max_ws_mb) MB |
| Final WorkingSet64 | $($memStats.final_ws_mb) MB |
| Net Memory Delta | $($memStats.net_delta_mb) MB |
| Linear Drift Rate | $($memStats.drift_mb_per_min) MB/min |
| Telemetry CSV | ``$telemetryCsvPath`` |
| UE Runtime Log | ``$ueLogPath`` ($($logAudit.total_lines) lines) |

## 4. Captured Runtime Screenshots

| Checkpoint | Captured | Resolution | Capture Mode | File Path | SHA-256 |
|---|---|---|---|---|---|
$shotRows

## 5. UE Engine `Saved/SoakTest/soak_summary.json`

$ueSummarySection
"@

$runMdPath    = Join-Path $runDir "SOAK_TEST_REPORT.md"
$latestMdPath = Join-Path $AuditRoot "SOAK_TEST_REPORT.md"
Write-Utf8NoBom -Path $runMdPath -Content $mdReport
Write-Utf8NoBom -Path $latestMdPath -Content $mdReport

Write-Host ""
Write-Host ("=" * 76) -ForegroundColor Cyan
Write-Host ("  SOAK TEST VERDICT: {0}" -f $verdictLabel) -ForegroundColor $(if ($passedAllHardGates) { "Green" } else { "Red" })
Write-Host ("  Verdict JSON     : {0}" -f $runVerdictPath) -ForegroundColor Gray
Write-Host ("  Markdown Report  : {0}" -f $runMdPath) -ForegroundColor Gray
Write-Host ("=" * 76) -ForegroundColor Cyan

if (-not $passedAllHardGates) { exit 1 }
exit 0
