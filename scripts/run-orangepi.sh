#!/bin/bash
# OrangeNX-recomp — run Pokémon Sword 1.3.2+DLCs on Orange Pi 5 Pro (RK3588S, Mali-G610 MP4).
# One instance only. Fullscreen KMSDRM. Uses the bundled Mali driver (driver/mali-g29p1). No game files included.
# Usage: scripts/run-orangepi.sh [path-to-your-own-romfs-or-extracted-game]
set -u
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DRV="$ROOT/driver/mali-g29p1/usr/lib/aarch64-linux-gnu"
ICD="$ROOT/driver/mali-g29p1/usr/share/vulkan/icd.d/mali.json"

# never two instances
pkill -x lasrecomp 2>/dev/null; sleep 2

# free DRM for KMSDRM (restore desktop afterwards)
STOP_LDM=0
if command -v systemctl >/dev/null 2>&1; then systemctl stop lightdm 2>/dev/null && STOP_LDM=1; fi
trap 'pkill -x lasrecomp 2>/dev/null; [ "$STOP_LDM" = 1 ] && systemctl start lightdm 2>/dev/null' EXIT

cd "$ROOT/run" 2>/dev/null || cd "$ROOT"

exec env \
  LD_LIBRARY_PATH="$DRV/mali:$DRV:$ROOT/driver:${LD_LIBRARY_PATH:-}" \
  VK_ICD_FILENAMES="$ICD" \
  SDL_VIDEODRIVER=kmsdrm \
  SDL_VIDEO_KMSDRM_DEVICE=/dev/dri/card0 \
  LARECOMP_WINDOW=1920x1080 \
  LARECOMP_VK_PRESENT=mailbox \
  LARECOMP_VK_SUBS=128 \
  LARECOMP_PASS_SKIP_BARRIER=1 \
  LARECOMP_VK_UBO_DIRECT=1 \
  LARECOMP_SYNC_FLUSH=0 \
  LARECOMP_VK_PASS_RESTART=1 \
  LARECOMP_NVN_BARRIER=0 \
  LARECOMP_VK_OPT=1 \
  LARECOMP_RENDER_THREAD=1 \
  LARECOMP_FPS60=0 \
  LARECOMP_FPS=35 \
  LARECOMP_NO_USER_INPUT=0 \
  taskset -c 4-7 ./lasrecomp --play "$@"
