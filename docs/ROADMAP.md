# Roadmap

What Kiroku does today is in the [README](../README.md). This page lists what isn't built yet, roughly in the order it would get done, and the ideas that were tested and dropped.

Sizes are rough effort for one person: S is a few days, M is a week or two, L is longer.

## Next

### One-line installs (S each)

Installing the CLI still means downloading a release binary or building from source. The release workflow already builds all three platforms on every tag, so the packages can point at those files.

- Homebrew tap: `brew install mal0ware/tap/kiroku`
- winget manifest for Windows
- AUR package for Arch

### A Windows launcher for the web UI (S)

`kiroku-web` is a bash script, so Windows users start the server with `python web\server.py` and have no way to run it at login. A `kiroku-web.ps1` with the same `install` and `uninstall` commands (a Scheduled Task in place of the macOS LaunchAgent) would close that gap.

### Playlist and channel links (M)

Kiroku only picks out single-video links, and it calls yt-dlp with `--no-playlist`. Pasting a playlist link should expand to its videos first, in both the CLI and the web UI. Watch Later is a private list, so it would need the browser's cookies and comes after public playlists.

### JSON output from the CLI (S)

`--format json` would print one record per video (id, title, URL, transcript, error) so scripts can use the results without parsing the text format. A matching option to print the merged transcripts to stdout, for use in pipes, belongs with it.

## Later

### Local transcription with Whisper (L)

Captions come from a YouTube endpoint that is rate-limited per IP, and some videos have no captions at all. A fallback would download the audio, which is served from a different endpoint, and transcribe it on the user's machine with `whisper.cpp`.

The catch is speed against accuracy. Estimates on Apple Silicon:

| Model | Size | Speed | A 5-hour video takes |
| --- | --- | --- | --- |
| `base.en` | 150 MB | 15 to 25x realtime | 12 to 20 minutes |
| `small.en` | 500 MB | 8 to 12x realtime | 25 to 40 minutes |
| `large-v3` | 3 GB | 1 to 2x realtime | 2.5 to 5 hours |

The small models are fast but not accurate enough for long videos, and the accurate model is too slow for them. So this only makes sense as an opt-in fallback for short and medium videos, off by default, used when captions are missing or the IP is blocked.

### Working with LLMs (M, after JSON output)

- Split a large batch at a token limit, on video boundaries, so it fits a model's context window.
- Wrap the output in a prompt read from a file.
- Run as an MCP server so an agent can ask for transcripts directly.

### Build and test upkeep

- Run the web UI tests on macOS and Windows in CI. They run on Linux only today.
- Add `clang-format` and `clang-tidy` checks.
- Add an ASan/UBSan job for the C++ tests.

## Tried and dropped

**Browser cookies to get past rate limits.** Tested with a signed-in YouTube session. yt-dlp accepted the cookies, and the captions request still came back HTTP 429. The limit is on the IP address whether or not you are signed in.

**Waiting and retrying after a 429.** YouTube sends no `Retry-After` header and blocks last from minutes to hours, so a retry on the same IP mostly just fails again. With a proxy list, Kiroku switches proxy. Without one, it stops after the first 429 and tells you.
