#!/usr/bin/env bash
# Verbindet direkt mit einem Host per IP (ohne Menue), z.B.:  ./join_ip.sh 192.168.0.12
set -euo pipefail

if [[ $# -lt 1 ]]; then
  echo "Benutzung: $0 <IP-Adresse> [weitere Optionen]"
  exit 1
fi

UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}"
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
HOST="$1"
shift

exec "$EDITOR" "$PROJECT_DIR/NativeShooter.uproject" "$HOST" \
  -game -windowed -ResX=1280 -ResY=720 -log "$@"
