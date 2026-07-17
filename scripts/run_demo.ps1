<#
.SYNOPSIS
    Windows 一键构建并运行 RTOS 地图模拟器（对标 run_demo.sh）。

.DESCRIPTION
    所有输出同步写入 logs\run_<时间戳>_<模式>.log，编码统一为 UTF-8（无 BOM），
    与 run_demo.sh 的 "command 2>&1 | tee -a LOG_FILE" 行为一致。

    完整流程：
      1. 解压 simulatorDevice\app.tar.gz 到 <工程根>\app（若不存在）
      2. 构建 mapsdk -> build\lib\mapsdk.lib
      3. cmake 配置 + 构建模拟器 -> build_win\mapapp_demo.exe
      4. 拷贝资源（app\、scripts\）到 exe 同目录
      5. 在 exe 所在目录运行 mapapp_demo.exe

.PARAMETER Debug
    使用 Debug 模式构建（默认 Release）。

.PARAMETER Rebuild
    强制从头重新构建 mapsdk 与模拟器。

.PARAMETER SkipSdk
    跳过 mapsdk 构建步骤（mapsdk.lib 已存在时可加速）。

.PARAMETER VcpkgRoot
    vcpkg 根目录，默认读取环境变量 VCPKG_ROOT，再回退到 C:\vcpkg。

.EXAMPLE
    .\scripts\run_demo.ps1
    .\scripts\run_demo.ps1 -Debug
    .\scripts\run_demo.ps1 -Rebuild
    .\scripts\run_demo.ps1 -SkipSdk -VcpkgRoot C:\dev\vcpkg
#>
param(
    [switch]$Debug,
    [switch]$Rebuild,
    [switch]$SkipSdk,
    [string]$VcpkgRoot = ""
)

# 若当前运行在 Windows PowerShell 5.x 下，自动用 pwsh (PS7) 重新启动，
# 避免 UTF-16 BOM、$OutputEncoding 等 PS5 兼容性问题。
if ($PSVersionTable.PSEdition -eq "Desktop") {
    $pwsh = Get-Command pwsh -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source
    if ($pwsh) {
        $boundArgs = @()
        if ($Debug)   { $boundArgs += "-Debug" }
        if ($Rebuild) { $boundArgs += "-Rebuild" }
        if ($SkipSdk) { $boundArgs += "-SkipSdk" }
        if ($VcpkgRoot) { $boundArgs += "-VcpkgRoot"; $boundArgs += $VcpkgRoot }
        & $pwsh -NoLogo -ExecutionPolicy Bypass -File $PSCommandPath @boundArgs
        exit $LASTEXITCODE
    }
    Write-Warning "未找到 pwsh (PowerShell 7+)，继续使用 Windows PowerShell $($PSVersionTable.PSVersion)"
}

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$ROOT_DIR      = Split-Path -Parent $PSScriptRoot
$MAPSDK_DIR    = "D:\code\rtos\windowsMonitorDev\map_for_simulator\baidu\openmap-client\mapsdk-rtos"
$BUILD_MODE    = if ($Debug) { "Debug" } else { "Release" }
$SIM_BUILD_DIR = Join-Path $ROOT_DIR "build_win"
$DEMO_EXE      = Join-Path $SIM_BUILD_DIR "$BUILD_MODE\mapapp_demo.exe"
$DEMO_EXE_FLAT = Join-Path $SIM_BUILD_DIR "mapapp_demo.exe"

# --------------------------------------------------------------------------
# 日志 —— 统一 UTF-8 无 BOM，全程 tee 到文件（对标 bash tee -a）
# --------------------------------------------------------------------------
$LOG_DIR  = Join-Path $ROOT_DIR "logs"
$TS       = Get-Date -Format "yyyyMMdd_HHmmss"
$LOG_FILE = Join-Path $LOG_DIR "run_${TS}_${BUILD_MODE}.log"
New-Item -ItemType Directory -Force -Path $LOG_DIR | Out-Null

$script:UTF8NoBOM = [System.Text.UTF8Encoding]::new($false)

