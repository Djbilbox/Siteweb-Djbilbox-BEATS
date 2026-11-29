"""ALGERIAN RHYTHMS - turns the rhythm book (styles.py) into the 13 patterns of every style.

Usage:  python gen_styles.py <out styles.json>

Per style: Intro 1-3, Main A-D, Fill 1-4, Break, Ending (like an arranger keyboard).
  Main A  the groove as written (core players)
  Main B  + the lead drummer's ornaments (ghost strokes, flams)
  Main C  + the extra players (plus=)
  Main D  everything, denser ornaments and a roll at the end of the phrase
  Fill 1  last beat rolled            Fill 2  second half: call and 16th roll, claps join
  Fill 3  a whole-bar call in unison  Fill 4  whole-bar crescendo roll
  Intro 1 count-in then the groove    Intro 2  bass drums only, then a roll    Intro 3  crescendo roll and calls
  Break   three unison hits then silence           Ending  groove, roll, and the final unison hit
"""
import json, os, sys, zlib, random
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from styles import FAMILIES, ROLES, KITS, STYLES

PPQ = 96
METERS = {  # steps per bar, ticks per step, steps per beat, bar length in quarter notes
    '2/4': (8, 24, 4), '4/4': (16, 24, 4), '3/4': (12, 24, 4), '6/8': (12, 24, 6), '12/8': (12, 48, 3),
}
KIT_ROLES = {
    # lead drummer for ornaments and fills (low, high, ghost), time keeper for intros, unison accent group
    'Chaabi':     dict(lead=('dum', 'tek', 'ka'), time='tar_jingle', accent=['dum', 'tar', 'claps', 'zil']),
    'Rai':        dict(lead=('dum', 'tek', 'ka'), time='hat', accent=['kick', 'crash', 'dum', 'claps']),
    'Kabyle':     dict(lead=('dum', 'tek', 'ka'), time='tar_jingle', accent=['bendir', 'dum', 'tar', 'claps']),
    'Zorna':      dict(lead=('tbel', 'tbel_tak', 'bendir_edge'), time='tar_jingle', accent=['tbel', 'bendir', 'dum', 'claps', 'zil']),
    'Diwane':     dict(lead=('tbel', 'tbel_tak', 'karkabou_closed'), time='karkabou_closed', accent=['tbel', 'karkabou', 'bendir', 'claps']),
    'Sahara':     dict(lead=('guellal', 'guellal_tak', 'bendir_edge'), time='clap', accent=['guellal', 'bendir', 'claps', 'karkabou']),
    'Andalusian': dict(lead=('dum', 'tek', 'ka'), time='tar_jingle', accent=['dum', 'tar', 'zil', 'bendir']),
    'Producer':   dict(lead=('dum', 'tek', 'ka'), time='hat', accent=['kick808', 'crash', 'claps', 'dum']),
}
VEL = {'upper': 96, 'lower': 50, 'accent': 120, 'soft': 72}
ORN_FAMILY = {'drb': 'ka', 'ben': 'bendir_edge', 'gll': 'guellal_tak', 'tbl': 'tbel_tak'}


