"""Create a Homebrew Launcher SD layout from a native Dub Pocket build."""
import argparse
from pathlib import Path
import re
import zipfile

root = Path(__file__).resolve().parent
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--binary", type=Path, default=root/"build"/"dub-pocket.3dsx")
parser.add_argument("--studio-guide", type=Path, help="Optional offline HTML walkthrough")
parser.add_argument("--output", type=Path, help="Destination ZIP")
args = parser.parse_args()

if not args.binary.is_file():
    parser.error("Build dub-pocket.3dsx first or supply --binary")
with args.binary.open("rb") as executable:
    if executable.read(4) != b"3DSX":
        parser.error("Expected a 3DSX executable")
if args.studio_guide and not args.studio_guide.is_file():
    parser.error("The supplied studio guide file does not exist")

version = re.search(r'DUB_POCKET_VERSION "([^"]+)"', (root/"version.h").read_text())[1]
target = args.output or root/"build"/f"Dub-Pocket-{version}-3DS-2DS.zip"
target.parent.mkdir(parents=True, exist_ok=True)
app = "3ds/dub-pocket"
with zipfile.ZipFile(target, "w", zipfile.ZIP_DEFLATED, compresslevel=7) as archive:
    archive.write(args.binary, f"{app}/dub-pocket.3dsx")
    for folder in ("projects", "exports", "samples", "imports"):
        archive.writestr(f"{app}/{folder}/", b"")
    for pack in sorted((root/"examples").glob("Song-*")):
        if not (pack/"session0.dp").is_file():
            raise ValueError(f"Missing demo project in {pack.name}")
        destination = f"{app}/imports/{pack.name}"
        archive.write(pack/"session0.dp", destination+"/session0.dp")
        archive.writestr(destination+"/samples/", b"")
        for sample in sorted((pack/"samples").glob("*.wav")):
            if sample.name not in {"Kick.wav","Perc.wav","Bass.wav","Chord.wav","Voice.wav"}:
                raise ValueError(f"Unexpected sample {sample.name} in {pack.name}. Export through writeSongPack first.")
            archive.write(sample, destination+"/samples/"+sample.name)
    archive.write(root/"transfer.py", "PC/transfer.py")
    if args.studio_guide:
        archive.write(args.studio_guide, "PC/Studio-guide.html")
    for filename in ("LICENSE", "NOTICE.md"):
        archive.write(root/filename, filename)
    for notice in sorted((root/"notices").iterdir()):
        if notice.is_file():
            archive.write(notice, "notices/"+notice.name)
    archive.write(root/"vendor/flite/ACKNOWLEDGEMENTS", "notices/Flite-acknowledgements.txt")
    archive.write(root/"PLAY.md", "START-HERE.md")
print(target)
