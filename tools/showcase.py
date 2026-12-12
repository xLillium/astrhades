"""Cut a 48 s gameplay reel from the Descent 1080p60 run made by record.py.

Every clip is a whole number of 120 BPM bars. Reuse the game's synchronized
music stems and keep the original action sounds aligned across the cuts.
"""
import subprocess as sp
import shutil
import numpy as np
from record import read, ROOT, BIN, SOUNDS, SR, FPS

DEST = ROOT/'release'/'v0.2.0'
MOVIE = DEST/'AshenVow-Descent-gameplay.mp4'
OUT = DEST/'AshenVow-Descent-showcase.mp4'
FIRST_FRAME = 19
FRAMES = FPS*48

def edit_list():
    # Keep the clips on the downbeat even when a change to combat timing
    # moves the encounters. Events in the cue sheet are indexed from frame 1.
    marks = {name: [] for name in ('wave', 'unseal', 'fury', 'clear', 'victory')}
    effects = []
    end = 0
    for line in (BIN/'take.tsv').read_text().splitlines():
        frame, name, *data = line.split()
        if name == 'bed':
            end = int(frame)
            continue
        i = int(frame)-FIRST_FRAME
        effects.append((i, name, float(data[0]), float(data[1])))
        if name in marks:
            marks[name].append(i)
    wave, gate, fury, clear, victory = marks.values()
    if tuple(map(len, marks.values())) != (12, 11, 3, 9, 1):
        raise RuntimeError('Capture a complete Dawnfire run through both havens first.')

    # Each shot starts at a cue plus an offset. Durations are whole 120 BPM bars.
    edits = [
        (0, 0, 1), (0, 2, 1), (wave[0], -2.10, 1), (wave[0], .03, 2),
        (wave[1], -2.56, 3),                     # gates, crossing and melee
        (wave[3], -2.33, 1), (fury[0], -.10, 1), # Bront and his sentinels
        (clear[3], -1.02, 1), (clear[3], 1.36, 1),
        (gate[3], 1.36, 1), (gate[4], -2.23, 1),
        (wave[5], 4.89, 2), (wave[7], 1.94, 2),  # Drowned Halls and tidal wall
        (gate[8], -2.23, 1), (wave[10], 5.10, 2),
        (wave[11], -2.37, 1), (victory[0], -4.37, 2)
    ]
    shots = [(cue+round(offset*FPS), bars*FPS*2) for cue, offset, bars in edits]
    if (sum(n for _, n in shots) != FRAMES or shots[-1][0]+shots[-1][1] > end-FIRST_FRAME+1
            or any(a+n > b for (a,n),(b,_) in zip(shots, shots[1:]))):
        raise RuntimeError('This take needs new edit points. Inspect take.tsv.')
    return shots, effects

def music(shots, events):
    seconds = np.arange(48*SR, dtype='f')/SR
    output = np.zeros((len(seconds), 2), dtype='f')
    curves = {
        'oath': [(0,.36),(6,.23),(21,.20),(24,0)],
        'war': [(0,.05),(4,.22),(8,.37),(18,.45),(23,.2),(29,.38),(44,.42),(47.86,0)],
        'avar': [(15,0),(16,.21),(21,.21),(23,0),(32,0),(34,.23),(36,0),(40,0),(42,.32),(48,.36)],
        'abyss': [(21,0),(24,.32),(34,.29),(36,0)],
        'eclipse': [(33,0),(36,.32),(42,.29),(48,.24)]
    }
    for stem, points in curves.items():
        track = read(SOUNDS/(stem+'.ogg'),2)
        gain = np.interp(seconds,*zip(*points))
        output += np.resize(track,output.shape)*gain[:,None]

    sounds = {name: read(SOUNDS/(name+'.wav'),1) for name in sorted({s[1] for s in events})}
    at = 0
    cues = 0
    for first,length in shots:
        for frame,name,level,x in events:
            if not first <= frame < first+length:
                continue
            start = round((at+frame-first)*SR/FPS)
            source = sounds[name][:len(output)-start]
            pan = np.clip(x*.085,-.79,.79)
            lr = np.sqrt(np.array([[.5-.5*pan,.5+.5*pan]]))
            output[start:start+len(source)] += source*level*lr*.64
            cues += 1
        at += length
    envelope = np.interp(seconds,[0,.15,47.44,48],[0,1,1,0])
    output *= envelope[:,None]
    output *= .926/max(.001,np.max(np.abs(output)))
    print(f'{len(shots)} cuts, {cues} live cues, {FRAMES} frames')
    return output.astype('<f4').tobytes()

def main():
    ffmpeg=shutil.which("ffmpeg")
    if not MOVIE.exists() or not ffmpeg:
        raise RuntimeError('Use record.py to capture gameplay first. FFmpeg must be on PATH.')
    shots, effects = edit_list()
    sel='+'.join(f'between(n,{first},{first+n-1})' for first,n in shots)
    vf=(f"select='{sel}',setpts=N/({FPS}*TB),scale=1600:900:flags=lanczos,"
        'fade=in:st=0:d=0.16,fade=out:st=47.54:d=0.46,format=yuv420p')
    sp.run([ffmpeg,'-nostdin','-hide_banner','-loglevel','error','-y','-threads','4','-i',str(MOVIE),
            '-f','f32le','-ar',str(SR),'-ac','2','-i','pipe:0','-map','0:v:0','-map','1:a:0',
            '-vf',vf,'-r',str(FPS),'-c:v','libx264','-preset','medium','-crf','17','-threads','6',
            '-maxrate','8500k','-bufsize','12750k','-g','120','-colorspace','bt709',
            '-color_primaries','bt709','-color_trc','bt709','-c:a','aac','-b:a','192k',
            '-movflags','+faststart',str(OUT)],input=music(shots, effects),check=True)
    print(OUT)

if __name__=='__main__':
    main()
