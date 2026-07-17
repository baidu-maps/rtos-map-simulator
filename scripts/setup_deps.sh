#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QJS_DIR="${ROOT_DIR}/third_party/quickjs"

if ! command -v brew >/dev/null 2>&1; then
  echo "Homebrew 未安装，请先安装 brew。"
  exit 1
fi

BREW_DEPS=(
  sdl2
  cmake
  ninja
  re2
  tmux
)

for dep in "${BREW_DEPS[@]}"; do
  brew list "${dep}" >/dev/null 2>&1 || brew install "${dep}"
done

if [[ ! -d "${QJS_DIR}" ]]; then
  mkdir -p "${ROOT_DIR}/third_party"
  git clone https://github.com/bellard/quickjs.git "${QJS_DIR}"
fi

make -C "${QJS_DIR}" libquickjs.a
CC_BIN="$(xcrun -f clang)"
AR_BIN="$(xcrun -f ar)"
RANLIB_BIN="$(xcrun -f ranlib)"
SDKROOT_PATH="$(xcrun --show-sdk-path)"
QJS_VERSION="$(tr -d '\n' < "${QJS_DIR}/VERSION")"
CFLAGS_COMMON="-isysroot ${SDKROOT_PATH} -O2 -D_GNU_SOURCE -DCONFIG_VERSION=\"\\\"${QJS_VERSION}\\\"\""

"${CC_BIN}" ${CFLAGS_COMMON} -c "${QJS_DIR}/quickjs.c" -o "${QJS_DIR}/quickjs.o"
"${CC_BIN}" ${CFLAGS_COMMON} -c "${QJS_DIR}/cutils.c" -o "${QJS_DIR}/cutils.o"
"${CC_BIN}" ${CFLAGS_COMMON} -c "${QJS_DIR}/libregexp.c" -o "${QJS_DIR}/libregexp.o"
"${CC_BIN}" ${CFLAGS_COMMON} -c "${QJS_DIR}/libunicode.c" -o "${QJS_DIR}/libunicode.o"
"${CC_BIN}" ${CFLAGS_COMMON} -c "${QJS_DIR}/dtoa.c" -o "${QJS_DIR}/dtoa.o"
"${AR_BIN}" -rcs "${QJS_DIR}/libquickjs_macos.a" \
  "${QJS_DIR}/quickjs.o" "${QJS_DIR}/cutils.o" "${QJS_DIR}/libregexp.o" \
  "${QJS_DIR}/libunicode.o" "${QJS_DIR}/dtoa.o"
"${RANLIB_BIN}" "${QJS_DIR}/libquickjs_macos.a"
mkdir -p "${QJS_DIR}/include/quickjs"
cp -f "${QJS_DIR}/quickjs.h" "${QJS_DIR}/include/quickjs/quickjs.h"
echo "依赖准备完成。"
