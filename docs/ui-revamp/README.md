# UI revamp (branch `ui-revamp`)

Direction A, "Console", chosen over direction B, "Gallery" (`mockup-b-gallery.png`, a static mockup).

| Before | After |
|---|---|
| ![before](before-dark-list.png) | ![after](after-dark-list.png) |
| ![before light](before-light-list.png) | ![after light](after-light-list.png) |

Narrow window: `after-dark-narrow.png`. Empty state: `after-dark-empty.png`.

## What changed
- Two panes on wide screens: a compact list on the left, and the selected video with its transcript on the right. Narrow windows fall back to one column with an inline transcript.
- Per-video actions are line icons that appear on hover or selection, instead of 9 to 11 text buttons on every card. Labelled versions are in the detail pane.
- A search box filters by title or channel. Keys: Up and Down (or j and k) to move, C to copy the transcript, / to search.
- A progress meter next to the ready count. Status shows only when a video still needs attention (queued, fetching, failed, no captions).
- No emoji or symbol glyphs anywhere: SVG line icons, a CSS drag handle, and plain-text marker labels. The shortcut hint says Ctrl on Windows and Cmd on a Mac.
- Theme: dark first, with a teal accent and gold pins, monospace for metadata, and a matching light theme.
- Everything else is unchanged: paste-to-fetch, tab grab (extension and session file), markers and filters, named dividers, day lines, drag to reorder, per-video and bulk downloads with progress, the yt-dlp warning, Quit in the packaged app, `?q=` and `?tabs`. Saved lists carry over, since localStorage keys are the same.

## Try it without touching the running copy
```powershell
cd "$HOME\Github Stuff\Kiroku-ui-revamp\web"
$env:PYTHONUTF8 = "1"; python server.py --port 8799
```
Then open http://localhost:8799. Its list is separate from the one on port 8765, because browsers keep storage per port.
