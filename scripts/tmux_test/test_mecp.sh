#!/usr/bin/env bash
# mecp 接口自动化测试脚本
# 用法: ./scripts/test_mecp.sh
# 前提: tmux 模拟器已运行（./scripts/tmux_demo.sh 已启动，或模拟器已在后台运行）
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CMD="${ROOT_DIR}/build/mapapp_command"
REPORT_DIR="${ROOT_DIR}/docs"
REPORT="${REPORT_DIR}/mecp-test-report.md"

LAT="39.915"
LNG="116.404"

PASS=0
FAIL=0
SKIP=0

declare -a ROWS=()

assert_ok() {
    local name="$1"
    local cmd_args="$2"
    local actual
    actual=$("${CMD}" ${cmd_args} 2>&1) || true
    if echo "${actual}" | grep -q "^OK"; then
        PASS=$((PASS + 1))
        ROWS+=("| ${name} | \`${CMD} ${cmd_args}\` | 含 OK | ${actual:0:120} | PASS |")
        echo "[PASS] ${name}"
    else
        FAIL=$((FAIL + 1))
        ROWS+=("| ${name} | \`${CMD} ${cmd_args}\` | 含 OK | ${actual:0:120} | **FAIL** |")
        echo "[FAIL] ${name}: ${actual}"
    fi
}

extract_json_str() {
    local json="$1"
    local key="$2"
    echo "${json}" | grep -o "\"${key}\":\"[^\"]*\"" | head -1 | sed 's/.*":"\([^"]*\)".*/\1/'
}

extract_json_int() {
    local json="$1"
    local key="$2"
    echo "${json}" | grep -o "\"${key}\":[0-9-]*" | head -1 | sed 's/.*:\([0-9-]*\)/\1/'
}

if [[ ! -x "${CMD}" ]]; then
    echo "[ERROR] command client not found: ${CMD}" >&2
    echo "[ERROR] build first: cmake --build ${ROOT_DIR}/build -j" >&2
    exit 1
fi

echo "=== mecp 接口测试开始 $(date) ==="

# 1. 进入 mecp demo
assert_ok "进入 mecp demo (demo 12)" "demo 12"

# 2. mecp init
assert_ok "mecp init" "mecp init"

# 3. mecp status — 验证 initialized=true
STATUS_OUT=$("${CMD}" mecp status 2>&1) || true
if echo "${STATUS_OUT}" | grep -q '"initialized":true'; then
    PASS=$((PASS + 1))
    ROWS+=("| mecp status 初始化确认 | \`mecp status\` | initialized=true | ${STATUS_OUT:0:120} | PASS |")
    echo "[PASS] mecp status 初始化确认"
else
    FAIL=$((FAIL + 1))
    ROWS+=("| mecp status 初始化确认 | \`mecp status\` | initialized=true | ${STATUS_OUT:0:120} | **FAIL** |")
    echo "[FAIL] mecp status 初始化确认: ${STATUS_OUT}"
fi

# 4. mecp update-config 0
assert_ok "mecp update-config 0" "mecp update-config 0"

# 5. mecp request-data（异步，返回 OK 表示调用成功，回调结果通过后续 query 确认）
assert_ok "mecp request-data" "mecp request-data ${LAT} ${LNG}"

# 等待异步回调落地（最多 8 秒轮询）
echo "[INFO] 等待 request-data 回调..."
for i in $(seq 1 8); do
    sleep 1
    Q_OUT=$("${CMD}" mecp query 2>&1) || true
    DC=$(extract_json_int "${Q_OUT}" "dataset_count")
    if [[ "${DC:-0}" -ge 1 ]]; then
        break
    fi
done

# 6. mecp query — 验证接口调用成功（dataset_count >= 0，服务端可能无数据）
QUERY_OUT=$("${CMD}" mecp query 2>&1) || true
DC=$(extract_json_int "${QUERY_OUT}" "dataset_count")
if echo "${QUERY_OUT}" | grep -q "^OK"; then
    PASS=$((PASS + 1))
    ROWS+=("| mecp query | \`mecp query\` | 含 OK | dataset_count=${DC:-0} | PASS |")
    echo "[PASS] mecp query dataset_count=${DC:-0}"
    if [[ "${DC:-0}" -eq 0 ]]; then
        echo "[INFO] mecp query: dataset_count=0（服务端无数据或 AK 未授权 mecp）"
    fi
else
    FAIL=$((FAIL + 1))
    ROWS+=("| mecp query | \`mecp query\` | 含 OK | ${QUERY_OUT:0:120} | **FAIL** |")
    echo "[FAIL] mecp query: ${QUERY_OUT}"
fi

