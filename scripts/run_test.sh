#!/usr/bin/env bash
# 用法:
#   ./scripts/run_test.sh           # release（默认）：重新构建 mapsdk host 库，构建并运行 api_test
#   ./scripts/run_test.sh -debug    # Debug 模式：增量编译 mapsdk
#   ./scripts/run_test.sh -h        # 帮助
#
# 支持环境变量:
#   MAPSDK_DIR=/abs/path/to/mapsdk-rtos ./scripts/run_test.sh
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build_test"
LOG_DIR="${ROOT_DIR}/logs"
TS="$(date +"%Y%m%d_%H%M%S")"
LOG_FILE="${LOG_DIR}/api_test_${TS}.log"
LAST_STEP="init"
BUILD_MODE="release"

# 与 run_demo.sh 保持一致：通过 MAPSDK_DIR 覆盖 mapsdk 路径。
MAPSDK_DIR_OVERRIDE="${MAPSDK_DIR:-}"
MAPSDK_DIR_DEFAULT="${ROOT_DIR}/../../mapsdk-rtos"
if [[ -n "${MAPSDK_DIR_OVERRIDE}" ]]; then
  MAPSDK_DIR_EFFECTIVE="${MAPSDK_DIR_OVERRIDE}"
  MAPSDK_DIR_SOURCE="env"
else
  MAPSDK_DIR_EFFECTIVE="${MAPSDK_DIR_DEFAULT}"
  MAPSDK_DIR_SOURCE="default"
fi

OS_TYPE="$(uname -s)"
case "${OS_TYPE}" in
  MINGW*|MSYS*|CYGWIN*)
    API_TEST_BIN="${BUILD_DIR}/api_test.exe"
    PLATFORM="windows"
    ;;
  *)
    API_TEST_BIN="${BUILD_DIR}/api_test"
    PLATFORM="unix"
    ;;
esac

usage() {
  cat <<EOF
用法: $(basename "$0") [选项]

选项:
  (无)     release 构建：mapsdk -host -rebuild，api_test Release
  -debug   debug 构建：mapsdk -host -debug（增量编译），api_test Debug
  -h       显示本帮助

平台: ${PLATFORM}
构建目录: ${BUILD_DIR}
日志目录: ${LOG_DIR}/api_test_<时间戳>.log
环境变量:
  MAPSDK_DIR  可选，覆盖默认 mapsdk-rtos 路径
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    -debug)
      BUILD_MODE="debug"
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "[run_test][ERROR] 未知参数: $1" >&2
      usage >&2
      exit 1
      ;;
  esac
done

on_error() {
  local exit_code=$?
  echo "[run_test][ERROR] 步骤失败: ${LAST_STEP}, exit_code=${exit_code}" | tee -a "${LOG_FILE}"
  echo "[run_test][ERROR] 详细日志: ${LOG_FILE}" | tee -a "${LOG_FILE}"
  exit "${exit_code}"
}
trap on_error ERR

mkdir -p "${LOG_DIR}"
touch "${LOG_FILE}"

echo "[run_test] 平台: ${PLATFORM}" | tee -a "${LOG_FILE}"
echo "[run_test] 构建模式: ${BUILD_MODE}" | tee -a "${LOG_FILE}"
echo "[run_test] 日志文件: ${LOG_FILE}" | tee -a "${LOG_FILE}"
echo "[run_test] 开始时间: $(date +"%F %T")" | tee -a "${LOG_FILE}"
echo "[run_test] MAPSDK_DIR: ${MAPSDK_DIR_EFFECTIVE}" | tee -a "${LOG_FILE}"
echo "[run_test] MAPSDK_DIR_SOURCE: ${MAPSDK_DIR_SOURCE}" | tee -a "${LOG_FILE}"

echo "[run_test] 1) 构建 mapsdk host 库" | tee -a "${LOG_FILE}"
LAST_STEP="build_mapsdk_host"
pushd "${MAPSDK_DIR_EFFECTIVE}" >/dev/null
if [[ "${BUILD_MODE}" == "debug" ]]; then
  ./build.sh -host -debug 2>&1 | tee -a "${LOG_FILE}"
else
  ./build.sh -host -rebuild 2>&1 | tee -a "${LOG_FILE}"
fi
popd >/dev/null

echo "[run_test] 2) 配置 api_test" | tee -a "${LOG_FILE}"
LAST_STEP="configure_api_test"
CMAKE_BUILD_TYPE="Release"
if [[ "${BUILD_MODE}" == "debug" ]]; then
  CMAKE_BUILD_TYPE="Debug"
fi
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" -G Ninja \
  -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}" \
  -DBUILD_API_TEST=ON \
  -DENABLE_MAPSDK=ON \
  -DMAPSDK_ROOT="${MAPSDK_DIR_EFFECTIVE}" 2>&1 | tee -a "${LOG_FILE}"

echo "[run_test] 3) 构建 api_test" | tee -a "${LOG_FILE}"
LAST_STEP="build_api_test"
cmake --build "${BUILD_DIR}" --target api_test -j 2>&1 | tee -a "${LOG_FILE}"

if [[ ! -f "${API_TEST_BIN}" ]]; then
  echo "[run_test][ERROR] 可执行文件不存在: ${API_TEST_BIN}" | tee -a "${LOG_FILE}"
  exit 1
fi

echo "[run_test] 4) 运行 api_test" | tee -a "${LOG_FILE}"
LAST_STEP="run_api_test"
set +e
"${API_TEST_BIN}" 2>&1 | tee -a "${LOG_FILE}"
run_exit=${PIPESTATUS[0]}
set -e

echo "[run_test] api_test 退出码: ${run_exit}" | tee -a "${LOG_FILE}"
LAST_STEP="done"
echo "[run_test] 结束时间: $(date +"%F %T")" | tee -a "${LOG_FILE}"
if [[ ${run_exit} -eq 0 ]]; then
  echo "[run_test] 完成状态: SUCCESS" | tee -a "${LOG_FILE}"
else
  echo "[run_test] 完成状态: EXIT ${run_exit}" | tee -a "${LOG_FILE}"
fi
echo "[run_test] 日志文件: ${LOG_FILE}" | tee -a "${LOG_FILE}"

exit "${run_exit}"
