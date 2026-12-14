"""PC companion for a 3DS running ftpd. Uses Python 3 and Tk."""
from datetime import datetime
from ftplib import FTP
from pathlib import Path
from queue import Empty, Queue
import os
import re
import shutil
import zipfile
import threading
import uuid
import wave

BASE = "/3ds/dub-pocket"


def send_samples(ftp, paths):
    ftp.cwd(BASE + "/samples")
    existing = {name.casefold() for name, _ in ftp.mlsd()}
    sent = skipped = 0
    for path in map(Path, paths):
        name = path.name
        if name.casefold() in existing:
            skipped += 1
            continue
        if (path.suffix.lower() != ".wav" or len(name.encode()) >= 128
                or any(ord(ch) < 32 or ch in '<>:"/\\|?*' for ch in name)):
            raise ValueError(f"Unsupported WAV filename: {name!r}")
        with wave.open(str(path), "rb") as wav:
            rate, frames = wav.getframerate(), wav.getnframes()
            if (wav.getcomptype() != "NONE" or wav.getnchannels() not in (1, 2)
                    or wav.getsampwidth() not in (1, 2) or not 4000 <= rate <= 96000
                    or not 0 < frames <= min(rate * 8, 384000)):
                raise ValueError(f"Unsupported sample format or duration: {name}")
        temp = "upload-" + uuid.uuid4().hex + ".part"
        try:
            with path.open("rb") as src:
                ftp.storbinary("STOR " + temp, src)
            if ftp.size(temp) != path.stat().st_size:
                raise OSError("Incomplete upload: " + name)
            ftp.rename(temp, name)
        except Exception:
            try:
                ftp.delete(temp)
            except Exception:
                pass
            raise
        existing.add(name.casefold())
        sent += 1
    return f"Uploaded {sent} sample(s). Skipped {skipped} existing."


EXPORT = re.compile(r"(?:Take|Loop|Track|Cycle)-(?:[A-Za-z0-9-]{1,19}-)?[0-9]+BPM-[0-9]+\.wav", re.I)
ALBUM = re.compile(r"Album-[A-Za-z0-9-]{1,19}-[0-9]{5}", re.I)
ALBUM_WAV = re.compile(r"[0-9]{2}-[A-Za-z0-9-]{1,19}-[0-9]+BPM\.wav", re.I)
PACK = re.compile(r"Song-[A-Za-z0-9-]{1,19}-[0-9]{5}", re.I)
PACK_SAMPLES = {"Kick.wav", "Perc.wav", "Bass.wav", "Chord.wav", "Voice.wav"}
PROJECT_FILE = re.compile(r"(?:session[01]\.dp|albums[01]\.dpb)", re.I)


def receive(ftp, name, facts, dest):
    length = 0
    def write(data):
        nonlocal length
        dest.write(data)
        length += len(data)
    ftp.retrbinary("RETR " + name, write)
    if "size" in facts and length != int(facts["size"]):
        raise OSError("Incomplete download: " + name)


def publish(local, target):
    # Both paths are on the same volume. Never replace an existing local recording.
    if os.name == "nt":
        local.rename(target)
    else:
        try:
            os.link(local, target)
        except FileExistsError:
            raise
        except OSError:
            dest = target.open("xb")
            try:
                with local.open("rb") as src, dest:
                    shutil.copyfileobj(src, dest)
            except Exception:
                target.unlink(missing_ok=True)
                raise


def download(ftp, folder, name, facts):
    target = folder / name
    if target.exists():
        return 0
    local = folder / ("transfer-" + uuid.uuid4().hex + ".part")
    try:
        with local.open("xb") as dest:
            receive(ftp, name, facts, dest)
        try:
            publish(local, target)
        except FileExistsError:
            return 0
        return 1
    finally:
        local.unlink(missing_ok=True)


