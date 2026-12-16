"""Run the shared engine tests in a fresh temporary directory; needs cl, cc or gcc."""
from pathlib import Path
import os, shutil, struct, subprocess, sys, tempfile, wave
from array import array
base=Path(__file__).resolve().parent
subprocess.run([sys.executable,base/'kits.py'],check=True)
from contextlib import chdir
with tempfile.TemporaryDirectory() as temp, chdir(temp):
    sources=[base/n for n in ('audio.c','storage.c','clipview.c','songbook.c','album.c','pack.c','host_test.c')]
    if shutil.which('cl'):
        subprocess.run(['cl','/nologo','/std:c11','/O2','/D_CRT_SECURE_NO_WARNINGS',*sources,'/Fe:check.exe','/link','/STACK:16777216'],check=True)
        exe='check.exe'
    else:
        exe='check.exe' if os.name=='nt' else 'check'
        subprocess.run([shutil.which('cc') or 'gcc','-std=c11','-O2',*sources,'-lm','-o',exe],check=True)
    with wave.open('tone.wav','wb') as f:
        f.setparams((2,2,44100,0,'NONE',''));f.writeframes(struct.pack('<hh',12345,-10000)*700)
    body=b'WAVEJUNK'+struct.pack('<I',3)+b'abc\0fmt '+struct.pack('<IHHIIHH',16,1,1,22050,22050,1,8)+b'data'+struct.pack('<I',4)+bytes([0,128,255,22])
    Path('odd.wav').write_bytes(b'RIFF'+struct.pack('<I',len(body))+body)
    Path('broken.wav').write_bytes(b'x')
    stress='--stress' in sys.argv
    packs=sorted((base/'examples').glob('Song-*'))
    assert packs, 'No bundled songs found'
    subprocess.run([Path(temp)/exe]+(['--stress'] if stress else [])+packs,check=True)
    if stress:
        long=Path('long-form')
        with wave.open(str(next(long.glob('Track*.wav')))) as f:
            assert f.getnframes()==round(32728*240*256/70)+65456
        album=next(long.glob('Album-*'))
        tracks=(album/'playlist.m3u8').read_text().splitlines()[2::2]
        assert len(tracks)==32 and len(list(album.glob('*.wav')))==32
        for i,track in enumerate(tracks):
            with wave.open(str(album/track)) as f:
                assert track.startswith(f'{i+1:02d}-Edition-{i+1:02d}-')
                assert f.getnframes()==round(32728*240/[122,136,112,132][i%4])+65456
        print('PASS independent headers and order for 32 masters and 14-minute track')
    with wave.open(str(next(Path('airtest').glob('Stems-*/06-Air*.wav'))),'rb') as f:
        assert f.getnframes()==6*32728 and any(f.readframes(32728))
    assert bytes([0x93]) in Path('airtest/notes.mid').read_bytes()
    for name,bars in zip(sorted(Path('.').glob('Loop*.wav')),[1,2,4,4],strict=True):
        with wave.open(str(name),'rb') as f:
            assert (f.getnchannels(),f.getsampwidth(),f.getframerate())==(2,2,32728)
            assert f.getnframes()==round(32728*240*bars/137)
            data=array('h',f.readframes(f.getnframes()))
            assert data[:2]==data[-2:] and max(data)>2000 and min(data)<-2000
    with wave.open(str(next(Path('.').glob('Cycle*.wav'))),'rb') as f:
        assert f.getnframes()==round(32728*240*16/137)
        pcm=array('h',f.readframes(f.getnframes()));assert pcm[:2]==pcm[-2:] and max(pcm)>2000
    with wave.open(str(next(Path('.').glob('Take*.wav'))),'rb') as f:
        assert f.getnframes()==32728*5 and f.getnchannels()==2
    with wave.open(str(next(Path('.').glob('Track*.wav'))),'rb') as f:
        assert (f.getnchannels(),f.getsampwidth(),f.getframerate(),f.getnframes())==(2,2,32728,32728*102)
        assert any(f.readframes(4096))
        f.setpos(f.getnframes()-1)
        assert f.readframes(1)==bytes(4)
    print('PASS independent WAV headers, non-silent PCM, exact lengths and stereo loop seams')

