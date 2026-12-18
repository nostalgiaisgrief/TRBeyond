"""Atomic TR3 PS1 disc import, retaining originals and independent source markers.

Usage: python tools/import_tr3_ps1.py disc.cue Source/TR3/PS1
Requires NumPy and PyAV during import only. Never downloads game assets.
"""
import argparse
import hashlib
import struct
from pathlib import Path

from importers.shared.manifest import check_cancel, digest, inventory, load, record as file_record, write_manifest
from importers.shared.staging import publish_assets, publish_new, staging
from importers.shared.cue import parse_cue_tracks
from importers.shared.disc import Image
from importers.shared.audio import SampleBank, wav_bytes
from importers.shared.ps1.pictures import unpack_raw
from importers.shared.ps1.sectors import extract_media
from importers.shared.movies import convert
from .levels_ps1 import decode


def picture(data):
    import numpy as np
    v = np.frombuffer(unpack_raw(data,512*256*2),dtype='<u2')
    rgb = np.stack(((v>>10)&31,(v>>5)&31,v&31),axis=1).astype('uint8')*8
    # BMP is bottom-up BGR. Keep all authored rows and the original 5-bit values.
    pixels=rgb.reshape(256,512,3)[::-1].tobytes()
    return b'BM'+struct.pack('<IHHI',54+len(pixels),0,0,54)+struct.pack('<IiiHHIIiiII',40,512,256,1,24,0,len(pixels),0,0,0,0)+pixels


def music(original, destination, report):
    """SLUS 6396c/63660: cue-2 selects file /8, channel &7.

    Signed end-sector adjustments at 97fa0 trim each interleaved channel.
    Decode XA with a separate predictor per channel; never concatenate channels.
    """
    import av
    exe=(original/'SLUS_006.91').read_bytes()
    if hashlib.sha256(exe).hexdigest()!='d73e1344720bb87b11a413a6cfa7ba3078a0c3a0f214ea6e450e2a5e5a0fd517':
        raise ValueError('Unverified PS1 executable; refusing to guess its XA cue table')
    adjustments=struct.unpack_from('<128h',exe,0x97fa0-0xf800)
    destination.parent.mkdir(parents=True,exist_ok=True)
    with destination.open('w+b') as wad:
        wad.write(bytes(130*268))
        for number in range(1,17):
            report('Decoding music and speech',number,16)
            raw=original/'XA'/f'F{number}.XA'
            sectors=raw.stat().st_size//2352
            decoders=[None]*8
            pcm=[bytearray() for _ in range(8)]
            rates=[0]*8
            with raw.open('rb') as stream:
                for sector in range(sectors):
                    s=stream.read(2352)
                    if len(s)!=2352 or s[16:20]!=s[20:24]:raise ValueError('Invalid XA sector')
                    if not s[18]&4:continue
                    channel=s[17]
                    if s[16]!=1 or channel>=8:raise ValueError('Unsupported XA filter')
                    if sector>=sectors+adjustments[(number-1)*8+channel]:continue
                    coding=s[19]
                    if coding&~5 or not coding&1:raise ValueError('Unsupported XA audio coding')
                    rate=18900 if coding&4 else 37800
                    if decoders[channel] is None:
                        c=av.CodecContext.create('adpcm_xa','r');c.sample_rate=rate;c.layout='stereo'
                        decoders[channel]=c;rates[channel]=rate
                    if rate!=rates[channel]:raise ValueError('XA format changes within cue')
                    for frame in decoders[channel].decode(av.Packet(s[24:2328])):
                        pcm[channel].extend(frame.to_ndarray().T.astype('<i2').tobytes())
            for channel,data in enumerate(pcm):
                cue=(number-1)*8+channel+2
                if not data:continue
                data = wav_bytes(data, 2, rates[channel])
                offset=wad.seek(0,2);wad.write(data)
                wad.seek(cue*268);wad.write(f'PS1 F{number} channel {channel}'.encode().ljust(260,b'\0'))
                wad.write(struct.pack('<II',len(data),offset))