def get_pack(ftp, root, name, target):
    ftp.cwd(root + "/" + name)
    try:
        listing = dict(ftp.mlsd())
        session = listing.get("session0.dp", {})
        if session.get("type") != "file" or listing.get("samples", {}).get("type") != "dir":
            return 0, 0
        if target.is_symlink() or (target / "samples").is_symlink():
            raise OSError("Choose a local folder for song " + name)
        (target / "samples").mkdir(parents=True, exist_ok=True)
        ftp.cwd(root + "/" + name + "/samples")
        members = [(n, f) for n, f in ftp.mlsd() if n in PACK_SAMPLES and f.get("type") == "file"]
        saved = sum(download(ftp, target / "samples", n, f) for n, f in members)
        ftp.cwd(root + "/" + name)
        saved += download(ftp, target, "session0.dp", session)
        return saved, len(members) + 1 - saved
    finally:
        ftp.cwd(root)


def send_pack(ftp, folder):
    folder = Path(folder)
    if not PACK.fullmatch(folder.name):
        raise ValueError("Choose the exported Song-…-00001 folder")
    session = folder / "session0.dp"
    samples = folder / "samples"
    if not session.is_file() or not samples.is_dir():
        raise ValueError("The pack needs session0.dp and its samples folder")
    with session.open("rb") as f:
        if not re.fullmatch(rb"DP[0-9]{2}", f.read(4)):
            raise ValueError("Unrecognized Dub Pocket project")
    members = sorted(p for p in samples.iterdir() if p.is_file() and p.name in PACK_SAMPLES)
    root = BASE + "/imports"
    ftp.cwd(root)
    if folder.name.casefold() in {n.casefold() for n, _ in ftp.mlsd()}:
        return "Song pack already exists on the handheld"
    staging = "upload-" + uuid.uuid4().hex + ".part"
    ftp.mkd(staging)
    attempted = []
    has_samples = False
    try:
        ftp.cwd(root + "/" + staging)
        ftp.mkd("samples")
        has_samples = True
        for src, name in [(p, "samples/" + p.name) for p in members] + [(session, "session0.dp")]:
            attempted.append(name)
            with src.open("rb") as f:
                ftp.storbinary("STOR " + name, f)
            if ftp.size(name) != src.stat().st_size:
                raise OSError("Incomplete pack upload: " + src.name)
        ftp.cwd(root)
        ftp.rename(staging, folder.name)
    except Exception:
        ftp.cwd(root + "/" + staging)
        for name in attempted:
            try:
                ftp.delete(name)
            except Exception:
                pass
        if has_samples:
            ftp.rmd("samples")
        ftp.cwd(root)
        ftp.rmd(staging)
        raise
    return "Song pack uploaded. Open Library / Song packs and tap Rescan."


def get_exports(ftp, folder):
    folder = Path(folder)
    root = BASE + "/exports"
    ftp.cwd(root)
    saved = skipped = 0
    for name, facts in list(ftp.mlsd()):
        if facts.get("type") == "file" and EXPORT.fullmatch(name):
            taken = download(ftp, folder, name, facts)
            saved += taken
            skipped += 1 - taken
        elif facts.get("type") == "dir" and PACK.fullmatch(name):
            added, present = get_pack(ftp, root, name, folder / name)
            saved += added
            skipped += present
        elif facts.get("type") == "dir" and ALBUM.fullmatch(name):
            ftp.cwd(root + "/" + name)
            try:
                target = folder / name
                members = [(n, f) for n, f in ftp.mlsd() if f.get("type") == "file"
                           and (ALBUM_WAV.fullmatch(n) or n == "playlist.m3u8")]
                if not any(n == "playlist.m3u8" for n, _ in members):
                    continue
                target.mkdir(exist_ok=True)
                if target.is_symlink():
                    raise OSError("Choose a local folder for album " + name)
                for member, info in sorted(members, key=lambda item: item[0] == "playlist.m3u8"):
                    taken = download(ftp, target, member, info)
                    saved += taken
                    skipped += 1 - taken
            finally:
                ftp.cwd(root)
    return f"Downloaded {saved} export file(s). Skipped {skipped} existing."


