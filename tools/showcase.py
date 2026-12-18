"""Edit five native 60 Hz recordings into the 48-second Reforged Armory trailer.

Run record.py for the full descent, --cast, --hero, --talons and --footwork first.
Each shot is timed in 120 BPM bars. Use the same music clock through the cuts
and move the original sound cues with their corresponding video frames.
"""
import argparse
from fractions import Fraction
import json
from pathlib import Path
import shutil
import subprocess as sp

import numpy as np
from record import read, ROOT, BIN, SOUNDS, SR, FPS, RELEASE

TAKES = {
    'run': ('AshenVow-Descent-gameplay.mp4', 'take.tsv'),
    'cast': ('AshenVow-Cast.mp4', 'take-cast.tsv'),
    'hero': ('AshenVow-Hero.mp4', 'take-hero.tsv'),
    'talons': ('AshenVow-Talons.mp4', 'take-talons.tsv'),
    'move': ('AshenVow-Footwork.mp4', 'take-motion.tsv')
}
OUT = RELEASE/'AshenVow-Descent-showcase.mp4'
FIRST_FRAME = 19  # One-based in the cue sheet, after renderer warmup
BAR = 2*FPS
FRAMES = FPS*48


def read_cues(path):
    events = []
    end = 0
    for line in path.read_text().splitlines():
        frame, name, *data = line.split()
        i = int(frame)-FIRST_FRAME
        if name == 'bed':
            end = i+1
        else:
            events.append((i, name, float(data[0]), float(data[1])))
    return end, events


def check_recording(probe, movie, frames):
    data = sp.check_output([
        probe, '-v', 'error', '-select_streams', 'v:0', '-show_entries',
        'stream=avg_frame_rate,nb_frames', '-of', 'json', str(movie)
    ])
    video = json.loads(data)['streams'][0]
    if Fraction(video['avg_frame_rate']) != FPS or int(video['nb_frames']) != frames:
        raise RuntimeError(f'{movie.name} must match its cue sheet ({frames} frames at {FPS} fps).')


def edit_list(cues):
    marks = {name: [] for name in ('wave', 'unseal', 'fury', 'clear', 'victory')}
    for frame, name, *_ in cues['run'][1]:
        if name in marks:
            marks[name].append(frame)
    if tuple(map(len, marks.values())) != (12, 11, 3, 9, 1):
        raise RuntimeError('Capture a complete Dawnfire run through both havens first.')
    wave, gate, fury, _, victory = marks.values()

    # Each entry gives the take, zero-based first frame and duration in bars.
    # Anchor the full run to events so cut points can follow the pilot's timing.
    # Each portrait fills exactly one bar. Cut from the close-up to the
    # same guardian at arena scale before moving on to the next realm.
    edits = [
        ('hero', 96, 1), ('talons', 218, 1), ('move', 542, 1),
        ('run', wave[0]+54, 1), ('move', 797, 1), ('hero', 445, 1),
        ('run', gate[0]+9, 1), ('cast', 0, 1),
        ('run', wave[3]+116, 1), ('run', fury[0]-56, 1),
        ('cast', 4*BAR, 1), ('run', gate[4]-127, 1),
        ('cast', 6*BAR, 1), ('run', wave[5]+261, 1),
        ('cast', 5*BAR, 1), ('run', wave[7]+116, 2),
        ('cast', 8*BAR, 1), ('run', wave[10]+306, 1),
        ('cast', 10*BAR, 1), ('run', wave[11]+102, 1), ('run', victory[0]-262, 2)
    ]
    shots, effects = [], []
    at = 0
    for take, first, bars in edits:
        length = bars*BAR
        end, events = cues[take]
        if first < 0 or first+length > end:
            raise RuntimeError(f'Check the cut at {first} in {take}, which has {end} frames.')
        shots.append((take, first, length))
        effects.extend((at+i-first, name, level, x) for i, name, level, x in events
                       if first <= i < first+length)
        at += length
    if at+BAR != FRAMES:
        raise RuntimeError('Leave one bar for the closing illustration.')
    effects.append((at, 'clear', .63, 0))
    return shots, effects


def music(shots, effects):
    seconds = np.arange(48*SR, dtype='f')/SR
    output = np.zeros((len(seconds), 2), dtype='f')
    curves = {
        'oath': [(0,.36),(6,.23),(21,.20),(24,0)],
        'war': [(0,.05),(4,.22),(8,.37),(18,.45),(23,.2),(29,.38),(44,.42),(45.98,.40),(46.1,0)],
        'avar': [(17,0),(18,.21),(21,.21),(23,0),(32,0),(34,.23),(36,0),(40,0),(42,.32),(46,.36),(47,.10),(48,0)],
        'abyss': [(21,0),(24,.32),(34,.29),(36,0)],
        'eclipse': [(33,0),(36,.32),(42,.29),(46,.24),(47,.08),(48,0)]
    }
    for stem, points in curves.items():
        track = read(SOUNDS/(stem+'.ogg'),2)
        gain = np.interp(seconds,*zip(*points))
        output += np.resize(track,output.shape)*gain[:,None]

    sounds = {name: read(SOUNDS/(name+'.wav'),1) for name in sorted({s[1] for s in effects})}
    for frame, name, level, x in effects:
        start = round(frame*SR/FPS)
        source = sounds[name][:len(output)-start]
        pan = np.clip(x*.085,-.79,.79)
        lr = np.sqrt(np.array([[.5-.5*pan,.5+.5*pan]]))
        output[start:start+len(source)] += source*level*lr*.64
    envelope = np.interp(seconds,[0,.15,47.36,48],[0,1,1,0])
    output *= envelope[:,None]
    output *= .926/max(.001,np.max(np.abs(output)))
    print(f'{len(shots)} cuts, {len(effects)} sound cues, {FRAMES} frames')
    return output.astype('<f4').tobytes()


