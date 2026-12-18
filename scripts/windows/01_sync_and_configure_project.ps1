<#
.SYNOPSIS
    FARSIDE DRIFT - Sync Original UE 5.5 Project to Working Copy & Configure for Win64 + PICO OpenXR
.DESCRIPTION
    Safely creates/updates the competition working copy at G:\PICO_Moon_2026\FarsideDrift
    WITHOUT EVER modifying the original graduation project on F:\.
    - Copies original project via robocopy (excluding Saved/Intermediate/Binaries) ONLY if not already copied
    - Installs FarsideDriftCore C++ module into Source\FarsideDriftCore\
    - Generates UE 5.5 <Project>.Target.cs and <Project>Editor.Target.cs if the original project was Blueprint-only
    - Patches .uproject JSON cleanly (registers FarsideDriftCore, enables OpenXR/XRBase/EnhancedInput/Python editor tools,
      and disables/isolates Win64-only NVIDIA DLSS/NIS/Streamline plugins so Android ARM64 Vulkan NEVER fails)
    - Backs up existing Config\*.ini and merges OpenXR / Android ARM64 Vulkan / MinSDK=29 / TargetSDK=34 /
      AndroidFileServer Shipping fix / GameInstance & GameMode defaults into DefaultEngine.ini, DefaultGame.ini,
      Config\Android\AndroidEngine.ini, and Config\Windows\WindowsEngine.ini
.NOTES
    Competition : PICO Space Program 2026 (China Region) - FARSIDE DRIFT
    Safety Rule : STRICTLY READ-ONLY on F:\ original project!
    Compatibility: Windows PowerShell 5.1 & PowerShell 7+
#>

