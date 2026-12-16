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
parser.add_argument("--session", type=Path, help="Folder with three MP4 clips and two MP3 tracks")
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
manual = (root / "PLAY.md").read_text(encoding="utf8")
parts = [f"""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Dub Pocket {version} · Studio guide</title>
<style>
:root{{color-scheme:dark;--ink:#edeee9;--paper:#0c1716;--mint:#93dfbf;--orange:#ffb578}}
*{{box-sizing:border-box}}
body{{margin:0;background:var(--paper);color:var(--ink);font:16px/1.52 system-ui,sans-serif}}
main{{max-width:66rem;margin:auto;padding:clamp(1rem,4vw,3rem)}}
header{{border-bottom:1px solid #39554a;padding-bottom:12px;display:flex;align-items:baseline;justify-content:space-between;gap:1em}}
header,small,nav,summary,input,button{{font:700 .93rem/1.45 ui-monospace,Consolas,monospace}}
header,small,a{{color:var(--mint)}} a{{text-underline-offset:.23em}}
h1,h2{{line-height:1.13;letter-spacing:-.035em}}h1{{font-size:clamp(2rem,5.6vw,3.7rem);margin:.3em 0}}
h2{{font-size:1.65rem;margin:1.6em 0 .5em}}code{{overflow-wrap:anywhere}}
section{{display:grid;grid-template-columns:1fr minmax(220px,42%);gap:1.4rem;align-items:center;padding:2rem 0}}
video,img{{display:block;max-width:100%;margin:auto;image-rendering:pixelated}}
video{{width:100%;height:auto;background:#020608}}
nav{{display:flex;gap:1.2rem;flex-wrap:wrap}}
audio{{width:100%;height:40px}}figure{{margin:1.25em 0}}figcaption{{margin-bottom:.5rem;font-weight:bold}}
.songs{{display:grid;gap:1.4rem;grid-template-columns:repeat(2,1fr)}}
button,input{{border:1px solid #51665c;background:#152723;color:var(--ink);border-radius:3px;padding:10px 14px}}button{{cursor:pointer;margin:.35em .15em .25em 0}}
button[aria-pressed=true]{{background:var(--mint);color:#091510}}input{{width:100%;margin:.5rem 0}}:focus-visible{{outline:3px solid var(--orange)}}
details{{border-bottom:1px solid #39554a;padding:.9rem 0}}summary{{cursor:pointer;font-size:1.06rem;color:var(--mint)}}
details[open] summary{{color:var(--orange)}}table{{border-collapse:collapse;width:100%}}th,td{{padding:.5em;border:1px solid #39554a;text-align:left}}
details p{{max-width:49rem}}#count{{color:var(--orange)}}
@media(max-width:660px){{section,.songs{{display:block}}video{{max-width:360px}}section{{padding:1.2em 0}}nav{{margin-top:1rem}}}}
</style><main><header><span>DUB POCKET / {version}</span><a href="#guide">Find a control ↓</a></header>
<section><div><small>NINTENDO 3DS + 2DS</small><h1>Play by ear.</h1>
<p>Start a pattern. Open <strong>Grid → Harmony → Play chords</strong>. Tap Home, Lift and Pull. Press X to write your own rhythm and Y to take back a hit.</p>"""]

clips = [
    ("Chords.mp4", "Chords", "Watch the keys light up. At 0:16, the recorded hits appear in Draw. The echo moves play back at 0:30."),
    ("Tones.mp4", "Instruments", "Kit → Synth → Presets. Listen for the bass at 0:16. Tap Shared to change just one pattern."),
    ("Sweep.mp4", "Live effects", "FX → DJ deck → Sweep. Try Filter, Jet, Gate and Crush. Lift to go dry. Select records a live take."),
]
if args.session:
    if (args.session / "Write.mp4").is_file():
        clips.insert(0, ("Write.mp4", "Sweep loop", "FX → DJ deck → Sweep. Tap Write and drag. At 0:08 the filter replays. At 0:19 a live Jet takes over briefly."))
    if (args.session / "Slip.mp4").is_file():
        clips.insert(0, ("Slip.mp4", "Slip loop", "FX > DJ deck > Write slip. Watch the roll and reverse pads. At 0:08 the recording plays with Sweep. Listen for the drop at 0:15."))
    if (args.session / "Echo.mp4").is_file():
        clips.insert(0, ("Echo.mp4", "Echo loop", "FX > DJ deck > Write echo. Hold R and drag Feedback. At 0:08 both gestures replay on their own over Slip and Sweep. The bass returns at 0:16."))
    if (args.session / "Stage.mp4").is_file():
        clips.insert(0, ("Stage.mp4", "Stage", "Grid > Track > Stage. Watch the lane cuts and pattern switch. At 0:17 Keep + play replays the performance. Tap an amber step in Mute grid to bring it back."))
    if (args.session / "Brush.mp4").is_file():
        clips.insert(0, ("Brush.mp4", "Mute grid", "Grid > Track > Mute grid > Loop part. At 0:04 drag across Kick, then Bass at 0:08. Exit loop lets the next section play at 0:16."))
    if (args.session / "Overdub.mp4").is_file():
        clips.insert(0, ("Overdub.mp4", "Song FX", "Grid > Track > Play > Dub FX. At 0:16 the same section replays hands-free. At 0:32 the song moves on."))
    for i, (_, label, hint) in enumerate(clips):
        parts.append(f'<button class="pick" data-clip="{i}" aria-pressed="{str(i == 0).lower()}">{label}</button>')
    parts.append(f'<p id="hint">{clips[0][2]}</p><small>Scripted PC performances · Original engine audio</small></div><div>')
    for i, (filename, label, hint) in enumerate(clips):
        src = embedded(args.session / filename, "video/mp4")
        parts.append(f'<div class="movie" {"" if not i else "hidden"}><video aria-label="{label}" data-hint="{html.escape(hint)}" controls playsinline preload="metadata" src="{src}"></video></div>')
