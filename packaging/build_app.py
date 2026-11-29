#!/usr/bin/env python3
"""Build the Kiroku desktop app: the web UI with Python bundled in.

The result needs no Python, no clone and no terminal. Double-clicking it
starts the local server and opens http://localhost:8765 in the browser.

    pip install pyinstaller pillow
    python packaging/build_app.py

Output lands in dist/:
    Windows  Kiroku-App-Windows.zip              Kiroku\\Kiroku.exe, plus the tabs extension
    macOS    Kiroku-App-macOS-AppleSilicon.zip   Kiroku.app   (-Intel on an Intel Mac)
    Linux    Kiroku-App-Linux-x86_64.tar.gz      one executable named Kiroku

The release workflow runs this on each OS. PyInstaller can't cross-build, so
each archive has to be built on the system it is for.
"""

from __future__ import annotations

import platform
import plistlib
import shutil
import subprocess
import sys
import tarfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build" / "app"
DIST = ROOT / "dist"
NAME = "Kiroku"
BUNDLE_ID = "com.mal0ware.kiroku"

WINDOWS_README = """\
Kiroku
======

Double-click Kiroku.exe. A page opens in your browser at http://localhost:8765.
Paste YouTube links into it.

The first time, Windows may say "Windows protected your PC". Click "More info",
then "Run anyway". That appears because the app isn't code-signed.

Kiroku keeps running in the background after you close the tab. Open
http://localhost:8765 again to get back to it, and use the Quit button at the
top of the page to stop it.

For video downloads, install ffmpeg once:  winget install ffmpeg
Transcripts and audio work without it.

The "extension" folder is optional. It lets the "Grab my YouTube tabs" button
see the tabs you have open right now. To add it, open your browser's extensions
page, turn on Developer mode, click "Load unpacked" and pick that folder.

https://github.com/mal0ware/Kiroku
"""


def make_icon(path: Path) -> None:
    """assets/logo.svg drawn as a 1024px PNG (a red rounded square with a white
    play triangle). PyInstaller turns it into .ico or .icns."""
    from PIL import Image, ImageDraw

    size, scale = 1024, 4
    big = size * scale
    unit = big / 32  # the logo's viewBox is 32 units wide
    img = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    draw.rounded_rectangle([0, 0, big - 1, big - 1], radius=7 * unit, fill="#e5484d")
    draw.polygon([(12 * unit, 9.5 * unit), (12 * unit, 22.5 * unit), (23 * unit, 16 * unit)], fill="#ffffff")
    img.resize((size, size), Image.LANCZOS).save(path)


def run_pyinstaller(icon: Path) -> None:
    system = platform.system()
    cmd = [
        sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean",
        "--name", NAME,
        "--windowed",  # no terminal window on Windows, a .app bundle on macOS
        "--icon", str(icon),
        "--paths", str(ROOT / "web"),
        "--add-data", f"{ROOT / 'web' / 'index.html'}{';' if system == 'Windows' else ':'}.",
        "--distpath", str(BUILD / "dist"),
        "--workpath", str(BUILD / "work"),
        "--specpath", str(BUILD),
    ]
    if system == "Darwin":
        cmd += ["--osx-bundle-identifier", BUNDLE_ID]
    if system == "Linux":
        cmd += ["--onefile"]
    cmd.append(str(ROOT / "web" / "server.py"))
    subprocess.run(cmd, check=True)


def finish_macos(app: Path) -> None:
    """Kiroku has no window of its own, so keep it out of the Dock (otherwise
    the icon bounces and macOS reports the app as not responding). Editing the
    plist breaks the signature PyInstaller made, so sign again, ad hoc."""
    plist = app / "Contents" / "Info.plist"
    info = plistlib.loads(plist.read_bytes())
    info["LSUIElement"] = True
    plist.write_bytes(plistlib.dumps(info))
    subprocess.run(["codesign", "--force", "--deep", "--sign", "-", str(app)], check=True)


def package() -> Path:
    system = platform.system()
    built = BUILD / "dist"
    DIST.mkdir(exist_ok=True)

    if system == "Windows":
        folder = built / NAME
        shutil.copytree(ROOT / "extension", folder / "extension", dirs_exist_ok=True)
        (folder / "README.txt").write_text(WINDOWS_README, encoding="utf-8", newline="\r\n")
        out = DIST / "Kiroku-App-Windows.zip"
        with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for f in sorted(folder.rglob("*")):
                if f.is_file():
                    z.write(f, Path(NAME) / f.relative_to(folder))
        return out

    if system == "Darwin":
        app = built / f"{NAME}.app"
        finish_macos(app)
        arch = "AppleSilicon" if platform.machine() == "arm64" else "Intel"
        out = DIST / f"Kiroku-App-macOS-{arch}.zip"
        out.unlink(missing_ok=True)
        # ditto keeps the symlinks and signature inside the bundle; zipfile doesn't.
        subprocess.run(["ditto", "-c", "-k", "--keepParent", str(app), str(out)], check=True)
        return out

    out = DIST / f"Kiroku-App-Linux-{platform.machine()}.tar.gz"
    with tarfile.open(out, "w:gz") as t:
        t.add(built / NAME, arcname=NAME)
    return out


def main() -> int:
    shutil.rmtree(BUILD, ignore_errors=True)
    BUILD.mkdir(parents=True)
    icon = BUILD / "icon.png"
    make_icon(icon)
    run_pyinstaller(icon)
    out = package()
    print(f"built {out} ({out.stat().st_size / 1e6:.1f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