# 写控制台 + UTF-8 日志文件（消除 PS5.1 Start-Transcript 的 UTF-16 LE 乱码问题）
function Write-Log([string]$msg) {
    $line = "[run_demo] $msg"
    Write-Host $line
    [System.IO.File]::AppendAllText($LOG_FILE, "$line`n", $script:UTF8NoBOM)
}

function Write-Fail([string]$msg) {
    $line = "[run_demo][ERROR] $msg"
    Write-Host $line -ForegroundColor Red
    [System.IO.File]::AppendAllText($LOG_FILE, "$line`n", $script:UTF8NoBOM)
    $hint = "[run_demo] 详细日志: $LOG_FILE"
    Write-Host $hint -ForegroundColor Yellow
    [System.IO.File]::AppendAllText($LOG_FILE, "$hint`n", $script:UTF8NoBOM)
    exit 1
}

# 将管道中的对象（含 ErrorRecord）转为纯字符串写控制台 + 日志
# 用法: some-cmd 2>&1 | Write-PipedLog
filter Write-PipedLog {
    $line = if ($_ -is [System.Management.Automation.ErrorRecord]) {
        $_.Exception.Message
    } else { "$_" }
    Write-Host $line
    [System.IO.File]::AppendAllText($LOG_FILE, "$line`n", $script:UTF8NoBOM)
}

# --------------------------------------------------------------------------
# 初始化 VS 开发者环境（始终设置 x64，保证 cl.exe / ninja / cmake 均为 x64）
# --------------------------------------------------------------------------
function Initialize-VsEnv {
    $vsDevCmd = Get-ChildItem "C:\Program Files\Microsoft Visual Studio" `
        -Recurse -Filter "VsDevCmd.bat" -ErrorAction SilentlyContinue |
        Select-Object -First 1 -ExpandProperty FullName
    if (-not $vsDevCmd) {
        Write-Log "警告: 未找到 VsDevCmd.bat，若编译报错请在 VS Developer PowerShell (x64) 中运行"
        return
    }
    Write-Log "初始化 VS 开发者环境 (x64): $vsDevCmd"
    cmd /c "`"$vsDevCmd`" -arch=x64 -host_arch=x64 >nul 2>&1 && set" |
        Where-Object { $_ -match "^([^=]+)=(.*)$" } |
        ForEach-Object {
            [System.Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], "Process")
        }
    Write-Log "VS 环境已加载，cmake: $(Get-Command cmake -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source)"
}

function Add-VcpkgToPath {
    if (Get-Command vcpkg -ErrorAction SilentlyContinue) { return }
    foreach ($d in @("C:\vcpkg", "C:\dev\vcpkg", "$env:USERPROFILE\vcpkg")) {
        if (Test-Path (Join-Path $d "vcpkg.exe")) {
            $env:PATH += ";$d"
            if ([string]::IsNullOrEmpty($VcpkgRoot)) { $script:VcpkgRoot = $d }
            $env:VCPKG_ROOT = $d
            Write-Log "vcpkg 已加入 PATH: $d"
            return
        }
    }
    Write-Log "警告: 未找到 vcpkg，请设置 VCPKG_ROOT 或传入 -VcpkgRoot 参数"
}

# --------------------------------------------------------------------------
# 主体
# --------------------------------------------------------------------------
Write-Log "构建模式: $BUILD_MODE"
Write-Log "日志文件: $LOG_FILE"
Write-Log "开始时间: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"

Initialize-VsEnv
Add-VcpkgToPath

# --------------------------------------------------------------------------
# Step 0: 解压 app 资源
# --------------------------------------------------------------------------
$APP_DIR = Join-Path $ROOT_DIR "app"
$APP_TAR = Join-Path $ROOT_DIR "simulatorDevice\app.tar.gz"

if (-not (Test-Path $APP_DIR)) {
    Write-Log "app/ 目录不存在，开始解压: $APP_TAR"
    if (-not (Test-Path $APP_TAR)) { Write-Fail "缺少 app 资源包: $APP_TAR" }
    $ErrorActionPreference = "Continue"
    tar -xzf $APP_TAR -C $ROOT_DIR 2>&1 | Write-PipedLog
    $ErrorActionPreference = "Stop"
    if (-not (Test-Path $APP_DIR)) { Write-Fail "解压完成后仍未找到 app/ 目录" }
    Write-Log "app/ 已解压到: $APP_DIR"
} else {
    Write-Log "app/ 已存在，跳过解压"
}

