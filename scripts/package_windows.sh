#!/usr/bin/env bash
# Windows 打包脚本：将 exe + 运行所需 DLL + 资源 打包到 dist/ 目录
# 在 MSYS2 MinGW64 shell 中运行：./scripts/package_windows.sh
# 用法:
#   ./scripts/package_windows.sh            # 打包 release 构建
#   ./scripts/package_windows.sh -debug     # 打包 debug 构建
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"
DIST_DIR="${ROOT_DIR}/dist"
BUILD_MODE="release"

# 检查平台
OS_TYPE="$(uname -s)"
case "${OS_TYPE}" in
    MINGW*|MSYS*|CYGWIN*) ;;
    *)
        echo "[package_windows][ERROR] 本脚本仅支持 MSYS2/MinGW 环境（当前: ${OS_TYPE}）"
        exit 1
        ;;
esac

while [[ $# -gt 0 ]]; do
  case "$1" in
    -debug) BUILD_MODE="debug"; shift ;;
    *) echo "[package_windows][ERROR] 未知参数: $1" >&2; exit 1 ;;
  esac
done

DEMO_EXE="${BUILD_DIR}/mapapp_demo.exe"
if [[ ! -f "${DEMO_EXE}" ]]; then
    echo "[package_windows][ERROR] 未找到 exe，请先运行 ./scripts/run_demo.sh 完成构建"
    exit 1
fi

echo "[package_windows] 开始打包到: ${DIST_DIR}"
rm -rf "${DIST_DIR}"
mkdir -p "${DIST_DIR}"

# 复制主程序
cp "${DEMO_EXE}" "${DIST_DIR}/"
echo "[package_windows] 已复制: mapapp_demo.exe"

# 复制所有运行时 DLL（使用 objdump 解析依赖）
MINGW_BIN="/mingw64/bin"
copy_deps() {
    local exe="$1"
    # 解析 exe/dll 的直接依赖
    objdump -p "${exe}" 2>/dev/null \
        | grep -i "DLL Name:" \
        | awk '{print $3}' \
        | while read -r dll; do
            local dll_lower
            dll_lower="$(echo "${dll}" | tr '[:upper:]' '[:lower:]')"
            local src="${MINGW_BIN}/${dll}"
            # 跳过系统 DLL（kernel32、user32 等）
            case "${dll_lower}" in
                kernel32.dll|user32.dll|gdi32.dll|advapi32.dll|shell32.dll|\
                ole32.dll|oleaut32.dll|ntdll.dll|msvcrt.dll|ws2_32.dll|\
                winmm.dll|imm32.dll|version.dll|setupapi.dll|wtsapi32.dll|\
                comctl32.dll|comdlg32.dll|shlwapi.dll|opengl32.dll|\
                rpcrt4.dll|bcrypt.dll|crypt32.dll|secur32.dll|iphlpapi.dll)
                    continue
                    ;;
            esac
            if [[ -f "${src}" ]] && [[ ! -f "${DIST_DIR}/${dll}" ]]; then
                cp "${src}" "${DIST_DIR}/"
                echo "[package_windows] 已复制 DLL: ${dll}"
                copy_deps "${DIST_DIR}/${dll}"
            fi
        done
}

copy_deps "${DIST_DIR}/mapapp_demo.exe"

# 补充核心 MinGW 运行时（防止 objdump 遗漏间接依赖）
REQUIRED_DLLS=(
    "libgcc_s_seh-1.dll"
    "libstdc++-6.dll"
    "libwinpthread-1.dll"
)
for dll in "${REQUIRED_DLLS[@]}"; do
    src="${MINGW_BIN}/${dll}"
    if [[ -f "${src}" ]] && [[ ! -f "${DIST_DIR}/${dll}" ]]; then
        cp "${src}" "${DIST_DIR}/"
        echo "[package_windows] 已补充 DLL: ${dll}"
    fi
done

# 复制 app 资源目录（地图数据）
if [[ -d "${ROOT_DIR}/app" ]]; then
    cp -r "${ROOT_DIR}/app" "${DIST_DIR}/"
    echo "[package_windows] 已复制资源目录: app/"
else
    echo "[package_windows][WARN] app/ 目录不存在，请手动解压 simulatorDevice/app.tar.gz"
fi

# 复制 scripts 目录（demo.js 等）
if [[ -d "${ROOT_DIR}/scripts" ]]; then
    mkdir -p "${DIST_DIR}/scripts"
    cp "${ROOT_DIR}/scripts/demo.js" "${DIST_DIR}/scripts/" 2>/dev/null || true
    echo "[package_windows] 已复制脚本资源: scripts/"
fi

# 复制 CA 证书（HTTPS 请求需要，避免 curl code=77）
CA_BUNDLE_SRC="/mingw64/etc/ssl/certs/ca-bundle.crt"
if [[ -f "${CA_BUNDLE_SRC}" ]]; then
    mkdir -p "${DIST_DIR}/certs"
    cp "${CA_BUNDLE_SRC}" "${DIST_DIR}/certs/ca-bundle.crt"
    echo "[package_windows] 已复制 CA 证书: certs/ca-bundle.crt"
else
    echo "[package_windows][WARN] 未找到 CA 证书: ${CA_BUNDLE_SRC}"
fi

echo ""
echo "[package_windows] 打包完成: ${DIST_DIR}"
echo "[package_windows] 文件列表:"
ls -lh "${DIST_DIR}"/*.exe "${DIST_DIR}"/*.dll 2>/dev/null | awk '{print "  " $NF "\t" $5}'
echo ""
echo "[package_windows] 可将 dist/ 目录直接复制到目标 Windows 机器运行："
echo "  dist/mapapp_demo.exe"
