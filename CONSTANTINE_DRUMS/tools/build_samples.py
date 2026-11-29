"""CONSTANTINE DRUMS - builds the embedded sample library.

Usage:  python -E -P build_samples.py <VCSL download dir> <out dir>

The VCSL download dir holds the CC0 recordings of the Versilian Community Sample Library
(github.com/sgossner/VCSL) saved as "<folder path with / replaced by __>". Every sound of the plug-in is
cut from those recordings (cleaned, trimmed, tuned, level-matched) except the karkabou and the 808 kick,
which are synthesised here. Output: mono 44.1 kHz 16-bit FLAC files + sounds.json (velocity layers x
round robins per sound), embedded into the plug-in by CMake.
"""
import json, os, sys, glob
import numpy as np, soundfile as sf
from scipy import signal

SR = 44100
rng = np.random.default_rng(1962)


# ---------------------------------------------------------------- helpers
def load(src_dir, name):
    hits = [p for p in glob.glob(os.path.join(src_dir, '*')) if p.endswith('__' + name)]
    if not hits:
        raise SystemExit('missing source ' + name)
    x, sr = sf.read(hits[0], always_2d=True)
    x = x.mean(1)
    if sr != SR:
        g = np.gcd(sr, SR)
        x = signal.resample_poly(x, SR // g, sr // g)
    return x


def onset_trim(x, pre=0.0015):
    pk = np.abs(x).max() + 1e-12
    on = int(np.argmax(np.abs(x) > pk * 0.04))
    on = max(0, on - int(pre * SR))
    return x[on:]


def tail_trim(x, max_len, floor_db=-62.0, fade=0.03):
    pk = np.abs(x).max() + 1e-12
    env = np.abs(x) > pk * 10 ** (floor_db / 20)
    end = len(x) - int(np.argmax(env[::-1])) if env.any() else len(x)
    end = min(end, int(max_len * SR))
    x = x[:end].copy()
    n = min(len(x), int(fade * SR))
    if n > 0:
        x[-n:] *= np.cos(np.linspace(0, np.pi / 2, n)) ** 2
    return x


def pitch(x, semis):
    if abs(semis) < 1e-3:
        return x
    r = 2 ** (semis / 12.0)
    n = int(len(x) / r)
    return signal.resample(x, n) if n < 400000 else np.interp(np.arange(n) * r, np.arange(len(x)), x)


def biquad(kind, f, q=0.707, gain_db=0.0):
    A = 10 ** (gain_db / 40)
    w = 2 * np.pi * f / SR
    c, s = np.cos(w), np.sin(w)
    al = s / (2 * q)
    if kind == 'hp':
        b = [(1 + c) / 2, -(1 + c), (1 + c) / 2]; a = [1 + al, -2 * c, 1 - al]
    elif kind == 'lp':
        b = [(1 - c) / 2, 1 - c, (1 - c) / 2]; a = [1 + al, -2 * c, 1 - al]
    elif kind == 'peak':
        b = [1 + al * A, -2 * c, 1 - al * A]; a = [1 + al / A, -2 * c, 1 - al / A]
    elif kind == 'lowshelf':
        sq = 2 * np.sqrt(A) * al
        b = [A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq)]
        a = [(A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq]
    elif kind == 'highshelf':
        sq = 2 * np.sqrt(A) * al
        b = [A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq)]
        a = [(A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq]
    else:
        raise ValueError(kind)
    return np.array(b) / a[0], np.array(a) / a[0]


def eq(x, bands):
    for band in bands:
        b, a = biquad(*band)
        x = signal.lfilter(b, a, x)
    return x


def env_follow(x, ms=8.0):
    k = np.exp(-1.0 / (ms * 0.001 * SR))
    return signal.lfilter([1 - k], [1, -k], np.abs(x))


def buzz(x, amount, lo=1800, hi=7000, seed=0):
    """Gut snare rattle of a bendir: noise grains gated by the skin's motion."""
    r = np.random.default_rng(seed)
    n = r.standard_normal(len(x))
    b, a = signal.butter(2, [lo / (SR / 2), hi / (SR / 2)], 'band')
    n = signal.lfilter(b, a, n)
    e = env_follow(x, 12.0)
    e = e / (e.max() + 1e-12)
    grains = 0.55 + 0.45 * np.sign(np.sin(2 * np.pi * np.cumsum(70 + 40 * r.random(len(x))) / SR))
    y = n * e ** 1.3 * grains
    return x + amount * y / (np.abs(y).max() + 1e-12) * np.abs(x).max()


def sat(x, drive):
    return np.tanh(x * drive) / np.tanh(drive)


def room(x, amount, t60=0.35, seed=0):
    """Tiny baked room so dry hits sound like a player, not a close mic in a box."""
    r = np.random.default_rng(seed)
    n = int(t60 * SR)
    ir = r.standard_normal(n) * np.exp(-6.9 * np.arange(n) / n)
    b, a = signal.butter(1, 5000 / (SR / 2))
    ir = signal.lfilter(b, a, ir)
    ir[: int(0.004 * SR)] = 0
    wet = signal.fftconvolve(x, ir)[: len(x) + n]
    wet = np.pad(wet, (0, len(x) + n - len(wet)))
    wet /= np.abs(wet).max() + 1e-12
    y = np.concatenate([x, np.zeros(n)])
    return y + amount * wet * np.abs(x).max()


def rms_attack(x, ms=60):
    seg = x[: int(ms * 0.001 * SR)]
    return np.sqrt(np.mean(seg ** 2)) + 1e-12


# ---------------------------------------------------------------- synthesised sounds
def karkabou(closed, vel, seed):
    """Iron castanets (qraqeb): two pairs of plates clack, the second pair a few ms later."""
    r = np.random.default_rng(seed)
    n = int((0.09 if closed else 0.32) * SR)
    t = np.arange(n) / SR
    y = np.zeros(n)
    for pair in range(2):
        off = int((0.0 if pair == 0 else r.uniform(0.004, 0.011)) * SR)
        amp = 1.0 if pair == 0 else r.uniform(0.45, 0.75)
        modes = r.uniform(2200, 9800, 9) * (1 + 0.02 * pair)
        for f in modes:
            d = r.uniform(0.012, 0.03) if closed else r.uniform(0.04, 0.13)
            ph = r.uniform(0, 2 * np.pi)
            tt = t[: n - off]
            y[off:] += amp * r.uniform(0.3, 1.0) * np.sin(2 * np.pi * f * tt + ph) * np.exp(-tt / d)
        click = r.standard_normal(int(0.003 * SR)) * np.exp(-np.arange(int(0.003 * SR)) / (0.0006 * SR))
        y[off: off + len(click)] += amp * 2.5 * click
    b, a = signal.butter(2, 1500 / (SR / 2), 'high')
    y = signal.lfilter(b, a, y)
    y = y / np.abs(y).max() * (0.5 + 0.5 * vel)
    return y


def kick808(vel, seed, decay=0.9, f_hi=130.0, f_lo=47.0):
    r = np.random.default_rng(seed)
    n = int((decay + 0.25) * SR)
    t = np.arange(n) / SR
    f = f_lo + (f_hi - f_lo) * np.exp(-t / 0.045)
    ph = 2 * np.pi * np.cumsum(f) / SR + r.uniform(-0.05, 0.05)
    y = np.sin(ph) * np.exp(-t / (decay * 0.42))
    y += 0.25 * r.standard_normal(n) * np.exp(-t / 0.002)
    y = sat(y, 1.6)
    return y / np.abs(y).max() * (0.55 + 0.45 * vel)


def trap_clap(vel, seed):
    r = np.random.default_rng(seed)
    n = int(0.45 * SR)
    t = np.arange(n) / SR
    e = np.zeros(n)
    for k, off in enumerate([0.0, 0.009, 0.019, 0.028]):
        i = int(off * SR)
        e[i:] += (0.8 if k < 3 else 1.0) * np.exp(-(t[: n - i]) / (0.006 if k < 3 else 0.11))
    nz = r.standard_normal(n)
    b, a = signal.butter(2, [900 / (SR / 2), 7000 / (SR / 2)], 'band')
    y = signal.lfilter(b, a, nz) * e
    return y / np.abs(y).max() * (0.55 + 0.45 * vel)


# ---------------------------------------------------------------- the library
V = 'Membranophones__Struck Membranophones__'
I = 'Idiophones__Struck Idiophones__'


def darb(stroke):
    return [[f'Darbuka_{stroke}_hit_vl1_rr1.wav', f'Darbuka_{stroke}_hit_vl1_rr2.wav'],
            [f'Darbuka_{stroke}_hit_vl2_rr1.wav', f'Darbuka_{stroke}_hit_vl2_rr2.wav']]


# Each sound: layers (soft -> loud) of round robins, then processing.
SOUNDS = {
    # --- Derbouka (goblet drum, metal body): VCSL Darbuka strokes 1..5
    'derbouka_dum':   dict(layers=darb(1), tail=0.9, eq=[('hp', 45), ('peak', 320, 1.0, -2.0)]),
    'derbouka_tek':   dict(layers=darb(2), tail=0.45, eq=[('hp', 120), ('highshelf', 6000, 0.7, 1.5)]),
    'derbouka_ka':    dict(layers=darb(3), tail=0.4, eq=[('hp', 140)]),
    'derbouka_slap':  dict(layers=darb(4), tail=0.5, eq=[('hp', 90)]),
    'derbouka_pop':   dict(layers=darb(5), tail=0.5, eq=[('hp', 90)]),
    # Clay derbouka of the chaabi / andalous orchestra: warmer, a bit lower, softer skin
    'clay_dum':       dict(layers=darb(1), tail=0.8, semis=-1.5, eq=[('hp', 45), ('lp', 6500), ('lowshelf', 180, 0.7, 2.0)], room=0.12),
    'clay_tek':       dict(layers=darb(2), tail=0.4, semis=-1.0, eq=[('hp', 110), ('lp', 7500), ('peak', 2500, 1.2, -2.0)], room=0.12),
    'clay_ka':        dict(layers=darb(3), tail=0.35, semis=-1.0, eq=[('hp', 120), ('lp', 7000)], room=0.12),
    # --- Bendir (frame drum with a gut snare): VCSL Frame Drum + snare rattle
    'bendir_dum':     dict(layers=[['HDrumL_Hit_v2_rr1_Sum.wav', 'HDrumL_Hit_v2_rr2_Sum.wav'],
                                   ['HDrumL_Hit_v3_rr1_Sum.wav', 'HDrumL_Hit_v3_rr2_Sum.wav']],
                           tail=1.3, eq=[('hp', 40)], buzz=0.22),
    'bendir_tak':     dict(layers=[['HDrumS_Hit_v2_rr1_Sum.wav', 'HDrumS_Hit_v2_rr2_Sum.wav'],
                                   ['HDrumS_Hit_v3_rr1_Sum.wav', 'HDrumS_Hit_v3_rr2_Sum.wav']],
                           tail=0.9, eq=[('hp', 90)], buzz=0.3),
    'bendir_mute':    dict(layers=[['HDrumL_HitMuted_v2_rr1_Sum.wav', 'HDrumL_HitMuted_v2_rr2_Sum.wav'],
                                   ['HDrumL_HitMuted_v3_rr1_Sum.wav', 'HDrumL_HitMuted_v3_rr2_Sum.wav']],
                           tail=0.5, eq=[('hp', 50)], buzz=0.12),
    'bendir_edge':    dict(layers=[['HDrumS_HitMuted_v2_rr1_Sum.wav', 'HDrumS_HitMuted_v2_rr2_Sum.wav'],
                                   ['HDrumS_HitMuted_v3_rr1_Sum.wav', 'HDrumS_HitMuted_v3_rr2_Sum.wav']],
                           tail=0.45, eq=[('hp', 150)], buzz=0.25),
    # --- Tar (frame drum with cymbals): VCSL tambourines
    'tar_hit':        dict(layers=[['Tamb1_Hit_v1_rr1_Mid.wav', 'Tamb2_Hit_v1_rr1_Mid.wav'],
                                   ['Tamb1_Hit_v2_rr1_Mid.wav', 'Tamb2_Hit_v2_rr2_Mid.wav']],
                           tail=0.8, eq=[('hp', 200), ('peak', 9000, 0.8, -2.5)]),
    'tar_shake':      dict(layers=[['Tamb1_Shake_rr1_Mid.wav', 'Tamb1_Shake_rr2_Mid.wav', 'Tamb2_Shake_rr3_Mid.wav', 'Tamb2_Shake_rr4_Mid.wav']],
                           tail=0.6, eq=[('hp', 300), ('peak', 9000, 0.8, -2.5)]),
    'tar_roll':       dict(layers=[['Tamb1_Roll_v3_rr1_Mid.wav', 'Tamb2_Roll_v3_rr1_Mid.wav']],
                           tail=1.6, fade=0.5, eq=[('hp', 300), ('peak', 9000, 0.8, -3.0)]),
    # --- Hands
    'clap':           dict(layers=[['SoloClap_vl1.wav', 'SoloClap_vl2.wav'], ['SoloClap_vl3.wav', 'SoloClap_vl4.wav']],
                           tail=0.35, eq=[('hp', 250)], room=0.18),
    'claps_group':    dict(layers=[['Clap_rr1.wav', 'Clap_rr2.wav', 'Clap_rr3.wav', 'Clap_rr4.wav', 'Clap_rr5.wav', 'Clap_rr6.wav']],
                           tail=0.5, eq=[('hp', 200), ('peak', 6500, 0.8, -2.0)], group=3, room=0.25),
    # --- Tbel / Ganga (double-headed bass drum, stick + switch)
    'tbel_dum':       dict(layers=[['bassdrum_hit_mp1.wav', 'bassdrum_hit_mp2.wav'], ['bassdrum_hit_mf1.wav', 'bassdrum_hit_mf2.wav'],
                                   ['bassdrum_hit_f.wav', 'bassdrum_hit_ff.wav']],
                           tail=1.2, fade=0.35, semis=2.0, eq=[('hp', 35), ('peak', 110, 1.0, 3.0), ('peak', 2500, 1.0, 3.0)]),
    'tbel_tak':       dict(layers=[['RopeSnare_low_ns_Main_vl1_rr2.wav', 'RopeSnare_low_ns_Main_vl1_rr3.wav'],
                                   ['RopeSnare_low_ns_Main_vl2_rr1.wav', 'RopeSnare_low_ns_Main_vl2_rr2.wav'],
                                   ['RopeSnare_low_ns_Main_vl3_rr1.wav', 'RopeSnare_low_ns_Main_vl3_rr2.wav']],
                           tail=0.35, fade=0.1, eq=[('hp', 180), ('peak', 3000, 1.0, 2.0)]),
    # --- Guellal (long single-headed drum of the Sahara): low conga tones, tuned down
    'guellal_dum':    dict(layers=[['Tumba_HitN_v2_rr1_Sum.wav', 'Tumba_HitN_v2_rr2_Sum.wav'], ['Tumba_HitN_v4_rr1_Sum.wav', 'Tumba_HitN_v4_rr2_Sum.wav']],
                           tail=0.9, semis=-5.0, eq=[('hp', 40), ('lowshelf', 150, 0.7, 2.5)], room=0.1),
    'guellal_tak':    dict(layers=[['Conga_HitFM_v1_rr1_Sum.wav', 'Conga_HitFM_v1_rr2_Sum.wav'], ['Conga_HitFM_v2_rr1_Sum.wav', 'Conga_HitFM_v2_rr2_Sum.wav']],
                           tail=0.5, semis=-3.0, eq=[('hp', 90)], room=0.1),
    'tinde':          dict(layers=[['HDrumL_HitMuted_v2_rr1_Sum.wav', 'HDrumL_HitMuted_v2_rr2_Sum.wav'],
                                   ['HDrumL_HitMuted_v3_rr1_Sum.wav', 'HDrumL_HitMuted_v3_rr2_Sum.wav']],
                           tail=0.6, semis=-4.0, eq=[('hp', 35), ('lowshelf', 120, 0.7, 3.0), ('lp', 5000)], room=0.15),
    # --- Pop rai percussion (80s/90s productions used congas and wood blocks next to the derbouka)
    'conga_open':     dict(layers=[['Conga_HitN_v1_rr1_Sum.wav', 'Conga_HitN_v1_rr2_Sum.wav'], ['Conga_HitN_v3_rr1_Sum.wav', 'Conga_HitN_v3_rr2_Sum.wav']],
                           tail=0.7, eq=[('hp', 70)]),
    'conga_high':     dict(layers=[['Quinto_HitN_v1_rr1_Sum.wav', 'Quinto_HitN_v1_rr2_Sum.wav'], ['Quinto_HitN_v3_rr1_Sum.wav', 'Quinto_HitN_v3_rr2_Sum.wav']],
                           tail=0.6, eq=[('hp', 90)]),
    'conga_slap':     dict(layers=[['Quinto_HitFM1_v1_rr1_Sum.wav', 'Quinto_HitFM1_v1_rr2_Sum.wav'], ['Quinto_HitFM1_v2_rr1_Sum.wav', 'Quinto_HitFM1_v2_rr2_Sum.wav']],
                           tail=0.4, eq=[('hp', 120)]),
    'wood':           dict(layers=[['wood_click_pp_rr1.wav', 'wood_click_pp_rr2.wav'], ['wood_click_f_rr1.wav', 'wood_click_f_rr2.wav']],
                           tail=0.25, eq=[('hp', 300)]),
    'zil':            dict(layers=[['Fing_Cymb.wav']], tail=1.4, fade=0.6, eq=[('hp', 1200)]),
    'shaker':         dict(layers=[['Mid_ShakerDouble_Down_rr1.wav', 'Mid_ShakerDouble_Down_rr2.wav', 'Mid_ShakerDouble_Up_rr1.wav', 'Mid_ShakerDouble_Up_rr2.wav']],
                           tail=0.3, eq=[('hp', 400)]),
    # --- Drum kit (modern rai, wedding orchestras, producer styles)
    'kick':           dict(layers=[['BDrumNew_hit_v5_rr1_Sum.wav', 'BDrumNew_hit_v5_rr2_Sum.wav'], ['BDrumNew_hit_v7_rr1_Sum.wav', 'BDrumNew_hit_v7_rr2_Sum.wav']],
                           tail=0.55, fade=0.2, semis=3.0, eq=[('hp', 30), ('peak', 65, 1.2, 4.0), ('peak', 350, 1.0, -5.0), ('peak', 3500, 1.0, 5.0)], drive=1.8),
    'snare':          dict(layers=[['Snare2_HitSN_v5_rr1_Mid.wav', 'Snare2_HitSN_v5_rr2_Mid.wav'], ['Snare2_HitSN_v7_rr1_Mid.wav', 'Snare2_HitSN_v7_rr2_Mid.wav'],
                                   ['Snare2_HitSN_v9_rr1_Mid.wav', 'Snare2_HitSN_v9_rr2_Mid.wav']],
                           tail=0.5, fade=0.15, eq=[('hp', 90), ('peak', 200, 1.0, 2.0)], room=0.15),
    'rim':            dict(layers=[['Snare2_stick_v1_rr1_Mid.wav', 'Snare2_stick_v1_rr2_Mid.wav']], tail=0.25, eq=[('hp', 250)]),
    'hat_closed':     dict(layers=[['HiHat_HitC_v1_rr1_Mid.wav', 'HiHat_HitC_v1_rr2_Mid.wav'], ['HiHat_HitC_v3_rr1_Mid.wav', 'HiHat_HitC_v3_rr2_Mid.wav'],
                                   ['HiHat_HitC_v4_rr1_Mid.wav', 'HiHat_HitC_v4_rr2_Mid.wav']],
                           tail=0.25, fade=0.08, eq=[('hp', 500)]),
    'hat_open':       dict(layers=[['HiHat_HitO_rr1_Mid.wav', 'HiHat_HitO_rr2_Mid.wav']], tail=0.9, fade=0.3, eq=[('hp', 450)]),
    'crash':          dict(layers=[['susCymb1_hit_mp1.wav'], ['susCymb1_hit_f1.wav'], ['susCymb1_hit_fff1.wav']], tail=2.4, fade=1.0, eq=[('hp', 250)]),
}

SYNTH = {
    'karkabou_open':   lambda v, s: karkabou(False, v, s),
    'karkabou_closed': lambda v, s: karkabou(True, v, s),
    'kick_808':        lambda v, s: kick808(v, s),
    'clap_trap':       lambda v, s: trap_clap(v, s),
}

TARGET_RMS_DB = -17.0  # loudest layer, first 60 ms


def build_sound(src, name, d, seed):
    layers = []
    for li, files in enumerate(d['layers']):
        rr = []
        for fi, f in enumerate(files):
            if d.get('group'):
                # several players clapping together: 3 claps, a few ms apart, slightly detuned
                x = None
                for k in range(d['group']):
                    c = onset_trim(load(src, files[(fi + k) % len(files)]))
                    c = pitch(c, rng.uniform(-0.6, 0.6))
                    off = int(rng.uniform(0.0, 0.016) * SR) if k else 0
                    c = np.concatenate([np.zeros(off), c]) * (1.0 if k == 0 else rng.uniform(0.5, 0.8))
                    x = c if x is None else (np.pad(x, (0, max(0, len(c) - len(x)))) + np.pad(c, (0, max(0, len(x) - len(c)))))
            else:
                x = onset_trim(load(src, f))
            x = pitch(x, d.get('semis', 0.0))
            x = eq(x, d.get('eq', []))
            if d.get('buzz'):
                x = buzz(x, d['buzz'], seed=seed + li * 10 + fi)
            if d.get('drive'):
                x = sat(x / (np.abs(x).max() + 1e-12), d['drive'])
            if d.get('room'):
                x = room(x, d['room'], seed=seed + fi)
            x = onset_trim(x, pre=0.001)
            x = tail_trim(x, d['tail'], fade=d.get('fade', 0.03))
            rr.append(x)
        layers.append(rr)
    return layers


def level_layers(layers):
    # loudest layer at the target, softer layers keep their natural ratio, limited to 14 dB below
    top = np.mean([rms_attack(x) for x in layers[-1]])
    g = 10 ** (TARGET_RMS_DB / 20) / top
    out = []
    for li, rr in enumerate(layers):
        lvl = np.mean([rms_attack(x) for x in rr]) * g
        floor = 10 ** ((TARGET_RMS_DB - 14) / 20)
        extra = floor / lvl if lvl < floor else 1.0
        layer = []
        for x in rr:
            # keep round robins of one layer within 1 dB of each other
            y = x * g * extra * (lvl / (rms_attack(x) * g))
            layer.append(y)
        out.append(layer)
    pk = max(np.abs(x).max() for rr in out for x in rr)
    if pk > 0.97:
        out = [[x * 0.97 / pk for x in rr] for rr in out]
    return out


def main():
    src, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    for f in glob.glob(os.path.join(out, '*.flac')):
        os.remove(f)
    manifest = {}
    total = 0
    for si, (name, d) in enumerate(SOUNDS.items()):
        layers = level_layers(build_sound(src, name, d, 100 * si))
        manifest[name] = []
        for li, rr in enumerate(layers):
            files = []
            for ri, x in enumerate(rr):
                fn = f'{name}_v{li + 1}_r{ri + 1}.flac'
                sf.write(os.path.join(out, fn), x.astype(np.float32), SR, subtype='PCM_16')
                files.append(fn)
                total += os.path.getsize(os.path.join(out, fn))
            manifest[name].append(files)
    for name, fn in SYNTH.items():
        layers = []
        for li, v in enumerate([0.45, 1.0]):
            layers.append([fn(v, 1000 + li * 17 + r) for r in range(4)])
        layers = level_layers(layers)
        manifest[name] = []
        for li, rr in enumerate(layers):
            files = []
            for ri, x in enumerate(rr):
                f = f'{name}_v{li + 1}_r{ri + 1}.flac'
                sf.write(os.path.join(out, f), x.astype(np.float32), SR, subtype='PCM_16')
                files.append(f)
                total += os.path.getsize(os.path.join(out, f))
            manifest[name].append(files)
    with open(os.path.join(out, 'sounds.json'), 'w') as fp:
        json.dump(manifest, fp, indent=0)
    print(len(manifest), 'sounds,', sum(len(f) for l in manifest.values() for f in l), 'files,', round(total / 1e6, 2), 'MB')


if __name__ == '__main__':
    main()
