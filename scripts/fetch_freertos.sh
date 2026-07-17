#!/usr/bin/env bash
# 下载 FreeRTOS 源码（仅需执行一次）
# 用法: ./scripts/fetch_freertos.sh [目标目录]
# 默认克隆到工作区的 FreeRtos/FreeRTOS，与三个仓库同级
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# 默认目标目录：rtos-mac-simulator 向上三级再进入 FreeRtos
# 目录结构: windowsSimulatorMinGW/
#   FreeRtos/FreeRTOS          ← 目标
#   windows_simulator_MinGW/baidu/openmap-client/rtos-mac-simulator  ← 本仓库
FREERTOS_TARGET="${1:-$(cd "${ROOT_DIR}/../../.." && pwd)/../../FreeRtos/FreeRTOS}"
FREERTOS_TARGET="$(realpath -m "${FREERTOS_TARGET}")"

if [[ -d "${FREERTOS_TARGET}/.git" ]]; then
    echo "[fetch_freertos] FreeRTOS 已存在: ${FREERTOS_TARGET}"
    echo "[fetch_freertos] 跳过克隆。如需更新请手动执行 git pull。"
    exit 0
fi

echo "[fetch_freertos] 克隆 FreeRTOS 到: ${FREERTOS_TARGET}"
mkdir -p "$(dirname "${FREERTOS_TARGET}")"
git clone --depth=1 https://github.com/FreeRTOS/FreeRTOS.git "${FREERTOS_TARGET}"

# 确认 MSVC-MingW 端口存在
MSVC_MINGW_PORT="${FREERTOS_TARGET}/FreeRTOS/Source/portable/MSVC-MingW"
if [[ -d "${MSVC_MINGW_PORT}" ]]; then
    echo "[fetch_freertos] MSVC-MingW 端口确认存在: ${MSVC_MINGW_PORT}"
else
    echo "[fetch_freertos][WARN] 未找到 MSVC-MingW 端口，可能需要更新子模块："
    echo "  cd ${FREERTOS_TARGET} && git submodule update --init --depth=1"
fi

echo "[fetch_freertos] 完成。"
