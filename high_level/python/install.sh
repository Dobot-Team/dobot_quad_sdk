#!/usr/bin/env bash
# Install the Python SDK only if it is not already importable.
# Usage: bash high_level/python/install.sh [--force]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PYTHON="${PYTHON:-python3}"
FORCE=0
if [[ "${1:-}" == "--force" ]]; then
  FORCE=1
  shift
fi

if ! command -v "${PYTHON}" >/dev/null 2>&1; then
  echo "Python not found: ${PYTHON}" >&2
  exit 2
fi

if [[ "${FORCE}" -eq 0 ]]; then
  if INSTALLED="$("${PYTHON}" -c 'import dobot_quad; print(dobot_quad.__file__)' 2>/dev/null)"; then
    echo "dobot_quad is already installed:"
    echo "  ${INSTALLED}"
    echo "skip pip install (use --force to reinstall)"
    exit 0
  fi
fi

if ! "${PYTHON}" -m pip --version >/dev/null 2>&1; then
  echo "pip is not available for ${PYTHON}" >&2
  echo "Offline machine? Preinstall the wheel/deps, or set PYTHON to a venv with pip." >&2
  exit 2
fi

echo "dobot_quad not found; installing from ${ROOT}"
"${PYTHON}" -m pip install -e "${ROOT}" "$@"
