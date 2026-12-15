# Optional: Hailo-8L Vision & Biometric HLE Bridge for macOS on Pi 5

> **Optional extra — not required for running macOS 27 on Raspberry Pi 5.**

Because `iDroid`'s `ikernel` runs macOS processes directly on the Pi 5 Linux host, **macOS apps share `127.0.0.1` (and Unix sockets) directly with Linux services** — no VM NAT needed.

## Hardware Reality: Hailo-8L vs. Hailo-10H

- **Hailo-8L (13 TOPS, Raspberry Pi AI Kit):** Built for **computer vision & CNNs** (face detection, face recognition, YOLO object detection, pose estimation, segmentation via **HailoRT** `.hef` models). It **does not** run LLMs (`hailo-ollama` requires the newer **Hailo-10H** / AI HAT+ 2 with on-module DRAM).
- **Why not emulate Apple's ANE (`AppleH11ANEInterface`) directly?** CoreML compiles models into Apple's proprietary `.anec` microcode, which cannot be translated 1:1 to Hailo `.hef` binaries at the IOKit syscall boundary.

## The HLE Approach (Open-Source Hailo Models → macOS APIs)

Instead of translating `.anec` microcode, an HLE bridge intercepts macOS **above** the compiler boundary where the intent is known, runs an open-source `.hef` model on `/dev/hailo0`, and returns the result macOS expects:

1. **Touch ID / Face Unlock HLE (Planned):**
   - **Pi 5 Linux host:** Runs Hailo's open-source **SCRFD + ArcFace `.hef`** face recognition pipeline on `/dev/hailo0` + a Pi/USB camera.
   - **macOS guest:** A `LocalAuthentication` / `PAM` shim answers macOS Touch ID prompts (`sudo`, System Settings, password dialogs) with a biometric match for `uid 501` when your enrolled face is recognized.
2. **`Vision.framework` Offload (Planned):**
   - Intercepts high-level `VNDetectFaceRectanglesRequest` / object detection requests, sends the image to the Pi 5 Hailo-8L daemon, and returns `VNFaceObservation` / `VNRecognizedObjectObservation` boxes to macOS.
3. **Local REST Bridge (`hailo-bridge.py`):**
   - If you run a Hailo-8L FastAPI/HTTP service on the Pi 5 host (or `hailo-ollama` on a Hailo-10H / CPU `ollama` on `127.0.0.1:11434`), `hailo-bridge.py` exposes it cleanly on `http://127.0.0.1:8080`:
     ```bash
     python3 hailo-bridge.py
     # Health check (from Pi 5 or macOS Terminal):
     curl -s http://127.0.0.1:8080/health
     ```
