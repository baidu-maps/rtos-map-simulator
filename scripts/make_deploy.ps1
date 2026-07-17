<#
.SYNOPSIS
    Extract runtime-only files from build_win\ into a clean deployable package.
    Copy the output directory to another Windows machine and run mapapp_demo.exe directly.

.PARAMETER BuildDir
    Build output directory. Defaults to build_win\ under the project root.

.PARAMETER OutDir
    Deployment package output directory. Defaults to deploy\.

.PARAMETER IncludePdb
    Include .pdb debug symbols (useful for crash stack analysis). Off by default.

.EXAMPLE
    .\scripts\make_deploy.ps1
    .\scripts\make_deploy.ps1 -IncludePdb
    .\scripts\make_deploy.ps1 -OutDir C:\ship\mapapp_v1
#>
param(
    [string]$BuildDir  = "",
    [string]$OutDir    = "",
    [switch]$IncludePdb
)

# ---------------------------------------------------------------------------
# Auto-restart with PowerShell 7 when invoked under PS 5.1.
# PS 5.1 misreads UTF-8 byte sequences as syntax in some locales.
# ---------------------------------------------------------------------------
if (-not $env:_PWSH7_RESTARTED -and $PSVersionTable.PSVersion.Major -lt 7) {
    $pwsh7 = Get-Command pwsh -ErrorAction SilentlyContinue
    if ($pwsh7) {
        $env:_PWSH7_RESTARTED = "1"
        $fwdArgs = @("-NoLogo", "-File", $MyInvocation.MyCommand.Path)
        if ($BuildDir)   { $fwdArgs += "-BuildDir";   $fwdArgs += $BuildDir }
        if ($OutDir)     { $fwdArgs += "-OutDir";     $fwdArgs += $OutDir }
        if ($IncludePdb) { $fwdArgs += "-IncludePdb" }
        & $pwsh7.Source @fwdArgs
        exit $LASTEXITCODE
    }
}

$ErrorActionPreference = "Stop"

# ---------------------------------------------------------------------------
# Resolve paths
# ---------------------------------------------------------------------------
$ScriptDir  = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectDir = Split-Path -Parent $ScriptDir

if (-not $BuildDir) { $BuildDir = Join-Path $ProjectDir "build_win" }
if (-not $OutDir)   { $OutDir   = Join-Path $ProjectDir "deploy" }

$BuildDir = [System.IO.Path]::GetFullPath($BuildDir)
$OutDir   = [System.IO.Path]::GetFullPath($OutDir)

if (-not (Test-Path $BuildDir)) {
    Write-Error "[deploy] Build directory not found: $BuildDir`nRun run_demo.ps1 first."
    exit 1
}
$ExePath = Join-Path $BuildDir "mapapp_demo.exe"
if (-not (Test-Path $ExePath)) {
    Write-Error "[deploy] mapapp_demo.exe not found in $BuildDir. Build the project first."
    exit 1
}

Write-Host "[deploy] Source : $BuildDir"
Write-Host "[deploy] Output : $OutDir"

# ---------------------------------------------------------------------------
# Clean and recreate output directory
# ---------------------------------------------------------------------------
if (Test-Path $OutDir) {
    Remove-Item $OutDir -Recurse -Force
}
New-Item $OutDir -ItemType Directory -Force | Out-Null

# ---------------------------------------------------------------------------
# 1. Executable
# ---------------------------------------------------------------------------
Copy-Item (Join-Path $BuildDir "mapapp_demo.exe") $OutDir
Write-Host "[deploy] + mapapp_demo.exe"

if ($IncludePdb) {
    $pdbPath = Join-Path $BuildDir "mapapp_demo.pdb"
    if (Test-Path $pdbPath) {
        Copy-Item $pdbPath $OutDir
        Write-Host "[deploy] + mapapp_demo.pdb  (debug symbols)"
    }
}

# ---------------------------------------------------------------------------
# 2. Runtime DLLs (from vcpkg)
# ---------------------------------------------------------------------------
$dlls = Get-ChildItem (Join-Path $BuildDir "*.dll") -ErrorAction SilentlyContinue
if (-not $dlls) {
    Write-Warning "[deploy] No DLLs found. Place vcpkg DLLs next to the exe before running on target machine."
} else {
    foreach ($dll in $dlls) {
        Copy-Item $dll.FullName $OutDir
        Write-Host "[deploy] + $($dll.Name)"
    }
}

# ---------------------------------------------------------------------------
# 3. Map resources (app/bd_map/)
# ---------------------------------------------------------------------------
$appDir = Join-Path $BuildDir "app"
if (Test-Path $appDir) {
    $destApp = Join-Path $OutDir "app"
    Copy-Item $appDir $destApp -Recurse
    $count = (Get-ChildItem $destApp -Recurse -File).Count
    Write-Host "[deploy] + app\  ($count files)"
} else {
    Write-Warning "[deploy] app\ directory not found. Map resources must be placed manually."
}

# ---------------------------------------------------------------------------
# 4. QuickJS script (scripts/demo.js only)
# ---------------------------------------------------------------------------
$jsPath = Join-Path $BuildDir "scripts\demo.js"
if (Test-Path $jsPath) {
    $destScripts = Join-Path $OutDir "scripts"
    New-Item $destScripts -ItemType Directory -Force | Out-Null
    Copy-Item $jsPath $destScripts
    Write-Host "[deploy] + scripts\demo.js"
} else {
    Write-Warning "[deploy] scripts\demo.js not found."
}

# ---------------------------------------------------------------------------
# Summary
# ---------------------------------------------------------------------------
$totalFiles = (Get-ChildItem $OutDir -Recurse -File).Count
$totalSizeKB = [math]::Round(
    (Get-ChildItem $OutDir -Recurse -File | Measure-Object -Property Length -Sum).Sum / 1KB)

Write-Host ""
Write-Host "[deploy] Done!  $totalFiles files, $totalSizeKB KB"
Write-Host "[deploy] Package: $OutDir"
Write-Host ""
Write-Host "Usage:"
Write-Host "  Copy the '$OutDir' folder to a Windows machine and run mapapp_demo.exe."
Write-Host "  Logs are saved to mapapp_<timestamp>.log in the same directory as the exe."
