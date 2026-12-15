#!/usr/bin/env python3
"""Optional local OpenAI-compatible bridge (127.0.0.1:8080) forwarding macOS guest
requests to a Hailo-8L backend (e.g. hailo-ollama on 127.0.0.1:11434)."""
import json
import os
import urllib.request
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

UPSTREAM = os.environ.get("HAILO_UPSTREAM", "http://127.0.0.1:11434")
HOST = os.environ.get("BRIDGE_HOST", "127.0.0.1")
PORT = int(os.environ.get("BRIDGE_PORT", "8080"))


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/health":
            hailo_present = os.path.exists("/dev/hailo0")
            body = json.dumps({"status": "ok", "hailo_device": hailo_present, "upstream": UPSTREAM}).encode()
            self.send_response(HTTPStatus.OK)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        self._proxy("GET")

    def do_POST(self):
        self._proxy("POST")

    def _proxy(self, method: str):
        n = int(self.headers.get("Content-Length", "0"))
        data = self.rfile.read(n) if n > 0 else None
        req = urllib.request.Request(
            f"{UPSTREAM}{self.path}",
            data=data,
            headers={"Content-Type": self.headers.get("Content-Type", "application/json")},
            method=method,
        )
        try:
            with urllib.request.urlopen(req, timeout=120) as resp:
                body = resp.read()
                self.send_response(resp.status)
                self.send_header("Content-Type", resp.headers.get("Content-Type", "application/json"))
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
        except Exception as e:
            body = json.dumps({"error": f"Upstream Hailo backend unreachable ({UPSTREAM}): {e}"}).encode()
            self.send_response(HTTPStatus.BAD_GATEWAY)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)


if __name__ == "__main__":
    print(f"[hailo-bridge] listening on http://{HOST}:{PORT} -> {UPSTREAM}", flush=True)
    ThreadingHTTPServer((HOST, PORT), Handler).serve_forever()
