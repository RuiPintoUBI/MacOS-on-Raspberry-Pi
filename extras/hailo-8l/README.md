# Optional: Hailo-8L / Local AI Bridge for macOS on Pi 5

> **Optional extra — not required for running macOS 27 on Raspberry Pi 5.**

Because `iDroid`'s `ikernel` runs macOS processes directly on the Pi 5 Linux host, **macOS apps share `127.0.0.1` directly with Linux services** (zero VM NAT).

### Hailo-8L vs. Hailo-10H (Important Hardware Distinction)
- **Hailo-8L (13 TOPS, Raspberry Pi AI Kit):** Designed for **computer vision & CNNs** (YOLO object detection, pose estimation, segmentation, image classification via **HailoRT** `.hef` models). It **does not** run LLMs (`hailo-ollama` requires the newer **Hailo-10H** / AI HAT+ 2 with on-module DRAM).
- **Why not emulate Apple's ANE (`AppleH11ANEInterface`)?** CoreML / Apple Intelligence compiles models into Apple's proprietary `.anec` microcode, which cannot be translated 1:1 to Hailo `.hef` binaries at the syscall level.

### What Works Today
1. **Hailo-8L Vision Inference:** Run a HailoRT Python/FastAPI service on the Pi 5 host (`/dev/hailo0`) for `.hef` vision models, and query it from macOS over `http://127.0.0.1:8080`.
2. **Hailo-10H (AI HAT+ 2) or CPU `ollama`:** Use `hailo-bridge.py` to proxy `http://127.0.0.1:8080/v1/...` from macOS Terminal to `hailo-ollama` (on Hailo-10H) or standard `ollama` on `127.0.0.1:11434`.
