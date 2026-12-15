# macOS 27 on Raspberry Pi 5

Booting **unmodified macOS 27.2.1 (`26B131`, `MacBookAir10,1`)** natively on a **Raspberry Pi 5** (4 GB or 8 GB RAM, Broadcom BCM2712, 4× Cortex-A76 ARMv8.2-A, 16 KB pages) using **[tiann/iDroid](https://github.com/tiann/iDroid)** HLE (`ikernel`) + **Metal-over-Vulkan** (`reims-vgpu` + `metal2vulkan` + Mesa `llvmpipe` Vulkan 1.4), with a **71 KB direct HDMI KMS/DRM fullscreen viewer** and a **Pointer Lock + USB HID browser remote desktop**.

**No QEMU, no KVM, no CPU emulation.** macOS arm64e userspace binaries (`launchd`, `WindowServer`, `Finder`, `Dock`, `ControlCenter`, `System Settings`, `TextEdit`, `Terminal`) run directly as Linux processes on the Pi 5's Cortex-A76 cores via `ikernel`'s `seccomp` HLE.

> **Honest Expectations:** This is a working proof-of-concept, not a daily driver. Because Pi 5's built-in VideoCore VII GPU lacks the Vulkan 1.4 features `metal2vulkan` requires (see [GPU Notes](#why-llvmpipe-instead-of-pi-5-videocore-vii-v3dv)), Metal runs on CPU `llvmpipe` — light desktop compositing reaches ~20–30 FPS, while heavy redraws and first-time app launches drop to ~2–10 FPS and take ~10–15 seconds on a 4 GB Pi 5 (8 GB Pi 5 avoids swap pressure).

![macOS 27.2.1 Tahoe Desktop on Raspberry Pi 5](idroid-pi5/screenshots/macos27-tahoe-live.jpg)

## Live Captures from Raspberry Pi 5 (4 GB)

| Apple Boot Progress Bar | Live Terminal (`zsh`) + TextEdit |
| :---: | :---: |
| ![Apple Boot](idroid-pi5/screenshots/macos27-apple-boot.png) | ![Terminal and TextEdit](idroid-pi5/screenshots/macos27-terminal-textedit.jpg) |

## Repository Structure

```text
.
├── idroid-pi5/
│   ├── install-on-pi5.sh                         # Step-by-step Pi 5 installer (ikernel, fwprep, HDMI viewer, systemd)
│   ├── configure-macos-root.sh                   # AutoLogin, disable leaking QuickLook/audiomxd, Tahoe wallpaper, Reduce Transparency
│   ├── patches/
│   │   └── idroid-pi5-cortex-a76-macos27.patch   # Cortex-A76 ISA compat (CNTVCTSS, SB, DIT, SHA3) + MacBookAir10,1 IPSW fetch
│   ├── gpu/
│   │   ├── build-reims-and-gpuhost.sh            # Cross-compile reims-vgpu + Linux arm64 gpu-host
│   │   ├── display_out_linux_stub.hpp            # Non-Android DisplayOut stub for iDroid's gpu-host.cpp
│   │   └── sdl3-headless.cmake                   # Headless SDL3 CMake toolchain (SDL_UNIX_CONSOLE_BUILD=ON)
│   ├── mac-web-panel.py                          # Browser remote desktop (:8081, Pointer Lock mouse + USB HID keyboard)
│   ├── hdmi-panel.c                              # 71 KB native C/SDL2 KMS/DRM fullscreen HDMI viewer (Ctrl+Alt+Q exits)
│   ├── start-macos.sh                            # Clean launcher (gpu-host + web panel + ikernel)
│   ├── systemd/
│   │   ├── idroid-macos.service                  # Auto-boot macOS 27.2.1 on power-on
│   │   └── idroid-hdmi.service                   # Auto-attach fullscreen HDMI viewer
│   └── screenshots/                              # Unedited captures directly from Raspberry Pi 5
├── extras/
│   └── hailo-8l/                                 # Optional: local OpenAI API bridge (127.0.0.1:8080) for Hailo-8L NPU
├── video/                                        # HyperFrames 1080p 3D showcase video project
└── agent-log.md                                  # Full engineering log
```

## Complete Step-by-Step Build & Install Guide

> **Prerequisites:**
> - Raspberry Pi 5 (4 GB or 8 GB RAM; **8 GB recommended** to avoid swap thrashing) running 64-bit Debian 13 / DietPi with **16 KB pages** (`getconf PAGESIZE` must print `16384` — default on Pi 5 `kernel_2712.img`).
> - At least **32 GB SD card / NVMe** (64 GB+ recommended if you don't want to trim the 30 GB macOS rootfs). On 4 GB Pi 5, configure at least 2 GiB LZ4 zram + 4 GiB swapfile.
> - An x86_64 Linux or WSL2 machine with `rustup`, `gcc-aarch64-linux-gnu`, `g++-aarch64-linux-gnu`, and `cmake` for cross-compiling `reims-vgpu` + `gpu-host`.
> - **No Apple firmware, IPSWs, or macOS binaries are included in this repo.**

### Step 1 — Install `ikernel`, `fwprep`, HDMI Viewer & Services on the Pi 5
```bash
git clone https://github.com/yrlmz14/MacOS-on-Raspberry-Pi.git
cd MacOS-on-Raspberry-Pi/idroid-pi5
sudo ./install-on-pi5.sh
```
This installs dependencies, clones `tiann/iDroid`, applies [`idroid-pi5-cortex-a76-macos27.patch`](idroid-pi5/patches/idroid-pi5-cortex-a76-macos27.patch) (emulating `CNTPCTSS_EL0`/`CNTVCTSS_EL0`, `SB`, `MSR/MRS DIT`, and ARMv8.2-SHA3 for Cortex-A76), builds `/usr/local/bin/ikernel` + `/usr/local/bin/fwprep`, compiles the 71 KB KMS/DRM HDMI viewer `/opt/idroid/hdmi-panel`, and installs the `systemd` units.

### Step 2 — Fetch & Prepare macOS 27.2.1 (`MacBookAir10,1`) RootFS
Run on the Pi 5 (if you have 64 GB+ storage) or on a fast x86_64 Linux/WSL2 host and transfer `/opt/idroid/root` to the Pi 5:
```bash
python3 /opt/idroid-src/docker/fetch-firmware.py --device MacBookAir10,1 --out /opt/idroid/firmware
fwprep install -device MacBookAir10,1 -firmware /opt/idroid/firmware -root /opt/idroid/root -ldar -nopauth
```
> **Important:** Do **not** run `fwprep cache` a second time after `fwprep install` — shared cache pointer rebases are not idempotent.

### Step 3 — Cross-Compile Linux arm64 `reims-vgpu` + `gpu-host`
On your x86_64 Linux / WSL2 host:
```bash
git clone --depth 1 https://github.com/tiann/iDroid.git ~/iDroid
cd MacOS-on-Raspberry-Pi/idroid-pi5/gpu
IDROID_REPO=~/iDroid ./build-reims-and-gpuhost.sh
```
Deploy `out/{bin,lib}` to `/opt/idroid/gpu/` on the Pi 5:
```bash
tar -C out -cf - bin lib | ssh root@<PI5_IP> 'mkdir -p /opt/idroid/gpu && tar -C /opt/idroid/gpu -xf -'
```
Extract the prebuilt macOS guest Metal driver **`assets/gpu-mac/reims-graphics.bundle`** from the official [`iDroid` v0.6 release APK](https://github.com/tiann/iDroid/releases/tag/v0.6) into `/opt/idroid/root/System/Library/Extensions/reims-graphics.bundle` on the Pi 5.

### Step 4 — Apply Pi 5 macOS Tweaks & Boot
On the Pi 5:
```bash
cd MacOS-on-Raspberry-Pi/idroid-pi5
sudo ./configure-macos-root.sh /opt/idroid/root
sudo /opt/idroid/start-macos.sh
```
- **Browser Desktop:** Open `http://<PI5_IP>:8081` (click screen for Pointer Lock mouse + full USB HID keyboard; `Esc` unlocks).
- **Direct HDMI + USB Mouse/Keyboard:** Plug in HDMI and run `/opt/idroid/hdmi-panel 27042` (`Ctrl+Alt+Q` exits).
- **Auto-Boot on Power-On:**
  ```bash
  sudo systemctl enable --now idroid-macos.service idroid-hdmi.service
  ```

## Why `llvmpipe` Instead of Pi 5 VideoCore VII (`V3DV`)?

We enabled Pi 5's VideoCore VII GPU (`dtoverlay=vc4-kms-v3d-pi5`, `/dev/dri/renderD128`, `V3D 7.1.7.0`, Vulkan `1.3.354`) and tested `gpu-host` directly against it. `metal2vulkan-runtime` rejects `V3DV` due to hardware limits:
- No `shaderInt64` or `tessellationShader`
- No bindless descriptor indexing (`maxPerStageDescriptorUpdateAfterBindSampledImages`: **16** on V3DV vs **196,608** required)
- `maxComputeWorkGroupInvocations`: **256** on V3DV vs **1,024** required

Mesa 26.2.8 **`llvmpipe` (Vulkan 1.4.354)** satisfies the full `metal2vulkan` floor on the Pi 5's 4× Cortex-A76 cores. For hardware GPU acceleration on Pi 5, either attach an **external PCIe AMD GPU** (Mesa `RADV` Vulkan 1.4) or see [Cam396/ProjectMalum](https://github.com/Cam396/ProjectMalum) for a bare-metal XNU approach that compiles Metal AIR directly to VideoCore VII QPUs.

## Credits & License

- Built on **[tiann/iDroid](https://github.com/tiann/iDroid)** (GPL-3.0-or-later), **[steelbrain/reims-vgpu](https://github.com/steelbrain/reims-vgpu)**, and **[steelbrain/metal2vulkan](https://github.com/steelbrain/metal2vulkan)**.
- Licensed under **GPL-3.0-or-later**.
