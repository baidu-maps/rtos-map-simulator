#!/usr/bin/env bash
# 用法:
#   ./scripts/run_demo.sh           # release（默认）：崩溃不打印堆栈
#   ./scripts/run_demo.sh -debug    # Debug 符号 + 直接运行；崩溃时信号处理打印 backtrace 到日志
#   ./scripts/run_demo.sh -h        # 帮助
#
# 支持平台：macOS、Linux、Windows (MSYS2 MinGW64 shell)
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# 可选：通过环境变量覆盖 mapsdk 路径
# 示例：
#   MAPSDK_DIR=/abs/path/to/mapsdk-rtos ./scripts/run_demo.sh
#   MAPSDK_DIR=/abs/path/to/mapsdk-rtos ./scripts/run_demo.sh -debug
MAPSDK_DIR_OVERRIDE="${MAPSDK_DIR:-}"
# 直接指定预编译 .a 路径，无需 mapsdk-rtos 源码树
# 示例：./scripts/run_demo.sh -lib /path/to/libmapsdk_posix.a
MAPSDK_LIB_PATH_OVERRIDE=""

# ---------- 平台检测 ----------
OS_TYPE="$(uname -s)"
case "${OS_TYPE}" in
    MINGW*|MSYS*|CYGWIN*)
        # Windows / MSYS2：路径相对于工作区父目录推导
        # 目录结构: windowsSimulatorMinGW/
        #   FreeRtos/FreeRTOS
        #   map_for_simulator/baidu/openmap-client/mapsdk-rtos
        #   windows_simulator_MinGW/baidu/openmap-client/rtos-mac-simulator  ← ROOT_DIR
        WORKSPACE_ROOT="$(cd "${ROOT_DIR}/../../.." && pwd)"
        MAPSDK_DIR_DEFAULT="${WORKSPACE_ROOT}/../map_for_simulator/baidu/openmap-client/mapsdk-rtos"
        DEMO_BIN="${ROOT_DIR}/build/mapapp_demo.exe"
        PLATFORM="windows"
        # cmake 是 native Windows 进程，不识别 MSYS2 POSIX 路径；用 cygpath 转成 Windows 路径
        MINGW_WIN="$(cygpath -m /mingw64)"
        SDL2_IMAGE_CMAKE_ARGS=(
            "-DSDL2_IMAGE_INCLUDE_DIR=${MINGW_WIN}/include/SDL2"
            "-DSDL2_IMAGE_LIBRARY=${MINGW_WIN}/lib/libSDL2_image.dll.a"
            "-DSDL2_TTF_INCLUDE_DIR=${MINGW_WIN}/include/SDL2"
            "-DSDL2_TTF_LIBRARY=${MINGW_WIN}/lib/libSDL2_ttf.dll.a"
        )
        ;;
    *)
        # macOS / Linux
        # macOS / Linux: 默认路径，可通过 MAPSDK_DIR 环境变量覆盖
        # 示例: MAPSDK_DIR=/your/path/mapsdk-rtos ./scripts/run_demo.sh
        MAPSDK_DIR_DEFAULT="${ROOT_DIR}/../../mapsdk-rtos"
        DEMO_BIN="${ROOT_DIR}/build/mapapp_demo"
        PLATFORM="unix"
        SDL2_IMAGE_CMAKE_ARGS=()
        ;;
esac

if [[ -n "${MAPSDK_DIR_OVERRIDE}" ]]; then
  # 优先使用外部传入路径，便于多工作区/多分支快速切换
  MAPSDK_DIR="${MAPSDK_DIR_OVERRIDE}"
  MAPSDK_DIR_SOURCE="env"
else
  # 未传入时使用平台默认路径，兼容历史脚本行为
  MAPSDK_DIR="${MAPSDK_DIR_DEFAULT}"
  MAPSDK_DIR_SOURCE="default"
fi

APP_DIR="${ROOT_DIR}/app"
APP_TAR="${ROOT_DIR}/simulatorDevice/app.tar.gz"
BUILD_APP_DIR="${ROOT_DIR}/build/app"
BUILD_CERTS_DIR="${ROOT_DIR}/build/certs"
LOG_DIR="${ROOT_DIR}/logs"
TS="$(date +"%Y%m%d_%H%M%S")"
BUILD_MODE="release"

