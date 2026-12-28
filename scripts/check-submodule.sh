#!/usr/bin/env bash
# Fails if MeshCore is not the unmodified, recorded commit.
set -euo pipefail
cd "$(dirname "$0")/.."

sub=external/MeshCore

case "$(git submodule status -- "$sub")" in
  -*) echo "$sub is not checked out" >&2; exit 1 ;;
  +*) echo "$sub is not on the recorded commit" >&2; exit 1 ;;
esac

changes="$(git -C "$sub" status --porcelain --untracked-files=all)"
if [ -n "$changes" ]; then
  printf '%s has local changes:\n%s\n' "$sub" "$changes" >&2
  exit 1
fi

# ignored by MeshCore's .gitignore, but PlatformIO would load it
if [ -e "$sub/platformio.local.ini" ] || [ -L "$sub/platformio.local.ini" ]; then
  echo "$sub/platformio.local.ini changes the build, remove it" >&2
  exit 1
fi

echo "MeshCore is clean at $(git -C "$sub" rev-parse --short HEAD)"
