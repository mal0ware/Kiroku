#!/usr/bin/env python3
"""Start the app that build_app.py just built and check that it works: the
page is served, the server knows it is the packaged app, and Quit stops it.

    python packaging/smoke_test.py
"""

from __future__ import annotations

import json
import os
import platform
import subprocess
import sys
import time
import urllib.request
from pathlib import Path

BUILT = Path(__file__).resolve().parent.parent / "build" / "app" / "dist"
PORT = 8799
BASE = f"http://localhost:{PORT}"


def executable() -> Path:
    system = platform.system()
    if system == "Windows":
        return BUILT / "Kiroku" / "Kiroku.exe"
    if system == "Darwin":
        return BUILT / "Kiroku.app" / "Contents" / "MacOS" / "Kiroku"
    return BUILT / "Kiroku"


def get(path: str) -> bytes:
    with urllib.request.urlopen(BASE + path, timeout=5) as r:
        return r.read()


def main() -> int:
    exe = executable()
    proc = subprocess.Popen([str(exe), "--no-open"], env={**os.environ, "KIROKU_PORT": str(PORT)})
    try:
        # The first start downloads yt-dlp before it serves anything.
        status = None
        for _ in range(90):
            if proc.poll() is not None:
                print(f"FAIL: the app exited early with code {proc.returncode}")
                return 1
            try:
                status = json.loads(get("/api/status"))
                break
            except OSError:
                time.sleep(1)
        if status is None:
            print("FAIL: the app never answered")
            return 1
        assert status["app"] is True, status
        assert status["ffmpegHint"], status
        page = get("/").decode("utf-8")
        assert 'id="quit"' in page and "kiro" in page, "index.html was not served"
        req = urllib.request.Request(BASE + "/api/quit", data=b"{}",
                                     headers={"Content-Type": "application/json"})
        urllib.request.urlopen(req, timeout=5).read()
        proc.wait(timeout=20)
        print(f"ok: {exe.name} served the page and quit cleanly (yt-dlp {status['ytdlp']['version']})")
        return 0
    finally:
        if proc.poll() is None:
            proc.kill()


if __name__ == "__main__":
    sys.exit(main())
