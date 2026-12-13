"""Optional offline step. Rebuild the sixteen contact-synchronized hero takes.

Run with the MotionBricks baker's Python environment. A normal build starts
from the checked-in Wicked scene. Inputs are procedural poses in art/steps.json.
The five original takes, rest transforms, mesh and materials stay untouched.
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys

import numpy as np
from scipy.interpolate import CubicSpline

ROOT = Path(__file__).resolve().parents[1]
HERO = ROOT / 'assets/characters/hero/character_all_anims.glb'
DIRECTIONS = ('F', 'FR', 'R', 'BR', 'B', 'BL', 'L', 'FL')
NAMES = ['Stride_' + d for d in DIRECTIONS] + ['Pace_' + d for d in DIRECTIONS]


def align(contacts, walk):
    """Match both support phases, including asymmetric side steps."""
    cycles = 4
    period = (len(contacts) - 1) // cycles
    if period * cycles + 1 != len(contacts) or period < 12:
        raise ValueError('Expected four complete cycles sampled at 30 Hz')
    # Circular means handle the right contact straddling a cycle boundary.
    weights = contacts[1:].reshape(cycles, period, 2, 2).mean((0, 3))
    wave = np.exp(2j * np.pi * np.arange(1, period + 1) / period)
    left, right = np.angle(wave @ weights) / (2 * np.pi)
    span = (left - right) % 1
    if not .30 < span < .70:
        raise ValueError('Ambiguous footfall order')
    count, load = (30, .245) if walk else (18, .135)
    beat = np.arange(count) / count - load
    # Retiming is periodic and has a continuous derivative at both contacts.
    phase = right + beat + (span - .5) * np.sin(np.pi * beat) ** 2

    def loop(values, rotation):
        v = values.astype(np.float64)
        if rotation:
            v[np.sum(v * v[0], axis=1) < 0] *= -1
        else:
            # Remove only net ground travel. Keep pelvic sway and suspension.
            v[:, (0, 2)] -= np.linspace(v[0, (0, 2)], v[-1, (0, 2)], len(v))
        v = np.average(v[:-1].reshape(cycles, period, -1), axis=0, weights=[1, 3, 3, 1])
        if not rotation:
            v[:, (0, 2)] -= v[:, (0, 2)].mean(0)
        spline = CubicSpline(np.arange(period + 1), np.vstack((v, v[:1])), bc_type='periodic')
        data = spline((phase % 1) * period)
        if rotation:
            data /= np.linalg.norm(data, axis=1, keepdims=True)
        return np.vstack((data, data[0]))
    return count, loop


def add(gltf, blob, data, kind):
    raw = np.asarray(data, dtype='<f4').tobytes()
    if not np.isfinite(data).all() or len(blob) % 4:
        raise ValueError('Invalid data or alignment')
    view = len(gltf['bufferViews'])
    gltf['bufferViews'].append(dict(buffer=0, byteLength=len(raw), byteOffset=len(blob)))
    blob.extend(raw)
    a = dict(bufferView=view, componentType=5126, count=len(data), type=kind)
    if kind == 'SCALAR':
        a.update(min=[0.0], max=[float(np.float32(data[-1]))])
    gltf['accessors'].append(a)
    return len(gltf['accessors']) - 1


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--scripts', type=Path, required=True, help='Directory with motionbricks_bake.py')
    parser.add_argument('--work', type=Path, default=ROOT / 'build/steps')
    parser.add_argument('--source', type=Path, default=HERO)
    parser.add_argument('--reuse', action='store_true', help='Repack existing validated .npz and .glb pairs')
    args = parser.parse_args()
    scripts = args.scripts.resolve()
    sys.path.insert(0, str(scripts))
    from motionbricks_bake import load_glb, save_glb, read_accessor

    def baker(*params):
        subprocess.run([sys.executable, scripts / 'motionbricks_bake.py', *params], check=True)

    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    gltf, blob = load_glb(args.source)
    # This file only appends animation data. Refuse to truncate other edits.
    meta = gltf.setdefault('extras', {})
    if 'vowSteps' in meta:
        first, views, size, last, end, total = meta['vowSteps']
        if ([a['name'] for a in gltf['animations'][5:]] != NAMES
                or (len(gltf['accessors']), len(gltf['bufferViews']), len(blob)) != (last, end, total)):
            raise ValueError('Use the original five-take source after editing the GLB')
        del gltf['animations'][5:], gltf['accessors'][first:], gltf['bufferViews'][views:], blob[size:]
    if [a['name'] for a in gltf['animations']] != ['Idle', 'Walk', 'Walk (Alt)', 'Run', 'Attack']:
        raise ValueError('Unexpected skeleton source')
    begin = [len(gltf['accessors']), len(gltf['bufferViews']), len(blob)]
    recipes = json.loads((ROOT / 'art/steps.json').read_text(encoding='utf8'))
    for i, name in enumerate(NAMES):
        spec = recipes[name]
        stem = spec['take']
        path, npz, source = (work / (stem + ext) for ext in ('.json', '.npz', '.glb'))
        if not args.reuse:
            path.write_text(json.dumps(spec['recipe'], indent=2), encoding='utf8')
            baker('synthesize', '--recipe', path, '--cycles', '4', '--out', npz)
            baker('retarget', '--input-npz', npz, '--target-glb', args.source.resolve(),
                  '--out-glb', source, '--clip-name', stem, '--mode', 'both', '--finger-curl', 'relaxed')
            for variant in ('_InPlace', '_RootMotion'):
                baker('validate', source, '--clip', stem + variant)
        elif json.loads(path.read_text(encoding='utf8')) != spec['recipe']:
            raise ValueError('Stale recipe for ' + name)
        with np.load(npz) as data:
            count, loop = align(data['foot_contacts'], i >= 8)
        src, raw = load_glb(source)
        if src['nodes'] != gltf['nodes']:
            raise ValueError('Rig changed for ' + name)
        take = next(a for a in src['animations'] if a['name'] == stem + '_RootMotion')
        times = add(gltf, blob, np.arange(count + 1) / 30, 'SCALAR')
        samplers = []
        for channel in take['channels']:
            target = channel['target']
            if channel['sampler'] != len(samplers) or target['path'] not in ('rotation', 'translation'):
                raise ValueError('Unexpected channel layout')
            idx = take['samplers'][channel['sampler']]['output']
            rotation = target['path'] == 'rotation'
            keys = loop(read_accessor(src, raw, idx), rotation)
            output = add(gltf, blob, keys, 'VEC4' if rotation else 'VEC3')
            samplers.append(dict(input=times, output=output, interpolation='LINEAR'))
        gltf['animations'].append(dict(name=name, channels=take['channels'], samplers=samplers))
    meta['vowSteps'] = begin + [len(gltf['accessors']), len(gltf['bufferViews']), len(blob)]
    dest = work / HERO.name
    if dest == args.source.resolve():
        raise ValueError('Use a separate work directory')
    save_glb(dest, gltf, blob)
    for name in NAMES:
        baker('validate', dest, '--clip', name)
    print(f'Inspect {dest} before copying it to {HERO}')


if __name__ == '__main__':
    main()
