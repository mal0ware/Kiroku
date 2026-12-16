<div align="center">

<img src="assets/logo.svg" width="80" alt="Kiroku logo">

# Kiroku

**Paste YouTube links. Get the transcripts, the videos, or both.**

[![CI](https://github.com/mal0ware/Kiroku/actions/workflows/ci.yml/badge.svg)](https://github.com/mal0ware/Kiroku/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/mal0ware/Kiroku)](https://github.com/mal0ware/Kiroku/releases/latest)
![Platforms](https://img.shields.io/badge/platforms-macOS%20%7C%20Linux%20%7C%20Windows-555)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

<img src="assets/screenshot.png" width="820" alt="The Kiroku web UI with three fetched videos">

</div>

Kiroku takes any text with YouTube links in it (a list, a chat log, your open browser tabs) and gives you back:

- the full transcript of each video, with timestamps and a metadata header, ready to paste into Claude or another LLM
- the video as an mp4, or just the audio
- one merged copy of every transcript, already on your clipboard

Kiroku (記録) is Japanese for a record. The project was called ytmerge until November 2026, and the old GitHub address still redirects here.

It runs on your own machine. Everything goes through [yt-dlp](https://github.com/yt-dlp/yt-dlp), which Kiroku downloads and keeps up to date for you.

There are two ways to use it: an app that opens a page in your browser (easiest, nothing to install first) and a command-line tool.

## Download

| Your computer | Download |
| --- | --- |
| Windows 10 or 11 | [Kiroku-App-Windows.zip](https://github.com/mal0ware/Kiroku/releases/latest/download/Kiroku-App-Windows.zip) |
| Mac with Apple Silicon (M1 or newer) | [Kiroku-App-macOS-AppleSilicon.zip](https://github.com/mal0ware/Kiroku/releases/latest/download/Kiroku-App-macOS-AppleSilicon.zip) |
| Mac with an Intel chip | [Kiroku-App-macOS-Intel.zip](https://github.com/mal0ware/Kiroku/releases/latest/download/Kiroku-App-macOS-Intel.zip) |
| Linux (x86_64) | [Kiroku-App-Linux-x86_64.tar.gz](https://github.com/mal0ware/Kiroku/releases/latest/download/Kiroku-App-Linux-x86_64.tar.gz) |

Unzip it and open Kiroku. A page opens in your browser at `http://localhost:8765`, and you paste links into it. You don't need Python, git or a terminal.

Kiroku isn't code-signed, so your computer will ask once whether you trust it:

- **Windows.** If you see "Windows protected your PC", click **More info**, then **Run anyway**.
- **macOS.** The first time you open it, macOS says it can't check the app. Open **System Settings → Privacy & Security**, scroll down, and click **Open Anyway** next to Kiroku. If you're comfortable in Terminal, `xattr -dr com.apple.quarantine Kiroku.app` does the same thing.
- **Linux.** Unpack it and run `./Kiroku` from a terminal.

Kiroku has no window of its own. It keeps running in the background after you close the tab, so `http://localhost:8765` brings the page back. The **Quit** button at the top of the page stops it.

Video downloads need ffmpeg, which you install once: `winget install ffmpeg` on Windows, `brew install ffmpeg` on a Mac, `sudo apt install ffmpeg` on Ubuntu or Debian. Transcripts and audio work without it.

## Web UI

The app above is the web UI with Python bundled in. If you already have `python3`, you can run the same thing from a clone:

```bash
git clone https://github.com/mal0ware/Kiroku.git
cd Kiroku
./kiroku-web          # opens http://localhost:8765
```

On Windows, run `python web\server.py` instead. The clone is the version to use if you want to change the code, or if you want Kiroku to start at login on a Mac (see below).

On the page you can:

- paste links into the box, and fetching starts right away
- click **Grab my YouTube tabs** to pull in every YouTube video open in Opera GX, Chrome, Brave, Edge or Vivaldi (this works on every system; on Windows, add the small tabs extension to get the tabs open right now instead of a slightly older list; setup is under *Web UI in depth* below)
- copy, download or save each transcript, video or audio on its own, or all of them at once
- keep your list between visits, sorted by the day you added things, with your own named dividers and drag-to-reorder
- turn on **Markers** to pin videos for later, flag ones you haven't watched, and mark ones you're done with

To have it start at login on a Mac, run `./kiroku-web install` from a clone (it starts at login; `./kiroku-web uninstall` removes it). The server only listens on `127.0.0.1`, so nothing else on your network can use it.

## Command line

### Install

Ready-made binaries for Linux, macOS (Apple Silicon) and Windows are on the [releases page](https://github.com/mal0ware/Kiroku/releases/latest). Download one, unpack it, and put `kiroku` somewhere on your PATH. Or build it yourself:

**macOS / Linux**

```bash
git clone https://github.com/mal0ware/Kiroku.git
cd Kiroku
./install.sh           # installs build deps, builds, copies kiroku to ~/.local/bin
```

**Windows** (needs [MSYS2](https://www.msys2.org/): `winget install MSYS2.MSYS2`)

```powershell
powershell -ExecutionPolicy Bypass -File .\install.ps1
```

### Use

```bash
kiroku                          # links from your clipboard
kiroku links.txt                # links from a file
kiroku "URL1" "URL2"            # links as arguments (quote them in zsh)
cat urls.txt | kiroku -         # links from stdin
```

Each video ends up in `downloaded/` as `<title>.mp4` and `<title>.txt`, and all the transcripts land on your clipboard.

| Option | What it does |
| --- | --- |
| `--no-video` | transcripts only, no downloads |
| `--audio` / `--mp3` | audio only (mp3 converts it) |
| `--out DIR` | output folder (default `downloaded`) |
| `--workers N` | parallel downloads (default 4) |
| `--proxy URL` / `--proxy-list FILE` | send requests through a proxy, or rotate through a list |
| `--no-cache` | ignore cached transcripts |
| `--update` | update yt-dlp now |
| `--format json` | print one JSON object per video on stdout instead of using the clipboard |

For scripts, `--format json` prints one JSON object per video to stdout (JSON Lines), with the id, title, channel, upload date, duration, caption language, whether the captions were auto-generated, timed segments, the plain text, and an error code for any video that failed:

```bash
kiroku --no-video --format json links.txt | jq -r 'select(.status == "ok") | .text'
```

The fields are described in [docs/json-output.md](docs/json-output.md).

Tip: bind `~/.local/bin/kiroku` to a keyboard shortcut (Shortcuts.app on macOS, your desktop's custom shortcuts on Linux). Copy some links, press the keys, and the transcripts are on your clipboard.

## What a transcript looks like

```
================================================================================
TITLE:    The video's title
CHANNEL:  Channel Name
DATE:     2026-08-05
DURATION: 12:34
URL:      https://www.youtube.com/watch?v=...
CHAPTERS: [0:00] Intro | [2:15] Setup | [6:45] Main demo

DESCRIPTION:
The video description...
================================================================================

[0:00] Intro text here.
[0:45] More content.
```

## If YouTube blocks you

Fetch a lot in a short time and YouTube may rate-limit your IP (HTTP 429). Kiroku tells you when that happens. You can wait it out, switch networks (a phone hotspot works), or use proxies:

```bash
./refresh-proxies.sh                                   # fetch a free public proxy list
kiroku --proxy-list ~/.cache/kiroku/proxies.txt links.txt
```

Free proxies are hit and miss. A paid rotating proxy is more reliable.

Transcripts are cached in `~/.cache/kiroku` for 7 days, so fetching the same video again costs nothing.

## Documentation

Click a topic to expand it.

<details>
<summary><b>Web UI in depth</b></summary>

<br>

The web UI is a small Python server (standard library only) plus one HTML page. It uses the same transcript format and the same `~/.cache/kiroku` cache as the CLI, so the two share cached transcripts and the yt-dlp binary.

**Starting it**

| Command | What it does |
| --- | --- |
| `./kiroku-web` | start the server and open the page; running it again while it's up just opens the tab |
| `./kiroku-web --no-open` | start the server without opening a browser tab |
| `./kiroku-web install` | macOS: register a LaunchAgent so it starts at login and restarts if it dies |
| `./kiroku-web uninstall` | macOS: remove the LaunchAgent |
| `KIROKU_PORT=9000 ./kiroku-web` | use a different port (default 8765) |

The downloaded app takes `--no-open` and `--port 9000` too. It's built by `packaging/build_app.py`, which bundles `web/server.py` and `web/index.html` with Python using PyInstaller. To build it yourself: `pip install pyinstaller pillow`, then `python packaging/build_app.py`.

With the LaunchAgent installed, bookmark `http://localhost:8765` or add it to the Dock from Safari (*File → Add to Dock*). The log is at `~/Library/Logs/kiroku-web.log`.

For an on-demand shortcut instead, add `alias kiroku-web="$HOME/path/to/Kiroku/kiroku-web"` to `~/.zshrc`. `Ctrl+C` stops it.

**Links that open the page pre-loaded**

- `http://localhost:8765/?q=<text with links>` fetches those links straight away. Handy for a bookmarklet or a Shortcut.
- `http://localhost:8765/?tabs` grabs every open YouTube tab. Bookmark it for a one-click grab.

**Grabbing browser tabs**

There are two ways Kiroku finds your open YouTube tabs. The page tries the first and falls back to the second.

1. **The Kiroku tabs extension** (in `extension/`). It asks the browser for the YouTube tabs open right now, so the list is always current. It works in any Chromium browser on any OS, and it's the way to go on Windows.
2. **The browser's session file.** Chromium browsers record the open tabs in `<profile>/Sessions/Session_*`, and Kiroku reads that file (no history, no closed tabs). Nothing needs installing. On macOS and Linux this gives the tabs open right now. On Windows, a running browser locks that file so nothing else can read it. Kiroku then reads the previous copy, which the browser writes every so often (anywhere from a minute to about an hour old), and the page tells you what time the list is from. Supported: Opera GX, Opera, Chrome, Brave, Edge and Vivaldi on macOS and Windows, and the same minus Opera GX on Linux.

**Installing the tabs extension**

1. Open your browser's extensions page: `opera://extensions` in Opera and Opera GX, `chrome://extensions` in Chrome, `edge://extensions` in Edge, `brave://extensions` in Brave.
2. Turn on **Developer mode**.
3. Click **Load unpacked** and pick the `extension` folder. It's inside the Windows download, next to `Kiroku.exe`, and at the top of a clone.
4. Reload the Kiroku page if it's open.

The extension can only see the addresses of YouTube tabs, and it only answers the Kiroku page at `http://localhost:8765`. It doesn't send anything anywhere else, and it skips private/incognito windows unless you allow it there. If you run the web UI on another port (`KIROKU_PORT`), change `8765` in `extension/manifest.json` to match and reload the extension.

**Downloads and storage**

- Videos and audio are prepared in `~/.cache/kiroku/media`, handed to your browser's Downloads folder, and deleted from the cache after 24 hours.
- Your list, markers, dividers and order are stored in the browser (localStorage), so they stay between visits but don't follow you to another browser.

**Organizing the list**

- Day lines (*Just now*, *Today*, *Yesterday*, a date, *Earlier*) show where each batch was added. They're labels, not real dividers: a line only shows while its videos sit together in date order, so dragging things out of order hides it. *Just now* marks only the latest batch and fades after 30 minutes.
- **+ Divider** adds a named divider. Drag videos and dividers by the ⠿ handle that appears on hover.
- **Markers** (off by default): 📌 Pin floats a video to the top of its group, ● New flags it as unwatched, ✓ Done dims it and sinks it to the bottom. Filter chips show one kind at a time, and the bulk buttons act on what's shown.

**Security**

The server only listens on `127.0.0.1` and rejects requests with a foreign `Host` or `Origin` header, so other machines and other websites can't drive it.

</details>

<details>
<summary><b>macOS setup for the web UI</b></summary>

<br>

1. python3 is already there if you have the Xcode Command Line Tools (`xcode-select --install`) or a python.org install.
2. ffmpeg is needed for video downloads, because YouTube serves video and audio as separate streams that ffmpeg joins. Transcripts and audio work without it.
   ```bash
   brew install ffmpeg deno   # deno is the JS runtime yt-dlp uses to see every format
   ```
   If brew complains about the Xcode license, run `sudo xcodebuild -license accept` first.
3. yt-dlp downloads itself into `~/.cache/kiroku/bin` on first run. If `yt-dlp` is already on your PATH (for example from `brew install yt-dlp` or `uv tool install yt-dlp`), that one is used instead.
4. While the web UI runs, it updates yt-dlp once a day: its own copy with `yt-dlp -U`, a uv install with `uv tool upgrade yt-dlp`. It waits until nothing is downloading. Other installs, such as brew, are left to you. If the yt-dlp in use is more than 60 days old, the page shows a note with the command to update it, because YouTube tends to refuse downloads from old versions (HTTP 403).

</details>

<details>
<summary><b>Building the CLI</b></summary>

<br>

**macOS and Linux:** `./install.sh` detects your OS, installs what's needed, builds with `make`, and copies `kiroku` to `~/.local/bin/`.

- macOS: Homebrew and the Xcode Command Line Tools; `nlohmann-json` from brew; libcurl from the SDK.
- Linux (apt, dnf or pacman): `build-essential`/`gcc-c++`, `libcurl-dev`, `nlohmann-json3-dev`, plus `xclip`, `wl-clipboard` and `libnotify` for clipboard and notifications.

Make sure `~/.local/bin` is on your PATH:

```bash
export PATH="$HOME/.local/bin:$PATH"   # in ~/.zshrc or ~/.bashrc
```

**Windows:** with MSYS2 installed, `install.ps1` installs the pacman packages, runs `make`, installs to `%LOCALAPPDATA%\kiroku\bin` (added to your user PATH), and copies the MSYS2 runtime DLLs next to the exe so it runs from any shell.

To build by hand instead:

1. Open the **MSYS2 UCRT64** shell.
2. Install the toolchain and libraries:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain \
                       mingw-w64-ucrt-x86_64-curl \
                       mingw-w64-ucrt-x86_64-nlohmann-json \
                       make pkgconf
   ```
3. Run `make` in the repo. You get `kiroku.exe`.

The exe needs the MSYS2 UCRT64 runtime DLLs (`libcurl-4.dll`, `libstdc++-6.dll` and others). Outside an MSYS2 shell, copy them next to it; `ldd kiroku.exe` lists them.

</details>

<details>
<summary><b>CLI behavior</b></summary>

<br>

**Input.** With no arguments, Kiroku reads links from the clipboard and falls back to `./links.txt`. You can also pass a file, URLs as arguments, or `-` for stdin. In zsh, always quote URLs: the `?` in `?v=` is a glob character and an unquoted URL gives `zsh: no matches found`.

**Links it understands.** `youtube.com/watch?v=`, `youtu.be/`, `youtube.com/shorts/` and `youtube.com/embed/`, anywhere in the text. Duplicates are dropped.

**Output.** For each video, `downloaded/<title>.mp4` (best mp4 + m4a) and `downloaded/<title>.txt`. Output order follows input order, whichever download finishes first. Videos download in parallel, 4 at a time by default. All transcripts are merged, separated by blank lines, and put on the clipboard.

**Platforms.** Clipboard and notifications are the only OS-specific parts; everything else is plain C++20.

| | Clipboard | Notification when done |
| --- | --- | --- |
| macOS | `pbcopy` / `pbpaste` | notification center |
| Linux | `wl-copy` on Wayland, else `xclip` or `xsel` | `notify-send` |
| Windows | Win32 clipboard API | none; status prints to the terminal |

**All options**

```
--no-video           transcripts + metadata only (no download)
--audio              audio-only download (best available format)
--mp3                audio-only download, converted to mp3
--out DIR            output directory (default: downloaded)
--workers N          parallel workers (default 4)
--proxy URL          single proxy for all requests
--proxy-list FILE    one proxy per line; round-robin with cooldown on 429
--no-cache           skip disk cache for this run
--update             force a yt-dlp self-update check now
--format FMT         text (default) or json: JSON Lines on stdout, one
                     object per video (see docs/json-output.md)
-h, --help           this message
```

</details>

<details>
<summary><b>Transcript format</b></summary>

<br>

```
================================================================================
TITLE:    The video's actual title
CHANNEL:  Channel Name
DATE:     2026-08-05
DURATION: 12:34
VIEWS:    45000        LIKES: 1200
URL:      https://www.youtube.com/watch?v=...
TAGS:     python, tutorial, coding
CHAPTERS: [0:00] Intro | [2:15] Setup | [6:45] Main demo

DESCRIPTION:
Full video description text here...
================================================================================

[0:00] Intro text here.
[0:45] More content.
[2:15] Setup section begins...
```

The clear delimiters help an LLM keep track of which video a point came from when you paste several at once.

</details>

<details>
<summary><b>Rate limits and proxies</b></summary>

<br>

YouTube rate-limits its captions endpoint per IP. From a home connection you can usually fetch dozens of transcripts without trouble, but many runs in a short window will get you an HTTP 429. Kiroku says so plainly:

```
  [1/1] InH25PzMqpk  FAIL: ip blocked (429)
all 1 failed  [1 ip blocked (429)]
  hint: YouTube has rate-limited this IP. Either:
    - switch network (phone hotspot, VPN, different wifi)
    - wait a few hours
    - re-run with --proxy URL or --proxy-list FILE
```

Your options:

1. **Wait.** Blocks clear within minutes to a few hours.
2. **Change your IP.** A phone hotspot for 30 seconds, a VPN, or another network.
3. **Use proxies.** Put one HTTP or SOCKS proxy URL per line in a file (lines starting with `#` are ignored) and pass `--proxy-list FILE`. Workers rotate through the list, and a proxy that hits a 429 rests for 10 minutes.

`./refresh-proxies.sh` writes about 100 fresh public proxies to `~/.cache/kiroku/proxies.txt`. Expect most of them to be dead or blocked; often only 5 to 30% reach YouTube, which is what the rotation is built for. Lists go stale within hours, so re-run it now and then. Public proxies are untrusted: HTTPS protects the content, and Kiroku sends no credentials, but they can see which URLs you request.

More reliable options: a rotating residential proxy such as Webshare (about $1/month, one URL that rotates IPs for you), or your VPN's SOCKS endpoint if it has one (Mullvad, ProtonVPN and others).

Browser cookies don't help here; the limit is on the IP whether you're signed in or not.

The `HTTPS_PROXY` and `ALL_PROXY` environment variables are picked up automatically. `--proxy` overrides them.

</details>

<details>
<summary><b>Cache</b></summary>

<br>

Transcripts are cached at `~/.cache/kiroku/<video_id>.txt` (or under `$XDG_CACHE_HOME`) for 7 days, so re-running on the same links is free. `--no-cache` skips the cache for one run, and `rm -rf ~/.cache/kiroku` clears it.

</details>

<details>
<summary><b>Keyboard shortcuts</b></summary>

<br>

**macOS (Shortcuts.app)**

1. Open Shortcuts.app and click **+**. Name it `kiroku`.
2. Add a **Run Shell Script** action. Set the shell to `/bin/zsh` and the script to `~/.local/bin/kiroku`.
3. Click the ⓘ icon, choose **Add Keyboard Shortcut**, and press your combo (for example `⌃⌥⌘Y`).
4. Optionally tick **Pin in Menu Bar**.

No code signing needed; Shortcuts runs the script as you.

**Linux**

- GNOME: Settings → Keyboard → View and Customize Shortcuts → Custom Shortcuts, with the command `~/.local/bin/kiroku`.
- KDE Plasma: System Settings → Shortcuts → Custom Shortcuts → New → Global Shortcut → Command/URL.
- i3, sway, Hyprland and others: add a `bindsym` or `bind` line for the binary.

**Windows**

- PowerToys Keyboard Manager with a small `.cmd` file that calls `kiroku.exe`, or
- AutoHotkey v2 with a hotkey that runs `Run "kiroku.exe"`.

</details>

## What's next

Planned work, and the ideas that were tested and dropped, are in [docs/ROADMAP.md](docs/ROADMAP.md).

## License

MIT. See [LICENSE](LICENSE).
