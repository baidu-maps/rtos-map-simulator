#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SESSION_NAME="${TMUX_DEMO_SESSION:-mapapp_demo}"
WINDOW_NAME="demo"

if ! command -v tmux >/dev/null 2>&1; then
  echo "[tmux_demo][ERROR] tmux not found in PATH." >&2
  echo "[tmux_demo][ERROR] Install tmux first, then run: ${ROOT_DIR}/scripts/tmux_demo.sh" >&2
  exit 1
fi

if tmux has-session -t "${SESSION_NAME}" 2>/dev/null; then
  exec tmux attach-session -t "${SESSION_NAME}"
fi

tmux new-session -d -s "${SESSION_NAME}" -n "${WINDOW_NAME}" -c "${ROOT_DIR}"
tmux set-option -t "${SESSION_NAME}" display-panes-time 3000
tmux bind-key -T prefix k kill-session
tmux send-keys -t "${SESSION_NAME}:${WINDOW_NAME}.0" "cd \"${ROOT_DIR}\" && ./scripts/run_demo.sh -debug" C-m

tmux split-window -h -p 50 -t "${SESSION_NAME}:${WINDOW_NAME}.0" -c "${ROOT_DIR}"
tmux split-window -v -p 50 -t "${SESSION_NAME}:${WINDOW_NAME}.1" -c "${ROOT_DIR}"

tmux send-keys -t "${SESSION_NAME}:${WINDOW_NAME}.2" "cd \"${ROOT_DIR}\" && ./scripts/control_demo_repl.sh" C-m

tmux select-pane -t "${SESSION_NAME}:${WINDOW_NAME}.2"
tmux attach-session -t "${SESSION_NAME}"
