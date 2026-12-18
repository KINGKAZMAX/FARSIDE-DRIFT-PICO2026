<#
.SYNOPSIS
    FARSIDE DRIFT - Unreal Engine 5.5 Win64 & PICO Android ARM64 Vulkan Build Orchestrator
.DESCRIPTION
    Compiles Editor + Game targets via UnrealBuildTool (Build.bat) and packages via
    RunUAT.bat BuildCookRun for Win64, Android (PICO ARM64 Vulkan ASTC), or All.
    - Captures complete build logs per step
    - Verifies Win64-only NVIDIA plugins are safely isolated before Android packaging
    - Optionally runs 02_editor_setup_farside_level.py before cooking (-RunLevelSetupBeforeCook)
    - Locates output .exe, .apk, and .obb artifacts, computes SHA-256 hashes & sizes
    - Writes structured build_manifest.json for submission & reproducibility proof
.NOTES
    Competition : PICO Space Program 2026 (China Region) - FARSIDE DRIFT
    Safety Rule : Never touches F:\ original project. Operates only on G:\ working copy.
    Compatibility: Windows PowerShell 5.1 & PowerShell 7+
#>

[CmdletBinding()]
param(
    [ValidateSet("Win64", "Android", "All")]
    [string]$Target = "All",

    [ValidateSet("Development", "Shipping")]
    [string]$Config = "Development",

    [string]$WorkingProjectDir = "G:\PICO_Moon_2026\FarsideDrift",
    [string]$UE5Root = "D:\Program Files\Epic Games\UE_5.5",
    [string]$OutputRoot = "G:\PICO_Moon_2026\builds",
    [string]$MapToCook = "/Game/Maps/FarsideDrift_Main",
    [string]$AndroidCookFlavor = "ASTC",

    [switch]$SkipEditorBuild,
    [switch]$RunLevelSetupBeforeCook,
    [switch]$Clean,
    [switch]$Distribution
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

try {
    [Console]::InputEncoding  = [System.Text.UTF8Encoding]::new($false)
    [Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
    $OutputEncoding           = [System.Text.UTF8Encoding]::new($false)
} catch {}

# ----------------------------------------------------------------------------
# Helpers
# ----------------------------------------------------------------------------
function Write-Banner {
    param([string]$Title)
    Write-Host ""
    Write-Host ("=" * 76) -ForegroundColor Cyan
    Write-Host ("  " + $Title) -ForegroundColor Cyan
    Write-Host ("=" * 76) -ForegroundColor Cyan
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
    $enc = New-Object System.Text.UTF8Encoding($false)
    [System.IO.File]::WriteAllText($Path, $Content, $enc)
}

function Invoke-LoggedStep {
    param(
        [Parameter(Mandatory = $true)][string]$StepName,
        [Parameter(Mandatory = $true)][string]$Executable,
        [Parameter(Mandatory = $true)][string[]]$Arguments,
        [Parameter(Mandatory = $true)][string]$LogPath
    )

    Write-Banner $StepName
    Write-Host ("Command : `"{0}`" {1}" -f $Executable, ($Arguments -join " ")) -ForegroundColor DarkCyan
    Write-Host ("Log File: {0}" -f $LogPath) -ForegroundColor Gray

    $logParent = Split-Path -Path $LogPath -Parent
    if (-not (Test-Path -LiteralPath $logParent)) {
        New-Item -ItemType Directory -Path $logParent -Force | Out-Null
    }

    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    $startIso = (Get-Date).ToString("yyyy-MM-ddTHH:mm:ssK")
    $enc = New-Object System.Text.UTF8Encoding($false)
    $writer = New-Object System.IO.StreamWriter($LogPath, $false, $enc)
    $writer.AutoFlush = $true

    $exitCode = -1
    $prevEap = $ErrorActionPreference
    try {
        $writer.WriteLine("# Step: $StepName")
        $writer.WriteLine("# Started: $startIso")
        $writer.WriteLine("# Command: `"$Executable`" $($Arguments -join ' ')")
        $writer.WriteLine(("-" * 76))

        $ErrorActionPreference = "Continue"
        & $Executable @Arguments 2>&1 | ForEach-Object {
            $lineText = if ($null -ne $_) { $_.ToString() } else { "" }
            Write-Host $lineText
            $writer.WriteLine($lineText)
        }
        $exitCode = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $prevEap
        $sw.Stop()
        $writer.WriteLine(("-" * 76))
        $writer.WriteLine("# ExitCode: $exitCode | DurationSec: $([math]::Round($sw.Elapsed.TotalSeconds, 2))")
        $writer.Dispose()
    }

    $status = if ($exitCode -eq 0) { "SUCCEEDED" } else { "FAILED" }
    $color = if ($exitCode -eq 0) { "Green" } else { "Red" }
    Write-Host ("[{0}] {1} (exit={2}, duration={3:N1}s)" -f $status, $StepName, $exitCode, $sw.Elapsed.TotalSeconds) -ForegroundColor $color

    return [ordered]@{
        step_name    = $StepName
        status       = $status
        exit_code    = $exitCode
        duration_sec = [math]::Round($sw.Elapsed.TotalSeconds, 2)
        started_at   = $startIso
        finished_at  = (Get-Date).ToString("yyyy-MM-ddTHH:mm:ssK")
        executable   = $Executable
        arguments    = $Arguments
        log_path     = $LogPath
    }
}

function Get-ArtifactInventory {
    param(
        [Parameter(Mandatory = $true)][string]$Directory,
        [Parameter(Mandatory = $true)][string[]]$Extensions
    )
    $items = @()
    if (-not (Test-Path -LiteralPath $Directory)) { return $items }

    $files = Get-ChildItem -LiteralPath $Directory -Recurse -File -ErrorAction SilentlyContinue |
        Where-Object { $Extensions -contains $_.Extension.ToLowerInvariant() } |
        Sort-Object FullName

    foreach ($f in $files) {
        $hashObj = Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256
        $role = "artifact"
        if ($f.Extension -ieq ".exe") {
            if ($f.FullName -match '\\Binaries\\Win64\\') { $role = "win64_game_binary" }
            else { $role = "win64_launcher_exe" }
        } elseif ($f.Extension -ieq ".apk") {
            $role = "pico_android_apk"
        } elseif ($f.Extension -ieq ".obb") {
            $role = "android_obb_expansion"
        }
        $items += [ordered]@{
            name       = $f.Name
            role       = $role
            path       = $f.FullName
            size_bytes = $f.Length
            size_mb    = [math]::Round(($f.Length / 1MB), 2)
            sha256     = $hashObj.Hash.ToLowerInvariant()
            last_write = $f.LastWriteTime.ToString("yyyy-MM-ddTHH:mm:ssK")
        }
    }
    return $items
}

function Get-RepoGitCommit {
    param([string]$StartDir)
    try {
        $prevEap = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        $sha = (& git -C $StartDir rev-parse HEAD 2>$null)
        $exit = $LASTEXITCODE
        $ErrorActionPreference = $prevEap
        if ($exit -eq 0 -and -not [string]::IsNullOrWhiteSpace($sha)) {
            return $sha.Trim()
        }
    } catch {}
    return $null
}

# ============================================================================
# Pre-flight Validation
# ============================================================================
Write-Banner "FARSIDE DRIFT Build Pipeline - Target=$Target | Config=$Config"

# Safety guard: NEVER build directly inside F:\ original graduation drive/folder
$normWorkDir = ([System.IO.Path]::GetFullPath($WorkingProjectDir)).ToLowerInvariant()
if ($normWorkDir -match '^f:\\' -or $normWorkDir -like '*spacevr_shoubing*') {
    throw "SAFETY ABORT: Refusing to build inside protected original F:\ drive/project ($WorkingProjectDir). Use G:\PICO_Moon_2026\FarsideDrift."
}

if (-not (Test-Path -LiteralPath $WorkingProjectDir)) {
    throw "WorkingProjectDir not found: $WorkingProjectDir. Run 01_sync_and_configure_project.ps1 first."
}

$uprojFiles = @(Get-ChildItem -LiteralPath $WorkingProjectDir -Filter "*.uproject" -File)
if ($uprojFiles.Count -eq 0) {
    throw "No .uproject file found in $WorkingProjectDir"
}
$uprojPath = $uprojFiles[0].FullName
$projectName = [System.IO.Path]::GetFileNameWithoutExtension($uprojFiles[0].Name)

$buildBat     = Join-Path $UE5Root "Engine\Build\BatchFiles\Build.bat"
$runUatBat    = Join-Path $UE5Root "Engine\Build\BatchFiles\RunUAT.bat"
$editorCmdExe = Join-Path $UE5Root "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"

foreach ($req in @($buildBat, $runUatBat, $editorCmdExe)) {
    if (-not (Test-Path -LiteralPath $req)) {
        throw "Required UE 5.5 executable not found: $req"
    }
}

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$repoRoot = [System.IO.Path]::GetFullPath((Join-Path $scriptDir "..\.."))
$levelSetupPy = Join-Path $scriptDir "02_editor_setup_farside_level.py"

$timestamp = (Get-Date).ToString("yyyyMMdd_HHmmss")
$logDir = Join-Path $OutputRoot ("logs\" + $timestamp)
New-Item -ItemType Directory -Path $logDir -Force | Out-Null

$win64ArchiveDir   = Join-Path $OutputRoot ("Win64_" + $Config)
$androidArchiveDir = Join-Path $OutputRoot ("Android_" + $Config)

# Android pre-flight check: verify NVIDIA Win64 plugins will NOT break Android ARM64 cook/compile
$buildAndroid = ($Target -eq "Android" -or $Target -eq "All")
$buildWin64   = ($Target -eq "Win64" -or $Target -eq "All")

if ($buildAndroid) {
    $uprojObj = Get-Content -LiteralPath $uprojPath -Raw -Encoding UTF8 | ConvertFrom-Json
    $androidTraps = @()
    if ($null -ne $uprojObj.PSObject.Properties["Plugins"] -and $null -ne $uprojObj.Plugins) {
        foreach ($p in $uprojObj.Plugins) {
            if ($p.Enabled -eq $true -and $p.Name -match '^(DLSS|NIS|Streamline|DLSSMoviePipelineSupport)') {
                $supported = @()
                if ($null -ne $p.PSObject.Properties["SupportedTargetPlatforms"] -and $null -ne $p.SupportedTargetPlatforms) {
                    $supported = @($p.SupportedTargetPlatforms)
                }
                if ($supported.Count -eq 0 -or ($supported -contains "Android")) {
                    $androidTraps += $p.Name
                }
            }
        }
    }
    if ($androidTraps.Count -gt 0) {
        throw "ANDROID BUILD TRAP DETECTED in $uprojPath! Win64-only NVIDIA plugin(s) still enabled for Android: $($androidTraps -join ', '). Run 01_sync_and_configure_project.ps1 first!"
    }

    # Ensure Android env hints are surfaced clearly
    if ([string]::IsNullOrWhiteSpace($env:ANDROID_HOME) -and (Test-Path -LiteralPath (Join-Path $env:LOCALAPPDATA "Android\Sdk"))) {
        $env:ANDROID_HOME = Join-Path $env:LOCALAPPDATA "Android\Sdk"
        Write-Host ("[INFO] Auto-populated ANDROID_HOME={0} for this build session." -f $env:ANDROID_HOME) -ForegroundColor Yellow
    }
    if ([string]::IsNullOrWhiteSpace($env:ANDROID_HOME)) {
        Write-Host "[WARN] ANDROID_HOME is not set; Android UBT/UAT packaging may fail if UE AndroidSDKSettings paths are unset." -ForegroundColor Yellow
    }
}

$manifest = [ordered]@{
    schema_version    = "1.0.0"
    project           = "FARSIDE DRIFT"
    project_base_name = $projectName
    build_timestamp   = (Get-Date).ToString("yyyy-MM-ddTHH:mm:ssK")
    host              = $env:COMPUTERNAME
    git_commit        = Get-RepoGitCommit -StartDir $repoRoot
    ue5_root          = $UE5Root
    uproject_path     = $uprojPath
    target            = $Target
    configuration     = $Config
    map_to_cook       = $MapToCook
    android_flavor    = if ($buildAndroid) { $AndroidCookFlavor } else { $null }
    log_directory     = $logDir
    steps             = New-Object System.Collections.ArrayList
    artifacts         = [ordered]@{
        win64   = @()
        android = @()
    }
    overall_status    = "FAILED"
    failure_reason    = $null
}

$failed = $false
try {
    # ========================================================================
    # Step 1: Build Editor Target (Required before Python setup or Cook)
    # ========================================================================
    if (-not $SkipEditorBuild) {
        $editorArgs = @(
            "${projectName}Editor",
            "Win64",
            "Development",
            "-Project=$uprojPath",
            "-WaitMutex",
            "-FromMsBuild"
        )
        if ($Clean) { $editorArgs += "-Clean" }

        $res = Invoke-LoggedStep `
            -StepName "Build Editor Target (${projectName}Editor Win64 Development)" `
            -Executable $buildBat `
            -Arguments $editorArgs `
            -LogPath (Join-Path $logDir "01_build_editor_win64.log")
        [void]$manifest.steps.Add($res)
        if ($res.exit_code -ne 0) {
            throw "Editor target build failed (exit code $($res.exit_code)). Inspect $($res.log_path)."
        }
    }

    # ========================================================================
    # Optional Step 1.5: Headless Level Setup (02_editor_setup_farside_level.py)
    # ========================================================================
    if ($RunLevelSetupBeforeCook) {
        if (-not (Test-Path -LiteralPath $levelSetupPy)) {
            throw "Level setup script not found: $levelSetupPy"
        }
        $pyArgs = @(
            $uprojPath,
            "-ExecutePythonScript=$levelSetupPy",
            "-unattended",
            "-nop4",
            "-nosplash",
            "-NullRHI",
            "-stdout",
            "-FullStdOutLogOutput"
        )
        $res = Invoke-LoggedStep `
            -StepName "Headless Editor Level Setup (FarsideDrift_Main)" `
            -Executable $editorCmdExe `
            -Arguments $pyArgs `
            -LogPath (Join-Path $logDir "01b_editor_level_setup.log")
        [void]$manifest.steps.Add($res)
        if ($res.exit_code -ne 0) {
            throw "Headless level setup failed (exit code $($res.exit_code)). Inspect $($res.log_path)."
        }
    }

    # ========================================================================
    # Step 2: Win64 Game Build & Package (Build.bat + RunUAT BuildCookRun)
    # ========================================================================
    if ($buildWin64) {
        $winBuildArgs = @(
            $projectName,
            "Win64",
            $Config,
            "-Project=$uprojPath",
            "-WaitMutex",
            "-FromMsBuild"
        )
        if ($Clean) { $winBuildArgs += "-Clean" }

        $resWinBuild = Invoke-LoggedStep `
            -StepName "Build Game Target ($projectName Win64 $Config)" `
            -Executable $buildBat `
            -Arguments $winBuildArgs `
            -LogPath (Join-Path $logDir "02_build_game_win64_${Config}.log")
        [void]$manifest.steps.Add($resWinBuild)
        if ($resWinBuild.exit_code -ne 0) {
            throw "Win64 game compilation failed (exit code $($resWinBuild.exit_code)). Inspect $($resWinBuild.log_path)."
        }

        $winUatArgs = @(
            "BuildCookRun",
            "-project=$uprojPath",
            "-noP4",
            "-platform=Win64",
            "-clientconfig=$Config",
            "-serverconfig=$Config",
            "-cook",
            "-map=$MapToCook",
            "-build",
            "-stage",
            "-package",
            "-pak",
            "-archive",
            "-archivedirectory=$win64ArchiveDir",
            "-utf8output",
            "-unattended"
        )
        if ($Clean) { $winUatArgs += "-clean" }

        $resWinUat = Invoke-LoggedStep `
            -StepName "Cook & Package Win64 ($Config) -> $win64ArchiveDir" `
            -Executable $runUatBat `
            -Arguments $winUatArgs `
            -LogPath (Join-Path $logDir "03_uat_package_win64_${Config}.log")
        [void]$manifest.steps.Add($resWinUat)
        if ($resWinUat.exit_code -ne 0) {
            throw "Win64 RunUAT BuildCookRun failed (exit code $($resWinUat.exit_code)). Inspect $($resWinUat.log_path)."
        }

        $manifest.artifacts.win64 = @(Get-ArtifactInventory -Directory $win64ArchiveDir -Extensions @(".exe"))
        if ($manifest.artifacts.win64.Count -eq 0) {
            throw "Win64 packaging exited 0 but no .exe artifact was found in $win64ArchiveDir"
        }
    }

    # ========================================================================
    # Step 3: Android ARM64 Vulkan (PICO) Build & APK Package
    # ========================================================================
    if ($buildAndroid) {
        $andBuildArgs = @(
            $projectName,
            "Android",
            $Config,
            "-Project=$uprojPath",
            "-WaitMutex",
            "-FromMsBuild"
        )
        if ($Clean) { $andBuildArgs += "-Clean" }

        $resAndBuild = Invoke-LoggedStep `
            -StepName "Build Game Target ($projectName Android ARM64 $Config)" `
            -Executable $buildBat `
            -Arguments $andBuildArgs `
            -LogPath (Join-Path $logDir "04_build_game_android_${Config}.log")
        [void]$manifest.steps.Add($resAndBuild)
        if ($resAndBuild.exit_code -ne 0) {
            throw "Android game compilation failed (exit code $($resAndBuild.exit_code)). Inspect $($resAndBuild.log_path)."
        }

        $andUatArgs = @(
            "BuildCookRun",
            "-project=$uprojPath",
            "-noP4",
            "-platform=Android",
            "-cookflavor=$AndroidCookFlavor",
            "-clientconfig=$Config",
            "-serverconfig=$Config",
            "-cook",
            "-map=$MapToCook",
            "-build",
            "-stage",
            "-package",
            "-pak",
            "-archive",
            "-archivedirectory=$androidArchiveDir",
            "-utf8output",
            "-unattended"
        )
        if ($Clean) { $andUatArgs += "-clean" }
        if ($Distribution) { $andUatArgs += "-distribution" }

        $resAndUat = Invoke-LoggedStep `
            -StepName "Cook & Package PICO Android APK ($AndroidCookFlavor / $Config) -> $androidArchiveDir" `
            -Executable $runUatBat `
            -Arguments $andUatArgs `
            -LogPath (Join-Path $logDir "05_uat_package_android_${Config}.log")
        [void]$manifest.steps.Add($resAndUat)
        if ($resAndUat.exit_code -ne 0) {
            throw "Android RunUAT BuildCookRun failed (exit code $($resAndUat.exit_code)). Inspect $($resAndUat.log_path)."
        }

        $manifest.artifacts.android = @(Get-ArtifactInventory -Directory $androidArchiveDir -Extensions @(".apk", ".obb"))
        $apkArtifacts = @($manifest.artifacts.android | Where-Object { $_.role -eq "pico_android_apk" })
        if ($apkArtifacts.Count -eq 0) {
            throw "Android packaging exited 0 but no .apk artifact was found in $androidArchiveDir"
        }

        # ====================================================================
        # Step 3.5: Automated PICO OpenXR / Vibe Lab APK Manifest Verification
        # ====================================================================
        $primaryApk = $apkArtifacts[0].path
        $manifestAudit = [ordered]@{
            apk_path          = $primaryApk
            tool_used         = $null
            has_pvr_vr        = $false
            has_immersive_hmd = $false
            has_controller    = $false
            version_name_v200 = $false
            dangerous_perms   = @()
            status            = "SKIPPED_NO_AAPT2"
        }
        $aapt2Candidates = @()
        if (-not [string]::IsNullOrWhiteSpace($env:ANDROID_HOME) -and (Test-Path -LiteralPath (Join-Path $env:ANDROID_HOME "build-tools"))) {
            $aapt2Candidates += Get-ChildItem -LiteralPath (Join-Path $env:ANDROID_HOME "build-tools") -Filter "aapt2.exe" -Recurse -ErrorAction SilentlyContinue | Select-Object -ExpandProperty FullName
        }
        $aapt2Exe = $aapt2Candidates | Sort-Object -Descending | Select-Object -First 1
        if ($aapt2Exe) {
            $manifestDumpLog = Join-Path $logDir "05b_apk_manifest_xmltree.log"
            $dumpText = & $aapt2Exe dump xmltree $primaryApk --file AndroidManifest.xml 2>&1 | Out-String
            Write-Utf8NoBom -Path $manifestDumpLog -Content $dumpText
            $manifestAudit.tool_used = $aapt2Exe
            $manifestAudit.has_pvr_vr = ($dumpText -match 'pvr\.app\.type')
            $manifestAudit.has_immersive_hmd = ($dumpText -match 'org\.khronos\.openxr\.intent\.category\.IMMERSIVE_HMD')
            $manifestAudit.has_controller = ($dumpText -match '"controller"')
            $manifestAudit.version_name_v200 = ($dumpText -match 'V2\.0\.0')
            foreach ($perm in @("RECORD_AUDIO", "CAMERA", "MANAGE_EXTERNAL_STORAGE", "ACCESS_FINE_LOCATION")) {
                if ($dumpText -match $perm) { $manifestAudit.dangerous_perms += $perm }
            }
            $manifestAudit.status = if ($manifestAudit.has_pvr_vr -and $manifestAudit.has_immersive_hmd -and $manifestAudit.version_name_v200 -and $manifestAudit.dangerous_perms.Count -eq 0) { "PASS" } else { "WARN_CHECK_MANIFEST" }
            Write-Host ("[AUDIT] APK Manifest check ({0}): pvr.vr={1} IMMERSIVE_HMD={2} controller={3} V2.0.0={4} dangerousPerms={5}" -f $manifestAudit.status, $manifestAudit.has_pvr_vr, $manifestAudit.has_immersive_hmd, $manifestAudit.has_controller, $manifestAudit.version_name_v200, ($manifestAudit.dangerous_perms -join ",")) -ForegroundColor Cyan
        } else {
            Write-Host "[WARN] aapt2.exe not found under ANDROID_HOME\build-tools; skipped automated AndroidManifest.xml audit." -ForegroundColor Yellow
        }
        $manifest["android_manifest_audit"] = $manifestAudit
    }

    $manifest.overall_status = "SUCCEEDED"
} catch {
    $failed = $true
    $manifest.overall_status = "FAILED"
    $manifest.failure_reason = $_.Exception.Message
    Write-Host ("[FAIL] Build pipeline error: {0}" -f $_.Exception.Message) -ForegroundColor Red
}

# Always persist build_manifest.json (latest + timestamped archive)
$latestManifestPath   = Join-Path $OutputRoot "build_manifest.json"
$archivedManifestPath = Join-Path $OutputRoot ("manifests\build_manifest_" + $timestamp + ".json")
$manifestJson = $manifest | ConvertTo-Json -Depth 10
Write-Utf8NoBom -Path $latestManifestPath -Content $manifestJson
Write-Utf8NoBom -Path $archivedManifestPath -Content $manifestJson

Write-Banner ("Build Summary: " + $manifest.overall_status)
Write-Host ("Manifest : {0}" -f $latestManifestPath) -ForegroundColor Cyan
Write-Host ("Logs     : {0}" -f $logDir) -ForegroundColor Gray

foreach ($art in $manifest.artifacts.win64) {
    Write-Host ("  [Win64  ] {0} ({1} MB) SHA256={2}" -f $art.path, $art.size_mb, $art.sha256) -ForegroundColor Green
}
foreach ($art in $manifest.artifacts.android) {
    Write-Host ("  [Android] {0} ({1} MB) SHA256={2}" -f $art.path, $art.size_mb, $art.sha256) -ForegroundColor Green
}

if ($failed) { exit 1 }
exit 0
