#!/usr/bin/env bash
set -euo pipefail

# GPU_MODE:
#   hybrid   (default) - Hardware V3D 7.1.7 (/dev/dri/renderD128) for compatible Metal 3D/compute
#                        workloads (MALUM_METAL_APP=1) + reims-graphics (llvmpipe) CPU fallback for
#                        WindowServer/apps requiring shaderInt64 & 196K bindless descriptors.
#   v3d                - Experimental full WindowServer on hardware V3D 7.1.7 via malum_gpud.
#   llvmpipe           - CPU-only reims-graphics (llvmpipe).
GPU_MODE="${GPU_MODE:-hybrid}"

for p in /proc/[0-9]*; do
  exe=$(readlink -f "$p/exe" 2>/dev/null || true)
  case "$exe" in
    /usr/local/bin/ikernel*|/opt/idroid/gpu/bin/gpu-host*|/opt/idroid/malum_gpud*)
      kill -9 "${p#/proc/}" 2>/dev/null || true
      ;;
  esac
done
if [ -f /opt/idroid/web-panel.pid ]; then
  kill -9 "$(cat /opt/idroid/web-panel.pid)" 2>/dev/null || true
  rm -f /opt/idroid/web-panel.pid
fi
rm -f /tmp/idroid-gpu.sock /opt/idroid/root/private/tmp/malum-gpu.*
sleep 1

mkdir -p "/opt/idroid/root/System/Library/Desktop Pictures/Solid Colors"
python3 - << "PYEOF"
from PIL import Image
p = "/opt/idroid/root/System/Library/Desktop Pictures/Solid Colors/Solid Gray Dark.png"
Image.new("RGB", (64, 64), (30, 40, 60)).save(p)
PYEOF

if [ "$GPU_MODE" = "v3d" ]; then
  setsid python3 /opt/idroid/mac-web-panel.py \
    --panel-host 127.0.0.1 --panel-port 27042 \
    --listen-host 0.0.0.0 --listen-port 8081 \
    </dev/null >/opt/idroid/web-panel.log 2>&1 &
  echo $! > /opt/idroid/web-panel.pid

  setsid /usr/local/bin/ikernel \
    --root /opt/idroid/root \
    --v3d \
    --panel 1280x800 \
    --panel-port 27042 \
    --refresh 30 \
    /sbin/launchd \
    </dev/null >/opt/idroid/ikernel.log 2>&1 &
  echo $! > /opt/idroid/ikernel.pid

  sleep 3
  LIB=/opt/idroid/root/System/Library/Frameworks/QuartzCore.framework/Versions/A/Resources/default.metallib
  setsid /opt/idroid/malum_gpud "$LIB" /opt/idroid/quartzcore.manifest \
    </dev/null >/opt/idroid/malum_gpud.log 2>&1 &
  echo $! > /opt/idroid/malum_gpud.pid
  echo "Started full experimental V3D mode (malum_gpud + ikernel --v3d, 1280x800)"
else
  VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json setsid /opt/idroid/gpu/bin/gpu-host --surface-ram 512 /tmp/idroid-gpu.sock \
    </dev/null >/opt/idroid/gpu-host.log 2>&1 &
  echo $! > /opt/idroid/gpu-host.pid

  for i in $(seq 1 30); do
    [ -S /tmp/idroid-gpu.sock ] && break
    sleep 0.5
  done

  setsid python3 /opt/idroid/mac-web-panel.py \
    --panel-host 127.0.0.1 --panel-port 27042 \
    --listen-host 0.0.0.0 --listen-port 8081 \
    </dev/null >/opt/idroid/web-panel.log 2>&1 &
  echo $! > /opt/idroid/web-panel.pid

  V3D_FLAG="--gpu-not Terminal"
  if [ "$GPU_MODE" = "hybrid" ]; then
    V3D_FLAG="--v3d -e MALUM_METAL_APP=1"
  fi

  setsid /usr/local/bin/ikernel \
    --root /opt/idroid/root \
    --gpu /tmp/idroid-gpu.sock \
    $V3D_FLAG \
    --panel 1024x640 \
    --panel-port 27042 \
    --refresh 30 \
    /sbin/launchd \
    </dev/null >/opt/idroid/ikernel.log 2>&1 &
  echo $! > /opt/idroid/ikernel.pid
  echo "Started GPU_MODE=$GPU_MODE (1024x640, hardware V3D + CPU llvmpipe fallback)"
fi