usage() {
  cat <<EOF
用法: $(basename "$0") [选项]

选项:
  (无)               release 构建：mapsdk -host -rebuild，直接运行，崩溃不打印堆栈
  -debug             debug 构建：mapsdk -host -debug（增量编译），mapapp Debug + 崩溃信号 backtrace，
                     直接运行（不经过调试器，比调试器流畅）
  -lib [path]        直接指定预编译 .a 路径，跳过 mapsdk 编译步骤
                     省略 path 时默认使用 libs/libmapsdk_posix.a
                     示例: $(basename "$0") -lib /path/to/libmapsdk_posix.a -debug
  -h                 显示本帮助

平台: ${PLATFORM}
日志目录: ${LOG_DIR}/run_<时间戳>_<模式>.log
崩溃时在日志中搜索: [mapapp_demo][CRASH]
环境变量:
  MAPSDK_DIR  可选，覆盖默认 mapsdk-rtos 路径（与 -lib 互斥，-lib 优先）
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    -debug)
      BUILD_MODE="debug"
      shift
      ;;
    -lib)
      if [[ -z "${2:-}" || "${2:-}" == -* ]]; then
        if [[ "${PLATFORM}" == "windows" ]]; then
          MAPSDK_LIB_PATH_OVERRIDE="${ROOT_DIR}/libs/libmapsdk_posix_windows.a"
        else
          MAPSDK_LIB_PATH_OVERRIDE="${ROOT_DIR}/libs/libmapsdk_posix.a"
        fi
        shift
      else
        MAPSDK_LIB_PATH_OVERRIDE="$2"
        shift 2
      fi
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "[run_demo][ERROR] 未知参数: $1" >&2
      usage >&2
      exit 1
      ;;
  esac
done

if [[ ! -d "${APP_DIR}" ]]; then
  echo "[run_demo] 检测到 app 目录不存在，准备解压: ${APP_TAR}"
  if [[ ! -f "${APP_TAR}" ]]; then
    echo "[run_demo][ERROR] 缺少 app 资源包: ${APP_TAR}" >&2
    exit 1
  fi
  tar -xzf "${APP_TAR}" -C "${ROOT_DIR}"
  if [[ ! -d "${APP_DIR}" ]]; then
    echo "[run_demo][ERROR] 解压完成后仍未找到目录: ${APP_DIR}" >&2
    exit 1
  fi
  echo "[run_demo] app 资源已解压到: ${APP_DIR}"
fi

# 运行时根目录按 exe 所在目录计算（Windows: build/mapapp_demo.exe -> build/app/bd_map），
# 因此在启动前同步一次 app 资源到 build/app。
mkdir -p "${ROOT_DIR}/build"
if [[ -d "${BUILD_APP_DIR}" ]]; then
  rm -rf "${BUILD_APP_DIR}"
fi
cp -r "${APP_DIR}" "${BUILD_APP_DIR}"
echo "[run_demo] 已同步 app 资源到: ${BUILD_APP_DIR}"

# 同步 CA 证书到 build/certs（Windows MSYS / macOS OpenSSL libcurl 需要）
CA_BUNDLE_SRC=""
if [[ "${PLATFORM}" == "windows" ]]; then
  CA_BUNDLE_SRC="/mingw64/etc/ssl/certs/ca-bundle.crt"
elif [[ "${PLATFORM}" == "macos" ]]; then
  for probe in \
    "/opt/homebrew/etc/openssl@3/cert.pem" \
    "/opt/homebrew/etc/ca-certificates/cert.pem" \
    "/usr/local/etc/openssl@3/cert.pem" \
    "/usr/local/etc/openssl/cert.pem" \
    "/etc/ssl/cert.pem"; do
    if [[ -f "${probe}" ]]; then
      CA_BUNDLE_SRC="${probe}"
      break
    fi
  done
fi
if [[ -n "${CA_BUNDLE_SRC}" ]]; then
  mkdir -p "${BUILD_CERTS_DIR}"
  cp -f "${CA_BUNDLE_SRC}" "${BUILD_CERTS_DIR}/ca-bundle.crt"
  echo "[run_demo] 已同步 CA 证书到: ${BUILD_CERTS_DIR}/ca-bundle.crt (from ${CA_BUNDLE_SRC})"
elif [[ "${PLATFORM}" == "windows" || "${PLATFORM}" == "macos" ]]; then
  echo "[run_demo][WARN] 未找到 CA 证书，HTTPS 请求可能失败"
fi

LOG_FILE="${LOG_DIR}/run_${TS}_${BUILD_MODE}.log"
LAST_STEP="init"
run_exit=0

on_error() {
  local exit_code=$?
  echo "[run_demo][ERROR] 步骤失败: ${LAST_STEP}, exit_code=${exit_code}" | tee -a "${LOG_FILE}"
  echo "[run_demo][ERROR] 详细日志: ${LOG_FILE}" | tee -a "${LOG_FILE}"
  exit "${exit_code}"
}
trap on_error ERR

mkdir -p "${LOG_DIR}"
touch "${LOG_FILE}"

echo "[run_demo] 平台: ${PLATFORM}" | tee -a "${LOG_FILE}"
echo "[run_demo] 构建模式: ${BUILD_MODE}" | tee -a "${LOG_FILE}"
echo "[run_demo] 日志文件: ${LOG_FILE}" | tee -a "${LOG_FILE}"
echo "[run_demo] 开始时间: $(date +"%F %T")" | tee -a "${LOG_FILE}"
if [[ -n "${MAPSDK_LIB_PATH_OVERRIDE}" ]]; then
  echo "[run_demo] MAPSDK_LIB_PATH: ${MAPSDK_LIB_PATH_OVERRIDE} (prebuilt .a, skipping mapsdk build)" | tee -a "${LOG_FILE}"
