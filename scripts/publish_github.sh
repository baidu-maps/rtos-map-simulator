#!/usr/bin/env bash
#
# publish_github.sh — 将 github 分支内容发布到 GitHub 仓库（单 commit，无历史）
#
# 用法：
#   ./scripts/publish_github.sh                    # 默认提交信息
#   ./scripts/publish_github.sh "feat: 更新描述"   # 自定义提交信息
#
# 目标仓库：https://github.com/baidu-maps/rtos-map-simulator
#

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

GITHUB_REPO="baidu-maps/rtos-map-simulator"
GITHUB_URL="https://github.com/${GITHUB_REPO}.git"
DEFAULT_BRANCH="main"

# ─── 颜色输出 ──────────────────────────────────────────────────────────────────
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
CYAN='\033[0;36m'
NC='\033[0m'

info()  { echo -e "${CYAN}[INFO]${NC} $*"; }
ok()    { echo -e "${GREEN}[OK]${NC} $*"; }
warn()  { echo -e "${YELLOW}[WARN]${NC} $*"; }
error() { echo -e "${RED}[ERROR]${NC} $*" >&2; }

# ─── 临时目录清理 ──────────────────────────────────────────────────────────────
WORK_DIR=""
cleanup() {
    if [[ -n "${WORK_DIR}" && -d "${WORK_DIR}" ]]; then
        rm -rf "${WORK_DIR}"
    fi
}
trap cleanup EXIT

# ─── 参数解析 ──────────────────────────────────────────────────────────────────
COMMIT_MSG="${1:-}"

# ─── 前置检查 ──────────────────────────────────────────────────────────────────
check_prerequisites() {
    if ! command -v git &>/dev/null; then
        error "未找到 git"; exit 1
    fi
    if ! command -v gh &>/dev/null; then
        error "未找到 gh（GitHub CLI），请先安装: https://cli.github.com/"; exit 1
    fi
    if ! gh auth status &>/dev/null; then
        error "GitHub CLI 未认证，请先执行: gh auth login"; exit 1
    fi
    if ! command -v rsync &>/dev/null; then
        error "未找到 rsync"; exit 1
    fi
}

# ─── 生成提交信息 ───────────────────────────────────────────────────────────────
generate_commit_msg() {
    if [[ -n "${COMMIT_MSG}" ]]; then
        return
    fi
    # 取本地 github 分支最新 commit 的 subject 作为默认提交信息
    local last_msg
    last_msg=$(git -C "${REPO_ROOT}" log github -1 --pretty=format:"%s" 2>/dev/null || true)
    if [[ -n "${last_msg}" ]]; then
        COMMIT_MSG="${last_msg}"
        info "使用最新 commit 信息: ${COMMIT_MSG}"
    else
        COMMIT_MSG="chore: sync $(date '+%Y-%m-%d %H:%M:%S')"
        info "使用默认提交信息: ${COMMIT_MSG}"
    fi
}

# ─── 主发布流程 ────────────────────────────────────────────────────────────────
main() {
    check_prerequisites

    # 确认当前在 github 分支或源目录存在
    local current_branch
    current_branch=$(git -C "${REPO_ROOT}" rev-parse --abbrev-ref HEAD)
    if [[ "${current_branch}" != "github" ]]; then
        warn "当前分支是 ${current_branch}，将使用 github 分支的内容导出"
    fi

    generate_commit_msg

    echo ""
    echo "=============================================="
    echo "  rtos-map-simulator 发布脚本"
    echo "  源分支: github"
    echo "  目标:   ${GITHUB_REPO}"
    echo "  提交:   ${COMMIT_MSG}"
    echo "=============================================="
    echo ""

    # 将 github 分支内容导出到临时目录
    WORK_DIR=$(mktemp -d)
    local source_dir="${WORK_DIR}/source"
    local target_dir="${WORK_DIR}/repo"

    info "导出 github 分支内容..."
    mkdir -p "${source_dir}"
    git -C "${REPO_ROOT}" archive github | tar -x -C "${source_dir}"
    ok "导出完成"

    # clone 或初始化目标仓库
    info "准备目标仓库..."
    if git clone "${GITHUB_URL}" "${target_dir}" 2>/dev/null; then
        ok "克隆成功"
        cd "${target_dir}"
        git checkout "${DEFAULT_BRANCH}" 2>/dev/null || git checkout -b "${DEFAULT_BRANCH}"
    else
        info "目标仓库为空，初始化新仓库..."
        mkdir -p "${target_dir}"
        cd "${target_dir}"
        git init
        git checkout -b "${DEFAULT_BRANCH}"
        git remote add origin "${GITHUB_URL}"
    fi

    # 清除旧内容（保留 .git）
    info "清除旧内容..."
    find . -maxdepth 1 -not -name '.git' -not -name '.' -exec rm -rf {} +

    # 复制新内容
    info "同步新内容..."
    rsync -a \
        --exclude='.DS_Store' \
        --exclude='build/' \
        --exclude='build_win/' \
        --exclude='build_test/' \
        --exclude='logs/' \
        --exclude='app/' \
        --exclude='dist/' \
        --exclude='deploy/' \
        --exclude='libs/freertos/' \
        --exclude='*.o' \
        --exclude='*.log' \
        "${source_dir}/" "${target_dir}/"

    # 检查变更
    git add -A
    if git diff --cached --quiet; then
        warn "没有内容变更，跳过发布"
        exit 0
    fi

    info "变更摘要:"
    git diff --cached --stat
    echo ""
    git diff --cached --name-status
    echo ""
    echo "  目标仓库: https://github.com/${GITHUB_REPO}"
    echo "  提交信息: ${COMMIT_MSG}"
    echo ""
    read -r -p "确认推送到 GitHub？[y/N] " confirm
    if [[ "${confirm}" != "y" && "${confirm}" != "Y" ]]; then
        warn "已取消"
        exit 0
    fi

    # 提交并推送
    info "提交..."
    git commit -m "${COMMIT_MSG}"

    info "推送到 ${GITHUB_URL}..."
    git push -u origin "${DEFAULT_BRANCH}"

    echo ""
    ok "发布完成！"
    echo "  仓库地址: https://github.com/${GITHUB_REPO}"
    echo ""
}

main
