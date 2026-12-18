<#
.SYNOPSIS
    FARSIDE DRIFT - Windows Rig & Toolchain Environment Audit (Read-Only on F:\)
.DESCRIPTION
    Audits DESKTOP-CIOST8O hardware, disks (C:/D:/F:/G:), UE 5.5 installation,
    Visual Studio / MSBuild / MSVC toolchain, Android SDK / NDK / JDK 17 / adb,
    original graduation project (STRICTLY READ-ONLY), existing G:\PICO_Moon_2026
    artifacts (including any STATUS.md created by Windows Codex), PICO OpenXR plugins,
    and CLI tools (tripo, pico-cli, node, git, gh).
    Writes a structured UTF-8 JSON report to G:\PICO_Moon_2026\audit\rig_env_report.json.
.NOTES
    Competition : PICO Space Program 2026 (China Region) - FARSIDE DRIFT
    Safety Rule : NEVER modifies, deletes, or writes inside F:\ original project!
    Compatibility: Windows PowerShell 5.1 & PowerShell 7+
#>

[CmdletBinding()]
param(
    [string]$UE5Root = "D:\Program Files\Epic Games\UE_5.5",
    [string]$OriginalUProjectPath = "F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing\SpaceVR.uproject",
    [string]$CompetitionRoot = "G:\PICO_Moon_2026",
    [string]$OutputReportPath = "G:\PICO_Moon_2026\audit\rig_env_report.json"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

try {
    [Console]::InputEncoding  = [System.Text.UTF8Encoding]::new($false)
    [Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
    $OutputEncoding           = [System.Text.UTF8Encoding]::new($false)
} catch {
    # Non-interactive hosts may not allow console encoding reassignment
}

# ----------------------------------------------------------------------------
# Helper Utilities (PS 5.1 + PS 7 compatible)
# ----------------------------------------------------------------------------
function Write-Section {
    param([string]$Title)
    Write-Host ""
    Write-Host ("=" * 76) -ForegroundColor Cyan
    Write-Host ("  " + $Title) -ForegroundColor Cyan
    Write-Host ("=" * 76) -ForegroundColor Cyan
}

function Write-StatusLine {
    param(
        [string]$Label,
        [string]$Value,
        [ValidateSet("OK", "WARN", "FAIL", "INFO")]
        [string]$Level = "INFO"
    )
    $color = switch ($Level) {
        "OK"   { "Green" }
        "WARN" { "Yellow" }
        "FAIL" { "Red" }
        default { "Gray" }
    }
    Write-Host ("[{0,-4}] {1,-32} : {2}" -f $Level, $Label, $Value) -ForegroundColor $color
}

function Write-Utf8NoBom {
    param(
        [Parameter(Mandatory = $true)][string]$Path,
        [Parameter(Mandatory = $true)][string]$Content
    )
    $parent = Split-Path -Path $Path -Parent
    if (-not [string]::IsNullOrWhiteSpace($parent) -and -not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    $utf8NoBom = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($Path, $Content, $utf8NoBom)
}

function Invoke-ExternalProbe {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [string[]]$Arguments = @(),
        [int]$TimeoutMs = 8000
    )
    $result = [ordered]@{
        found     = $false
        path      = $null
        exit_code = $null
        stdout    = $null
        stderr    = $null
        error     = $null
    }

    try {
        $resolved = $null
        if (Test-Path -LiteralPath $FilePath) {
            $resolved = (Resolve-Path -LiteralPath $FilePath).Path
        } else {
            $cmd = Get-Command -Name $FilePath -ErrorAction SilentlyContinue | Select-Object -First 1
            if ($null -ne $cmd) {
                $resolved = $cmd.Source
            }
        }

        if ([string]::IsNullOrWhiteSpace($resolved)) {
            return $result
        }

        $result.found = $true
        $result.path = $resolved

        $psi = New-Object System.Diagnostics.ProcessStartInfo
        $psi.FileName = $resolved
        if ($Arguments.Count -gt 0) {
            $escapedArgs = foreach ($arg in $Arguments) {
                if ($arg -match '[\s"]') { '"' + ($arg -replace '"', '\"') + '"' } else { $arg }
            }
            $psi.Arguments = ($escapedArgs -join " ")
        }
        $psi.UseShellExecute = $false
        $psi.RedirectStandardOutput = $true
        $psi.RedirectStandardError = $true
        $psi.CreateNoWindow = $true
        $psi.StandardOutputEncoding = [System.Text.Encoding]::UTF8
        $psi.StandardErrorEncoding = [System.Text.Encoding]::UTF8

        $proc = New-Object System.Diagnostics.Process
        $proc.StartInfo = $psi
        [void]$proc.Start()

        $stdoutTask = $proc.StandardOutput.ReadToEndAsync()
        $stderrTask = $proc.StandardError.ReadToEndAsync()

        if (-not $proc.WaitForExit($TimeoutMs)) {
            try { $proc.Kill() } catch {}
            $result.error = "Timed out after ${TimeoutMs}ms"
            return $result
        }

        $result.exit_code = $proc.ExitCode
        $outText = $stdoutTask.Result
        $errText = $stderrTask.Result
        if ($null -ne $outText) { $result.stdout = $outText.Trim() }
        if ($null -ne $errText) { $result.stderr = $errText.Trim() }
    } catch {
        $result.error = $_.Exception.Message
    }

    return $result
}

function Get-FirstNonEmptyLine {
    param([string]$Text)
    if ([string]::IsNullOrWhiteSpace($Text)) { return $null }
    foreach ($line in ($Text -split "`r?`n")) {
        $trimmed = $line.Trim()
        if ($trimmed.Length -gt 0) { return $trimmed }
    }
    return $null
}

# Safety guard: OutputReportPath must NEVER point inside F:\ original project
$origDirNormalized = Split-Path -Path $OriginalUProjectPath -Parent
if ($OutputReportPath.ToLowerInvariant().StartsWith($origDirNormalized.ToLowerInvariant())) {
    throw "SAFETY ABORT: OutputReportPath ($OutputReportPath) must NEVER reside inside original project ($origDirNormalized)."
}

$auditStartUtc = [DateTime]::UtcNow
$auditStartLocal = Get-Date

$report = [ordered]@{
    schema_version   = "1.0.0"
    project          = "FARSIDE DRIFT (PICO Space Program 2026)"
    audit_timestamp  = $auditStartLocal.ToString("yyyy-MM-ddTHH:mm:ssK")
    audit_utc        = $auditStartUtc.ToString("yyyy-MM-ddTHH:mm:ssZ")
    host             = [ordered]@{}
    hardware         = [ordered]@{}
    disks            = @()
    unreal_engine    = [ordered]@{}
    visual_studio    = [ordered]@{}
    android_toolchain = [ordered]@{}
    original_project = [ordered]@{}
    competition_dir  = [ordered]@{}
    pico_plugins     = [ordered]@{}
    cli_tools        = [ordered]@{}
    readiness        = [ordered]@{}
    warnings         = New-Object System.Collections.ArrayList
    blockers         = New-Object System.Collections.ArrayList
}

# ============================================================================
# 1. Host & Hardware (CPU / RAM / GPU / Disks C:/D:/F:/G:)
# ============================================================================
Write-Section "1. Host & Hardware Audit"

$osInfo = $null
try { $osInfo = Get-CimInstance -ClassName Win32_OperatingSystem -ErrorAction Stop } catch {}

$report.host = [ordered]@{
    computer_name      = $env:COMPUTERNAME
    user_name          = $env:USERNAME
    os_caption         = if ($null -ne $osInfo) { $osInfo.Caption } else { [System.Environment]::OSVersion.VersionString }
    os_version         = if ($null -ne $osInfo) { $osInfo.Version } else { [System.Environment]::OSVersion.Version.ToString() }
    os_build           = if ($null -ne $osInfo) { $osInfo.BuildNumber } else { $null }
    is_64bit_os        = [System.Environment]::Is64BitOperatingSystem
    powershell_version = $PSVersionTable.PSVersion.ToString()
}

Write-StatusLine "Host / OS" ("{0} | {1}" -f $report.host.computer_name, $report.host.os_caption) "INFO"

# CPU
$cpus = @()
try {
    foreach ($cpu in (Get-CimInstance -ClassName Win32_Processor -ErrorAction Stop)) {
        $cpus += [ordered]@{
            name               = $cpu.Name.Trim()
            cores              = $cpu.NumberOfCores
            logical_processors = $cpu.NumberOfLogicalProcessors
            max_clock_mhz      = $cpu.MaxClockSpeed
        }
    }
} catch {
    [void]$report.warnings.Add("Unable to query Win32_Processor: $($_.Exception.Message)")
}

# RAM
$totalRamGb = $null
$freeRamGb = $null
if ($null -ne $osInfo) {
    $totalRamGb = [math]::Round(($osInfo.TotalVisibleMemorySize / 1MB), 2)
    $freeRamGb  = [math]::Round(($osInfo.FreePhysicalMemory / 1MB), 2)
}

# GPU (WMI + nvidia-smi)
$gpus = @()
try {
    foreach ($gpu in (Get-CimInstance -ClassName Win32_VideoController -ErrorAction Stop)) {
        $vramGb = if ($null -ne $gpu.AdapterRAM -and $gpu.AdapterRAM -gt 0) {
            [math]::Round(($gpu.AdapterRAM / 1GB), 2)
        } else { $null }
        $gpus += [ordered]@{
            name                = $gpu.Name
            driver_version      = $gpu.DriverVersion
            adapter_ram_wmi_gb  = $vramGb
            status              = $gpu.Status
        }
    }
} catch {
    [void]$report.warnings.Add("Unable to query Win32_VideoController: $($_.Exception.Message)")
}

$nvidiaProbe = Invoke-ExternalProbe -FilePath "nvidia-smi" -Arguments @("--query-gpu=name,memory.total,driver_version", "--format=csv,noheader")
$nvidiaGpus = @()
if ($nvidiaProbe.found -and $nvidiaProbe.exit_code -eq 0 -and -not [string]::IsNullOrWhiteSpace($nvidiaProbe.stdout)) {
    foreach ($line in ($nvidiaProbe.stdout -split "`r?`n")) {
        $parts = $line -split ","
        if ($parts.Count -ge 3) {
            $nvidiaGpus += [ordered]@{
                name           = $parts[0].Trim()
                vram_total     = $parts[1].Trim()
                driver_version = $parts[2].Trim()
            }
        }
    }
}

$report.hardware = [ordered]@{
    cpus         = $cpus
    ram_total_gb = $totalRamGb
    ram_free_gb  = $freeRamGb
    gpus_wmi     = $gpus
    gpus_nvidia  = $nvidiaGpus
}

if ($cpus.Count -gt 0) {
    Write-StatusLine "CPU" ("{0} ({1}C/{2}T)" -f $cpus[0].name, $cpus[0].cores, $cpus[0].logical_processors) "OK"
}
if ($null -ne $totalRamGb) {
    $ramLevel = if ($totalRamGb -ge 32) { "OK" } elseif ($totalRamGb -ge 16) { "WARN" } else { "FAIL" }
    Write-StatusLine "RAM" ("{0} GB total ({1} GB free)" -f $totalRamGb, $freeRamGb) $ramLevel
}
if ($nvidiaGpus.Count -gt 0) {
    Write-StatusLine "GPU (nvidia-smi)" ("{0} | {1} | Driver {2}" -f $nvidiaGpus[0].name, $nvidiaGpus[0].vram_total, $nvidiaGpus[0].driver_version) "OK"
} elseif ($gpus.Count -gt 0) {
    Write-StatusLine "GPU (WMI)" ("{0} | Driver {1}" -f $gpus[0].name, $gpus[0].driver_version) "OK"
}

# Disks C:, D:, F:, G:
$targetDrives = @("C", "D", "F", "G")
$diskEntries = @()
foreach ($letter in $targetDrives) {
    $driveRoot = "${letter}:\"
    $entry = [ordered]@{
        drive      = "${letter}:"
        exists     = $false
        label      = $null
        filesystem = $null
        total_gb   = $null
        free_gb    = $null
        free_pct   = $null
    }
    try {
        $di = New-Object System.IO.DriveInfo($letter)
        if ($di.IsReady) {
            $entry.exists     = $true
            $entry.label      = $di.VolumeLabel
            $entry.filesystem = $di.DriveFormat
            $entry.total_gb   = [math]::Round(($di.TotalSize / 1GB), 2)
            $entry.free_gb    = [math]::Round(($di.AvailableFreeSpace / 1GB), 2)
            $entry.free_pct   = if ($di.TotalSize -gt 0) { [math]::Round((($di.AvailableFreeSpace / $di.TotalSize) * 100), 1) } else { 0 }
        }
    } catch {}
    $diskEntries += $entry

    if ($entry.exists) {
        $diskLevel = if ($entry.free_gb -ge 50) { "OK" } elseif ($entry.free_gb -ge 20) { "WARN" } else { "FAIL" }
        Write-StatusLine ("Disk " + $entry.drive) ("{0} GB free / {1} GB total ({2}%) [{3}]" -f $entry.free_gb, $entry.total_gb, $entry.free_pct, $entry.filesystem) $diskLevel
        if ($letter -eq "G" -and $entry.free_gb -lt 30) {
            [void]$report.warnings.Add("Drive G: has less than 30 GB free ($($entry.free_gb) GB); UE 5.5 working copy + cook + builds need ~30-60 GB.")
        }
    } else {
        Write-StatusLine ("Disk " + $entry.drive) "Not present / not ready" "WARN"
    }
}
$report.disks = $diskEntries

# ============================================================================
# 2. Unreal Engine 5.5 Verification
# ============================================================================
Write-Section "2. Unreal Engine 5.5 Audit"

$ueBins = [ordered]@{
    editor_exe     = Join-Path $UE5Root "Engine\Binaries\Win64\UnrealEditor.exe"
    editor_cmd_exe = Join-Path $UE5Root "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
    build_bat      = Join-Path $UE5Root "Engine\Build\BatchFiles\Build.bat"
    run_uat_bat    = Join-Path $UE5Root "Engine\Build\BatchFiles\RunUAT.bat"
    build_version  = Join-Path $UE5Root "Engine\Build\Build.version"
}

$ueRootExists = Test-Path -LiteralPath $UE5Root
$ueVersionObj = $null
if (Test-Path -LiteralPath $ueBins.build_version) {
    try {
        $ueVersionObj = Get-Content -LiteralPath $ueBins.build_version -Raw -Encoding UTF8 | ConvertFrom-Json
    } catch {}
}

$keyEnginePlugins = @(
    "OpenXR", "OpenXREyeTracker", "OpenXRHandTracking", "XRBase",
    "EnhancedInput", "PythonScriptPlugin", "EditorScriptingUtilities",
    "AndroidFileServer", "PICOOpenXR", "PICOXR",
    "DLSS", "NIS", "StreamlineCore"
)
$enginePluginStatus = [ordered]@{}
$enginePluginsRoot = Join-Path $UE5Root "Engine\Plugins"
if (Test-Path -LiteralPath $enginePluginsRoot) {
    $allUPlugins = Get-ChildItem -LiteralPath $enginePluginsRoot -Filter "*.uplugin" -Recurse -ErrorAction SilentlyContinue
    $pluginLookup = @{}
    foreach ($up in $allUPlugins) {
        $base = [System.IO.Path]::GetFileNameWithoutExtension($up.Name)
        if (-not $pluginLookup.ContainsKey($base)) {
            $pluginLookup[$base] = $up.FullName
        }
    }
    foreach ($pName in $keyEnginePlugins) {
        $enginePluginStatus[$pName] = [ordered]@{
            installed = $pluginLookup.ContainsKey($pName)
            path      = if ($pluginLookup.ContainsKey($pName)) { $pluginLookup[$pName] } else { $null }
        }
    }
}

$report.unreal_engine = [ordered]@{
    root_path          = $UE5Root
    root_exists        = $ueRootExists
    version_info       = $ueVersionObj
    editor_exe_ok      = Test-Path -LiteralPath $ueBins.editor_exe
    editor_cmd_exe_ok  = Test-Path -LiteralPath $ueBins.editor_cmd_exe
    build_bat_ok       = Test-Path -LiteralPath $ueBins.build_bat
    run_uat_bat_ok     = Test-Path -LiteralPath $ueBins.run_uat_bat
    key_engine_plugins = $enginePluginStatus
}

if ($ueRootExists -and $report.unreal_engine.build_bat_ok -and $report.unreal_engine.run_uat_bat_ok) {
    $verStr = if ($null -ne $ueVersionObj) { "$($ueVersionObj.MajorVersion).$($ueVersionObj.MinorVersion).$($ueVersionObj.PatchVersion) (CL $($ueVersionObj.Changelist))" } else { "Present" }
    Write-StatusLine "UE 5.5 Installation" "$UE5Root | $verStr" "OK"
} else {
    Write-StatusLine "UE 5.5 Installation" "Missing or incomplete at $UE5Root" "FAIL"
    [void]$report.blockers.Add("UE 5.5 installation incomplete or missing at $UE5Root")
}

foreach ($pName in @("OpenXR", "XRBase", "EnhancedInput", "PythonScriptPlugin", "EditorScriptingUtilities")) {
    $found = ($enginePluginStatus.Contains($pName) -and $enginePluginStatus[$pName].installed)
    Write-StatusLine ("Engine Plugin: " + $pName) (if ($found) { "Installed" } else { "Not found" }) (if ($found) { "OK" } else { "WARN" })
}

# ============================================================================
# 3. Visual Studio / MSBuild / MSVC / Windows SDK / .NET Toolchain
# ============================================================================
Write-Section "3. Visual Studio / MSVC Toolchain Audit"

$vswherePath = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
$vsInstances = @()
if (Test-Path -LiteralPath $vswherePath) {
    $vsProbe = Invoke-ExternalProbe -FilePath $vswherePath -Arguments @("-all", "-products", "*", "-format", "json")
    if ($vsProbe.found -and $vsProbe.exit_code -eq 0 -and -not [string]::IsNullOrWhiteSpace($vsProbe.stdout)) {
        try {
            $parsedVs = $vsProbe.stdout | ConvertFrom-Json
            if ($parsedVs -isnot [System.Array]) { $parsedVs = @($parsedVs) }
            foreach ($inst in $parsedVs) {
                $installPath = $inst.installationPath
                $msvcVersions = @()
                $msvcDir = Join-Path $installPath "VC\Tools\MSVC"
                if (Test-Path -LiteralPath $msvcDir) {
                    $msvcVersions = @(Get-ChildItem -LiteralPath $msvcDir -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | Select-Object -ExpandProperty Name)
                }
                $msbuildExe = Join-Path $installPath "MSBuild\Current\Bin\MSBuild.exe"
                $vsInstances += [ordered]@{
                    display_name      = $inst.displayName
                    version           = $inst.installationVersion
                    installation_path = $installPath
                    msbuild_exists    = Test-Path -LiteralPath $msbuildExe
                    msbuild_path      = if (Test-Path -LiteralPath $msbuildExe) { $msbuildExe } else { $null }
                    msvc_toolsets     = $msvcVersions
                }
            }
        } catch {
            [void]$report.warnings.Add("Failed to parse vswhere JSON: $($_.Exception.Message)")
        }
    }
}

$winSdkDir = Join-Path ${env:ProgramFiles(x86)} "Windows Kits\10\Include"
$winSdks = @()
if (Test-Path -LiteralPath $winSdkDir) {
    $winSdks = @(Get-ChildItem -LiteralPath $winSdkDir -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | Select-Object -ExpandProperty Name)
}

$dotnetProbe = Invoke-ExternalProbe -FilePath "dotnet" -Arguments @("--version")

$hasUsableMsvc = ($vsInstances | Where-Object { $_.msbuild_exists -and $_.msvc_toolsets.Count -gt 0 } | Measure-Object).Count -gt 0

$report.visual_studio = [ordered]@{
    vswhere_found    = Test-Path -LiteralPath $vswherePath
    instances        = $vsInstances
    windows_sdks     = $winSdks
    dotnet_found     = $dotnetProbe.found
    dotnet_version   = Get-FirstNonEmptyLine $dotnetProbe.stdout
    has_usable_msvc  = $hasUsableMsvc
}

if ($hasUsableMsvc) {
    $primaryVs = $vsInstances | Where-Object { $_.msbuild_exists -and $_.msvc_toolsets.Count -gt 0 } | Select-Object -First 1
    Write-StatusLine "Visual Studio / MSVC" ("{0} ({1}) | MSVC: {2}" -f $primaryVs.display_name, $primaryVs.version, ($primaryVs.msvc_toolsets -join ", ")) "OK"
} else {
    Write-StatusLine "Visual Studio / MSVC" "No MSBuild + MSVC toolset detected via vswhere" "FAIL"
    [void]$report.blockers.Add("Visual Studio 2022 with Desktop Development with C++ (MSVC v143 + Windows SDK) is required to compile FarsideDriftCore.")
}
Write-StatusLine "Windows 10/11 SDKs" (if ($winSdks.Count -gt 0) { $winSdks -join ", " } else { "None found" }) (if ($winSdks.Count -gt 0) { "OK" } else { "WARN" })
Write-StatusLine "dotnet CLI" (if ($dotnetProbe.found) { $report.visual_studio.dotnet_version } else { "Not found" }) (if ($dotnetProbe.found) { "OK" } else { "WARN" })

# ============================================================================
# 4. Android SDK / NDK / JDK 17 / Android Studio / ADB
# ============================================================================
Write-Section "4. Android & PICO Packaging Toolchain Audit"

$androidStudioCandidates = @(
    "C:\Program Files\Android\Android Studio",
    "D:\Program Files\Android\Android Studio",
    (Join-Path $env:LOCALAPPDATA "Programs\Android Studio")
)
$androidStudioPath = $androidStudioCandidates | Where-Object { -not [string]::IsNullOrWhiteSpace($_) -and (Test-Path -LiteralPath $_) } | Select-Object -First 1

$androidHomeCandidates = @(
    $env:ANDROID_HOME,
    $env:ANDROID_SDK_ROOT,
    (Join-Path $env:LOCALAPPDATA "Android\Sdk"),
    "C:\Android\Sdk",
    "D:\Android\Sdk"
)
$resolvedAndroidHome = $androidHomeCandidates | Where-Object { -not [string]::IsNullOrWhiteSpace($_) -and (Test-Path -LiteralPath $_) } | Select-Object -First 1

$sdkPlatforms = @()
$sdkBuildTools = @()
$ndkVersions = @()
if (-not [string]::IsNullOrWhiteSpace($resolvedAndroidHome)) {
    $platDir = Join-Path $resolvedAndroidHome "platforms"
    if (Test-Path -LiteralPath $platDir) {
        $sdkPlatforms = @(Get-ChildItem -LiteralPath $platDir -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | Select-Object -ExpandProperty Name)
    }
    $btDir = Join-Path $resolvedAndroidHome "build-tools"
    if (Test-Path -LiteralPath $btDir) {
        $sdkBuildTools = @(Get-ChildItem -LiteralPath $btDir -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | Select-Object -ExpandProperty Name)
    }
    $ndkParent = Join-Path $resolvedAndroidHome "ndk"
    if (Test-Path -LiteralPath $ndkParent) {
        $ndkVersions = @(Get-ChildItem -LiteralPath $ndkParent -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending | Select-Object -ExpandProperty Name)
    }
}

$resolvedNdkRoot = @(
    $env:NDKROOT,
    $env:ANDROID_NDK_ROOT
) | Where-Object { -not [string]::IsNullOrWhiteSpace($_) -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
if ([string]::IsNullOrWhiteSpace($resolvedNdkRoot) -and $ndkVersions.Count -gt 0) {
    $resolvedNdkRoot = Join-Path (Join-Path $resolvedAndroidHome "ndk") $ndkVersions[0]
}

# JDK 17 check
$javaExe = "java"
if (-not [string]::IsNullOrWhiteSpace($env:JAVA_HOME)) {
    $candidateJava = Join-Path $env:JAVA_HOME "bin\java.exe"
    if (Test-Path -LiteralPath $candidateJava) { $javaExe = $candidateJava }
}
$javaProbe = Invoke-ExternalProbe -FilePath $javaExe -Arguments @("-version")
$javaVersionText = if (-not [string]::IsNullOrWhiteSpace($javaProbe.stderr)) {
    Get-FirstNonEmptyLine $javaProbe.stderr
} else {
    Get-FirstNonEmptyLine $javaProbe.stdout
}
$isJdk17 = ($null -ne $javaVersionText -and $javaVersionText -match 'version\s+"17\.')

# ADB check
$adbExe = "adb"
if (-not [string]::IsNullOrWhiteSpace($resolvedAndroidHome)) {
    $sdkAdb = Join-Path $resolvedAndroidHome "platform-tools\adb.exe"
    if (Test-Path -LiteralPath $sdkAdb) { $adbExe = $sdkAdb }
}
$adbVerProbe = Invoke-ExternalProbe -FilePath $adbExe -Arguments @("version")
$adbDevicesProbe = if ($adbVerProbe.found) { Invoke-ExternalProbe -FilePath $adbExe -Arguments @("devices", "-l") } else { $null }
$connectedDevices = @()
if ($null -ne $adbDevicesProbe -and $adbDevicesProbe.exit_code -eq 0 -and -not [string]::IsNullOrWhiteSpace($adbDevicesProbe.stdout)) {
    foreach ($line in ($adbDevicesProbe.stdout -split "`r?`n")) {
        $trimmed = $line.Trim()
        if ($trimmed -and -not $trimmed.StartsWith("List of devices") -and -not $trimmed.StartsWith("*")) {
            $connectedDevices += $trimmed
        }
    }
}

$report.android_toolchain = [ordered]@{
    android_studio_path = $androidStudioPath
    env_android_home    = $env:ANDROID_HOME
    env_android_sdk_root = $env:ANDROID_SDK_ROOT
    env_ndkroot         = $env:NDKROOT
    env_java_home       = $env:JAVA_HOME
    resolved_sdk_root   = $resolvedAndroidHome
    resolved_ndk_root   = $resolvedNdkRoot
    sdk_platforms       = $sdkPlatforms
    sdk_build_tools     = $sdkBuildTools
    ndk_versions        = $ndkVersions
    java_found          = $javaProbe.found
    java_path           = $javaProbe.path
    java_version_line   = $javaVersionText
    is_jdk_17           = $isJdk17
    adb_found           = $adbVerProbe.found
    adb_path            = $adbVerProbe.path
    adb_version         = Get-FirstNonEmptyLine $adbVerProbe.stdout
    adb_devices         = $connectedDevices
}

Write-StatusLine "Android Studio" (if ($androidStudioPath) { $androidStudioPath } else { "Not detected in standard paths" }) (if ($androidStudioPath) { "OK" } else { "WARN" })
Write-StatusLine "Android SDK" (if ($resolvedAndroidHome) { "$resolvedAndroidHome | Platforms: $($sdkPlatforms -join ', ')" } else { "Missing" }) (if ($resolvedAndroidHome -and $sdkPlatforms.Count -gt 0) { "OK" } else { "WARN" })
Write-StatusLine "Android NDK" (if ($resolvedNdkRoot) { "$resolvedNdkRoot | Versions: $($ndkVersions -join ', ')" } else { "Missing" }) (if ($resolvedNdkRoot) { "OK" } else { "WARN" })
Write-StatusLine "Java / JDK 17" (if ($javaVersionText) { "$javaVersionText (JDK17=$isJdk17)" } else { "Missing" }) (if ($isJdk17) { "OK" } elseif ($javaProbe.found) { "WARN" } else { "FAIL" })
Write-StatusLine "ADB & Devices" (if ($adbVerProbe.found) { "$($report.android_toolchain.adb_version) | Devices: $($connectedDevices.Count)" } else { "adb not found" }) (if ($adbVerProbe.found) { "OK" } else { "WARN" })

if (-not $resolvedAndroidHome) { [void]$report.warnings.Add("ANDROID_HOME / Android SDK not found; required for PICO Android ARM64 APK packaging.") }
if (-not $resolvedNdkRoot) { [void]$report.warnings.Add("NDKROOT / Android NDK (r25b/r26/r27 per UE 5.5) not found; required for PICO Android APK packaging.") }
if (-not $isJdk17) { [void]$report.warnings.Add("JDK 17 not active on JAVA_HOME/PATH (detected: $javaVersionText); UE 5.5 Gradle packaging expects JDK 17.") }

# ============================================================================
# 5. Original Project Read-Only Audit (F:\ NEVER MODIFIED)
# ============================================================================
Write-Section "5. Original Project Read-Only Audit (F:\ Protected)"

$origExists = Test-Path -LiteralPath $OriginalUProjectPath
$origDir = Split-Path -Path $OriginalUProjectPath -Parent
$origData = [ordered]@{
    uproject_path           = $OriginalUProjectPath
    exists                  = $origExists
    read_only_verified      = $true
    engine_association      = $null
    is_blueprint_only       = $null
    modules                 = @()
    plugins_enabled         = @()
    win64_only_plugin_traps = @()
    verified_maps           = [ordered]@{}
    content_packs           = @()
    config_files_present    = [ordered]@{}
}

$win64TrapPattern = '^(DLSS|NIS|Streamline|DLSSMoviePipelineSupport)'

if ($origExists) {
    try {
        $uprojJson = Get-Content -LiteralPath $OriginalUProjectPath -Raw -Encoding UTF8 | ConvertFrom-Json
        $origData.engine_association = $uprojJson.EngineAssociation

        $hasModulesProp = $null -ne $uprojJson.PSObject.Properties["Modules"] -and $null -ne $uprojJson.Modules
        if ($hasModulesProp) {
            foreach ($m in $uprojJson.Modules) {
                $origData.modules += [ordered]@{
                    name          = $m.Name
                    type          = $m.Type
                    loading_phase = $m.LoadingPhase
                }
            }
        }
        $sourceDirExists = Test-Path -LiteralPath (Join-Path $origDir "Source")
        $origData.is_blueprint_only = (-not $sourceDirExists) -or ($origData.modules.Count -eq 0)

        $hasPluginsProp = $null -ne $uprojJson.PSObject.Properties["Plugins"] -and $null -ne $uprojJson.Plugins
        if ($hasPluginsProp) {
            foreach ($p in $uprojJson.Plugins) {
                if ($p.Enabled -eq $true) {
                    $origData.plugins_enabled += $p.Name
                    if ($p.Name -match $win64TrapPattern) {
                        $origData.win64_only_plugin_traps += $p.Name
                    }
                }
            }
        }

        $expectedMaps = @(
            "Content\SCI_FI_Moon_Base\Maps\SpaceVR.umap",
            "Content\Brushify\Maps\Moon\Moon.umap"
        )
        foreach ($relMap in $expectedMaps) {
            $fullMap = Join-Path $origDir $relMap
            $origData.verified_maps[$relMap] = Test-Path -LiteralPath $fullMap
        }

        $contentDir = Join-Path $origDir "Content"
        if (Test-Path -LiteralPath $contentDir) {
            $origData.content_packs = @(Get-ChildItem -LiteralPath $contentDir -Directory -ErrorAction SilentlyContinue | Sort-Object Name | Select-Object -ExpandProperty Name)
        }

        foreach ($cfgName in @("DefaultEngine.ini", "DefaultGame.ini", "DefaultInput.ini")) {
            $cfgPath = Join-Path (Join-Path $origDir "Config") $cfgName
            $origData.config_files_present[$cfgName] = Test-Path -LiteralPath $cfgPath
        }
    } catch {
        [void]$report.warnings.Add("Error inspecting original .uproject (read-only): $($_.Exception.Message)")
    }
    Write-StatusLine "Original .uproject" "Found (Read-Only) | BlueprintOnly=$($origData.is_blueprint_only)" "OK"
    if ($origData.win64_only_plugin_traps.Count -gt 0) {
        Write-StatusLine "Win64 Plugin Traps" ($origData.win64_only_plugin_traps -join ", ") "WARN"
        [void]$report.warnings.Add("Original project enables Win64-only NVIDIA plugins ($($origData.win64_only_plugin_traps -join ', ')); 01_sync_and_configure_project.ps1 MUST isolate/disable them in the G:\ working copy before Android packaging.")
    }
    Write-StatusLine "Original Content Packs" ("{0} folders ({1})" -f $origData.content_packs.Count, (($origData.content_packs | Select-Object -First 8) -join ", ")) "OK"
} else {
    Write-StatusLine "Original .uproject" "Not found at $OriginalUProjectPath" "FAIL"
    [void]$report.blockers.Add("Original project not found at $OriginalUProjectPath")
}
$report.original_project = $origData

# ============================================================================
# 6. Competition Folder Audit (G:\PICO_Moon_2026 & Windows Codex files)
# ============================================================================
Write-Section "6. Competition Workspace Audit (G:\PICO_Moon_2026)"

$compExists = Test-Path -LiteralPath $CompetitionRoot
$compEntries = @()
$statusMdPath = $null
$statusMdPreview = @()

if ($compExists) {
    $items = Get-ChildItem -LiteralPath $CompetitionRoot -Force -ErrorAction SilentlyContinue | Sort-Object PSIsContainer, Name
    foreach ($it in $items) {
        $compEntries += [ordered]@{
            name          = $it.Name
            is_directory  = $it.PSIsContainer
            size_bytes    = if ($it.PSIsContainer) { $null } else { $it.Length }
            last_write    = $it.LastWriteTime.ToString("yyyy-MM-ddTHH:mm:ssK")
        }
    }

    $foundStatusFiles = @(Get-ChildItem -LiteralPath $CompetitionRoot -Filter "STATUS.md" -Recurse -Depth 2 -ErrorAction SilentlyContinue)
    if ($foundStatusFiles.Count -gt 0) {
        $statusMdPath = $foundStatusFiles[0].FullName
        try {
            $statusMdPreview = @(Get-Content -LiteralPath $statusMdPath -TotalCount 40 -Encoding UTF8)
        } catch {}
    }

    Write-StatusLine "Competition Root" "$CompetitionRoot ($($compEntries.Count) top-level entries)" "OK"
    if ($statusMdPath) {
        Write-StatusLine "Detected STATUS.md" $statusMdPath "OK"
    }
} else {
    Write-StatusLine "Competition Root" "Does not exist yet at $CompetitionRoot" "WARN"
}

$report.competition_dir = [ordered]@{
    root_path          = $CompetitionRoot
    exists             = $compExists
    top_level_entries  = $compEntries
    status_md_path     = $statusMdPath
    status_md_preview  = $statusMdPreview
}

# ============================================================================
# 7. PICO OpenXR Plugins Discovery (Engine / Marketplace / Workspace)
# ============================================================================
Write-Section "7. PICO OpenXR Plugin Discovery"

$picoSearchRoots = @(
    (Join-Path $UE5Root "Engine\Plugins"),
    (Join-Path $UE5Root "Engine\Plugins\Marketplace"),
    $CompetitionRoot,
    (Join-Path $origDir "Plugins")
)
$foundPicoPlugins = @()
foreach ($sRoot in $picoSearchRoots) {
    if (-not [string]::IsNullOrWhiteSpace($sRoot) -and (Test-Path -LiteralPath $sRoot)) {
        $hits = Get-ChildItem -LiteralPath $sRoot -Filter "*PICO*.uplugin" -Recurse -ErrorAction SilentlyContinue
        foreach ($h in $hits) {
            $foundPicoPlugins += [ordered]@{
                name = [System.IO.Path]::GetFileNameWithoutExtension($h.Name)
                path = $h.FullName
            }
        }
    }
}

$report.pico_plugins = [ordered]@{
    installed_count = $foundPicoPlugins.Count
    plugins         = $foundPicoPlugins
}

if ($foundPicoPlugins.Count -gt 0) {
    Write-StatusLine "PICO OpenXR Plugins" (($foundPicoPlugins | ForEach-Object { $_.name }) -join ", ") "OK"
} else {
    Write-StatusLine "PICO OpenXR Plugins" "No PICO*.uplugin found yet (standard UE OpenXR still available)" "WARN"
    [void]$report.warnings.Add("No PICOOpenXR / PICOXR plugin (.uplugin) found in UE 5.5 or G:\PICO_Moon_2026. Standard UE OpenXR works for base VR, or install official PICO OpenXR Unreal SDK for PICO-specific extensions.")
}

# ============================================================================
# 8. CLI Tools Audit (tripo, pico-cli, node, npm, git, gh, python)
# ============================================================================
Write-Section "8. Developer CLI Tools Audit"

$cliChecks = @(
    @{ key = "git";      cmd = "git";      args = @("--version") },
    @{ key = "gh";       cmd = "gh";       args = @("--version") },
    @{ key = "node";     cmd = "node";     args = @("--version") },
    @{ key = "npm";      cmd = "npm";      args = @("--version") },
    @{ key = "python";   cmd = "python";   args = @("--version") },
    @{ key = "tripo";    cmd = "tripo";    args = @("--version") },
    @{ key = "pico_cli"; cmd = "pico-cli"; args = @("--version") }
)

foreach ($check in $cliChecks) {
    $probe = Invoke-ExternalProbe -FilePath $check.cmd -Arguments $check.args
    $ver = Get-FirstNonEmptyLine $probe.stdout
    if ([string]::IsNullOrWhiteSpace($ver)) { $ver = Get-FirstNonEmptyLine $probe.stderr }
    $report.cli_tools[$check.key] = [ordered]@{
        found     = $probe.found
        path      = $probe.path
        version   = $ver
        exit_code = $probe.exit_code
    }
    Write-StatusLine ("CLI: " + $check.cmd) (if ($probe.found) { "$ver ($($probe.path))" } else { "Not installed / not on PATH" }) (if ($probe.found) { "OK" } else { "INFO" })
}

# ============================================================================
# 9. Readiness Summary & Save JSON Report
# ============================================================================
Write-Section "9. Readiness Verdict & Report Export"

$readyWin64   = ($report.unreal_engine.build_bat_ok -and $report.unreal_engine.run_uat_bat_ok -and $report.visual_studio.has_usable_msvc -and $origExists)
$readyAndroid = ($readyWin64 -and (-not [string]::IsNullOrWhiteSpace($resolvedAndroidHome)) -and (-not [string]::IsNullOrWhiteSpace($resolvedNdkRoot)) -and $isJdk17)
$readyPySetup = ($report.unreal_engine.editor_cmd_exe_ok -and $origExists)

$report.readiness = [ordered]@{
    ready_for_win64_build        = [bool]$readyWin64
    ready_for_android_pico_build = [bool]$readyAndroid
    ready_for_editor_python_setup = [bool]$readyPySetup
    original_project_verified    = [bool]$origExists
    headset_connected_via_adb    = ($connectedDevices.Count -gt 0)
    blocker_count                = $report.blockers.Count
    warning_count                = $report.warnings.Count
}

Write-StatusLine "Win64 Build Ready" ([string]$readyWin64) (if ($readyWin64) { "OK" } else { "FAIL" })
Write-StatusLine "Android PICO APK Ready" ([string]$readyAndroid) (if ($readyAndroid) { "OK" } else { "WARN" })
Write-StatusLine "Editor Python Setup Ready" ([string]$readyPySetup) (if ($readyPySetup) { "OK" } else { "FAIL" })
Write-StatusLine "PICO Headset via ADB" (if ($connectedDevices.Count -gt 0) { "$($connectedDevices.Count) device(s)" } else { "None attached [PENDING HEADSET TEST]" }) "INFO"

$jsonText = $report | ConvertTo-Json -Depth 10
Write-Utf8NoBom -Path $OutputReportPath -Content $jsonText

Write-StatusLine "Report Written" $OutputReportPath "OK"
Write-Host ""
exit 0
