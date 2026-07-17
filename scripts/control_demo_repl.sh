#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CONTROL_SCRIPT="${ROOT_DIR}/scripts/control_demo.sh"
HISTFILE="${ROOT_DIR}/.control_demo_history"
HISTSIZE=200
HISTFILESIZE=200

cd "${ROOT_DIR}"
touch "${HISTFILE}"
history -r

echo "[control_demo_repl] input command args, for example: ping"
echo "[control_demo_repl] each line runs: scripts/control_demo.sh <input>"
echo "[control_demo_repl] type exit or quit-repl to leave this pane"

while true; do
  if ! IFS= read -e -r -p "control_demo> " line; then
    echo
    break
  fi

  case "${line}" in
    "" )
      continue
      ;;
    exit|quit-repl )
      break
      ;;
  esac

  history -s "${line}"
  history -w

  # Let the shell parse quotes so commands like:
  #   tap 120 240
  #   screenshot "logs/one shot.bmp"
  # behave like direct control_demo.sh invocations.
  eval "\"${CONTROL_SCRIPT}\" ${line}"
done