def import_assets(cue, output, progress=None, cancel=None):
    cue,output=Path(cue).resolve(),Path(output).resolve()
    if output.exists():raise ValueError('Destination already exists; choose a new destination.')
    def report(phase,current=0,total=0):
        check_cancel(cancel)
        if progress:
            progress(phase,current,total)
            check_cancel(cancel)
    first=parse_cue_tracks(cue,1,('MODE2/2352',))[0]
    sources=[dict(name=p.name,size=p.stat().st_size,sha256=digest(p, cancel)) for p in (cue,first['file'])]
    output.parent.mkdir(parents=True,exist_ok=True)
    with staging(output, '.tr3-ps1-import-') as stage:
        original = stage/'Original'
        original.mkdir()
        disc=Image(first['file'],2352,first['begin'],mode=2)
        try:
            entries=list(disc.walk(*disc.root))
            names={e['path'].upper() for e in entries}
            if not {'SLUS_006.91','DATA/SHORE.PSX','DATA/TITLE.PSX','XA/F16.XA'}<=names:
                raise ValueError('Supported disc is TR3 USA SLUS_006.91; other editions need layout verification.')
            for i,e in enumerate(entries):
                report('Extracting originals',i,len(entries));name=e['path'].upper();path=original/name
                if not path.resolve().is_relative_to(original.resolve()):raise ValueError('Unsafe disc path')
                path.parent.mkdir(parents=True,exist_ok=True)
                if name.endswith(('.FMV','.XA')):
                    extract_media(disc.file, first, e, path)
                else:
                    path.write_bytes(disc.read(e['sector'], e['size']))
        finally:disc.file.close()
        for p in sorted(original.glob('PIX*/*.RAW')):
            report('Preparing pictures')
            name={'TITLEUS':'TITLEUK','LEGALUS':'LEGAL'}.get(p.stem,p.stem)
            target=stage/'pix'/(name+'.BMP');target.parent.mkdir(exist_ok=True);target.write_bytes(picture(p.read_bytes()))
        (stage/'picture_source.ready').write_text('TR3 PS1 pictures v1\n')
        bank = SampleBank()
        files=sorted(original.glob('DATA/*.PSX'))+sorted(original.glob('CUTS/*.PSX'))
        for i,p in enumerate(files):
            report('Preparing '+p.stem,i,len(files))
            target=stage/p.parent.name/(p.stem+'.TR2');target.parent.mkdir(exist_ok=True)
            target.write_bytes(decode(p, bank.add))
        (stage/'DATA/MAIN.SFX').write_bytes(bank.data)
        (stage/'level_source.ready').write_text('TR3 PS1 levels v1\n')
        music(original,stage/'audio/cdaudio.wad',report)
        (stage/'music_source.ready').write_text('TR3 PS1 XA v1\n')
        movies={'LOGO':'LOGO','INTRO':'INTR_ENG','LAGOON':'SAIL_ENG','HUEY':'CRSH_ENG','END':'ENDGAME'}
        for i,(ps,pc) in enumerate(movies.items()):
            report('Preparing movie '+ps,i,len(movies));convert(original/'FMV'/(ps+'.FMV'),stage/'fmv'/(pc+'.RPL'),cancel)
        (stage/'fmv_source.ready').write_text('TR3 PS1 MDEC cache v1\n')
        manifest = dict(source='PS1', version=1, inputs=sources, files=inventory(stage, cancel))
        write_manifest(stage, manifest, 'TR3', 'PS1', cancel=cancel)
        for p,expected in zip((cue,first['file']),sources):
            if digest(p, cancel)!=expected['sha256']:raise ValueError('Source changed during import')
        report('Publishing verified import');publish_new(stage, output, cancel)
    return manifest


def rebuild_levels(output, cancel=None):
    """Regenerate normalized levels from retained originals after converter updates.

    Only manifest-owned level files are replaced. Readiness is removed during
    publication, and media, saves and settings are never modified.
    """
    output=Path(output).resolve()
    manifest = load(output, game='TR3', source='PS1', cancel=cancel)
    records = {r['path']: r for r in manifest['files']}
    names = [n for n in records if n.endswith('.TR2') or n == 'DATA/MAIN.SFX']
    # Match fresh import order so sample indices and the shared bank stay identical.
    names.sort(key=lambda n: (not n.startswith('DATA/'), n))
    with staging(output, '.tr3-level-rebuild-') as stage:
        bank = SampleBank()
        for name in names:
            check_cancel(cancel)
            if name.endswith('.TR2'):
                print('Rebuilding '+name,flush=True);target=stage/name;target.parent.mkdir(parents=True,exist_ok=True)
                target.write_bytes(decode(output/'Original'/Path(name).with_suffix('.PSX'), bank.add))
        (stage/'DATA/MAIN.SFX').write_bytes(bank.data)
        marker = 'level_source.ready'
        (stage/marker).write_text('TR3 PS1 levels v1\n')
        for path in names + [marker]:
            records[path].update(file_record(stage, stage/path, cancel))
        publish_assets(stage, output, manifest, 'TR3', 'PS1', cancel=cancel,
                       changed=set(names + [marker]), markers=(marker,))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('cue',type=Path);parser.add_argument('output',type=Path)
    parser.add_argument('--rebuild-levels',action='store_true',help='Rebuild only imported levels from verified retained originals')
    args=parser.parse_args()
    if args.rebuild_levels:rebuild_levels(args.output)
    else:import_assets(args.cue,args.output,lambda phase,current,total:print(f'{phase} {current}/{total}',flush=True))
