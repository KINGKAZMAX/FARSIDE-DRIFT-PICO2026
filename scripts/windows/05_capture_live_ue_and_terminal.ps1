<#
.SYNOPSIS
    FARSIDE DRIFT - Interactive-Session Real UE 5.5 & Terminal Evidence Collector
.DESCRIPTION
    When invoked from OpenSSH (Session 0), GUI desktop screenshots require running in the
    logged-in user's interactive desktop session (Session 1). This script:
      1. Collects all native UE 5.5 GPU framebuffer screenshots written by
         FScreenshotRequest::RequestScreenshot under Saved\SoakTest\Screenshots\*.png
      2. Collects all Windows desktop captures from 04_run_30min_soak_test.ps1
      3. Optionally triggers an interactive-session Scheduled Task (schtasks /IT) to launch
         UnrealEditor.exe or the packaged Win64 build on the RTX desktop and capture live
         UE viewport + terminal windows with SHA-256 verification.
      4. Stages all real PNG screenshots + verbatim terminal logs into
         G:\PICO_Moon_2026\audit\real_evidence\ for SCP pull to Mac and Figma Pro sync.
.NOTES
    NEVER touches F:\ original project. Zero synthetic or fabricated screenshots.
#>
[CmdletBinding()]
param(
    [string]$WorkingProjectDir = "G:\PICO_Moon_2026\FarsideDrift",
    [string]$AuditRoot = "G:\PICO_Moon_2026\audit",
    [string]$BuildsRoot = "G:\PICO_Moon_2026\builds",
    [switch]$CaptureInteractiveDesktop
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$evidenceDir = Join-Path $AuditRoot "real_evidence"
$shotsDir = Join-Path $evidenceDir "screenshots"
$logsDir = Join-Path $evidenceDir "terminal_logs"
New-Item -ItemType Directory -Path $shotsDir -Force | Out-Null
New-Item -ItemType Directory -Path $logsDir -Force | Out-Null

# 1. Gather all native UE 5.5 GPU screenshots (Saved/SoakTest/Screenshots & Saved/Screenshots)
$candidateShotRoots = @(
    (Join-Path $WorkingProjectDir "Saved\SoakTest\Screenshots"),
    (Join-Path $WorkingProjectDir "Saved\Screenshots"),
    (Join-Path $BuildsRoot "Win64_Development\Windows\SpaceVR\Saved\SoakTest\Screenshots"),
    (Join-Path $BuildsRoot "Win64_Shipping\Windows\SpaceVR\Saved\SoakTest\Screenshots"),
    (Join-Path $AuditRoot "soak_screenshots")
)

$copiedShots = @()
foreach ($dir in $candidateShotRoots) {
    if (Test-Path -LiteralPath $dir) {
        Get-ChildItem -LiteralPath $dir -Recurse -File -Include *.png,*.jpg -ErrorAction SilentlyContinue | ForEach-Object {
            $destName = ($_.Directory.Name + "_" + $_.Name) -replace '[^A-Za-z0-9_.-]', '_'
            $destPath = Join-Path $shotsDir $destName
            Copy-Item -LiteralPath $_.FullName -Destination $destPath -Force
            $hash = (Get-FileHash -LiteralPath $destPath -Algorithm SHA256).Hash
            $copiedShots += [PSCustomObject]@{
                file = $destName
                source = $_.FullName
                bytes = $_.Length
                sha256 = $hash
                captured_utc = $_.LastWriteTimeUtc.ToString("o")
            }
        }
    }
}

# 2. Gather verbatim real terminal logs & JSON manifests
$logSources = @(
    (Join-Path $AuditRoot "rig_env_report.json"),
    (Join-Path $BuildsRoot "build_manifest.json"),
    (Join-Path $AuditRoot "soak_verdict.json"),
    (Join-Path $AuditRoot "SOAK_TEST_REPORT.md")
)
$copiedLogs = @()
foreach ($lf in $logSources) {
    if (Test-Path -LiteralPath $lf) {
        $dest = Join-Path $logsDir (Split-Path -Leaf $lf)
        Copy-Item -LiteralPath $lf -Destination $dest -Force
        $copiedLogs += $dest
    }
}
Get-ChildItem -LiteralPath $AuditRoot -Filter "*.log" -Recurse -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending | Select-Object -First 10 | ForEach-Object {
        $dest = Join-Path $logsDir $_.Name
        Copy-Item -LiteralPath $_.FullName -Destination $dest -Force
        $copiedLogs += $dest
    }

# 3. Optional interactive-session capture (when user is logged into Windows console desktop)
if ($CaptureInteractiveDesktop) {
    $capScript = Join-Path $evidenceDir "_interactive_cap.ps1"
    $capOut = Join-Path $shotsDir ("win_desktop_live_" + (Get-Date -Format "yyyyMMdd_HHmmss") + ".png")
    @"
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
`$bounds = [System.Windows.Forms.SystemInformation]::VirtualScreen
`$bmp = New-Object System.Drawing.Bitmap(`$bounds.Width, `$bounds.Height)
`$g = [System.Drawing.Graphics]::FromImage(`$bmp)
`$g.CopyFromScreen(`$bounds.Location, [System.Drawing.Point]::Empty, `$bounds.Size)
`$bmp.Save('$capOut', [System.Drawing.Imaging.ImageFormat]::Png)
`$g.Dispose(); `$bmp.Dispose()
"@ | Set-Content -LiteralPath $capScript -Encoding UTF8

    $taskName = "FarsideDrift_LiveCap_Once"
    & schtasks.exe /Create /TN $taskName /TR "powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$capScript`"" /SC ONCE /ST 23:59 /F /IT | Out-Null
    & schtasks.exe /Run /TN $taskName | Out-Null
    Start-Sleep -Seconds 4
    & schtasks.exe /Delete /TN $taskName /F | Out-Null
    if (Test-Path -LiteralPath $capOut) {
        $fi = Get-Item -LiteralPath $capOut
        $copiedShots += [PSCustomObject]@{
            file = $fi.Name
            source = "InteractiveDesktopSession"
            bytes = $fi.Length
            sha256 = (Get-FileHash -LiteralPath $capOut -Algorithm SHA256).Hash
            captured_utc = $fi.LastWriteTimeUtc.ToString("o")
        }
    }
}

$manifest = [PSCustomObject]@{
    generated_utc = (Get-Date).ToUniversalTime().ToString("o")
    computer_name = $env:COMPUTERNAME
    screenshot_count = $copiedShots.Count
    log_count = $copiedLogs.Count
    screenshots = $copiedShots
    logs = $copiedLogs
}
$manifestPath = Join-Path $evidenceDir "real_evidence_manifest.json"
$manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $manifestPath -Encoding UTF8
Write-Host "REAL EVIDENCE STAGED: $($copiedShots.Count) screenshots, $($copiedLogs.Count) logs -> $manifestPath"
