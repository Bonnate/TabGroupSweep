# English screen recordings

These recordings show the retired 2.0 menu-automation app. They are historical footage and do not demonstrate the 2.1 offline batch engine or backup/restore workflow. Do not use them as a current product demo.

Two silent 1080p / 30 fps walkthroughs were recorded on Windows on 2026-12-14:

- `01-before-manual-cleanup-en.mp4`: six real, individual Chrome deletions.
- `02-after-batch-cleanup-en-v2.mp4`: refresh, white/black themes, Done filter, select all, review, confirm, and verified results.

Both start with the same eight closed saved groups. Six names begin with ✅ and two keeper groups are named 📌 Personal and 📚 Reading list. The browser profile has no connected account. Only these sample groups are deleted. No personal browser profile is recorded.

The recordings have burned-in English captions and matching SRT files. They are edited for pacing. The automatic processing section is explicitly marked **3x**; the clips are not a performance benchmark. Displayed menu actions and deletion results come from the real app and Chrome, not a mocked interface.

The revised batch clip switches to the full desktop before the deletion confirmation and keeps that view throughout Chrome's native menu automation. The app moves behind Chrome during processing; a fixed crop of the app's old position would show a blank page and clip the menus. The entire last deletion through the verified result is retained. The superseded batch clip is moved to the local trash after checking the replacement.

## Local files

Media is kept under `media/2026-12-14/`, which is ignored by Git. The recording profile, timing notes and intermediate encodes also stay local. `.keep` marks the media directory for local retention. The videos have not been published to GitHub or a social service.

## Repeating the shoot

1. Run `node tools/demo/server.mjs` to serve the account-free backdrop on `127.0.0.1:18463`.
2. Create a signed-out profile using Chrome's profile picker. Set Chrome and the app to English, show the bookmarks bar, and maximize Chrome. Do not use a personal profile for deletion demonstrations.
3. Create the eight named sample groups using Chrome's own UI. Close them while leaving them saved. Keep the ungrouped backdrop tab open.
4. Record manual deletion of all six completed groups. Restore the same sample group names through Chrome's UI before recording the app.
5. Record the app from Refresh through the final remaining group list. The recorded app window was at `(1099,171)` with size `562×682` on a `1920×1080` desktop. Capture excludes the bottom taskbar.
6. Stop recording before restoring the usual profile and language. Close the demo window and local server.

Use a recorder with a controllable stdin or a fixed duration. Capture at `1920×1032` into Matroska with H.264, without system audio. The local `work/recording-marks.json` contains action timestamps for the existing footage; times begin about ten seconds after capture starts. Repeating the shoot requires new timing notes and updating the selected processing/end ranges in the editor.

With the matching source recordings and timing notes in place:

```powershell
python tools/demo/edit-video.py before
python tools/demo/edit-video.py after
```

The editor requires Python, FFmpeg/ffprobe, and the existing Windows Segoe UI / Arial fonts. It trims pauses, changes playback speed where stated, frames the screen capture and adds editorial text. It does not control Chrome or modify profile data.
