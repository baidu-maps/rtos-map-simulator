#!/usr/bin/env bash
# Windows (MSYS2 MinGW-w64) 环境依赖安装脚本
# 在 MSYS2 MinGW64 shell 中运行：./scripts/setup_deps_windows.sh
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QJS_DIR="${ROOT_DIR}/third_party/quickjs"

# 检查是否在 MSYS2 环境中运行
OS_TYPE="$(uname -s)"
case "${OS_TYPE}" in
    MINGW*|MSYS*|CYGWIN*)
        ;;
    *)
        echo "[setup_deps_windows][ERROR] 本脚本仅支持 MSYS2/MinGW 环境（当前: ${OS_TYPE}）"
        echo "macOS 请使用 scripts/setup_deps.sh"
        exit 1
        ;;
esac

echo "[setup_deps_windows] 检测到 MSYS2 环境: ${OS_TYPE}"
echo "[setup_deps_windows] 开始安装依赖..."

# 更新 pacman 数据库
pacman -Sy --noconfirm

# 安装构建工具
pacman -S --noconfirm --needed \
    mingw-w64-x86_64-gcc \
    mingw-w64-x86_64-cmake \
    mingw-w64-x86_64-ninja \
    make \
    git

# 安装运行时依赖
pacman -S --noconfirm --needed \
    mingw-w64-x86_64-SDL2 \
    mingw-w64-x86_64-SDL2_ttf \
    mingw-w64-x86_64-SDL2_image \
    mingw-w64-x86_64-curl

echo "[setup_deps_windows] 系统依赖安装完成。"

# 构建 QuickJS（Windows/MinGW 版本）
if [[ ! -d "${QJS_DIR}" ]]; then
    echo "[setup_deps_windows] 克隆 QuickJS..."
    mkdir -p "${ROOT_DIR}/third_party"
    git clone https://github.com/bellard/quickjs.git "${QJS_DIR}"
fi

QJS_LIB="${QJS_DIR}/libquickjs_windows.a"
if [[ ! -f "${QJS_LIB}" ]]; then
    echo "[setup_deps_windows] 编译 QuickJS (MinGW/gcc)..."
    QJS_VERSION="$(tr -d '\n' < "${QJS_DIR}/VERSION")"
    CFLAGS_COMMON="-O2 -D_GNU_SOURCE -DCONFIG_VERSION=\"\\\"${QJS_VERSION}\\\"\""

    gcc ${CFLAGS_COMMON} -c "${QJS_DIR}/quickjs.c"    -o "${QJS_DIR}/quickjs.o"
    gcc ${CFLAGS_COMMON} -c "${QJS_DIR}/cutils.c"     -o "${QJS_DIR}/cutils.o"
    gcc ${CFLAGS_COMMON} -c "${QJS_DIR}/libregexp.c"  -o "${QJS_DIR}/libregexp.o"
    gcc ${CFLAGS_COMMON} -c "${QJS_DIR}/libunicode.c" -o "${QJS_DIR}/libunicode.o"
    gcc ${CFLAGS_COMMON} -c "${QJS_DIR}/dtoa.c"       -o "${QJS_DIR}/dtoa.o"

    ar -rcs "${QJS_LIB}" \
        "${QJS_DIR}/quickjs.o" "${QJS_DIR}/cutils.o" \
        "${QJS_DIR}/libregexp.o" "${QJS_DIR}/libunicode.o" \
        "${QJS_DIR}/dtoa.o"
    ranlib "${QJS_LIB}"

    mkdir -p "${QJS_DIR}/include/quickjs"
    cp -f "${QJS_DIR}/quickjs.h" "${QJS_DIR}/include/quickjs/quickjs.h"
    echo "[setup_deps_windows] QuickJS 编译完成: ${QJS_LIB}"
else
    echo "[setup_deps_windows] QuickJS 已存在，跳过编译: ${QJS_LIB}"
fi

echo "[setup_deps_windows] 全部依赖准备完成。"
echo "[setup_deps_windows] 可以运行: ./scripts/run_demo.sh"
