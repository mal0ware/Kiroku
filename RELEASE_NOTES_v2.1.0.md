# Kiroku v2.1.0

Kiroku now comes as an app you download and open. You don't need Python, git or a terminal to use the web UI.

## New

**A desktop app for Windows, macOS and Linux.** It is the web UI with Python bundled in. Open it and a page appears in your browser at `http://localhost:8765`, where you paste links.

| Your computer | Download |
| --- | --- |
| Windows 10 or 11 | `Kiroku-App-Windows.zip` |
| Mac with Apple Silicon (M1 or newer) | `Kiroku-App-macOS-AppleSilicon.zip` |
| Mac with an Intel chip | `Kiroku-App-macOS-Intel.zip` |
| Linux (x86_64) | `Kiroku-App-Linux-x86_64.tar.gz` |

Kiroku isn't code-signed, so your computer asks once whether you trust it:

- On Windows, if you see "Windows protected your PC", click **More info**, then **Run anyway**.
- On macOS, open **System Settings → Privacy & Security**, scroll down, and click **Open Anyway** next to Kiroku. In Terminal, `xattr -dr com.apple.quarantine Kiroku.app` does the same thing.
- On Linux, unpack it and run `./Kiroku` from a terminal.

**A Quit button.** The app has no window of its own and keeps running after you close the tab, so `http://localhost:8765` brings the page back. The **Quit** button at the top of the page stops it.

**ffmpeg instructions for your system.** When ffmpeg is missing, the page shows the install command for the system you're on: `winget install ffmpeg`, `brew install ffmpeg` or `sudo apt install ffmpeg`. Video downloads need ffmpeg. Transcripts and audio work without it.

The Windows download includes the `extension` folder, next to `Kiroku.exe`, for grabbing the tabs you have open right now.

## Unchanged

The command-line tool is the same as in v2.0.1. Its files are attached as before: `kiroku-linux-x86_64.tar.gz`, `kiroku-macos-arm64.tar.gz` and `kiroku-windows-x86_64.zip`.

Running the web UI from a clone with `./kiroku-web` (on Windows, `python web\server.py`) still works, and it is the version to use if you want to change the code or have Kiroku start at login on a Mac.

## Known limits

- The app has been started and tested automatically on all three systems, but the Mac and Linux builds have not yet been tried by hand.
- The first start downloads yt-dlp, so it needs an internet connection and takes a little longer.
- YouTube rate-limits caption requests per IP. Heavy use from one address gets HTTP 429; Kiroku says so and lists what you can do.
- Playlist links aren't expanded. Paste the video links themselves.

## License

MIT.
