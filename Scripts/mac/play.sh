#!/usr/bin/env bash
# Startet das Spiel (mit Hauptmenue) direkt aus dem Projekt, ohne den Editor-UI.
# Mehrfach ausfuehren = mehrere Spieler auf einem Mac (einer hostet, die anderen suchen/joinen).
#
# Optional: UE_ROOT setzen, falls die Engine woanders liegt:
#   UE_ROOT="/Users/Shared/Epic Games/UE_5.9" ./play.sh
set -euo pipefail

if [[ -z "${UE_ROOT:-}" ]]; then
  # Neueste installierte Engine-Version automatisch nehmen (z.B. UE_5.9)
  UE_ROOT="$(ls -d "/Users/Shared/Epic Games"/UE_5.* 2>/dev/null | sort -V | tail -n 1 || true)"
  UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
fi
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"

if [[ ! -x "$EDITOR" ]]; then
  echo "Unreal Engine nicht gefunden unter: $UE_ROOT"
  echo "Setze UE_ROOT auf deinen Engine-Ordner, z.B.:"
  echo "  UE_ROOT=\"/Users/Shared/Epic Games/UE_5.9\" $0"
  exit 1
fi

exec "$EDITOR" "$PROJECT_DIR/NativeShooter.uproject" /Engine/Maps/Entry \
  -game -windowed -ResX=1280 -ResY=720 -log "$@"
