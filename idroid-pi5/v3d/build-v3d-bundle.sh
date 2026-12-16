#!/usr/bin/env bash
# Reproducibly build ProjectMalum's RavynV3DMetal.bundle (universal arm64+arm64e)
# and the 3D Metal hardware showcase (metal_v3d_3d_game) for Raspberry Pi 5 V3D 7.1.7.
# Requires: clang, ld64.lld, python3, git.
set -euo pipefail

PROJECTMALUM_DIR="${PROJECTMALUM_DIR:-$HOME/ProjectMalum}"
OUT_DIR="${OUT_DIR:-$(pwd)/out-v3d}"
mkdir -p "$OUT_DIR"

if [ ! -d "$PROJECTMALUM_DIR/.git" ]; then
  git clone --depth 1 https://github.com/Cam396/ProjectMalum.git "$PROJECTMALUM_DIR"
else
  git -C "$PROJECTMALUM_DIR" pull --ff-only || true
fi

# 1. Build universal arm64 + arm64e RavynV3DMetal.bundle
(cd "$PROJECTMALUM_DIR" && python3 malum-metal/build_malum_metal.py)
rm -rf "$OUT_DIR/RavynV3DMetal.bundle"
cp -a "$PROJECTMALUM_DIR/build/malum-metal/RavynV3DMetal.bundle" "$OUT_DIR/RavynV3DMetal.bundle"

echo "Built $OUT_DIR/RavynV3DMetal.bundle"
echo "Install on Pi 5 into:"
echo "  /opt/idroid/root/System/Library/Extensions/RavynV3DMetal.bundle"
echo "  /opt/idroid/root/Library/GPUBundles/RavynV3DMetal.bundle"
