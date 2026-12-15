"""Build the optional desktop listening guide for a Dub Pocket release."""
import argparse
import base64
import html
import re
from pathlib import Path

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("output", type=Path)
parser.add_argument("--comparison", type=Path)
parser.add_argument("--song", type=Path)
parser.add_argument("--filter-demo", type=Path)
parser.add_argument("--video", type=Path)
parser.add_argument("--video-title", default="Live performance")
args = parser.parse_args()

def embedded(file, mime):
    return "data:" + mime + ";base64," + base64.b64encode(file.read_bytes()).decode("ascii")

def markup(text):
    result = html.escape(text)
    result = re.sub(r"\*\*(.+?)\*\*", r"<strong>\1</strong>", result)
    result = re.sub(r"`([^`]+)`", r"<code>\1</code>", result)
    result = re.sub(r"\[([^\]]+)\]\((https://[^)]+)\)", r'<a href="\2">\1</a>', result)
    return result

version = re.search(r'DUB_POCKET_VERSION "([^"]+)"', (root / "version.h").read_text())[1]
parts = [f"""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Dub Pocket {version} • Studio guide</title>
<style>
:root{{color-scheme:dark}}body{{margin:0;background:#15131b;color:#eee5e8;font:17px/1.62 system-ui,sans-serif}}
main{{max-width:52rem;margin:auto;padding:clamp(1rem,4vw,3.5rem)}}h1,h2{{line-height:1.15;color:#ffe1b9}}
h1{{font-size:clamp(2.4rem,8vw,4.7rem);letter-spacing:-.055em;margin:.25em 0}}
h2{{margin:2rem 0 .5rem}}picture,img{{max-width:100%;height:auto;image-rendering:pixelated}}figure{{margin:1rem 0}}
figcaption,small{{color:#d8baca}}a{{color:#ffcc8e}}code{{font-size:.88em;overflow-wrap:anywhere}}audio{{width:100%;margin:.4em 0 .8em}}
details{{border-bottom:1px solid #534356;padding:.6rem 0}}summary{{font-size:1.12rem;font-weight:700;cursor:pointer;color:#f9d9ad}}
</style><main><small>NEW NINTENDO 3DS / XL</small><h1>Dub Pocket</h1><p>Studio guide · {version}</p>
<h2>Make your first loop</h2>
<p>On a fresh installation, follow the white outline. Already have songs? Tap <strong>Record → Guide</strong>, then press <strong>A</strong> for a new practice song. Press <strong>B</strong> to leave the lesson.</p>"""]
manual = (root / "PLAY.md").read_text(encoding="utf8")
for title in ("Install", "Pick a mood", "Start playing in two taps", "First loop from start to finish"):
    body = manual.split("## " + title + "\n", 1)[1].split("\n## ", 1)[0]
    parts.append("<details><summary>" + title + "</summary>")
    parts.extend("<p>" + markup(line) + "</p>" for line in body.splitlines() if line.strip())
    parts.append("</details>")
parts.append(f"""<figure><img src="{embedded(root/'docs'/'harmony.png','image/png')}" alt="Pick a mood or lock a bar"> <img src="{embedded(root/'docs'/'chord-steps.png','image/png')}" alt="Place a chord on a step"></figure>""")
parts.append("<h2>Follow the two screens</h2><p>Open any step to see both screens. The last seven steps are optional.</p>")
steps = re.findall(r'\{"([^"]+)","([^"]+)","([^"]+)"', (root/"guide.h").read_text())[1:]
for number, (title, action, why) in enumerate(steps, 1):
    shot = embedded(root/"docs"/"first-loop"/f"step-{number+1:02}.png", "image/png")
    label = str(number) if number <= 14 else f"Bonus {number-14}"
    parts.append(f'<details><summary>{label} · {html.escape(title)}</summary><p><strong>{html.escape(action)}</strong></p><p>{html.escape(why)}</p><img loading="lazy" src="{shot}" alt="{html.escape(action)}"></details>')
parts.append(f"""<h2>Take a loop live</h2>
<p>Tap Grid → Live. Store A, mute the kick, then Store B. Start a take and tap Recall A. Try Fill, Answer, then Break. Each lasts one bar. Tap Save take to keep the performance.</p>
<figure><img src="{embedded(root/'docs'/'live13.png','image/png')}" alt="Live controls"> <img src="{embedded(root/'docs'/'mix13.png','image/png')}" alt="EQ and compression"></figure>
<h2>Play the included project</h2>
<p>Grid → New → Open saved songs → Song packs → D minor 126 → Import a copy. Tap Grid → Track and press Play beside the time. Go to Grid → Live for one-bar fills and jumps. Press Select to start or finish a take. Track → Stems exports five aligned WAV files.</p>
<p>Kit → Synth → Presets lets you try 12 bass sounds and 12 chord sounds. Tap Edit tone to shape one.</p>
<h2>Build a track</h2>
<p>Tap Grid → Track → Club → 4 min → Build new copy. Tap a numbered part to jump on the next bar. Stop the track to edit that part. Use Track WAV for sound or MIDI for notes. Try Kit → Synth → Chords → Saw and drag Attack to hear the notes fade in.</p>
<figure><img src="{embedded(root/'docs'/'track15.png','image/png')}" alt="Track timeline"> <img src="{embedded(root/'docs'/'tones15.png','image/png')}" alt="Synth controls"></figure>""")
for file, name in ((args.comparison, "Four drum pairs with and without bass and keys"), (args.filter_demo, "Cutoff and resonance comparison"), (args.song, "Night Ferry Live")):
    if file:
        parts.append(f'<figure><figcaption>{name}</figcaption><audio controls preload="none" src="{embedded(file,"audio/wav")}"></audio></figure>')
if args.video:
    poster = embedded(root / "docs" / "live13.png", "image/png")
    movie = embedded(args.video, "video/mp4")
    parts.append(f'<figure><figcaption>{html.escape(args.video_title)}</figcaption><video style="max-width:100%;height:auto" controls preload="none" playsinline poster="{poster}" src="{movie}"></video></figure>')
section = False
for line in manual[manual.index("## Install"):].splitlines():
    line = line.strip()
    if line.startswith("## "):
        if section:
            parts.append("</details>")
        parts.append("<details><summary>" + markup(line[3:]) + "</summary>")
        section = True
    elif section and line:
        parts.append("<p>" + markup(line) + "</p>")
if section:
    parts.append("</details>")
parts.append("</main></html>")
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text("\n".join(parts),encoding="utf8")
