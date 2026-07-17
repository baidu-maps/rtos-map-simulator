#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
COMMAND_BIN="${ROOT_DIR}/build/mapapp_command"

if [[ ! -x "${COMMAND_BIN}" ]]; then
  echo "[control_demo][ERROR] command client not found: ${COMMAND_BIN}" >&2
  echo "[control_demo][ERROR] build it first with: cmake --build ${ROOT_DIR}/build --target mapapp_command" >&2
  exit 1
fi

exec "${COMMAND_BIN}" "$@"