# --------------------------------------------------------------------------
# Step 1: 构建 mapsdk -> mapsdk.lib
# --------------------------------------------------------------------------
if (-not $SkipSdk) {
    Write-Log "1) 构建 mapsdk 静态库"
    # 注意：不可用数组 splatting 传 -Debug，PowerShell 会将 "-Debug" 字符串
    # 解析为内置通用参数（Common Parameter），导致子脚本的 [switch]$Debug 永远为 $false。
    # 改用哈希表 splatting，确保具名参数正确绑定。
    $sdkBuildArgs = @{}
    if ($Debug)   { $sdkBuildArgs["Debug"]   = $true }
    if ($Rebuild) { $sdkBuildArgs["Rebuild"] = $true }
    Push-Location $MAPSDK_DIR
    try {
        $ErrorActionPreference = "Continue"
        & "$MAPSDK_DIR\build.ps1" @sdkBuildArgs 2>&1 | Write-PipedLog
        $sdkEc = $LASTEXITCODE
        $ErrorActionPreference = "Stop"
        if ($sdkEc -ne 0) { Write-Fail "mapsdk 构建失败 (exit $sdkEc)" }
    } finally {
        Pop-Location
    }
} else {
    Write-Log "1) 跳过 mapsdk 构建（-SkipSdk）"
}

# --------------------------------------------------------------------------
# Step 2: 查找 vcpkg 工具链
# 优先 C:\vcpkg（含 SDL2 等包），不使用 VS 内置 vcpkg
# --------------------------------------------------------------------------
$vcpkgCandidates = @()
if (-not [string]::IsNullOrEmpty($VcpkgRoot)) { $vcpkgCandidates += $VcpkgRoot }
$vcpkgCandidates += "C:\vcpkg"
$vcpkgCandidates += "C:\dev\vcpkg"
$vcpkgCandidates += "$env:USERPROFILE\vcpkg"
if (-not [string]::IsNullOrEmpty($env:VCPKG_ROOT)) { $vcpkgCandidates += $env:VCPKG_ROOT }

$vcpkgToolchain = ""
foreach ($c in $vcpkgCandidates) {
    $tc = Join-Path $c "scripts\buildsystems\vcpkg.cmake"
    if (Test-Path $tc) {
        $vcpkgToolchain = $tc
        $VcpkgRoot = $c
        $env:VCPKG_ROOT = $c
        Write-Log "vcpkg 工具链: $vcpkgToolchain"
        break
    }
}
if ([string]::IsNullOrEmpty($vcpkgToolchain)) {
    Write-Log "警告: 未找到 vcpkg 工具链，cmake 将使用系统默认路径"
}

# --------------------------------------------------------------------------
# Step 3: cmake 配置 + 构建模拟器
# --------------------------------------------------------------------------
Write-Log "3) cmake 配置 mapapp_demo"

if ($Rebuild -and (Test-Path $SIM_BUILD_DIR)) {
    Write-Log "清空构建目录: $SIM_BUILD_DIR"
    Remove-Item -Recurse -Force $SIM_BUILD_DIR
}

# 每次配置前删除 CMakeCache.txt，防止旧工具链路径残留
$cacheFile = Join-Path $SIM_BUILD_DIR "CMakeCache.txt"
if (Test-Path $cacheFile) {
    Write-Log "清除旧 cmake 缓存: $cacheFile"
    Remove-Item -Force $cacheFile
}

$cmakeArgs = @(
    "-S", $ROOT_DIR,
    "-B", $SIM_BUILD_DIR,
    "-DENABLE_MAPSDK=ON",
    "-DENABLE_QUICKJS=OFF",
    "-DMAPSDK_ROOT=$MAPSDK_DIR",
    "-DVCPKG_TARGET_TRIPLET=x64-windows"
)
if (-not [string]::IsNullOrEmpty($vcpkgToolchain)) {
    $cmakeArgs += "-DCMAKE_TOOLCHAIN_FILE=$vcpkgToolchain"
}
if (Get-Command ninja -ErrorAction SilentlyContinue) {
    $cmakeArgs += @("-G", "Ninja", "-DCMAKE_BUILD_TYPE=$BUILD_MODE")
    Write-Log "生成器: Ninja"
} else {
    Write-Log "ninja 不可用，使用 Visual Studio 生成器"
}

