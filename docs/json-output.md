# JSON output

`kiroku --format json` prints one JSON object per video to stdout, one per line (JSON Lines). Lines come in the same order as the links in the input, and each ends with `\n`. Split the output on `\n` only. U+0085, U+2028 and U+2029 inside strings are written as `\u` escapes, so splitters that treat them as line breaks (Python's `str.splitlines()`, for one) still see one record per line. Progress and the summary still go to stderr, so stdout holds only the records.

```bash
kiroku --no-video --format json links.txt > videos.jsonl
kiroku --no-video --format json "https://youtu.be/AbCdEfGhIjK" | jq -r .text
```

Everything else works as in text mode: the `.txt` documents (and the media files, unless you pass `--no-video`) are still written to `--out`, and the cache is shared. Two things differ. Nothing goes on the clipboard, and stdout is always UTF-8 with `\n` line ends, Windows included.

The default `--format text` output is unchanged.

## Record for a video that worked

```json
{
  "schema_version": 1,
  "status": "ok",
  "id": "AbCdEfGhIjK",
  "url": "https://www.youtube.com/watch?v=AbCdEfGhIjK",
  "title": "Building a Tiny Compiler",
  "channel": "Made Up Channel",
  "upload_date": "2026-08-05",
  "duration": 754,
  "language": "en",
  "auto_generated": false,
  "has_transcript": true,
  "segments": [
    {"start": 0.0, "end": 1.5, "text": "Hello and welcome."},
    {"start": 1.5, "end": 4.5, "text": "Today we build a compiler."}
  ],
  "text": "Hello and welcome. Today we build a compiler.",
  "description": "A made-up video used as a test fixture.",
  "tags": ["compilers", "tutorial"],
  "chapters": [{"start": 0.0, "title": "Intro"}, {"start": 6.0, "title": "Lexer"}],
  "view_count": 45000,
  "like_count": 1200,
  "cached": false,
  "files": {"transcript": "C:\\Users\\you\\downloaded\\Building a Tiny Compiler.txt", "media": null},
  "warnings": []
}
```

(Each record is printed on a single line; it is spread out here to read.)

| Field | Type | Meaning |
| --- | --- | --- |
| `schema_version` | integer | Version of this format. Currently `1`. |
| `status` | `"ok"` | The video's metadata was fetched. It may still have no transcript. |
| `id` | string | The 11-character YouTube video id. |
| `url` | string | `https://www.youtube.com/watch?v=<id>` |
| `title` | string or null | |
| `channel` | string or null | The channel name, or the uploader when YouTube gives no channel. |
| `upload_date` | string or null | `YYYY-MM-DD`. |
| `duration` | integer or null | Length in seconds. |
| `language` | string or null | Language code of the caption track used, such as `en`, `en-US` or `en-orig`. Null when there is no transcript. Kiroku asks only for English tracks. |
| `auto_generated` | boolean or null | `true` for YouTube's speech-recognition captions, `false` for captions the uploader provided. Null when there is no transcript or yt-dlp's metadata doesn't say. |
| `has_transcript` | boolean | Whether any captions were found. |
| `segments` | array | The caption cues in order, each `{"start", "end", "text"}`. Times are seconds, rounded to milliseconds, or null if YouTube's value is not a finite number below 10^9 seconds. Empty when there is no transcript. |
| `text` | string | All segment texts joined with single spaces, without timestamps. `""` when there is no transcript. |
| `description` | string or null | |
| `tags` | array of strings | Empty when there are none. |
| `chapters` | array | `{"start", "title"}` for each chapter, start in seconds (null on the same terms as segment times). |
| `view_count`, `like_count` | integer or null | |
| `cached` | boolean | The record came from Kiroku's cache rather than a fresh fetch (see "Cache" below). |
| `files.transcript` | string or null | Absolute path of the `.txt` document written for this video. Null if writing it failed. |
| `files.media` | string or null | Absolute path of the downloaded video or audio. Null with `--no-video`, or when the download failed. |
| `warnings` | array of strings | Problems that didn't stop the transcript, such as `"video download failed: network error"` or `"doc write failed: <path>"`. |

Missing metadata is always `null` (or an empty array for `tags`, `chapters` and `segments`). Kiroku never fills a gap with an empty string or a zero.

On segment times: `end` is the cue's start plus its duration as YouTube gives it. When a cue has no duration, `end` is the next cue's start, or its own start for the last cue. Automatic captions overlap, because YouTube shows them in a rolling window, so a segment's `end` can be later than the next segment's `start`. Repeated cues from that rolling window are merged into one segment, as in the text transcript.

## Record for a video that failed

```json
{"schema_version": 1, "status": "error", "id": "Fail_000001", "url": "https://www.youtube.com/watch?v=Fail_000001", "error": {"code": "unavailable", "message": "video unavailable"}}
```

An error record has only these fields. `error.message` is the same short text the stderr log shows. `error.code` is one of:

| Code | Meaning |
| --- | --- |
| `ip_blocked` | YouTube answered HTTP 429 (see "Rate limits and proxies" in the README). |
| `unavailable` | Private, deleted, members-only, region-blocked, or not a valid video. |
| `network` | Any other yt-dlp failure. |
| `timeout` | yt-dlp ran longer than the time limit. |
| `ytdlp_missing` | yt-dlp couldn't be found or downloaded. Every video in the run gets this record. |
| `parse_failed` | yt-dlp's metadata file couldn't be read. |

## Exit status

`0` when at least one video worked. `1` when none did: stdout then holds only error records, or nothing at all when no links were found. When yt-dlp is missing, every requested video gets a `ytdlp_missing` record and the exit status is `1`. `2` for an unknown `--format` value, with nothing on stdout.

## Cache

Kiroku caches each video for 7 days in its cache folder (`%LOCALAPPDATA%\kiroku\cache` on Windows, `~/.cache/kiroku` or `$XDG_CACHE_HOME/kiroku` elsewhere). Each video has two files there: `<id>.txt`, the text document, and `<id>.json`, the same fields as an `ok` record minus `status`, `cached`, `files` and `warnings`. Both modes write both files; the `.json` is written to `<id>.json.part` first and then renamed, so a reader never sees half a file.

A JSON run uses a cached video only when both files are there and the `.json` has the current `schema_version`, the right `id`, and `segments` and `text` of the right types. Otherwise it fetches the video again and rewrites both files. That covers caches from Kiroku versions before JSON output, which have only the `.txt`. Text mode reads only the `.txt`. `--no-cache` skips the cache in both modes.

## Versions

`schema_version` goes up when a field is removed or renamed, or when its type or meaning changes. New fields can appear without a version change, so ignore fields you don't know.

## Reading it

Python:

```python
import json, subprocess

out = subprocess.run(
    ["kiroku", "--no-video", "--format", "json", "links.txt"],
    capture_output=True, text=True, encoding="utf-8",
).stdout
for rec in map(json.loads, out.split("\n")[:-1]):  # the output ends with "\n"
    if rec["status"] == "ok":
        print(rec["id"], rec["channel"], len(rec["segments"]))
    else:
        print(rec["id"], "failed:", rec["error"]["code"])
```

jq, the plain text of every video that worked:

```bash
kiroku --no-video --format json links.txt | jq -r 'select(.status == "ok") | .text'
```