else
  echo "[run_demo] MAPSDK_DIR: ${MAPSDK_DIR}" | tee -a "${LOG_FILE}"
  echo "[run_demo] MAPSDK_DIR_SOURCE: ${MAPSDK_DIR_SOURCE}" | tee -a "${LOG_FILE}"
fi

if [[ -n "${MAPSDK_LIB_PATH_OVERRIDE}" ]]; then
  echo "[run_demo] 1) 跳过 mapsdk host 库编译（使用预编译 .a: ${MAPSDK_LIB_PATH_OVERRIDE}）" | tee -a "${LOG_FILE}"
  if [[ ! -f "${MAPSDK_LIB_PATH_OVERRIDE}" ]]; then
    echo "[run_demo][ERROR] 指定的 .a 文件不存在: ${MAPSDK_LIB_PATH_OVERRIDE}" | tee -a "${LOG_FILE}"
    exit 1
  fi
else
  echo "[run_demo] 1) 构建 mapsdk host 库" | tee -a "${LOG_FILE}"
  LAST_STEP="build_mapsdk_host"
  pushd "${MAPSDK_DIR}" >/dev/null
  if [[ "${BUILD_MODE}" == "debug" ]]; then
    ./build.sh -host -debug 2>&1 | tee -a "${LOG_FILE}"
    # ./build.sh -host -debug 2>&1 | tee -a "${LOG_FILE}"
  else
    # ./build.sh -host 2>&1 | tee -a "${LOG_FILE}"
    ./build.sh -host -rebuild 2>&1 | tee -a "${LOG_FILE}"
  fi
  popd >/dev/null
fi

echo "[run_demo] 2) 构建 mapAPP" | tee -a "${LOG_FILE}"
LAST_STEP="configure_mapapp"
CMAKE_BUILD_TYPE="Release"
if [[ "${BUILD_MODE}" == "debug" ]]; then
  CMAKE_BUILD_TYPE="Debug"
fi
if [[ -n "${MAPSDK_LIB_PATH_OVERRIDE}" ]]; then
  cmake -S "${ROOT_DIR}" -B "${ROOT_DIR}/build" -G Ninja \
    -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}" \
    -DENABLE_MAPSDK=ON \
    -DMAPSDK_LIB_PATH="${MAPSDK_LIB_PATH_OVERRIDE}" \
    -DENABLE_QUICKJS=ON \
    ${SDL2_IMAGE_CMAKE_ARGS+"${SDL2_IMAGE_CMAKE_ARGS[@]}"} 2>&1 | tee -a "${LOG_FILE}"
else
  cmake -S "${ROOT_DIR}" -B "${ROOT_DIR}/build" -G Ninja \
    -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}" \
    -DENABLE_MAPSDK=ON \
    -DENABLE_QUICKJS=ON \
    -DMAPSDK_ROOT="${MAPSDK_DIR}" \
    ${SDL2_IMAGE_CMAKE_ARGS+"${SDL2_IMAGE_CMAKE_ARGS[@]}"} 2>&1 | tee -a "${LOG_FILE}"
fi
LAST_STEP="build_mapapp"
cmake --build "${ROOT_DIR}/build" -j 2>&1 | tee -a "${LOG_FILE}"

if [[ ! -f "${DEMO_BIN}" ]]; then
  echo "[run_demo][ERROR] 可执行文件不存在: ${DEMO_BIN}" | tee -a "${LOG_FILE}"
  exit 1
fi

echo "[run_demo] 3) 启动 mapapp_demo (Ctrl+C 停止)" | tee -a "${LOG_FILE}"
LAST_STEP="run_mapapp_demo"

if [[ "${BUILD_MODE}" == "debug" ]]; then
  echo "[run_demo] debug 模式：直接运行" | tee -a "${LOG_FILE}"
else
  echo "[run_demo] release 模式：直接运行" | tee -a "${LOG_FILE}"
fi

set +e
"${DEMO_BIN}" 2>&1 | tee -a "${LOG_FILE}"
run_exit=${PIPESTATUS[0]}
set -e

echo "[run_demo] mapapp_demo 退出码: ${run_exit}" | tee -a "${LOG_FILE}"

LAST_STEP="done"
echo "[run_demo] 结束时间: $(date +"%F %T")" | tee -a "${LOG_FILE}"
if [[ ${run_exit} -ne 0 ]]; then
  if [[ "${BUILD_MODE}" == "debug" ]]; then
    echo "[run_demo] 完成状态: CRASHED（请在日志中搜索 [mapapp_demo][CRASH] 查看堆栈）" | tee -a "${LOG_FILE}"
  else
    echo "[run_demo] 完成状态: EXIT ${run_exit}" | tee -a "${LOG_FILE}"
  fi
else
  echo "[run_demo] 完成状态: SUCCESS" | tee -a "${LOG_FILE}"
fi
echo "[run_demo] 日志文件: ${LOG_FILE}" | tee -a "${LOG_FILE}"

if [[ ${run_exit} -ne 0 ]]; then
  exit "${run_exit}"
fi