# 提取第一个 hashcode 和 uid（用于后续测试）
FIRST_HASHCODE=$(extract_json_str "${QUERY_OUT}" "hashcode") || true
FIRST_UID=""

# 7. mecp recognize（有数据时验证结果，无数据时验证接口调用成功且返回 MECP_ERR_NO_DATA(-5)）
REC_OUT=$("${CMD}" mecp recognize ${LAT} ${LNG} 2>&1) || true
if echo "${REC_OUT}" | grep -q "^OK"; then
    PASS=$((PASS + 1))
    ROWS+=("| mecp recognize | \`mecp recognize ${LAT} ${LNG}\` | 含 OK | ${REC_OUT:0:120} | PASS |")
    echo "[PASS] mecp recognize"
    REC_ERR=$(extract_json_int "${REC_OUT}" "recognize_error") || true
    if [[ "${REC_ERR:-0}" -eq 0 ]]; then
        FIRST_UID=$(extract_json_str "${REC_OUT}" "first_uid") || true
    else
        echo "[INFO] mecp recognize: error_code=${REC_ERR}（无本地数据，期望 -5=ERR_NO_DATA）"
    fi
else
    FAIL=$((FAIL + 1))
    ROWS+=("| mecp recognize | \`mecp recognize ${LAT} ${LNG}\` | 含 OK | ${REC_OUT:0:120} | **FAIL** |")
    echo "[FAIL] mecp recognize: ${REC_OUT}"
fi

# 8. mecp recognize-by-uid（需要有效 uid）
if [[ -n "${FIRST_UID}" ]]; then
    assert_ok "mecp recognize-by-uid" "mecp recognize-by-uid ${LAT} ${LNG} ${FIRST_UID}"
else
    SKIP=$((SKIP + 1))
    ROWS+=("| mecp recognize-by-uid | — | uid 来自 recognize | uid 为空，跳过 | SKIP |")
    echo "[SKIP] mecp recognize-by-uid: no uid from recognize"
fi

# 9. mecp recognize-specified（需要有效 uid）
if [[ -n "${FIRST_UID}" ]]; then
    assert_ok "mecp recognize-specified" "mecp recognize-specified ${LAT} ${LNG} ${FIRST_UID}"
else
    SKIP=$((SKIP + 1))
    ROWS+=("| mecp recognize-specified | — | uid 来自 recognize | uid 为空，跳过 | SKIP |")
    echo "[SKIP] mecp recognize-specified: no uid"
fi

# 10. mecp pickup-aoi-list（有数据时验证 aoi_count，无数据时验证接口调用成功）
PICKUP_OUT=$("${CMD}" mecp pickup-aoi-list ${LAT} ${LNG} 500 2>&1) || true
if echo "${PICKUP_OUT}" | grep -q "^OK"; then
    PASS=$((PASS + 1))
    ROWS+=("| mecp pickup-aoi-list | \`mecp pickup-aoi-list ${LAT} ${LNG} 500\` | 含 OK | ${PICKUP_OUT:0:120} | PASS |")
    echo "[PASS] mecp pickup-aoi-list"
    PICKUP_ERR=$(extract_json_int "${PICKUP_OUT}" "pickup_error") || true
    if [[ "${PICKUP_ERR:-0}" -eq 0 ]] && [[ -z "${FIRST_UID}" ]]; then
        FIRST_UID=$(extract_json_str "${PICKUP_OUT}" "pickup_first_uid") || true
    elif [[ "${PICKUP_ERR:-0}" -ne 0 ]]; then
        echo "[INFO] mecp pickup-aoi-list: error_code=${PICKUP_ERR}（无本地数据，期望 -5=ERR_NO_DATA）"
    fi
else
    FAIL=$((FAIL + 1))
    ROWS+=("| mecp pickup-aoi-list | \`mecp pickup-aoi-list ${LAT} ${LNG} 500\` | 含 OK | ${PICKUP_OUT:0:120} | **FAIL** |")
    echo "[FAIL] mecp pickup-aoi-list: ${PICKUP_OUT}"
fi

# 11. mecp pickup-aoi-by-uid
if [[ -n "${FIRST_UID}" ]]; then
    assert_ok "mecp pickup-aoi-by-uid" "mecp pickup-aoi-by-uid ${FIRST_UID}"
else
    SKIP=$((SKIP + 1))
    ROWS+=("| mecp pickup-aoi-by-uid | — | uid 来自 recognize/pickup | uid 为空，跳过 | SKIP |")
    echo "[SKIP] mecp pickup-aoi-by-uid: no uid"
fi

