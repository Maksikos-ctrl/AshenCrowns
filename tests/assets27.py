"""Portable asset sanity checks, run from the source directory."""
from pathlib import Path
import json
import wave
import array
import sys
import hashlib

clips=sorted(Path('assets/sound').glob('reforge??.wav'))
assert len(clips)==60
hashes=set()
for i,clip in enumerate(clips):
    assert clip.stem==f'reforge{i:02}'
    with wave.open(str(clip),'rb') as wav:
        assert wav.getframerate()==22050 and wav.getsampwidth()==2 and wav.getnchannels()==1
        raw=wav.readframes(wav.getnframes())
        samples=array.array('h',raw)
        if sys.byteorder!='little':
            samples.byteswap()
        assert 2000<max(samples)<32767 and len(samples)>1000
        if i<10:
            assert 23*22050<=len(samples)<24*22050
        else:
            assert len(samples)<22050*2
        hashes.add(hashlib.sha256(raw).digest())
assert len(hashes)==60
table=Path('data/reborn.txt').read_text(encoding='utf-8').splitlines()[-137:]
assert len(set(s.split('|')[0] for s in table))==137
assert all(s.count('|')==2 and all(s.split('|')) for s in table)
model=json.loads(Path('assets/models/mantle.gltf').read_text())
assert len(model['nodes'])==3 and len(model['animations'])==2
assert model['buffers'][0]['byteLength']==Path('assets/models/mantle.bin').stat().st_size
print('60 distinct PCM clips; 137 dictionary rows; 2 mantle clips OK')