else:
    parts.append(f'</div><div><img src="{embedded(root/"docs"/"pocket.gif","image/gif")}" alt="Dub Pocket step grid">')
parts.append('</div></section><nav><a href="#install">Installation</a><a href="#chords">Play chords</a><a href="#preview">Song packs</a><a href="#sweep">Live effects</a></nav>')
if args.session:
    parts.append('<div class="songs">')
    if (args.session / "Reprise.mp3").is_file():
        parts.append(f'<figure><figcaption>Reprise / French house / 122 BPM</figcaption><audio controls preload="metadata" src="{embedded(args.session/"Reprise.mp3","audio/mpeg")}"></audio></figure>')
    if (args.session / "No-Vacancy.mp3").is_file():
        parts.append(f'<figure><figcaption>No Vacancy / French house / 124 BPM</figcaption><audio controls preload="metadata" src="{embedded(args.session/"No-Vacancy.mp3","audio/mpeg")}"></audio></figure>')
    if (args.session / "Minuit.mp3").is_file():
        parts.append(f'<figure><figcaption>Minuit / French house / 122 BPM</figcaption><audio controls preload="metadata" src="{embedded(args.session/"Minuit.mp3","audio/mpeg")}"></audio></figure>')
    if (args.session / "Cutback.mp3").is_file():
        parts.append(f'<figure><figcaption>Cutback / French house / 126 BPM</figcaption><audio controls preload="metadata" src="{embedded(args.session/"Cutback.mp3","audio/mpeg")}"></audio></figure>')
    if (args.session / "Repress.mp3").is_file():
        parts.append(f'<figure><figcaption>Repress · French house · 124 BPM</figcaption><audio controls preload="metadata" src="{embedded(args.session/"Repress.mp3","audio/mpeg")}"></audio></figure>')
    for filename, title in (("Relay.mp3","Relay Keys · House · 120 BPM"),("Avenida.mp3","Avenida · Cumbia · 96 BPM")):
        parts.append(f'<figure><figcaption>{title}</figcaption><audio controls preload="metadata" src="{embedded(args.session/filename,"audio/mpeg")}"></audio></figure>')
    parts.append('</div>')
for file, name in ((args.comparison, "Four drum pairs with and without bass and keys"), (args.filter_demo, "Cutoff and resonance comparison"), (args.song, "Night Ferry Live")):
    if file:
        parts.append(f'<figure><figcaption>{name}</figcaption><audio controls preload="metadata" src="{embedded(file,"audio/wav")}"></audio></figure>')
if args.video:
    parts.append(f'<figure><figcaption>{html.escape(args.video_title)}</figcaption><video controls preload="metadata" playsinline src="{embedded(args.video,"video/mp4")}"></video></figure>')

parts.append('<h2 id="guide">Player guide</h2><label for="q">Search by sound, page or button</label><input id="q" type="search" placeholder="Try mic, echo, export or C-stick"><small id="count" role="status"></small>')
anchors = {"Install":"install","Play chords by ear":"chords","Preview a song without a save slot":"preview","Perform a sweep":"sweep"}
for i, chapter in enumerate(re.split(r"(?m)^## ",manual)[1:]):
    title, *lines = chapter.splitlines()
    anchor = anchors.get(title, f"topic-{i}")
    parts.append(f'<details id="{anchor}"><summary>{markup(title)}</summary>')
    table = False
    for line in lines:
        line = line.strip()
        if line.startswith("|"):
            if not table:
                parts.append("<table>")
            if not re.fullmatch(r"[| :\-]+",line):
                tag = "td" if table else "th"
                parts.append("<tr>"+"".join(f"<{tag}>{markup(x.strip())}</{tag}>" for x in line.strip("|").split("|"))+"</tr>")
            table = True
            continue
        if table:
            parts.append("</table>")
            table = False
        if line:
            parts.append("<p>"+markup(line)+"</p>")
    if table:
        parts.append("</table>")
    parts.append("</details>")
parts.append(r"""</main><script>
const all = s => [...document.querySelectorAll(s)]
const topics=all("details"), q=document.querySelector("#q")
function filter(){
 const terms=q.value.toLowerCase().trim().split(/\s+/)
 topics.forEach(d=>d.hidden=!terms.every(t=>d.textContent.toLowerCase().includes(t)))
 document.querySelector("#count").textContent=topics.filter(d=>!d.hidden).length+" sections"
}
q.oninput=filter
filter()
function jump(){
 const target=document.getElementById(location.hash.slice(1))
 if(target && target.matches("details")){q.value="";filter();target.open=true;target.scrollIntoView()}
}
window.onhashchange=jump
all("nav a").forEach(a=>a.addEventListener("click",()=>setTimeout(jump)))
jump()
const movies=all(".movie")
all(".pick").forEach((b,i)=>b.onclick=()=>{
 movies.forEach((m,j)=>{m.querySelector("video").pause();m.hidden=i!==j})
 all(".pick").forEach((p,j)=>p.setAttribute("aria-pressed",String(i===j)))
 const v=movies[i].querySelector("video")
 document.querySelector("#hint").textContent=v.dataset.hint
 v.currentTime=0;v.play().catch(()=>{})
})
all("video,audio").forEach(m=>m.onplay=()=>all("video,audio").forEach(n=>{if(n!==m)n.pause()}))
</script></html>""")
args.output.parent.mkdir(parents=True, exist_ok=True)
args.output.write_text("\n".join(parts),encoding="utf8")