def render(ffmpeg, shots, audio):
    # Seek the short sections independently so scrubbing between distant
    # chambers never queues a full run of raw 1080p frames in memory.
    cmd = [ffmpeg, '-nostdin', '-hide_banner', '-loglevel', 'error', '-y',
           '-filter_complex_threads', '2']
    filters = []
    for i, (take, start, count) in enumerate(shots):
        cmd.extend(['-ss', f'{start/FPS:.8f}', '-t', f'{(count+1)/FPS:.8f}',
                    '-threads', '1', '-i', str(RELEASE/TAKES[take][0])])
        filters.append(f'[{i}:v]trim=end_frame={count},setpts=N/({FPS}*TB),'
                       f'scale=1920:1080:flags=lanczos,setsar=1[v{i}]')
    n = len(shots)
    sequence = ''.join(f'[v{i}]' for i in range(n))
    # Hard cuts keep the first frame and the entire closing card visible.
    filters.append(f'{sequence}concat=n={n}:v=1:a=0[game]')

    for name in ('oath.png', 'mark.png'):
        cmd.extend(['-framerate', str(FPS), '-i', str(ROOT/'assets'/'art'/name)])
    matrix = 'flags=lanczos:out_color_matrix=bt709:out_range=tv'
    filters.extend([
        f'[{n}:v]scale=1920:1080:{matrix},format=yuv444p,setsar=1[art]',
        f'[{n+1}:v]scale=782:-2:{matrix},format=yuva444p,setsar=1[mark]',
        '[art][mark]overlay=104:(H-h)/2:format=yuv444,format=yuv420p,'
        f'loop=loop={BAR-1}:size=1:start=0,setpts=N/({FPS}*TB)[slate]',
        '[game][slate]concat=n=2:v=1:a=0[video]'
    ])
    cmd.extend([
        '-f','f32le','-ar',str(SR),'-ac','2','-i','pipe:0',
        '-filter_complex',';'.join(filters),'-map','[video]','-map',f'{n+2}:a',
        '-r',str(FPS),'-c:v','libx264','-preset','medium','-crf','16','-threads','6',
        '-maxrate','15500k','-bufsize','22500k','-g','120','-colorspace','bt709',
        '-color_primaries','bt709','-color_trc','bt709','-pix_fmt','yuv420p',
        '-c:a','aac','-ar','48000','-b:a','192k','-movflags','+faststart',
        '-metadata','title=Ashen Vow | The Reforged Armory',str(OUT)
    ])
    sp.run(cmd, input=audio, check=True)


def readme_loop(ffmpeg, cues):
    """Use a separate palette for the firelight, water and eclipse sequences."""
    waves = [i for i, name, *_ in cues['run'][1] if name == 'wave']
    # Pair a close look at each weapon with a guardian in the same realm.
    shots = [('move', 32, 52), ('run', waves[3]+124, 48),
             ('talons', 264, 60), ('run', waves[7]+258, 48),
             ('move', 554, 52), ('run', waves[11]+789, 48)]
    cmd = [ffmpeg, '-nostdin', '-loglevel', 'error', '-y', '-filter_complex_threads', '2']
    filters = []
    for i, (take, start, count) in enumerate(shots):
        cmd.extend(['-threads', '2', '-ss', f'{start/FPS:.8f}', '-t', f'{(count+1)/FPS:.8f}',
                    '-i', str(RELEASE/TAKES[take][0])])
        filters.extend([
            f'[{i}:v]trim=end_frame={count},setpts=PTS-STARTPTS,fps=15,'
            f'scale=608:-2:flags=lanczos,setsar=1,split[g{i}][t{i}]',
            f'[t{i}]palettegen=stats_mode=diff:reserve_transparent=1:max_colors=192[p{i}]',
            f'[g{i}][p{i}]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle[v{i}]'
        ])
    streams = ''.join(f'[v{i}]' for i in range(len(shots)))
    filters.append(f'{streams}concat=n={len(shots)}:v=1:a=0[gif]')
    path = ROOT/'docs'/'media'/'living-underworld.gif'
    cmd.extend(['-filter_complex',';'.join(filters),'-map','[gif]','-loop','0','-an','-r','15',str(path)])
    sp.run(cmd, check=True)
    print(path, f'({path.stat().st_size:,} bytes)')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cues', type=Path, default=BIN, help='Directory with the five take*.tsv files')
    parser.add_argument('--readme-loop', action='store_true', help='Export only the gameplay GIF')
    args = parser.parse_args()
    ffmpeg = shutil.which('ffmpeg')
    probe = shutil.which('ffprobe')
    if not ffmpeg or not probe:
        raise RuntimeError('FFmpeg and ffprobe must be on PATH.')
    cues = {}
    for take, (movie, sheet) in TAKES.items():
        if not (RELEASE/movie).is_file() or not (args.cues/sheet).is_file():
            raise RuntimeError(f'Record {movie} and {sheet} with record.py first.')
        cues[take] = read_cues(args.cues/sheet)
        check_recording(probe, RELEASE/movie, cues[take][0])
    shots, effects = edit_list(cues)
    if args.readme_loop:
        readme_loop(ffmpeg, cues)
    else:
        render(ffmpeg, shots, music(shots, effects))
        print(OUT)


if __name__ == '__main__':
    main()