def parse(text, fam, steps, nbars=2):
    """-> list of (step, sub, nsub, role, vel)"""
    letters = FAMILIES[fam]
    toks = []  # one per step: list of (role, vel, mult)
    mod = None
    for ch in text.replace('|', '').replace(' ', ''):
        if ch in '!~':
            mod = ch
            continue
        if ch == '.':
            toks.append(None)
        elif ch in '=3':
            if not toks or toks[-1] is None:
                raise SystemExit(f'"{ch}" without a stroke before it in {text}')
            r, v, _ = toks[-1]
            toks.append((r, int(v * 0.85), 2 if ch == '=' else 3))
        else:
            up = ch.upper()
            if up not in letters:
                raise SystemExit(f'unknown letter {ch} for {fam} in {text}')
            v = VEL['lower'] if ch.islower() else VEL['upper']
            if mod == '!':
                v = VEL['accent']
            elif mod == '~':
                v = VEL['soft']
            toks.append((letters[up], v, 1))
        mod = None
    total = steps * nbars
    if len(toks) * 2 in (steps, total) or (len(toks) * 2) % steps == 0 and len(toks) * 2 < total and steps % 2 == 0 and len(toks) * 2 <= steps:
        pass
    if len(toks) not in (steps, total) and len(toks) * 2 in (steps, total):
        toks = [t for tok in toks for t in (tok, None)]  # 8th-note writing
    if total % len(toks) != 0:
        raise SystemExit(f'line length {len(toks)} does not fit {steps} steps/bar: {text}')
    toks = toks * (total // len(toks))
    out = []
    for i, t in enumerate(toks):
        if t is None:
            continue
        r, v, mult = t
        for k in range(mult):
            out.append((i, k, mult, r, v if k == mult - 1 else int(v * 0.8)))
    return out


class Pat:
    def __init__(self, st, nbars):
        self.st = st
        self.steps, self.tps, self.spb = METERS[st['meter']]
        self.nbars = nbars
        self.hits = {}  # (step, sub, nsub, role) -> vel

    @property
    def n(self):
        return self.steps * self.nbars

    def add(self, step, role, vel, sub=0, nsub=1):
        if not (0 <= step < self.n):
            return
        key = (step, sub, nsub, role)
        self.hits[key] = max(self.hits.get(key, 0), max(1, min(127, int(vel))))

    def has(self, step, roles):
        return any(k[0] == step and k[3] in roles for k in self.hits)

    def clear_from(self, step):
        self.hits = {k: v for k, v in self.hits.items() if k[0] < step}

    def copy_from(self, other, src_from, src_to, dst_from):
        for (s, sub, nsub, r), v in other.hits.items():
            if src_from <= s < src_to:
                self.add(s - src_from + dst_from, r, v, sub, nsub)

    def events(self):
        st = self.st
        ev = []
        for (s, sub, nsub, r), v in self.hits.items():
            t = s * self.tps + (sub * self.tps) // nsub
            pos = s % self.spb
            if st['swing'] and self.spb == 4 and pos % 2 == 1 and nsub == 1:
                t += int(st['swing'] * self.tps * 0.5)
            if st['lilt'] and self.spb == 3 and pos == 1 and nsub == 1:
                t += int(st['lilt'] * self.tps)
            ev.append((t, r, v))
        ev.sort()
        return ev


def lead_roll(p, start, end, lead, v0=55, v1=115, subdiv=2):
    """alternating high/ghost strokes, crescendo; subdiv=2 -> 32nds"""
    low, high, ghost = lead
    n = (end - start) * subdiv
    for i in range(n):
        step, sub = start + i // subdiv, i % subdiv
        v = v0 + (v1 - v0) * i / max(1, n - 1)
        p.add(step, high if i % 2 == 0 else ghost, v, sub, subdiv)
    p.add(start, low, v0 + 20)


def ornaments(p, kit, prob, rnd, lead_fams):
    """ghost strokes after a stroke of the lead drum when the next step is free, flams on some strokes"""
    for fam in lead_fams:
        role = ORN_FAMILY[fam]
        if role not in kit['pads']:
            role = {'drb': 'tek', 'ben': 'bendir_tak', 'gll': 'guellal_tak', 'tbl': 'tbel_tak'}[fam]
        if role not in kit['pads']:
            continue
        fam_roles = set(FAMILIES[fam].values())
        occupied = {k[0] for k in p.hits if k[3] in fam_roles}
        for s in range(p.n):
            if s in occupied or (s + 1) % p.spb == 0 and False:
                continue
            if (s - 1) in occupied and rnd.random() < prob:
                p.add(s, role, rnd.randint(38, 58))
        # flams: a ghost 32nd just before some backbeat strokes
        if prob > 0.5:
            for (s, sub, nsub, r), v in list(p.hits.items()):
                if r in fam_roles and nsub == 1 and s % p.spb == 0 and s > 0 and rnd.random() < 0.25 and not p.has(s - 1, fam_roles):
                    p.add(s - 1, role, 44, 1, 2)


def kit_has(kit, role):
    return role in kit['pads']


def build_style(st, kit):
    meta = KIT_ROLES[kit['name']]
    steps, tps, spb = METERS[st['meter']]
    rnd = random.Random(zlib.crc32(st['name'].encode()))
    lead = meta['lead']
    lead_fams = [f for f in ('drb', 'ben', 'gll', 'tbl') if f in st['lines'] or f in st['plus']]
    unit = 2 if st['meter'] == '2/4' else 1  # fills/breaks are one 4/4-sized unit

    def fam_of(key):
        return key.rstrip('0123456789')

    core = Pat(st, 2)
    for k, text in st['lines'].items():
        for s, sub, nsub, r, v in parse(text, fam_of(k), steps):
            core.add(s, r, v, sub, nsub)
    plus = Pat(st, 2)
    for k, text in st['plus'].items():
        for s, sub, nsub, r, v in parse(text, fam_of(k), steps):
            plus.add(s, r, v, sub, nsub)
    for p in (core, plus):
        for k in p.hits:
            if not kit_has(kit, k[3]):
                raise SystemExit(f"{st['name']}: role {k[3]} not in kit {kit['name']}")

    A = core
    B = Pat(st, 2); B.hits = dict(core.hits); ornaments(B, kit, 0.4, rnd, lead_fams)
    C = Pat(st, 2); C.hits = dict(core.hits); C.hits.update(plus.hits)
    for k, v in plus.hits.items():
        C.hits[k] = max(v, core.hits.get(k, 0))
    D = Pat(st, 2); D.hits = dict(C.hits); ornaments(D, kit, 0.7, rnd, lead_fams or ['drb'])
    # D: a roll on the last beat of the phrase and an accent at the top
    last_beat = D.n - spb
    D.clear_from(last_beat) if False else None
    D.hits = {k: v for k, v in D.hits.items() if not (k[0] >= last_beat and k[3] in lead)}
    lead_roll(D, last_beat, D.n, lead, 60, 110)
    for r in meta['accent'][:2]:
        if r in ('crash', 'zil') and kit_has(kit, r):
            D.add(0, r, 100)

    U = steps * unit  # steps in one fill unit

    def fill_base(src):
        f = Pat(st, unit)
        f.copy_from(src, 0, U, 0)
        return f

    # Fill 1: last beat rolled
    F1 = fill_base(B)
    F1.hits = {k: v for k, v in F1.hits.items() if k[0] < U - spb}
    lead_roll(F1, U - spb, U, lead, 55, 112)
    # Fill 2: second half = call + 16th roll; claps join
    F2 = fill_base(C)
    half = U // 2
    F2.hits = {k: v for k, v in F2.hits.items() if k[0] < half or k[3] not in lead and k[3] not in ('claps', 'clap')}
    F2.hits = {k: v for k, v in F2.hits.items() if k[0] < half or k[3] in (meta['time'],)}
    low, high, ghost = lead
    q = max(1, spb // 2)
    for i, s in enumerate(range(half, U - spb, q)):
        F2.add(s, low if i % 2 == 0 else high, 92 + 6 * (i % 2))
    lead_roll(F2, U - spb, U, lead, 70, 118, subdiv=1 if st['meter'] == '12/8' else 2)
    for r in ('claps', 'clap'):
        if kit_has(kit, r):
            for s in range(U - 2 * spb, U, spb):
                F2.add(s, r, 100)
            break
    # Fill 3: whole-bar call in unison (syncopated)
    F3 = Pat(st, unit)
    call = {4: [0, 3, 6, 8, 10, 12, 13, 14], 6: [0, 3, 6, 8, 10], 3: [0, 2, 3, 5, 6, 8, 9, 10, 11]}[spb]
    calls = [c for c in call if c < steps]
    if unit == 2:
        calls = [0, 3, 6] + [steps + c for c in (0, 2, 4, 5, 6, 7)]
    for i, s in enumerate(calls):
        last = i == len(calls) - 1
        F3.add(s, low if i % 3 != 2 else high, 105 if i == 0 or last else 92)
        if i % 2 == 0 or last:
            for r in meta['accent']:
                if kit_has(kit, r) and r not in ('crash',):
                    F3.add(s, r, 90 if not last else 112)
    t = meta['time']
    if kit_has(kit, t):
        for s in range(0, U, spb):
            F3.add(s, t, 70)
    # Fill 4: whole bar crescendo roll
    F4 = Pat(st, unit)
    lead_roll(F4, 0, U, lead, 40, 120, subdiv=1 if st['meter'] == '12/8' else 2)
    for s in range(0, U, spb):
        F4.add(s, low, 70 + 40 * s / U)
    if kit_has(kit, 'tar_roll'):
        F4.add(0, 'tar_roll', 80)
    for r in ('claps', 'clap'):
        if kit_has(kit, r):
            F4.add(U - spb, r, 105)
            F4.add(U - spb // 2, r, 115)
            break

    # Intro 1: count-in then the groove
    I1 = Pat(st, 2)
    t = meta['time'] if kit_has(kit, meta['time']) else high
    for s in range(0, steps, spb):
        I1.add(s, t, 100 if s == 0 else 80)
    for s in range(0, steps):
        if spb == 4 and s % 2 == 1 and t in ('hat', 'shaker'):
            I1.add(s, t, 60)
    I1.copy_from(A, steps, 2 * steps, steps)
    # Intro 2: only the bass strokes and the time keeper, then a roll
    I2 = Pat(st, 2)
    lows = {'dum', 'bendir', 'tbel', 'guellal', 'tinde', 'kick', 'kick808', 'conga', 'karkabou'}
    for (s, sub, nsub, r), v in A.hits.items():
        if r in lows or r == meta['time']:
            I2.add(s, r, v, sub, nsub)
    I2.hits = {k: v for k, v in I2.hits.items() if k[0] < 2 * steps - spb}
    lead_roll(I2, 2 * steps - spb, 2 * steps, lead, 50, 110)
    # Intro 3: crescendo roll then calls
    I3 = Pat(st, 2)
    roll_end = steps + steps // 2
    lead_roll(I3, 0, roll_end, lead, 30, 115, subdiv=1 if st['meter'] == '12/8' else 2)
    if kit_has(kit, 'tar_roll'):
        I3.add(0, 'tar_roll', 60); I3.add(steps // 2, 'tar_roll', 85)
    for i, s in enumerate(range(roll_end, 2 * steps, max(1, spb // 2))):
        I3.add(s, low if i % 2 == 0 else high, 110)
        for r in meta['accent']:
            if kit_has(kit, r) and r != 'crash' and i % 2 == 0:
                I3.add(s, r, 100)
    # Break: three unison hits then silence
    BR = Pat(st, unit)
    hits = {4: [0, 3, 6], 6: [0, 3, 6], 3: [0, 2, 3]}[spb]
    for i, s in enumerate(hits):
        BR.add(s, low if i != 1 else high, 118)
        for r in meta['accent']:
            if kit_has(kit, r):
                BR.add(s, r, 110 if r != 'crash' or i == 0 else 0)
    BR.hits = {k: v for k, v in BR.hits.items() if v > 1}
    # Ending: groove with a roll, then the final hit
    EN = Pat(st, 2 * unit)
    EN.copy_from(C, 0, U, 0)
    EN.hits = {k: v for k, v in EN.hits.items() if not (k[0] >= U - spb and k[3] in lead)}
    lead_roll(EN, U - spb, U, lead, 60, 118)
    EN.add(U, low, 124)
    for r in meta['accent']:
        if kit_has(kit, r):
            EN.add(U, r, 118)
    if kit_has(kit, 'tar_roll'):
        EN.add(U, 'tar_roll', 70)

    order = [('Intro 1', I1), ('Intro 2', I2), ('Intro 3', I3), ('Main A', A), ('Main B', B), ('Main C', C), ('Main D', D),
             ('Fill 1', F1), ('Fill 2', F2), ('Fill 3', F3), ('Fill 4', F4), ('Break', BR), ('Ending', EN)]
    pads = kit['pads']
    out = []
    for name, p in order:
        ev = []
        for t, r, v in p.events():
            ev += [t, pads.index(r), v]
        out.append(dict(name=name, len=p.n * tps, ev=ev))
    return out


def main():
    styles = []
    count = {}
    for st in STYLES:
        kit = next(k for k in KITS if k['name'] == st['kit'])
        num, den = st['meter'].split('/')
        pats = build_style(st, kit)
        styles.append(dict(kit=[k['name'] for k in KITS].index(st['kit']), name=st['name'], bpm=st['bpm'],
                           num=int(num), den=int(den), patterns=pats))
        count[st['kit']] = count.get(st['kit'], 0) + 1
    kits = []
    for k in KITS:
        sounds = k.get('sounds', {})
        kits.append(dict(name=k['name'], desc=k['desc'],
                         pads=[dict(role=r, name=ROLES[r][1], sound=sounds.get(r, ROLES[r][0])) for r in k['pads']]))
    data = dict(ppq=PPQ, kits=kits, styles=styles)
    with open(sys.argv[1], 'w') as fp:
        json.dump(data, fp, separators=(',', ':'))
    npat = sum(len(s['patterns']) for s in styles)
    nev = sum(len(p['ev']) // 3 for s in styles for p in s['patterns'])
    print(len(styles), 'styles,', npat, 'patterns,', nev, 'notes;', count)


if __name__ == '__main__':
    main()