$ErrorActionPreference = "Continue"
cmake @cmakeArgs 2>&1 | Write-PipedLog
$cmakeConfigEc = $LASTEXITCODE
$ErrorActionPreference = "Stop"
if ($cmakeConfigEc -ne 0) { Write-Fail "cmake 配置失败 (exit $cmakeConfigEc)" }

Write-Log "3) cmake 构建 ($BUILD_MODE)"
$ErrorActionPreference = "Continue"
cmake --build $SIM_BUILD_DIR --config $BUILD_MODE -j 2>&1 | Write-PipedLog
$cmakeBuildEc = $LASTEXITCODE
$ErrorActionPreference = "Stop"
if ($cmakeBuildEc -ne 0) { Write-Fail "cmake 构建失败 (exit $cmakeBuildEc)" }

# 定位产物（Ninja -> 根目录；VS 多配置 -> Release\ 或 Debug\）
$DEMO_BIN = ""
foreach ($candidate in @($DEMO_EXE_FLAT, $DEMO_EXE)) {
    if (Test-Path $candidate) { $DEMO_BIN = $candidate; break }
}
if ([string]::IsNullOrEmpty($DEMO_BIN)) {
    Write-Fail "找不到可执行文件，候选路径: $DEMO_EXE_FLAT | $DEMO_EXE"
}
Write-Log "产物路径: $DEMO_BIN"

# --------------------------------------------------------------------------
# Step 4: 兜底拷贝资源到 exe 同目录
# --------------------------------------------------------------------------
$EXE_DIR     = Split-Path $DEMO_BIN
$appDest     = Join-Path $EXE_DIR "app"
$scriptsDest = Join-Path $EXE_DIR "scripts"

Write-Log "4) 确认资源就位于 $EXE_DIR"
if ((Test-Path $APP_DIR) -and (-not (Test-Path $appDest))) {
    Write-Log "拷贝 app/ -> $appDest"
    Copy-Item -Recurse -Force $APP_DIR $appDest
}
$srcScripts = Join-Path $ROOT_DIR "scripts"
if ((Test-Path $srcScripts) -and (-not (Test-Path $scriptsDest))) {
    Write-Log "拷贝 scripts/ -> $scriptsDest"
    Copy-Item -Recurse -Force $srcScripts $scriptsDest
}

# --------------------------------------------------------------------------
# Step 5: 运行 exe，实时输出 + UTF-8 写日志（对标 tee -a）
# --------------------------------------------------------------------------
Write-Log "5) 启动 mapapp_demo.exe（Ctrl+C 停止）"
Write-Log "实时输出同步写入: $LOG_FILE"
if ($Debug) {
    Write-Log "debug 模式：崩溃时由信号处理打印 backtrace（搜索 [mapapp_demo][CRASH]）"
} else {
    Write-Log "release 模式：直接运行"
}

Push-Location $EXE_DIR
$runExitCode = 0
$ErrorActionPreference = "Continue"
try {
    & $DEMO_BIN 2>&1 | Write-PipedLog
    $runExitCode = $LASTEXITCODE
} catch {
    $runExitCode = 1
    $errMsg = "[run_demo] 运行异常: $_"
    Write-Host $errMsg -ForegroundColor Red
    [System.IO.File]::AppendAllText($LOG_FILE, "$errMsg`n", $script:UTF8NoBOM)
} finally {
    $ErrorActionPreference = "Stop"
    Pop-Location
}

# 结束摘要
Write-Log "mapapp_demo.exe 退出码: $runExitCode"
Write-Log "结束时间: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"
if ($runExitCode -ne 0) {
    if ($Debug) {
        Write-Log "完成状态: CRASHED（在日志中搜索 [mapapp_demo][CRASH] 查看堆栈）"
    } else {
        Write-Log "完成状态: EXIT $runExitCode"
    }
} else {
    Write-Log "完成状态: SUCCESS"
}
Write-Log "日志文件: $LOG_FILE"

if ($runExitCode -ne 0) { exit $runExitCode }