[CmdletBinding()]
param(
    [string]$OriginalProjectDir = "F:\100_项目\2025 Graduation Design Exhibition\1-SpaceXR\SpaceVR_ShouBing",
    [string]$CompetitionRoot = "G:\PICO_Moon_2026",
    [string]$WorkingProjectDir = "G:\PICO_Moon_2026\FarsideDrift",
    [string]$UEUpgradeSourceDir = "",
    [string]$UE5Root = "D:\Program Files\Epic Games\UE_5.5",
    [int]$AndroidMinSdk = 29,
    [int]$AndroidTargetSdk = 34,
    [switch]$ForceResyncContent,
    [switch]$RegenerateTargetFiles,
    [switch]$KeepWin64NvidiaPlugins,
    [switch]$PreserveEngineAssociation,
    [switch]$SkipCppCopy
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

try {
    [Console]::InputEncoding  = [System.Text.UTF8Encoding]::new($false)
    [Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
    $OutputEncoding           = [System.Text.UTF8Encoding]::new($false)
} catch {}

# Resolve default ue_upgrade directory relative to this script (<repo>\scripts\windows\ -> <repo>\ue_upgrade)
if ([string]::IsNullOrWhiteSpace($UEUpgradeSourceDir)) {
    $scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
    $repoRoot = [System.IO.Path]::GetFullPath((Join-Path $scriptDir "..\.."))
    $UEUpgradeSourceDir = Join-Path $repoRoot "ue_upgrade"
}

# ----------------------------------------------------------------------------
# Helpers
# ----------------------------------------------------------------------------
function Write-Step {
    param([string]$Message)
    Write-Host ""
    Write-Host ("==> " + $Message) -ForegroundColor Cyan
}

function Write-Ok { param([string]$Msg) Write-Host ("[OK  ] " + $Msg) -ForegroundColor Green }
function Write-Warn { param([string]$Msg) Write-Host ("[WARN] " + $Msg) -ForegroundColor Yellow }
function Write-Info { param([string]$Msg) Write-Host ("[INFO] " + $Msg) -ForegroundColor Gray }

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

function Normalize-DirPath {
    param([string]$Path)
    return ([System.IO.Path]::GetFullPath($Path)).TrimEnd('\', '/').ToLowerInvariant()
}

function Find-InstalledPluginsMap {
    param(
        [string]$EngineRoot,
        [string]$ProjectRoot
    )
    $map = @{}
    $roots = @(
        (Join-Path $EngineRoot "Engine\Plugins"),
        (Join-Path $ProjectRoot "Plugins")
    )
    foreach ($r in $roots) {
        if (-not [string]::IsNullOrWhiteSpace($r) -and (Test-Path -LiteralPath $r)) {
            $files = Get-ChildItem -LiteralPath $r -Filter "*.uplugin" -Recurse -ErrorAction SilentlyContinue
            foreach ($f in $files) {
                $name = [System.IO.Path]::GetFileNameWithoutExtension($f.Name)
                if (-not $map.ContainsKey($name)) {
                    $map[$name] = $f.FullName
                }
            }
        }
    }
    return $map
}

function Merge-UnrealIniFile {
    <#
    .SYNOPSIS
        Section-aware, idempotent Unreal Engine INI merger.
        - Replaces existing Key=Value inside matching [Section]
        - Appends array lines (+Key=Value) inside matching [Section] only if exact line does not already exist
        - Preserves all untouched sections and comments
    #>
    param(
        [Parameter(Mandatory = $true)][string]$IniPath,
        [Parameter(Mandatory = $true)][System.Collections.Specialized.OrderedDictionary]$SectionUpdates
    )

    $lines = New-Object System.Collections.Generic.List[string]
    if (Test-Path -LiteralPath $IniPath) {
        $raw = [System.IO.File]::ReadAllLines($IniPath, [System.Text.Encoding]::UTF8)
        foreach ($l in $raw) { [void]$lines.Add($l) }
    }

    foreach ($sectionName in $SectionUpdates.Keys) {
        $headerLine = "[$sectionName]"
        $entries = $SectionUpdates[$sectionName]

        # Locate section bounds
        $sectionStart = -1
        $sectionEnd = $lines.Count
        for ($i = 0; $i -lt $lines.Count; $i++) {
            $trimmed = $lines[$i].Trim()
            if ($trimmed.StartsWith("[") -and $trimmed.EndsWith("]")) {
                if ($sectionStart -ge 0) {
                    $sectionEnd = $i
                    break
                }
                if ($trimmed.Equals($headerLine, [System.StringComparison]::OrdinalIgnoreCase)) {
                    $sectionStart = $i
                }
            }
        }

        if ($sectionStart -lt 0) {
            if ($lines.Count -gt 0 -and -not [string]::IsNullOrWhiteSpace($lines[$lines.Count - 1])) {
                [void]$lines.Add("")
            }
            [void]$lines.Add($headerLine)
            $sectionStart = $lines.Count - 1
            $sectionEnd = $lines.Count
        }

        foreach ($entry in $entries) {
            $key = $entry.Key
            $val = $entry.Value
            $isArrayAdd = $key.StartsWith("+") -or $key.StartsWith("-")
            $targetLine = "$key=$val"

            if ($isArrayAdd) {
                $existsExact = $false
                for ($j = $sectionStart + 1; $j -lt $sectionEnd; $j++) {
                    if ($lines[$j].Trim().Equals($targetLine, [System.StringComparison]::OrdinalIgnoreCase)) {
                        $existsExact = $true
                        break
                    }
                }
                if (-not $existsExact) {
                    $insertIdx = $sectionEnd
                    while ($insertIdx -gt ($sectionStart + 1) -and [string]::IsNullOrWhiteSpace($lines[$insertIdx - 1])) {
                        $insertIdx--
                    }
                    $lines.Insert($insertIdx, $targetLine)
                    $sectionEnd++
                }
            } else {
                $replaced = $false
                $prefixPattern = '^' + [regex]::Escape($key) + '\s*='
                for ($j = $sectionStart + 1; $j -lt $sectionEnd; $j++) {
                    if ($lines[$j].Trim() -match $prefixPattern) {
                        $lines[$j] = $targetLine
                        $replaced = $true
                        break
                    }
                }
                if (-not $replaced) {
                    $insertIdx = $sectionEnd
                    while ($insertIdx -gt ($sectionStart + 1) -and [string]::IsNullOrWhiteSpace($lines[$insertIdx - 1])) {
                        $insertIdx--
                    }
                    $lines.Insert($insertIdx, $targetLine)
                    $sectionEnd++
                }
            }
        }
    }

    $outputText = ($lines -join "`r`n") + "`r`n"
    Write-Utf8NoBom -Path $IniPath -Content $outputText
}

# ============================================================================
# Step 0: Safety Checks (NEVER modify F:\ original!)
# ============================================================================
Write-Step "0. Safety Guard & Path Validation"

if (-not (Test-Path -LiteralPath $OriginalProjectDir)) {
    throw "Original project directory not found: $OriginalProjectDir"
}

$normOrig = Normalize-DirPath $OriginalProjectDir
$normWork = Normalize-DirPath $WorkingProjectDir
if ($normWork -eq $normOrig -or $normWork.StartsWith($normOrig + "\") -or $normOrig.StartsWith($normWork + "\")) {
    throw "SAFETY ABORT: WorkingProjectDir ($WorkingProjectDir) overlaps OriginalProjectDir ($OriginalProjectDir). F:\ original MUST NEVER be modified!"
}

$origUProjFiles = @(Get-ChildItem -LiteralPath $OriginalProjectDir -Filter "*.uproject" -File)
if ($origUProjFiles.Count -eq 0) {
    throw "No .uproject file found in OriginalProjectDir: $OriginalProjectDir"
}
Write-Ok "Original project verified (STRICT READ-ONLY): $($origUProjFiles[0].FullName)"
Write-Ok "Working copy target: $WorkingProjectDir"
Write-Info "UE Upgrade source dir: $UEUpgradeSourceDir"

$timestamp = (Get-Date).ToString("yyyyMMdd_HHmmss")
$syncReport = [ordered]@{
    timestamp               = (Get-Date).ToString("yyyy-MM-ddTHH:mm:ssK")
    original_project_dir    = $OriginalProjectDir
    working_project_dir     = $WorkingProjectDir
    ue_upgrade_source_dir   = $UEUpgradeSourceDir
    robocopy_executed       = $false
    robocopy_exit_code      = $null
    project_base_name       = $null
    uproject_path           = $null
    cpp_module_copied       = $false
    generated_target_files  = @()
    backup_dir              = $null
    plugins_enabled         = @()
    plugins_isolated_win64  = @()
    plugins_skipped_missing = @()
    ini_files_updated       = @()
}

# ============================================================================
# Step 1: Non-Destructive Copy from F:\ to G:\PICO_Moon_2026\FarsideDrift
# ============================================================================
Write-Step "1. Sync Original Project to Competition Working Copy (robocopy)"

if (-not (Test-Path -LiteralPath $WorkingProjectDir)) {
    New-Item -ItemType Directory -Path $WorkingProjectDir -Force | Out-Null
}

$existingWorkUProj = @(Get-ChildItem -LiteralPath $WorkingProjectDir -Filter "*.uproject" -File -ErrorAction SilentlyContinue)
$syncMarkerPath = Join-Path $WorkingProjectDir ".farside_origin_synced.json"

if ($existingWorkUProj.Count -eq 0 -or $ForceResyncContent) {
    Write-Info "Running robocopy from F:\ (read-only) -> $WorkingProjectDir (excluding Saved/Intermediate/Binaries)..."
    $roboArgs = @(
        $OriginalProjectDir,
        $WorkingProjectDir,
        "/E",
        "/COPY:DAT",
        "/DCOPY:DAT",
        "/R:2",
        "/W:3",
        "/MT:8",
        "/NP",
        "/NFL",
        "/NDL",
        "/XD", "Saved", "Intermediate", "Binaries", "DerivedDataCache", ".vs", ".git", ".idea",
        "/XF", "*.sln", "*.suo", "*.opensdf", "*.sdf"
    )
    & robocopy @roboArgs
    $roboCode = $LASTEXITCODE
    $syncReport.robocopy_executed = $true
    $syncReport.robocopy_exit_code = $roboCode

    if ($roboCode -ge 8) {
        throw "robocopy failed with exit code $roboCode while copying original project."
    }
    Write-Ok "robocopy completed cleanly (exit code $roboCode; <8 = success)."

    $markerJson = ([ordered]@{
        copied_from  = $OriginalProjectDir
        copied_at    = (Get-Date).ToString("yyyy-MM-ddTHH:mm:ssK")
        excluded_dirs = @("Saved", "Intermediate", "Binaries", "DerivedDataCache", ".vs", ".git", ".idea")
        robocopy_exit_code = $roboCode
    }) | ConvertTo-Json -Depth 4
    Write-Utf8NoBom -Path $syncMarkerPath -Content $markerJson
} else {
    Write-Ok "Working copy already exists ($($existingWorkUProj[0].Name)); skipping robocopy (pass -ForceResyncContent to re-sync)."
}

$workUProjFiles = @(Get-ChildItem -LiteralPath $WorkingProjectDir -Filter "*.uproject" -File)
if ($workUProjFiles.Count -eq 0) {
    throw "No .uproject found in $WorkingProjectDir after sync."
}
$workUProjFile = $workUProjFiles[0]
$projectBaseName = [System.IO.Path]::GetFileNameWithoutExtension($workUProjFile.Name)
$syncReport.project_base_name = $projectBaseName
$syncReport.uproject_path = $workUProjFile.FullName
Write-Ok "Active working .uproject: $($workUProjFile.FullName) (Target base: $projectBaseName)"

# Create timestamped backup folder inside Working Copy BEFORE mutating .uproject or Config
$backupDir = Join-Path $WorkingProjectDir ("Config\_backups\" + $timestamp)
New-Item -ItemType Directory -Path $backupDir -Force | Out-Null
$syncReport.backup_dir = $backupDir
Copy-Item -LiteralPath $workUProjFile.FullName -Destination (Join-Path $backupDir ($workUProjFile.Name + ".bak")) -Force

# ============================================================================
# Step 2: Copy FarsideDriftCore C++ Module & Generate UE 5.5 Target.cs Files
# ============================================================================
Write-Step "2. Install FarsideDriftCore C++ Module & UE 5.5 Target Rules"

$destSourceDir = Join-Path $WorkingProjectDir "Source"
if (-not (Test-Path -LiteralPath $destSourceDir)) {
    New-Item -ItemType Directory -Path $destSourceDir -Force | Out-Null
}

if (-not $SkipCppCopy) {
    $srcModuleDir = Join-Path $UEUpgradeSourceDir "Source\FarsideDriftCore"
    $dstModuleDir = Join-Path $destSourceDir "FarsideDriftCore"
    if (-not (Test-Path -LiteralPath $srcModuleDir)) {
        throw "FarsideDriftCore C++ source directory not found at: $srcModuleDir (pass -UEUpgradeSourceDir or -SkipCppCopy)."
    }

    & robocopy $srcModuleDir $dstModuleDir /MIR /R:2 /W:2 /NP /NFL /NDL
    $cppRoboCode = $LASTEXITCODE
    if ($cppRoboCode -ge 8) {
        throw "robocopy failed copying FarsideDriftCore module (exit code $cppRoboCode)."
    }
    $syncReport.cpp_module_copied = $true
    Write-Ok "Synced FarsideDriftCore C++ module -> $dstModuleDir"
} else {
    Write-Warn "Skipped FarsideDriftCore C++ copy (-SkipCppCopy)."
}

# Detect if a primary project module already exists in Source\<ProjectBaseName>\<ProjectBaseName>.Build.cs
$primaryModuleBuildCs = Join-Path $destSourceDir (Join-Path $projectBaseName ($projectBaseName + ".Build.cs"))
$hasExistingPrimaryModule = Test-Path -LiteralPath $primaryModuleBuildCs
$extraModulesList = New-Object System.Collections.Generic.List[string]
if ($hasExistingPrimaryModule) {
    [void]$extraModulesList.Add($projectBaseName)
}
[void]$extraModulesList.Add("FarsideDriftCore")
$extraModulesCSharp = ($extraModulesList | ForEach-Object { '"' + $_ + '"' }) -join ", "

$gameTargetPath = Join-Path $destSourceDir ($projectBaseName + ".Target.cs")
$editorTargetPath = Join-Path $destSourceDir ($projectBaseName + "Editor.Target.cs")

$gameTargetContent = @"
// Auto-generated by 01_sync_and_configure_project.ps1 for FARSIDE DRIFT (UE 5.5)
using UnrealBuildTool;
using System.Collections.Generic;

public class ${projectBaseName}Target : TargetRules
{
    public ${projectBaseName}Target(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.AddRange(new string[] { $extraModulesCSharp });
    }
}
"@

$editorTargetContent = @"
// Auto-generated by 01_sync_and_configure_project.ps1 for FARSIDE DRIFT (UE 5.5)
using UnrealBuildTool;
using System.Collections.Generic;

public class ${projectBaseName}EditorTarget : TargetRules
{
    public ${projectBaseName}EditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.AddRange(new string[] { $extraModulesCSharp });
    }
}
"@

if ((-not (Test-Path -LiteralPath $gameTargetPath)) -or $RegenerateTargetFiles) {
    Write-Utf8NoBom -Path $gameTargetPath -Content $gameTargetContent
    $syncReport.generated_target_files += $gameTargetPath
    Write-Ok "Generated Game target rules: $gameTargetPath (Modules: $extraModulesCSharp)"
} else {
    $existingGameTarget = Get-Content -LiteralPath $gameTargetPath -Raw -Encoding UTF8
    if ($existingGameTarget -notmatch "FarsideDriftCore") {
        Copy-Item -LiteralPath $gameTargetPath -Destination (Join-Path $backupDir ($projectBaseName + ".Target.cs.bak")) -Force
        Write-Utf8NoBom -Path $gameTargetPath -Content $gameTargetContent
        $syncReport.generated_target_files += $gameTargetPath
        Write-Warn "Updated existing $gameTargetPath to include FarsideDriftCore (backup saved)."
    } else {
        Write-Info "Existing Game target rules already reference FarsideDriftCore."
    }
}

if ((-not (Test-Path -LiteralPath $editorTargetPath)) -or $RegenerateTargetFiles) {
    Write-Utf8NoBom -Path $editorTargetPath -Content $editorTargetContent
    $syncReport.generated_target_files += $editorTargetPath
    Write-Ok "Generated Editor target rules: $editorTargetPath (Modules: $extraModulesCSharp)"
} else {
    $existingEditorTarget = Get-Content -LiteralPath $editorTargetPath -Raw -Encoding UTF8
    if ($existingEditorTarget -notmatch "FarsideDriftCore") {
        Copy-Item -LiteralPath $editorTargetPath -Destination (Join-Path $backupDir ($projectBaseName + "Editor.Target.cs.bak")) -Force
        Write-Utf8NoBom -Path $editorTargetPath -Content $editorTargetContent
        $syncReport.generated_target_files += $editorTargetPath
        Write-Warn "Updated existing $editorTargetPath to include FarsideDriftCore (backup saved)."
    } else {
        Write-Info "Existing Editor target rules already reference FarsideDriftCore."
    }
}

# ============================================================================
# Step 3: Patch .uproject JSON Cleanly (Modules + OpenXR + Win64 Plugin Isolation)
# ============================================================================
Write-Step "3. Patch .uproject JSON (FarsideDriftCore + OpenXR + Android Build Trap Isolation)"

$installedPlugins = Find-InstalledPluginsMap -EngineRoot $UE5Root -ProjectRoot $WorkingProjectDir
$uprojObj = Get-Content -LiteralPath $workUProjFile.FullName -Raw -Encoding UTF8 | ConvertFrom-Json

# Preserve top-level fields in clean ordered hashtable
$patchedUProj = [ordered]@{
    FileVersion       = if ($null -ne $uprojObj.PSObject.Properties["FileVersion"]) { $uprojObj.FileVersion } else { 3 }
    EngineAssociation = if ($PreserveEngineAssociation -and $null -ne $uprojObj.PSObject.Properties["EngineAssociation"]) { $uprojObj.EngineAssociation } else { "5.5" }
    Category          = if ($null -ne $uprojObj.PSObject.Properties["Category"]) { $uprojObj.Category } else { "" }
    Description       = "FARSIDE DRIFT (PICO Space Program 2026) - OpenXR VR upgrade derived from SpaceVR_ShouBing."
}

# Modules array
$modulesList = New-Object System.Collections.Generic.List[object]
$hasFarsideModule = $false
if ($null -ne $uprojObj.PSObject.Properties["Modules"] -and $null -ne $uprojObj.Modules) {
    foreach ($m in $uprojObj.Modules) {
        $modHash = [ordered]@{
            Name         = $m.Name
            Type         = $m.Type
            LoadingPhase = $m.LoadingPhase
        }
        if ($m.Name -eq "FarsideDriftCore") { $hasFarsideModule = $true }
        [void]$modulesList.Add($modHash)
    }
}
if (-not $hasFarsideModule) {
    [void]$modulesList.Add([ordered]@{
        Name         = "FarsideDriftCore"
        Type         = "Runtime"
        LoadingPhase = "Default"
    })
}
$patchedUProj["Modules"] = $modulesList.ToArray()

# Plugins map (ordered by name preservation)
$pluginOrder = New-Object System.Collections.Generic.List[string]
$pluginEntries = @{}
if ($null -ne $uprojObj.PSObject.Properties["Plugins"] -and $null -ne $uprojObj.Plugins) {
    foreach ($p in $uprojObj.Plugins) {
        $entry = [ordered]@{
            Name    = $p.Name
            Enabled = [bool]$p.Enabled
        }
        foreach ($optField in @("TargetAllowList", "TargetDenyList", "SupportedTargetPlatforms", "PlatformAllowList", "PlatformDenyList", "MarketplaceURL")) {
            if ($null -ne $p.PSObject.Properties[$optField] -and $null -ne $p.$optField) {
                $entry[$optField] = $p.$optField
            }
        }
        if (-not $pluginEntries.ContainsKey($p.Name)) {
            [void]$pluginOrder.Add($p.Name)
        }
        $pluginEntries[$p.Name] = $entry
    }
}

function Set-PluginEntry {
    param(
        [string]$Name,
        [bool]$Enabled,
        [string[]]$SupportedTargetPlatforms = $null,
        [string[]]$TargetAllowList = $null
    )
    $entry = [ordered]@{
        Name    = $Name
        Enabled = $Enabled
    }
    if ($null -ne $SupportedTargetPlatforms -and $SupportedTargetPlatforms.Count -gt 0) {
        $entry["SupportedTargetPlatforms"] = $SupportedTargetPlatforms
    }
    if ($null -ne $TargetAllowList -and $TargetAllowList.Count -gt 0) {
        $entry["TargetAllowList"] = $TargetAllowList
    }
    if (-not $pluginEntries.ContainsKey($Name)) {
        [void]$pluginOrder.Add($Name)
    }
    $pluginEntries[$Name] = $entry
}

# 3A. Isolate / Disable Win64-only NVIDIA plugins (CRITICAL Android ARM64 build trap fix!)
# Note on UE 5.5 FPluginReferenceDescriptor schema:
#   - Platform restriction field is "SupportedTargetPlatforms": ["Win64"]
#   - Target type restriction field is "TargetAllowList": ["Editor"] (NOT platform names!)
$nvidiaTrapRegex = '^(DLSS|NIS|Streamline|DLSSMoviePipelineSupport)'
$knownNvidiaTraps = @(
    "DLSS", "NIS", "StreamlineCore", "StreamlineDLSSG",
    "StreamlineDeepDVC", "StreamlineReflex", "DLSSMoviePipelineSupport"
)
$allTrapNames = New-Object System.Collections.Generic.HashSet[string]
foreach ($n in $knownNvidiaTraps) { [void]$allTrapNames.Add($n) }
foreach ($existingName in @($pluginOrder)) {
    if ($existingName -match $nvidiaTrapRegex) { [void]$allTrapNames.Add($existingName) }
}

foreach ($trapName in $allTrapNames) {
    if ($pluginEntries.ContainsKey($trapName)) {
        $isInstalled = $installedPlugins.ContainsKey($trapName)
        if ($KeepWin64NvidiaPlugins -and $isInstalled) {
            $tAllow = if ($trapName -eq "DLSSMoviePipelineSupport") { @("Editor") } else { $null }
            Set-PluginEntry -Name $trapName -Enabled $true -SupportedTargetPlatforms @("Win64") -TargetAllowList $tAllow
            $syncReport.plugins_isolated_win64 += "$trapName (Win64-only enabled)"
            Write-Warn "Restricted $trapName to SupportedTargetPlatforms=[Win64] (kept enabled for Win64 per -KeepWin64NvidiaPlugins)."
        } else {
            Set-PluginEntry -Name $trapName -Enabled $false -SupportedTargetPlatforms @("Win64")
            $syncReport.plugins_isolated_win64 += "$trapName (disabled + Win64-restricted)"
            Write-Ok "Disabled & Win64-isolated Android build trap plugin: $trapName"
        }
    }
}

# Disable conflicting legacy VR plugins if present
foreach ($legacyVr in @("OculusVR", "GoogleVRHMD", "SteamVR")) {
    if ($pluginEntries.ContainsKey($legacyVr)) {
        Set-PluginEntry -Name $legacyVr -Enabled $false
        Write-Ok "Disabled conflicting legacy VR plugin: $legacyVr"
    }
}

# CRITICAL UE 5.5 Shipping Fix: AndroidFileServer is EnabledByDefault=true in UE 5.5,
# so it is usually ABSENT from SpaceVR.uproject and MUST be explicitly disabled even if not previously listed.
if ($pluginEntries.ContainsKey("AndroidFileServer") -or $installedPlugins.ContainsKey("AndroidFileServer") -or $installedPlugins.Count -eq 0) {
    Set-PluginEntry -Name "AndroidFileServer" -Enabled $false
    Write-Ok "Explicitly disabled default-on AndroidFileServer plugin in .uproject (Shipping APK safety)"
}

# 3B. Enable Required & Available OpenXR / Input / Headless Editor Scripting Plugins
$desiredPlugins = @(
    @{ Name = "OpenXR";                   Required = $true;  TargetAllow = $null },
    @{ Name = "XRBase";                   Required = $true;  TargetAllow = $null },
    @{ Name = "EnhancedInput";            Required = $false; TargetAllow = $null },
    @{ Name = "OpenXREyeTracker";         Required = $false; TargetAllow = $null },
    @{ Name = "OpenXRHandTracking";       Required = $false; TargetAllow = $null },
    @{ Name = "PICOOpenXR";               Required = $false; TargetAllow = $null },
    @{ Name = "PythonScriptPlugin";       Required = $false; TargetAllow = @("Editor") },
    @{ Name = "EditorScriptingUtilities"; Required = $false; TargetAllow = @("Editor") }
)

foreach ($dp in $desiredPlugins) {
    $pName = $dp.Name
    $isPresent = ($installedPlugins.Count -eq 0) -or $installedPlugins.ContainsKey($pName)
    if ($dp.Required -or $isPresent) {
        Set-PluginEntry -Name $pName -Enabled $true -TargetAllowList $dp.TargetAllow
        $syncReport.plugins_enabled += $pName
        Write-Ok "Enabled plugin in .uproject: $pName"
    } else {
        $syncReport.plugins_skipped_missing += $pName
        Write-Info "Skipped optional plugin not installed in UE 5.5/Project: $pName"
    }
}

$finalPlugins = foreach ($pName in $pluginOrder) { $pluginEntries[$pName] }
$patchedUProj["Plugins"] = @($finalPlugins)

# Preserve TargetPlatforms if present, ensuring Win64 + Android
$patchedUProj["TargetPlatforms"] = @("Windows", "Android")

$uprojJsonOut = $patchedUProj | ConvertTo-Json -Depth 12
Write-Utf8NoBom -Path $workUProjFile.FullName -Content $uprojJsonOut
Write-Ok "Updated $($workUProjFile.FullName) cleanly (backup in $backupDir)."

# ============================================================================
# Step 4: Backup & Merge Config INI Files (DefaultEngine, DefaultGame, Platform Overrides)
# ============================================================================
Write-Step "4. Backup & Configure INI Files (OpenXR, Android ARM64 Vulkan, AFS Shipping Fix)"

$configDir = Join-Path $WorkingProjectDir "Config"
$androidCfgDir = Join-Path $configDir "Android"
$windowsCfgDir = Join-Path $configDir "Windows"
foreach ($d in @($configDir, $androidCfgDir, $windowsCfgDir)) {
    if (-not (Test-Path -LiteralPath $d)) { New-Item -ItemType Directory -Path $d -Force | Out-Null }
}

$defaultEngineIni = Join-Path $configDir "DefaultEngine.ini"
$defaultGameIni   = Join-Path $configDir "DefaultGame.ini"
$androidEngineIni = Join-Path $androidCfgDir "AndroidEngine.ini"
$androidGameIni   = Join-Path $androidCfgDir "AndroidGame.ini"
$windowsEngineIni = Join-Path $windowsCfgDir "WindowsEngine.ini"
$windowsGameIni   = Join-Path $windowsCfgDir "WindowsGame.ini"
$windowsInputIni  = Join-Path $windowsCfgDir "WindowsInput.ini"

foreach ($cfgFile in @($defaultEngineIni, $defaultGameIni, $androidEngineIni, $androidGameIni, $windowsEngineIni, $windowsGameIni, $windowsInputIni)) {
    if (Test-Path -LiteralPath $cfgFile) {
        $bakName = (Split-Path -Leaf $cfgFile) + ".bak"
        Copy-Item -LiteralPath $cfgFile -Destination (Join-Path $backupDir $bakName) -Force
    }
}
Write-Ok "Backed up existing INI files to $backupDir"

# Copy platform override files from ue_upgrade\Config\
$srcAndroidOverride = Join-Path $UEUpgradeSourceDir "Config\Android_OpenXR_Overrides.ini"
$srcWin64Override   = Join-Path $UEUpgradeSourceDir "Config\Win64_OpenXR_Overrides.ini"

if (Test-Path -LiteralPath $srcAndroidOverride) {
    $androidContent = Get-Content -LiteralPath $srcAndroidOverride -Raw -Encoding UTF8
    $androidContent = $androidContent -replace '(?m)^MinSDKVersion=\d+', "MinSDKVersion=$AndroidMinSdk"
    $androidContent = $androidContent -replace '(?m)^TargetSDKVersion=\d+', "TargetSDKVersion=$AndroidTargetSdk"
    $androidContent = $androidContent -replace '(?m)^NDKAPILevel=android-\d+', "NDKAPILevel=android-$AndroidMinSdk"
    Write-Utf8NoBom -Path $androidEngineIni -Content $androidContent
    $syncReport.ini_files_updated += $androidEngineIni
    Write-Ok "Installed Android OpenXR overrides -> $androidEngineIni (MinSDK=$AndroidMinSdk, TargetSDK=$AndroidTargetSdk)"
} else {
    Write-Warn "Android_OpenXR_Overrides.ini not found at $srcAndroidOverride"
}

if (Test-Path -LiteralPath $srcWin64Override) {
    Copy-Item -LiteralPath $srcWin64Override -Destination $windowsEngineIni -Force
    $syncReport.ini_files_updated += $windowsEngineIni
    Write-Ok "Installed Win64 OpenXR/Desktop dual-mode overrides -> $windowsEngineIni"
} else {
    Write-Warn "Win64_OpenXR_Overrides.ini not found at $srcWin64Override"
}

# Merge core cross-platform + Android packaging + AFS Shipping fix into DefaultEngine.ini
$defaultEngineUpdates = [ordered]@{
    "/Script/EngineSettings.GameMapsSettings" = @(
        @{ Key = "GameInstanceClass";     Value = "/Script/FarsideDriftCore.FarsideDriftGameInstance" },
        @{ Key = "GlobalDefaultGameMode"; Value = "/Script/FarsideDriftCore.FarsideDriftGameMode" },
        @{ Key = "GameDefaultMap";        Value = "/Game/Maps/FarsideDrift_Main.FarsideDrift_Main" },
        @{ Key = "EditorStartupMap";      Value = "/Game/Maps/FarsideDrift_Main.FarsideDrift_Main" }
    )
    "/Script/AndroidRuntimeSettings.AndroidRuntimeSettings" = @(
        @{ Key = "PackageName";                         Value = "com.farsidedrift.pico2026" },
        @{ Key = "ApplicationDisplayName";              Value = "FARSIDE DRIFT" },
        @{ Key = "StoreVersion";                        Value = "2" },
        @{ Key = "VersionDisplayName";                  Value = "V2.0.0" },
        @{ Key = "MinSDKVersion";                       Value = "$AndroidMinSdk" },
        @{ Key = "TargetSDKVersion";                    Value = "$AndroidTargetSdk" },
        @{ Key = "bBuildForArm64";                      Value = "True" },
        @{ Key = "bBuildForX8664";                      Value = "False" },
        @{ Key = "bSupportsVulkan";                     Value = "True" },
        @{ Key = "bBuildForVulkan";                     Value = "True" },
        @{ Key = "bSupportsVulkanSM5";                  Value = "False" },
        @{ Key = "bDetectVulkanByDefault";              Value = "True" },
        @{ Key = "bBuildForES31";                       Value = "False" },
        @{ Key = "bPackageDataInsideApk";               Value = "True" },
        @{ Key = "bDisableVerifyOBBOnStartUp";          Value = "False" },
        @{ Key = "bUseExternalFilesDirForUEGameFiles";  Value = "True" },
        @{ Key = "bFullScreen";                         Value = "True" },
        @{ Key = "Orientation";                         Value = "Landscape" },
        @{ Key = "ExtraApplicationSettings";            Value = '<meta-data android:name="pvr.app.type" android:value="vr" />\n<meta-data android:name="controller" android:value="1" />' }
    )
    "/Script/AndroidPlatformEditor.AndroidSDKSettings" = @(
        @{ Key = "SDKAPILevel"; Value = "latest" },
        @{ Key = "NDKAPILevel"; Value = "android-$AndroidMinSdk" }
    )
    "/Script/AndroidFileServerEditor.AndroidFileServerRuntimeSettings" = @(
        @{ Key = "bEnablePlugin";                 Value = "False" },
        @{ Key = "bUseAFS";                       Value = "False" },
        @{ Key = "bAllowNetworkConnection";       Value = "False" },
        @{ Key = "bIncludeInShipping";            Value = "False" },
        @{ Key = "bAllowExternalStartInShipping"; Value = "False" },
        @{ Key = "bCompileAFSProject";            Value = "False" }
    )
    "/Script/Engine.RendererSettings" = @(
        @{ Key = "vr.InstancedStereo";          Value = "True" },
        @{ Key = "vr.MobileMultiView";          Value = "True" },
        @{ Key = "r.DefaultFeature.MotionBlur"; Value = "False" },
        @{ Key = "r.DefaultFeature.AutoExposure"; Value = "False" }
    )
    "/Script/Engine.Engine" = @(
        @{ Key = "bSmoothFrameRate";    Value = "False" },
        @{ Key = "bUseFixedFrameRate";  Value = "False" }
    )
}
Merge-UnrealIniFile -IniPath $defaultEngineIni -SectionUpdates $defaultEngineUpdates
$syncReport.ini_files_updated += $defaultEngineIni
Write-Ok "Merged OpenXR / Android Vulkan / AFS Shipping fix into $defaultEngineIni"

# Merge Project metadata & Cook Map list into DefaultGame.ini
$defaultGameUpdates = [ordered]@{
    "/Script/EngineSettings.GeneralProjectSettings" = @(
        @{ Key = "ProjectName";           Value = "FARSIDE DRIFT" },
        @{ Key = "ProjectDisplayedTitle"; Value = 'NSLOCTEXT("[/Script/EngineSettings]", "FarsideDriftTitle", "FARSIDE DRIFT")' },
        @{ Key = "CompanyName";           Value = "Farside Drift Team (PICO Space Program 2026)" },
        @{ Key = "Description";           Value = "First-person lunar orbital drift, farside blackout EVA, and Space Mailbox VR experience for PICO OpenXR." },
        @{ Key = "ProjectVersion";        Value = "V2.0.0" }
    )
    "/Script/UnrealEd.ProjectPackagingSettings" = @(
        @{ Key = "bCookAll";                      Value = "False" },
        @{ Key = "bCookMapsOnly";                 Value = "True" },
        @{ Key = "+MapsToCook";                   Value = '(FilePath="/Game/Maps/FarsideDrift_Main")' },
        @{ Key = "bShareMaterialShaderCode";      Value = "True" },
        @{ Key = "bSharedMaterialNativeLibraries"; Value = "True" }
    )
}
Merge-UnrealIniFile -IniPath $defaultGameIni -SectionUpdates $defaultGameUpdates
$syncReport.ini_files_updated += $defaultGameIni
Write-Ok "Merged project identity & MapsToCook into $defaultGameIni"

# Platform-specific config=Game and config=Input INI files
# (UE 5.5 ignores GeneralProjectSettings / OpenXRHMDSettings inside *Engine.ini and InputSettings outside *Input.ini!)
$androidGameUpdates = [ordered]@{
    "/Script/EngineSettings.GeneralProjectSettings" = @(
        @{ Key = "bStartInVR"; Value = "True" }
    )
    "/Script/OpenXRHMD.OpenXRHMDSettings" = @(
        @{ Key = "bIsFBFoveationEnabled"; Value = "True" }
    )
}
Merge-UnrealIniFile -IniPath $androidGameIni -SectionUpdates $androidGameUpdates
$syncReport.ini_files_updated += $androidGameIni
Write-Ok "Configured Android Game INI (bStartInVR=True, bIsFBFoveationEnabled=True) -> $androidGameIni"

$windowsGameUpdates = [ordered]@{
    "/Script/EngineSettings.GeneralProjectSettings" = @(
        @{ Key = "bStartInVR"; Value = "False" }
    )
}
Merge-UnrealIniFile -IniPath $windowsGameIni -SectionUpdates $windowsGameUpdates
$syncReport.ini_files_updated += $windowsGameIni
Write-Ok "Configured Windows Game INI (bStartInVR=False for -nohmd dual-mode) -> $windowsGameIni"

$windowsInputUpdates = [ordered]@{
    "/Script/Engine.InputSettings" = @(
        @{ Key = "bEnableMouseSmoothing"; Value = "False" },
        @{ Key = "bCaptureMouseOnLaunch"; Value = "True" }
    )
}
Merge-UnrealIniFile -IniPath $windowsInputIni -SectionUpdates $windowsInputUpdates
$syncReport.ini_files_updated += $windowsInputIni
Write-Ok "Configured Windows Input INI -> $windowsInputIni"

# ============================================================================
# Step 4.5: Sync Custom Android Launcher Icons & Custom HLSL (.usf) Shaders
# ============================================================================
$repoAndroidResDir = Join-Path $RepoRoot "ue_upgrade\Build\Android\res"
if (Test-Path -LiteralPath $repoAndroidResDir) {
    $destAndroidResDir = Join-Path $WorkingProjectDir "Build\Android\res"
    Assert-NotUnderProtectedSource -CandidatePath $destAndroidResDir -Label "AndroidResDestination"
    New-Item -ItemType Directory -Path $destAndroidResDir -Force | Out-Null
    Copy-Item -Path (Join-Path $repoAndroidResDir "*") -Destination $destAndroidResDir -Recurse -Force
    Write-Ok "Synced custom FARSIDE DRIFT Android launcher icons -> $destAndroidResDir (eliminates default UE/PICO template icon risk)"
}

$repoShadersDir = Join-Path $RepoRoot "ue_upgrade\Shaders"
if (Test-Path -LiteralPath $repoShadersDir) {
    $destShadersDir = Join-Path $WorkingProjectDir "Shaders"
    Assert-NotUnderProtectedSource -CandidatePath $destShadersDir -Label "ShadersDestination"
    New-Item -ItemType Directory -Path $destShadersDir -Force | Out-Null
    Copy-Item -Path (Join-Path $repoShadersDir "*") -Destination $destShadersDir -Recurse -Force
    Write-Ok "Synced custom UE 5.5 HLSL shaders (.usf) -> $destShadersDir"
}

# ============================================================================
# Step 5: Export Audit Report
# ============================================================================
$auditOutPath = Join-Path $CompetitionRoot "audit\sync_config_report.json"
Write-Utf8NoBom -Path $auditOutPath -Content ($syncReport | ConvertTo-Json -Depth 8)

Write-Step "Sync & Configuration Complete"
Write-Ok "Original F:\ project untouched."
Write-Ok "Working copy ready at: $WorkingProjectDir"
Write-Ok "Sync report saved to : $auditOutPath"
Write-Info "Next step: Run 03_build_win64_and_pico_apk.ps1 (compiles Editor target) and 02_editor_setup_farside_level.py."
exit 0
