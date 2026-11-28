# Kiroku v2.0.1

This release replaces v2.0.0, whose macOS binary would not start on a Mac without Homebrew's curl installed. The macOS binary now uses the libcurl that ships with macOS. Nothing else changed.

The project has a new name, a web UI, and a new engine. It was called ytmerge until November 2026; the old GitHub address redirects here.

## New

**A web UI.** Run `./kiroku-web` from a clone and a page opens at `http://localhost:8765`. Paste links and it fetches them. From the page you can:

- copy or save each transcript, and download each video or its audio
- grab every YouTube tab open in Opera GX, Opera, Chrome, Brave, Edge or Vivaldi
- keep your list between visits, grouped by the day you added things, with named dividers and drag to reorder
- pin videos, flag the ones you haven't watched, and mark the ones you're done with

The server listens on `127.0.0.1` only and rejects requests from other sites. A small browser extension in `extension/` gives live tab grabbing on Windows, where the browser locks its session file.

**Videos as well as transcripts.** The CLI now saves `<title>.mp4` and `<title>.txt` for every link. `--no-video` keeps it to transcripts, and `--audio` or `--mp3` downloads audio only.

**Transcripts with context.** Each transcript starts with the title, channel, date, duration, views, tags, chapters and description, and the text is timestamped.

**yt-dlp does the fetching.** Kiroku downloads yt-dlp on first run and updates it daily. The web UI warns you when the copy in use is more than 60 days old.

**More ways to pass links.** `kiroku links.txt` reads any text file, alongside arguments, stdin and the clipboard. `--out DIR` sets the output folder.

## Changed since v1.0.0

- The command is `kiroku`, not `ytmerge`.
- Running it with no options now downloads the videos too. Use `--no-video` for the old transcripts-only behavior.
- The cache moved from `~/.cache/ytmerge` to `~/.cache/kiroku`. Old cached transcripts aren't carried over, so you can delete the old folder.
- A list saved in the web UI under the old name is carried over automatically.

## Install

The files attached to this release are the command-line tool:

- `kiroku-linux-x86_64.tar.gz` needs libcurl, which most distributions already have.
- `kiroku-macos-arm64.tar.gz` is for Apple Silicon. If macOS refuses to run it, clear the download flag with `xattr -d com.apple.quarantine kiroku`.
- `kiroku-windows-x86_64.zip` holds `kiroku.exe` and the DLLs it needs. Unzip it anywhere and run it.

Video downloads need ffmpeg for full quality. Without it, Kiroku falls back to a single-file format.

The web UI isn't in those files. Clone the repository, or download the source archive below, and run `./kiroku-web` (on Windows, `python web\server.py`). It needs only `python3`.

To build the CLI yourself, run `./install.sh` on macOS or Linux, or `install.ps1` on Windows. The README has the details.

## Known limits

- YouTube rate-limits caption requests per IP. Heavy use from one address gets HTTP 429; Kiroku says so and lists what you can do.
- Playlist links aren't expanded. Paste the video links themselves.
- `./kiroku-web install` (start at login) is macOS only.
- No desktop notification on Windows; status prints to the terminal.

## License

MIT.