def backup_library(ftp, folder):
    folder = Path(folder)
    filename = "Dub-Pocket-library-" + datetime.now().strftime("%Y%m%d-%H%M%S")
    local = folder / (uuid.uuid4().hex + ".part")
    count = 0
    try:
        with zipfile.ZipFile(local, "x", zipfile.ZIP_DEFLATED) as archive:
            def add(directory, accept):
                nonlocal count
                ftp.cwd(BASE + "/" + directory)
                for name, facts in list(ftp.mlsd()):
                    if facts.get("type") == "file" and accept(name):
                        with archive.open("3ds/dub-pocket/" + directory + "/" + name, "w") as dest:
                            receive(ftp, name, facts, dest)
                        count += 1
            add("projects", PROJECT_FILE.fullmatch)
            shelves = [name for name, facts in ftp.mlsd() if facts.get("type") == "dir"
                       and re.fullmatch(r"song(?:[2-9]|[12][0-9]|3[012])", name)]
            for shelf in shelves:
                add("projects/" + shelf, PROJECT_FILE.fullmatch)
            add("samples", lambda name: name.lower().endswith(".wav") and
                len(name.encode()) < 128 and not any(ord(c) < 32 or c in '<>:"/\\|?*' for c in name))
        if not count:
            raise OSError("No saved projects or samples found")
        for number in range(1, 10000):
            target = folder / (filename + (f"-{number}" if number > 1 else "") + ".zip")
            try:
                publish(local, target)
                return f"Backed up {count} files to {target.name}"
            except FileExistsError:
                continue
        raise OSError("No free backup filename")
    finally:
        local.unlink(missing_ok=True)


def main():
    import tkinter as tk
    from tkinter import ttk, filedialog
    root = tk.Tk()
    root.title("Dub Pocket · Wi-Fi transfers")
    box = ttk.Frame(root, padding=16)
    box.grid(sticky="nsew")
    ttk.Label(box, text="Open ftpd on the 3DS and enter its address.").grid(row=0, columnspan=2, pady=(0, 10))
    fields = []
    for i, (label, default) in enumerate([("Host / IP", ""), ("Port", "5000"), ("User", "anonymous"), ("Password", "")], 1):
        ttk.Label(box, text=label).grid(row=i, column=0, sticky="w")
        field = ttk.Entry(box, width=30, show="*" if i == 4 else "")
        field.insert(0, default)
        field.grid(row=i, column=1, pady=2)
        fields.append(field)
    status = tk.StringVar()
    ttk.Label(box, textvariable=status, wraplength=350).grid(row=7, columnspan=2, sticky="w", pady=8)
    result = Queue()
    def poll():
        try:
            msg = result.get_nowait()
        except Empty:
            root.after(100, poll)
            return
        status.set(msg)
        for btn in buttons:
            btn.state(["!disabled"])
        root.protocol("WM_DELETE_WINDOW", root.destroy)
    def transfer(action):
        host, raw_port, user, password = [f.get() for f in fields]
        if not host.strip() or not raw_port.isdigit() or not 1 <= int(raw_port) <= 65535:
            status.set("Enter the host and port shown in ftpd.")
            return
        selection = (filedialog.askopenfilenames(filetypes=[("WAV files", "*.wav")])
                     if action == "send" else filedialog.askdirectory(title="Choose an exported Song folder" if action == "pack" else "Choose a destination folder"))
        if not selection:
            return
        for btn in buttons:
            btn.state(["disabled"])
        status.set("Transferring…")
        root.protocol("WM_DELETE_WINDOW", lambda: status.set("Finishing transfer…"))
        def worker():
            try:
                with FTP(timeout=25) as ftp:
                    ftp.connect(host.strip(), int(raw_port))
                    ftp.login(user or "anonymous", password)
                    message = {"send": send_samples, "exports": get_exports, "backup": backup_library, "pack": send_pack}[action](ftp, selection)
            except Exception as exc:
                message = str(exc)
            result.put(message)
        threading.Thread(target=worker, daemon=True).start()
        poll()
    buttons = [ttk.Button(box, text="Send samples...", command=lambda: transfer("send")),
               ttk.Button(box, text="Get exports...", command=lambda: transfer("exports")),
               ttk.Button(box, text="Back up library...", command=lambda: transfer("backup")),
               ttk.Button(box, text="Send song pack...", command=lambda: transfer("pack"))]
    for i, btn in enumerate(buttons):
        btn.grid(row=6 if i < 2 else 8, column=i % 2,
                 columnspan=1, pady=5, padx=2, sticky="ew")
    root.mainloop()


if __name__ == "__main__":
    main()
