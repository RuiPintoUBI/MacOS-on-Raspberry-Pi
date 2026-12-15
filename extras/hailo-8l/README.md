# Optional: Hailo-8L Local AI Bridge for macOS on Pi 5

> **Optional extra — not required for running macOS 27 on Raspberry Pi 5.**

Because `iDroid`'s `ikernel` runs macOS processes directly on the Pi 5 Linux host, **macOS apps share `127.0.0.1` directly with Linux services** (zero VM NAT).

### Why Not Emulate Apple's ANE (`AppleH11ANEInterface`)?
Apple Intelligence / CoreML's Neural Engine backend compiles models into Apple's undocumented proprietary `.anec` microcode format. Translating Apple MIL/ANEC graphs to Hailo-8L `.hef` binaries at the syscall level is not feasible without a full ANE-to-Hailo compiler.

### What Works Today
Run an OpenAI-compatible local inference server on the Pi 5 Linux host backed by **HailoRT / `hailo-ollama`** (listening on `127.0.0.1:11434` or `127.0.0.1:8080`), and call it directly from macOS Terminal or any macOS app that supports custom OpenAI endpoints:

```bash
# On Pi 5 Linux host (with Hailo-8L + hailo-ollama installed):
hailo-ollama serve   # listens on 127.0.0.1:11434

# Inside macOS 27 Terminal on the Pi 5:
curl -s http://127.0.0.1:11434/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"model":"qwen2.5:1.5b","messages":[{"role":"user","content":"Hello from macOS 27 on Pi 5!"}]}'
```

You can also run `hailo-bridge.py` in this folder to expose a lightweight `/health` + `/v1/chat/completions` proxy to `hailo-ollama` (or HailoRT Python bindings) on `127.0.0.1:8080`.
