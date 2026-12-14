"""Edit real, local screen recordings into two silent English walkthroughs.

Only trims, playback speed, framing and editorial text are changed. No UI
state or deletion result is synthesized. Requires ffmpeg on PATH.
"""
import argparse
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MEDIA = ROOT / "media" / "2026-12-14"
RENDER = ROOT / "work" / "video-render"
FONT = "C\\:/Windows/Fonts/segoeui.ttf"
BOLD = "C\\:/Windows/Fonts/segoeuib.ttf"
FEATURE = "C\\:/Windows/Fonts/arialbd.ttf"


def run(args):
    subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-nostdin", *args],
                   cwd=ROOT, check=True)


def label(text, filename, size, x, y, color="white", bold=False, font=None):
    path = RENDER / filename
    path.write_text(text, encoding="utf-8")
    rel = path.relative_to(ROOT).as_posix()
    return (f"drawtext=fontfile='{font or (BOLD if bold else FONT)}':textfile='{rel}':"
            f"fontsize={size}:fontcolor={color}:x={x}:y={y}:line_spacing=12")


def build(which):
    marks = json.loads((ROOT / "work" / "recording-marks.json").read_text())
    baseline = marks[which][0]["time"]
    stamp = {m["name"]: (m["time"] - baseline) / 1000 + 10 for m in marks[which]}
    segments = []
    if which == "before":
        source = MEDIA / "before-source.mkv"
        heading = "BEFORE  /  THE MANUAL WAY"
        segments.append((1, 4, 1, "wide", "Saved Chrome groups add up. Even completed sessions stay here."))
        # Show the first deletion slowly, then the same real actions for all
        # five remaining completed groups. Short cuts remove operator pauses.
        for i, name in enumerate(["design", "copy", "api", "release", "bugs", "ui"]):
            menu = 10 if i == 0 else stamp[f"manual menu {name}"]
            delete = stamp[f"manual delete {name}"]
            confirm = stamp[f"manual confirm {name}"]
            if i == 0:
                captions = ["Right-click a saved group.", "Choose Delete group.", "Confirm the deletion."]
                lengths = [3.0, 3.0, 2.0]
            else:
                captions = [f"Group {i+1} of 6. Open the menu again.", "Delete. Confirm. Repeat.", "One more completed group removed."]
                lengths = [1.15, 1.15, 1.15]
            for t, duration, caption in zip([menu, delete, confirm], lengths, captions):
                segments.append((t-0.25, duration, 1, "wide", caption))
        segments.append((stamp["manual finished"]+0.6, 3.2, 1, "wide", "Six completed groups removed. Two groups kept. One deletion at a time."))
        output = MEDIA / "01-before-manual-cleanup-en.mp4"
    else:
        source = MEDIA / "after-raw.mkv"
        heading = "AFTER  /  TAB GROUP SWEEP"
        segments = [
            (1, 3, 1, "wide", "The same eight saved groups. A simpler way to clean up."),
            (9.7, 3.4, 1, "wide", "Refresh to read the closed groups saved in Chrome."),
            (stamp["light mode"]-0.25, 2.8, 1, "app", "A clean white theme..."),
            (stamp["dark mode"]-0.25, 2.5, 1, "app", "...or a focused black theme."),
            (stamp["done filter"]-0.25, 3.2, 1, "app", "Filter by Done to match the checkmarks in your group names."),
            (stamp["select all six"]-0.25, 3.2, 1, "app", "Select all six matches. Personal and Reading list stay excluded."),
            # Change to the full desktop BEFORE confirmation. Chrome takes
            # the foreground during deletion, so an app-position crop would
            # otherwise show a blank page and clipped native Chrome menus.
            (stamp["delete request"]-0.25, 3.5, 1, "wide", "Review the selected names before you delete."),
            (stamp["batch confirm"]-0.3, 1.5, 1, "wide", "Confirm once. The app will handle Chrome's menus."),
            (stamp["batch confirm"]+1.2, 85-(stamp["batch confirm"]+1.2), 3, "wide", "Hands off: the app handles Chrome's menus. Playback: 3x."),
            (85, 3, 1, "app", "Verified: all six selected groups have been deleted."),
            (stamp["show keepers"]-0.25, 5, 1, "app", "Two groups kept. Your next workspace is ready."),
        ]
        output = MEDIA / "02-after-batch-cleanup-en-v2.mp4"

    RENDER.mkdir(parents=True, exist_ok=True)
    parts = []
    subtitles = []
    elapsed = 0
    for i, (start, duration, speed, mode, caption) in enumerate(segments):
        part = RENDER / f"{which}-{i:02d}.mp4"
        filters = [f"setpts=(PTS-STARTPTS)/{speed}", "fps=30"]
        if mode == "app":
            filters += ["crop=680:730:1040:140", "scale=800:858:flags=lanczos",
                        "pad=1920:1080:1056:110:color=0x0c0c0c"]
            filters += [label(word, f"{which}-feature-{i}-{j}.txt", 74, 90, 300+j*110, font=FEATURE)
                        for j, word in enumerate(["Filter.", "Select.", "Sweep."])]
            filters += [label("Keep the groups that matter.", f"{which}-sub-{i}.txt", 26, 94, 660, "0xaaaaaa")]
        else:
            # Crop the capture border and unused page bottom, keeping the
            # actual group bar, native menus, confirmation and whole app.
            filters += ["crop=1912:900:4:4", "pad=1920:1080:4:96:color=0x0c0c0c"]
        filters += [
            label(heading, f"{which}-heading-{i}.txt", 25, 54, 32, bold=True),
            label("BONNATE", f"{which}-brand-{i}.txt", 20, 1730, 35, "0xbfbfbf"),
            label(caption, f"{which}-caption-{i}.txt", 27, "(w-tw)/2", 1008),
            label("REAL WINDOWS RECORDING  /  SAMPLE GROUPS  /  EDITED FOR PACING", f"{which}-note-{i}.txt", 13, "(w-tw)/2", 1054, "0x777777"),
        ]
        run(["-ss", str(max(0, start)), "-t", str(duration), "-i", str(source),
             "-vf", ",".join(filters), "-an", "-c:v", "libx264", "-preset", "fast",
             "-crf", "19", "-pix_fmt", "yuv420p", "-movflags", "+faststart", "-y", str(part)])
        parts.append(part)
        actual_duration = float(subprocess.check_output(["ffprobe", "-v", "error", "-show_entries",
                              "format=duration", "-of", "default=nw=1:nk=1", str(part)], text=True))
        subtitles.append((elapsed, elapsed + actual_duration, caption))
        elapsed += actual_duration
        print(f"{which}: {i+1}/{len(segments)}", flush=True)
    concat = RENDER / f"{which}-concat.txt"
    concat.write_text("\n".join(f"file '{p.as_posix()}'" for p in parts), encoding="utf-8")
    run(["-f", "concat", "-safe", "0", "-i", str(concat), "-c", "copy", "-movflags", "+faststart", "-y", str(output)])

    def clock(t):
        ms = round(t * 1000)
        return f"{ms//3600000:02}:{ms//60000%60:02}:{ms//1000%60:02},{ms%1000:03}"
    output.with_suffix(".srt").write_text("\n\n".join(
        f"{i}\n{clock(a)} --> {clock(b)}\n{text}" for i, (a,b,text) in enumerate(subtitles,1)), encoding="utf-8")
    print(f"Exported {output.name}: {elapsed:.2f}s", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("which", choices=["before", "after"])
    build(parser.parse_args().which)
