"""Record the native game's 60 fps test run. Requires the built game, NumPy and FFmpeg.
Pixels stream from the swap chain. The engine is muted during accelerated capture.
Render the score and effects from the game's per-frame cue sheet at their original rate.
"""
from pathlib import Path
import argparse
import os
import re
import subprocess as sp
import shutil
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
VERSION=re.search(r'project\(AshenVow VERSION ([\d.]+)',(ROOT/'CMakeLists.txt').read_text(encoding='utf-8')).group(1)
RELEASE=ROOT/'release'/('v'+VERSION)
BIN=ROOT/'bin'
SOUNDS=ROOT/'assets'/'audio'
TAKE=ROOT/'build'/'take.mp4'
FFMPEG=shutil.which("ffmpeg")
SR=32000
FPS=60

def take(width,height,frames,hero=False,talons=False,footwork=False,ultra=False,cast=False):
    cmd=[str(BIN/'AshenVow.exe'),'--qa','--film',f'--width={width}',f'--height={height}']
    if cast:
        cmd.extend(['--bestiary','--ultra'])
    elif footwork:
        cmd.extend(['--movement-reel','--ultra'])
        frames=frames or 1218
    elif hero:
        cmd.extend(['--hero-reel','--ultra'])
        if talons:cmd.append('--talons')
        frames=frames or (1098 if talons else 1458)  # 18 or 24 seconds plus 18 startup frames
    elif ultra:
        cmd.append('--ultra')
    if frames:cmd.append(f'--frames={frames}')
    encode=[FFMPEG,'-nostdin','-hide_banner','-y','-loglevel','error','-f','rawvideo',
            '-pixel_format','rgba','-video_size',f'{width}x{height}','-framerate',str(FPS),'-i','pipe:0',
            '-vf','scale=out_color_matrix=bt709:out_range=tv,format=yuv420p',
            '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
            '-c:v','libx264','-preset','medium','-crf','17','-maxrate','13000k','-bufsize','19500k',
            '-g','120','-an',str(TAKE)]
    with sp.Popen(encode,stdin=sp.PIPE,creationflags=sp.CREATE_NO_WINDOW) as sink:
        result=sp.run(cmd,cwd=BIN,stdout=sink.stdin,creationflags=sp.CREATE_NO_WINDOW)
        sink.stdin.close()
        if result.returncode:
            raise RuntimeError((BIN/'run.txt').read_text(errors='replace')[:540])
        if sink.wait():
            raise RuntimeError('Video encoding failed')

def read(path,channels):
    data=sp.check_output([FFMPEG,'-nostdin','-loglevel','error','-i',str(path),'-ar',str(SR),
                          '-ac',str(channels),'-f','f32le','pipe:1'])
    return np.frombuffer(data,'<f4').reshape(-1,channels)

def soundtrack(start,hero=False,talons=False,footwork=False,cast=False):
    music=[]
    cues=[]
    sheet=BIN/('take-cast.tsv' if cast else 'take-motion.tsv' if footwork else 'take-talons.tsv' if talons else 'take-hero.tsv' if hero else 'take.tsv')
    for line in sheet.read_text().splitlines():
        frame,name,*data=line.split()
        if name=='bed':
            music.append(list(map(float,data)))
        else:
            cues.append((int(frame)-1,name,float(data[0]),float(data[1])))
    gains=np.array(music,dtype='f')
    length=round(len(gains)*SR/FPS)
    t=np.arange(length)*FPS/SR
    times=np.arange(len(gains))
    mix=np.zeros((length,2),dtype='f')
    beds=('oath','war','avar','abyss','eclipse','caldera','falls','breeze')
    levels=(gains[:,len(beds):]*.1)**2
    for i,name in enumerate(beds):
        music=read(SOUNDS/(name+'.ogg'),2)
        volume=np.interp(t,times,gains[:,i]*levels[:,int(i>=5)])
        mix+=np.resize(music,(length,2))*volume[:,None]
    sounds={name:read(SOUNDS/(name+'.wav'),1) for name in sorted({cue[1] for cue in cues})}
    for frame,name,volume,x in cues:
        i=round(frame*SR/FPS)
        snd=sounds[name][:length-i]
        # Center local foley and spread distant enemy sounds across the stereo field.
        pan=np.clip(x*.085,-.79,.79)
        balance=np.sqrt(np.array([[.5-.5*pan,.5+.5*pan]]))
        mix[i:i+len(snd)]+=snd*balance*volume*levels[frame,1]
    mix=mix[round((start-1)*SR/FPS):]*.89
    mix[:3200]*=np.linspace(0,1,3200)[:,None]
    fade=min(len(mix),int(SR*.61))
    mix[-fade:]*=np.linspace(1,0,fade)[:,None]
    peak=float(np.max(np.abs(mix)))
    rms=float(np.sqrt(np.mean(mix**2)))
    print(f'{len(cues)} sound cues, peak {peak:.3f}, RMS {rms:.4f}, {len(mix)/SR:.2f} seconds')
    mix*=min(1.48,.93/max(.001,peak))
    return mix.astype('<f4').tobytes()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--width',type=int,default=1600)
    parser.add_argument('--height',type=int,default=900)
    parser.add_argument('--ultra',action='store_true',help='Use native scene resolution and 4x MSAA for the full run')
    cuts=parser.add_mutually_exclusive_group()
    cuts.add_argument('--cast',action='store_true',help='22 second Bestiary tour of all eleven new characters')
    cuts.add_argument('--hero',action='store_true',help='24 second Armory, combat and photo mode take')
    cuts.add_argument('--talons',action='store_true',help='18 second Rose Talons preview and fight')
    cuts.add_argument('--footwork',action='store_true',help='20 second movement reel across all three realms')
    parser.add_argument('--frames',type=int,default=0,help='Shortened test take in the build directory')
    args=parser.parse_args()
    if args.talons:args.hero=True
    if not FFMPEG or os.name!='nt':
        raise RuntimeError('Run on Windows with ffmpeg.exe on PATH')
    if not (BIN/'AshenVow.exe').is_file():
        raise RuntimeError('Run Build.bat before recording')
    if args.frames and args.frames<80:
        raise ValueError('Specify at least 80 frames')
    take(args.width,args.height,args.frames,args.hero,args.talons,args.footwork,args.ultra,args.cast)
    info=(BIN/'run.txt').read_text(errors='replace')
    print(info[:info.index('Created GraphicsDevice')])
    start=int(re.search(r'Video starts at (\d+)',info).group(1))
    if not args.frames and not (args.hero or args.footwork or args.cast) and not re.search(r'Wave 12 kills [0-9]+ hp [1-9][0-9]* result 1', info):
        raise RuntimeError('Test player missed the victory')
    audio=soundtrack(start,args.hero,args.talons,args.footwork,args.cast)
    name=('AshenVow-Cast.mp4' if args.cast else 'AshenVow-Footwork.mp4' if args.footwork else 'AshenVow-Talons.mp4' if args.talons
          else 'AshenVow-Hero.mp4' if args.hero else 'AshenVow-Descent-gameplay.mp4')
    out=ROOT/'build'/'review.mp4' if args.frames else RELEASE/name
    out.parent.mkdir(exist_ok=True,parents=True)
    sp.run([FFMPEG,'-nostdin','-hide_banner','-loglevel','error','-y','-i',str(TAKE),
            '-f','f32le','-ar',str(SR),'-ac','2','-i','pipe:0','-c:v','copy','-c:a','aac',
            '-b:a','192k','-movflags','+faststart',str(out)],input=audio,check=True)
    print(out)
if __name__=='__main__':
    main()