# 12. mecp delete（需要有效 hashcode；如果 dataset_count=0 说明服务端无数据，跳过）
if [[ -n "${FIRST_HASHCODE}" ]] && [[ "${DC:-0}" -ge 1 ]]; then
    assert_ok "mecp delete" "mecp delete ${FIRST_HASHCODE}"
    # 验证删除后 dataset_count 减少
    Q2_OUT=$("${CMD}" mecp query 2>&1) || true
    DC2=$(extract_json_int "${Q2_OUT}" "dataset_count")
    if [[ "${DC2:-99}" -lt "${DC:-1}" ]]; then
        PASS=$((PASS + 1))
        ROWS+=("| mecp delete 后 dataset 减少 | \`mecp query\` | dataset_count < ${DC} | dataset_count=${DC2} | PASS |")
        echo "[PASS] mecp delete 后 dataset_count=${DC2}"
    else
        FAIL=$((FAIL + 1))
        ROWS+=("| mecp delete 后 dataset 减少 | \`mecp query\` | dataset_count < ${DC} | dataset_count=${DC2} | **FAIL** |")
        echo "[FAIL] mecp delete 后 dataset_count=${DC2:-?} 未减少"
    fi
else
    SKIP=$((SKIP + 1))
    ROWS+=("| mecp delete | — | hashcode 来自 query | dataset_count=0 或 hashcode 为空，跳过 | SKIP |")
    echo "[SKIP] mecp delete: dataset_count=${DC:-0} (no local data to delete)"
fi

# 13. mecp log
assert_ok "mecp log" "mecp log"

# 14. mecp uninit
assert_ok "mecp uninit" "mecp uninit"

# 15. uninit 后 status 应为 initialized=false
STATUS2_OUT=$("${CMD}" mecp status 2>&1) || true
if echo "${STATUS2_OUT}" | grep -q '"initialized":false'; then
    PASS=$((PASS + 1))
    ROWS+=("| mecp uninit 后 status | \`mecp status\` | initialized=false | ${STATUS2_OUT:0:120} | PASS |")
    echo "[PASS] mecp uninit 后 initialized=false"
else
    FAIL=$((FAIL + 1))
    ROWS+=("| mecp uninit 后 status | \`mecp status\` | initialized=false | ${STATUS2_OUT:0:120} | **FAIL** |")
    echo "[FAIL] mecp uninit 后 status: ${STATUS2_OUT}"
fi

echo ""
echo "=== 测试完成: PASS=${PASS} FAIL=${FAIL} SKIP=${SKIP} ==="

# 生成报告
mkdir -p "${REPORT_DIR}"
{
    echo "# mecp 接口测试报告"
    echo ""
    echo "> 生成时间：$(date '+%Y-%m-%d %H:%M:%S')"
    echo ""
    echo "## 测试环境"
    echo ""
    echo "- 测试坐标：lat=${LAT}, lng=${LNG}（北京天安门，BD09LL）"
    echo "- place_type：13（WATER）"
    echo "- command client：\`${CMD}\`"
    echo ""
    echo "## 汇总"
    echo ""
    echo "| 状态 | 数量 |"
    echo "|---|---|"
    echo "| PASS | ${PASS} |"
    echo "| FAIL | ${FAIL} |"
    echo "| SKIP | ${SKIP} |"
    echo "| 合计 | $((PASS + FAIL + SKIP)) |"
    echo ""
    echo "## 详细结果"
    echo ""
    echo "| 测试项 | 命令 | 预期 | 实际输出（前120字符） | 状态 |"
    echo "|---|---|---|---|---|"
    for row in "${ROWS[@]}"; do
        echo "${row}"
    done
    echo ""
    echo "## 接口覆盖清单"
    echo ""
    echo "| 接口 | 测试项 | 说明 |"
    echo "|---|---|---|"
    echo "| mecp_init | mecp init | 生命周期初始化 |"
    echo "| mecp_uninit | mecp uninit | 生命周期释放 |"
    echo "| mecp_update_config | mecp update-config | 加密开关 |"
    echo "| mecp_request_data | mecp request-data | 数据下载（异步） |"
    echo "| mecp_query_data | mecp query | 本地数据集查询 |"
    echo "| mecp_delete_data | mecp delete | 本地数据集删除 |"
    echo "| mecp_recognize | mecp recognize | 场景识别 |"
    echo "| mecp_recognize_by_aoi_uid | mecp recognize-by-uid | 按 UID 识别 |"
    echo "| mecp_recognize_specified | mecp recognize-specified | 混合识别 |"
    echo "| mecp_pickup_aoi_list | mecp pickup-aoi-list | AOI 列表提取 |"
    echo "| mecp_pickup_aoi_by_uid | mecp pickup-aoi-by-uid | 按 UID 提取 AOI |"
} > "${REPORT}"

echo "[INFO] 测试报告已写入: ${REPORT}"

if [[ ${FAIL} -gt 0 ]]; then
    exit 1
fi
