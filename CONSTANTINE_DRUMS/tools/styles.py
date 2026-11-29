"""CONSTANTINE DRUMS - the rhythm book.

Every style is written the way a percussionist writes it: one line per instrument family, one character per
step (16th notes in 2/4 and 4/4, 16th notes in 6/8 and 3/4 (12 steps), 8th notes in 12/8 (12 steps)).
A line may also be written at half resolution (8th notes); it is then doubled. "|" and spaces are ignored.
A line shorter than the phrase (2 bars) is repeated.

Letters (per family, see FAMILIES): UPPER = normal stroke, lower = ghost stroke.
   !X  accent      ~X  soft      =  re-strike of the previous stroke (two 32nds in the step)
   3   triplet ratchet of the previous stroke (three hits in the step)        .  rest

Families listed in `plus=` are the extra players: they join in the variations C and D (and in fills).
"""

FAMILIES = {
    'drb': {'D': 'dum', 'T': 'tek', 'K': 'ka', 'S': 'slap', 'P': 'pop'},          # derbouka
    'ben': {'D': 'bendir', 'T': 'bendir_tak', 'M': 'bendir_mute', 'E': 'bendir_edge'},
    'tar': {'H': 'tar', 'J': 'tar_jingle', 'L': 'tar_roll'},
    'clp': {'C': 'claps', 'S': 'clap'},
    'tbl': {'D': 'tbel', 'T': 'tbel_tak'},
    'krk': {'O': 'karkabou', 'C': 'karkabou_closed'},
    'gll': {'D': 'guellal', 'T': 'guellal_tak', 'N': 'tinde'},
    'kit': {'K': 'kick', 'B': 'kick808', 'S': 'snare', 'R': 'rim', 'P': 'trapclap', 'C': 'crash'},
    'hat': {'H': 'hat', 'O': 'openhat', 'K': 'shaker'},
    'cga': {'O': 'conga', 'H': 'conga_high', 'S': 'conga_slap', 'W': 'wood', 'Z': 'zil'},
}

# role -> (sound in the sample library, pad name)
ROLES = {
    'dum': ('derbouka_dum', 'Derbouka Dum'), 'tek': ('derbouka_tek', 'Derbouka Tek'), 'ka': ('derbouka_ka', 'Derbouka Ka'),
    'slap': ('derbouka_slap', 'Derbouka Slap'), 'pop': ('derbouka_pop', 'Derbouka Pop'),
    'bendir': ('bendir_dum', 'Bendir Dum'), 'bendir_tak': ('bendir_tak', 'Bendir Tak'),
    'bendir_mute': ('bendir_mute', 'Bendir Mute'), 'bendir_edge': ('bendir_edge', 'Bendir Edge'),
    'tar': ('tar_hit', 'Tar Hit'), 'tar_jingle': ('tar_shake', 'Tar Jingle'), 'tar_roll': ('tar_roll', 'Tar Roll'),
    'claps': ('claps_group', 'Hand Claps'), 'clap': ('clap', 'Clap'),
    'tbel': ('tbel_dum', 'Tbel Dum'), 'tbel_tak': ('tbel_tak', 'Tbel Tak'),
    'karkabou': ('karkabou_open', 'Karkabou Open'), 'karkabou_closed': ('karkabou_closed', 'Karkabou Closed'),
    'guellal': ('guellal_dum', 'Guellal Dum'), 'guellal_tak': ('guellal_tak', 'Guellal Tak'), 'tinde': ('tinde', 'Tinde'),
    'kick': ('kick', 'Kick'), 'kick808': ('kick_808', '808'), 'snare': ('snare', 'Snare'), 'rim': ('rim', 'Rim'),
    'trapclap': ('clap_trap', 'Clap'), 'crash': ('crash', 'Crash'),
    'hat': ('hat_closed', 'Hi-Hat'), 'openhat': ('hat_open', 'Open Hat'), 'shaker': ('shaker', 'Shaker'),
    'conga': ('conga_open', 'Conga'), 'conga_high': ('conga_high', 'Conga High'), 'conga_slap': ('conga_slap', 'Conga Slap'),
    'wood': ('wood', 'Wood Block'), 'zil': ('zil', 'Zil'),
}

# Kits: 16 pads max (MIDI notes C1 = 36 upward). Optional sound overrides per role.
KITS = [
    dict(name='Chaabi', desc='Algiers chaabi orchestra: clay derbouka, tar, bendir, hand claps',
         pads=['dum', 'tek', 'ka', 'slap', 'pop', 'tar', 'tar_jingle', 'tar_roll', 'bendir', 'bendir_tak', 'claps', 'clap', 'zil', 'wood'],
         sounds={'dum': 'clay_dum', 'tek': 'clay_tek', 'ka': 'clay_ka'}),
    dict(name='Rai', desc='Oran rai: derbouka with the drum machine, congas and claps of the 80s and 90s',
         pads=['kick', 'snare', 'rim', 'hat', 'openhat', 'crash', 'dum', 'tek', 'ka', 'slap', 'claps', 'clap', 'conga', 'conga_high', 'conga_slap', 'tar_jingle']),
    dict(name='Kabyle', desc='Kabylie: bendir, derbouka, tar, tbel and the women\'s hand claps',
         pads=['bendir', 'bendir_tak', 'bendir_mute', 'bendir_edge', 'dum', 'tek', 'ka', 'slap', 'tar', 'tar_jingle', 'tar_roll', 'claps', 'clap', 'tbel', 'tbel_tak', 'zil']),
    dict(name='Zorna', desc='Wedding zorna bands of Setif, the Aures and the high plains: tbel, bendir, derbouka',
         pads=['tbel', 'tbel_tak', 'bendir', 'bendir_tak', 'bendir_mute', 'bendir_edge', 'dum', 'tek', 'ka', 'slap', 'tar', 'tar_jingle', 'tar_roll', 'claps', 'clap', 'zil']),
    dict(name='Diwane', desc='Algerian gnawa (diwane): karkabou, tbel, bendir, guellal and claps',
         pads=['karkabou', 'karkabou_closed', 'tbel', 'tbel_tak', 'bendir', 'bendir_tak', 'bendir_mute', 'claps', 'clap', 'guellal', 'guellal_tak', 'tinde', 'tar', 'tar_jingle', 'dum', 'tek']),
    dict(name='Sahara', desc='Sahara and the south-west: guellal, tinde, bendir, karkabou, claps',
         pads=['guellal', 'guellal_tak', 'tinde', 'bendir', 'bendir_tak', 'bendir_mute', 'bendir_edge', 'claps', 'clap', 'karkabou', 'karkabou_closed', 'dum', 'tek', 'tar', 'tar_jingle', 'zil']),
    dict(name='Andalusian', desc='Andalusian nouba of Tlemcen, Algiers and Constantine: clay derbouka, tar, zil',
         pads=['dum', 'tek', 'ka', 'slap', 'pop', 'tar', 'tar_jingle', 'tar_roll', 'bendir', 'bendir_tak', 'zil', 'clap', 'wood', 'claps'],
         sounds={'dum': 'clay_dum', 'tek': 'clay_tek', 'ka': 'clay_ka'}),
    dict(name='Producer', desc='Rai trap, DZ drill, afro rai and house: 808, drums and real derbouka',
         pads=['kick808', 'kick', 'snare', 'trapclap', 'rim', 'hat', 'openhat', 'crash', 'dum', 'tek', 'ka', 'shaker', 'tar_jingle', 'claps', 'karkabou', 'karkabou_closed']),
]

STYLES = []


def S(kit_name, name, bpm, meter, plus=None, swing=0.0, lilt=0.0, **lines):
    STYLES.append(dict(kit=kit_name, name=name, bpm=bpm, meter=meter, lines=lines, plus=plus or {}, swing=swing, lilt=lilt))


# =====================================================================================  CHAABI
K = 'Chaabi'
S(K, 'Chaabi 1', 108, '4/4', drb='D..TK.T.D.tkT.k. | D..TK.T.D.tkT.tk', tar='H...J.J.H...J.J.',
  plus=dict(clp='....S.......S...'))
S(K, 'Chaabi 2', 112, '4/4', drb='D.T.kTk.D.T.kTk. | D.T.kTk.D.tkT.TK', tar='H.J.H.J.H.J.H.J.',
  plus=dict(ben='D.......T.......'))
S(K, 'Chaabi Slow', 84, '4/4', drb='D...T.k.D.D.T.k. | D...T.k.D.tkT.kt', tar='H.......H...J...',
  plus=dict(clp='....S.......S...'))
S(K, 'Berouali', 148, '2/4', drb='D.TkD.Tk | D.TkT.TK', tar='H.J.H.J.', plus=dict(clp='S...S.S.'))
S(K, 'Chaabi Wedding', 132, '2/4', drb='D.TkTkT. | D.TkT.Tk', tar='H.J.H.JJ', plus=dict(clp='C...C...', ben='D...T...'))
S(K, 'Chaabi 6/8', 104, '6/8', drb='D.k.T.D.T.k. | D.k.T.D.T.tk', tar='H.....H.J.J.', plus=dict(clp='S.....S.....'))
S(K, 'Hawzi', 96, '4/4', drb='D...T...D.D.T... | D...T.k.D.D.T.tk', tar='H...H...H...H...', plus=dict(clp='........S.......'))
S(K, 'Aroubi', 120, '2/4', drb='D..TD.T. | D..TT.Tk', tar='H.J.H.J.', plus=dict(ben='D...T.T.'))
S(K, 'Medh', 100, '4/4', ben='D...T...D.D.T... | D...T...D.D.T.T.', clp='S.......S.......',
  plus=dict(drb='D.tkT.tkD.tkT.tk'))
S(K, 'Qacida Slow', 76, '4/4', drb='D.....T.D...T.k. | D.....T.D.D.T.tk', tar='H...........J...', plus=dict(ben='D.......T.......'))
S(K, 'Chaabi Fast', 138, '4/4', drb='D.TKT.TKD.TKT.TK | D.TKT.TKD.T.TKTK', tar='H.J.H.J.H.J.H.J.', plus=dict(clp='....C.......C...'))
S(K, 'Chaabi Modern', 110, '4/4', drb='D..TK.T.D..TK.T.', clp='....C.......C...', tar='J.J.J.J.J.J.J.J.',
  plus=dict(ben='D.......D.......'))
S(K, 'Chaabi Bounce', 102, '4/4', drb='D.kTD.T.k.D.T.kt | D.kTD.T.k.DDT.TK', tar='H...J...H...J...', plus=dict(clp='....S..S....S...'))

# =====================================================================================  RAI
K = 'Rai'
S(K, 'Rai 1', 112, '4/4', kit='K...S..KK.K.S... | K...S..KK.K.S.S.', hat='H.H.H.H.H.H.H.H.', drb='D..TK.T.D.tkT.k.',
  plus=dict(cga='..H.O..H..H.O.H.'))
S(K, 'Rai 2', 104, '4/4', kit='K..KS...K.K.S... | K..KS...K.K.S..S', hat='H.HHH.H.H.HHH.H.', drb='D.TkT.TkD.TkT.Tk',
  plus=dict(clp='....C.......C...'))
S(K, 'Rai Wahrani', 116, '4/4', drb='D..T..T.D..T.KT. | D..T..T.D.KT.KTK', clp='....C.......C...', tar='J.J.J.J.J.J.J.J.',
  plus=dict(kit='K.......K.......'))
S(K, 'Rai Love', 98, '4/4', kit='K......KK.....K. | K......KK...S.K.', hat='H.HHH.H.H.HHH.H.', clp='....C.......C...',
  drb='D..T..T.D.T..TK.')
S(K, 'Rai Pop 90s', 108, '4/4', kit='K..KS..KK..KS... | K..KS..KK..KS..S', hat='H.H.H.H.H.H.HOH.', drb='D.tkT.tkD.tkT.k.',
  plus=dict(cga='O..HO.H.O..HO.HS'))
S(K, 'Rai Dance', 124, '4/4', kit='K...S...K...S...', hat='..H...H...H...H.', drb='D..TK.T.D..TK.TK',
  plus=dict(clp='....C.......C...', cga='..H...H...H.S.H.'))
S(K, 'Rai 6/8', 100, '6/8', kit='K.....S..... | K..K..S.....', hat='H.H.H.H.H.H.', drb='D..T.TD..T.T',
  plus=dict(clp='......C.....'))
S(K, 'Rai Slow', 86, '4/4', kit='K.......S....... | K......KS.......', hat='H.H.H.H.H.H.H.H.', drb='D...T.k.D.T.k.T.',
  plus=dict(cga='O.....H.O...H.S.'))
S(K, 'Rai Gasba', 104, '6/8', drb='D...T.D...T. | D...T.D.T.T.', clp='S.....S.S...', tar='J.J.J.J.J.J.',
  plus=dict(kit='K.....K.....'))
S(K, 'Rai Fast', 132, '4/4', kit='K..KS.K.K..KS...', hat='HHHHHHHHHHHHHHHH', drb='D.TKT.TKD.TKT.TK',
  plus=dict(clp='....C.......C...'))
S(K, 'Rai Mariage', 128, '2/4', drb='D.TKD.TK | D.TKT.TK', clp='C...C.C.', tar='J.J.J.J.',
  plus=dict(kit='K...S...'))
S(K, 'Rai Funk', 104, '4/4', kit='K..K..S.K.K...S. | K..K..S.K.K..KS.', hat='HHHHHHHOHHHHHHHO', drb='D....TK.D..T.TK.',
  plus=dict(cga='..S...H...S...H.'))
S(K, 'Rai Reggae', 88, '4/4', kit='........K...S...', hat='..H...H...H...H.', drb='D...T...D.T.T...',
  plus=dict(cga='O.....H.O.....HS'))
S(K, 'Rai Disco', 118, '4/4', kit='K...K...K...K... | K...K...K...K..K', hat='..O...O...O...O.', drb='D..TK.TKD..TK.T.',
  plus=dict(clp='....C.......C...'))

# =====================================================================================  KABYLE
K = 'Kabyle'
S(K, 'Kabyle 1', 126, '2/4', drb='D.TKD.TK | D.TKT.TK', ben='D...T... | D...T.T.', plus=dict(clp='C...C...'))
S(K, 'Kabyle 2', 132, '2/4', drb='D.TkT.Tk | D.TkTkT.', ben='D..TD.T.', plus=dict(tar='H.J.H.J.'))
S(K, 'Kabyle 6/8', 112, '6/8', ben='D.....T.T... | D.....T.T.T.', drb='D...T.D.T.k.', plus=dict(clp='C.....C.....'))
S(K, 'Kabyle 6/8 Fast', 138, '6/8', ben='D..T.TD..T.T', drb='D.k.T.D.k.T.', plus=dict(tar='H..J..H..J..'))
S(K, 'Urar', 140, '2/4', clp='S.S.S.SS | S.S.S.S.', ben='D...T.T.', plus=dict(drb='D.TkT.Tk'))
S(K, 'Kabyle Slow', 90, '4/4', ben='D.......T...T... | D.......T.T.T...', drb='D...T.k.D...T.k.', plus=dict(tar='H...J...H...J...'))
S(K, 'Kabyle Dance', 150, '2/4', drb='D.TKT.TK', ben='D.T.D.T.', clp='....C...', plus=dict(tar='J.J.J.J.'))
S(K, 'Kabyle Pop', 112, '4/4', drb='D..TK.T.D.TK.T.. | D..TK.T.D.TKT.TK', ben='D.......T.......', clp='....S.......S...',
  plus=dict(tar='J.J.J.J.J.J.J.J.'))
S(K, 'Kabyle Tbel', 124, '2/4', tbl='D.TTD.T. | D.TTD.TT', ben='D...T...', plus=dict(drb='D.TkT.Tk'))
S(K, 'Kabyle Chaabi', 108, '4/4', drb='D..T..T.D.tkT.k.', tar='H...J...H...J...', ben='D.......T.......',
  plus=dict(clp='....S.......S...'))
S(K, 'Kabyle Bendir', 118, '6/8', ben='D..T..D.T.T. | D..T..D.TTT.', clp='S.....S.....', plus=dict(tar='J.J.J.J.J.J.'))
S(K, 'Kabyle 3/4', 100, '3/4', drb='D...T.k.T.k. | D...T.k.T.T.', ben='D...T...T...', plus=dict(clp='S...S...S...'))
S(K, 'Kabyle Modern', 120, '4/4', drb='D.kTD.TkD.kTD.Tk', ben='D...T...D...T...', clp='....C.......C...',
  plus=dict(tbl='D.......D.......'))

# =====================================================================================  ZORNA (weddings)
K = 'Zorna'
S(K, 'Staifi 1', 128, '2/4', drb='D.TKT.TK | D.TKT.T.', ben='D...T...', clp='....C...', plus=dict(tbl='D...D.T.'))
S(K, 'Staifi 2', 134, '2/4', drb='D.TkD.Tk | D.TkTkTK', ben='D..TD.T.', plus=dict(tar='H.J.H.J.', clp='C...C.C.'))
S(K, 'Staifi Fast', 152, '2/4', drb='D.TKT.TK', ben='D.T.D.T.', clp='C...C...', plus=dict(tbl='D...T.T.'))
S(K, 'Chaoui', 118, '2/4', ben='D..TD.T. | D..TT.T.', tbl='D...T...', plus=dict(clp='C...C...'))
S(K, 'Chaoui 6/8', 112, '6/8', ben='D....TD.T... | D....TD.T.T.', tbl='D.....D.....', plus=dict(clp='C.....C.C...'))
S(K, 'Rahaba', 104, '6/8', clp='C.....C..... | C.....C.C...', ben='D.....T.T...', plus=dict(tbl='D.....D.....'))
S(K, 'Naili', 116, '6/8', ben='D..D..T..T.. | D..D..T.TT..', tbl='D.....T.....', plus=dict(clp='C.....C.....'))
S(K, 'Zorna Tbel', 126, '2/4', tbl='D.T.D.TT | D.T.D.T.', ben='D...T...', plus=dict(drb='D.TkT.Tk'))
S(K, 'Fantasia', 120, '2/4', tbl='!D.D.D.T. | D.D.D.TT', ben='D...D...', plus=dict(tar='L.......'))
S(K, 'Aroubi Zorna', 118, '2/4', tbl='D..TD.T.', drb='D..TD.Tk | D..TT.Tk', plus=dict(ben='D...T...'))
S(K, 'Reggada', 132, '2/4', tbl='!D.TD.TD. | D.TD.TT.', ben='D.T.D.T.', clp='C...C...', plus=dict(drb='D.TKT.TK'))
S(K, 'Henna Night', 110, '4/4', drb='D..TK.T.D.tkT.k.', clp='C...C...C...C.C.', tar='H...J...H...J...',
  plus=dict(ben='D.......T.......'))
S(K, 'Procession', 100, '4/4', tbl='D...T...D.D.T... | D...T...D.D.T.T.', ben='D.......T.......', plus=dict(tar='J.J.J.J.J.J.J.J.'))

# =====================================================================================  DIWANE (gnawa)
K = 'Diwane'
S(K, 'Diwane 1', 104, '12/8', krk='OCOOCOOCOOCO', tbl='D.....T..D.. | D.....T..D.T', lilt=0.28,
  plus=dict(clp='..C..C..C..C'))
S(K, 'Diwane 2', 112, '12/8', krk='OCOOCOOCOOCO', tbl='D..D..T..D..', clp='..C.....C...', lilt=0.3,
  plus=dict(ben='D.....D.....'))
S(K, 'Diwane Fast', 132, '12/8', krk='OCOOCOOCOOCO', tbl='D..T..D..T..', clp='..C..C..C..C', lilt=0.22)
S(K, 'Diwane Slow', 84, '12/8', krk='O.OO.OO.OO.O', tbl='D........T.. | D.....D..T..', lilt=0.33,
  plus=dict(clp='.....C.....C'))
S(K, 'Diwane Trance', 120, '12/8', krk='OCOOCOOCOOCO', tbl='D..D..D..D..', ben='......T.....', lilt=0.25,
  plus=dict(clp='..C..C..C..C', gll='D.....D.....'))
S(K, 'Boussaadia', 116, '12/8', krk='OCOOCO.CO.CO', tbl='D.....D..T..', lilt=0.3, plus=dict(tar='H.....H.....'))
S(K, 'Diwane 4/4', 100, '4/4', krk='O.CO.CO.O.CO.CO.', tbl='D.......T..D....', swing=0.35, plus=dict(clp='....C.......C...'))
S(K, 'Diwane Lila', 92, '12/8', krk='OCOOCOOCOOCO', tbl='D.....T..... | D.....T..T..', ben='D.....D.....', lilt=0.3,
  plus=dict(clp='.....C.....C'))
S(K, 'Diwane Hadra', 126, '12/8', krk='OCOOCOOCOOCO', ben='D..T..D..T..', clp='C.....C.....', lilt=0.25,
  plus=dict(tbl='D.....D.....'))
S(K, 'Karkabou Solo', 110, '12/8', krk='OCOOCOOCOOCO | OCOOCOOCOOOO', lilt=0.3, plus=dict(tbl='D.....D.....'))
S(K, 'Ganga', 118, '2/4', tbl='D.TTD.T. | D.TTD.TT', krk='O.CO.CO.', swing=0.3, plus=dict(clp='C...C...'))
S(K, 'Diwane Guellal', 108, '12/8', gll='D..T..D.TT.. | D..T..D.T.T.', krk='OCOOCOOCOOCO', lilt=0.28,
  plus=dict(clp='..C..C..C..C'))

# =====================================================================================  SAHARA
K = 'Sahara'
S(K, 'Allaoui 1', 138, '2/4', gll='D.D.T.D. | D.D.TTD.', ben='D...T...', clp='C.....C.', plus=dict(krk='O.C.O.C.'))
S(K, 'Allaoui 2', 146, '2/4', gll='!D.DT.DT. | D.DT.TT.', ben='D.T.D.T.', plus=dict(clp='C...C...'))
S(K, 'Ahellil', 88, '6/8', clp='C.....C..... | C.....C.C...', ben='D.....T.....', plus=dict(gll='D.....D.....'))
S(K, 'Tinde 1', 108, '6/8', gll='N..T..N.TT.. | N..T..N.T.T.', clp='C.....C.....', plus=dict(ben='D.....D.....'))
S(K, 'Tinde 2', 118, '6/8', gll='N.TN.TN.TN.T', clp='..C.....C...', plus=dict(krk='O.CO.CO.CO.C'))
S(K, 'Tergui', 112, '6/8', gll='D.T.TD.T.T.. | D.T.TD.T.TT.', clp='C.....C.....', lilt=0.15, plus=dict(ben='D.....T.....'))
S(K, 'Sahraoui 6/8', 120, '6/8', ben='D..T.TD..T.T', gll='D.....D.....', clp='S.....S.....', plus=dict(tar='J.J.J.J.J.J.'))
S(K, 'Sahraoui 2/4', 124, '2/4', ben='D..TD.T. | D..TT.T.', gll='D...D...', plus=dict(clp='C...C...'))
S(K, 'Baroud', 112, '2/4', gll='!D.D.D.T. | D.D.D.TT', ben='D...D...', plus=dict(clp='C...C.C.'))
S(K, 'Saharan Hadra', 128, '6/8', ben='D..T..D..T..', clp='C..C..C..C..', plus=dict(krk='OCOOCOOCOOCO'))
S(K, 'Guellal Groove', 116, '4/4', gll='D..T..D.T..D.T.. | D..T..D.T..D.TT.', clp='....C.......C...', plus=dict(ben='D.......D.......'))
S(K, 'Bechar', 120, '6/8', gll='D..TD.T..TD. | D..TD.T.TTD.', ben='D.....D.....', plus=dict(clp='C.....C.C...'))
S(K, 'Gourara Fast', 140, '6/8', clp='C.C.C.C.C.C.', ben='D..T..D..T..', plus=dict(gll='D.....D.....'))

# =====================================================================================  ANDALUSIAN
K = 'Andalusian'
S(K, 'Msaddar', 70, '4/4', drb='D.......T...T... | D.......T.D.T...', tar='H.......H.......', plus=dict(ben='D.......T.......'))
S(K, 'Btaihi', 80, '4/4', drb='D...D...T...T... | D...T...T.T.T...', tar='H...........J...', plus=dict(ben='D.......D.......'))
S(K, 'Derj', 96, '4/4', drb='D...T.T.D.D.T... | D...T.T.D.D.T.k.', tar='H...H...H...H...', plus=dict(cga='Z...........Z...'))
S(K, 'Insiraf', 110, '6/8', drb='D..T.TD.T.T. | D..T.TD.T.tk', tar='H.....H.J...', plus=dict(cga='Z.....Z.....'))
S(K, 'Khlass', 140, '6/8', drb='D.TDT.D.TDT. | D.TDT.D.TTT.', tar='H..J..H..J..', plus=dict(clp='S.....S.....'))
S(K, 'Zendani', 120, '2/4', drb='D..TD.T. | D..TT.Tk', tar='H.J.H.J.', plus=dict(clp='S...S...'))
S(K, 'Malouf', 92, '4/4', drb='D.....T.D...T... | D.....T.D.D.T.k.', tar='H.......H...J...', plus=dict(ben='D.......T.......'))
S(K, 'Gharnati', 88, '4/4', drb='D...T.k.D...T.k. | D...T.k.D.D.T...', tar='H...J...H...J...', plus=dict(cga='Z...............'))
S(K, 'Hawzi Andalous', 100, '4/4', drb='D..TD.T.D..TD.T.', tar='H...J...H...J...', plus=dict(clp='....S.......S...'))
S(K, 'Nouba Fast', 150, '2/4', drb='D.TKT.TK', tar='H.J.H.J.', plus=dict(clp='S...S...'))
S(K, 'Andalous 3/4', 96, '3/4', drb='D...T...T.k. | D...T.k.T...', tar='H...J...J...', plus=dict(ben='D...........'))
S(K, 'Mjenba', 108, '4/4', drb='D..T..T.D.T.T... | D..T..T.D.T.T.tk', tar='H.J.H.J.H.J.H.J.', plus=dict(ben='D.......D.......'))

# =====================================================================================  PRODUCER
K = 'Producer'
S(K, 'Rai Trap 1', 140, '4/4', kit='B.........B..... | B.....B...B..B..', hat='H.H.H.H.H3H.H.H. | H.H.H.H.H.H.H=H3',
  drb='D..T..T.D..T.KT.', plus=dict(kit2='........P.......'))
S(K, 'Rai Trap 2', 150, '4/4', kit='B.......P.....B. | B..B....P.......', hat='H.HHH.H3H.HHH.H=', drb='D.tkT.tkD.tkT.k.',
  plus=dict(tar='J.......J.......'))
S(K, 'DZ Drill 1', 142, '4/4', kit='B......B..B..... | B.........B..B..', kit2='........S......S | ........S.......',
  hat='H..H..H.H..H..H. | H..H..H.H3.H..H.', plus=dict(drb='D...T..TD...T.K.'))
S(K, 'DZ Drill 2', 144, '4/4', kit='B.....B.....B... | B..B......B.....', kit2='........P....... | ........P..P....',
  hat='H..H.HH.H..H.H3.', drb='D..T..T...T.T.K.')
S(K, 'Rai House', 124, '4/4', kit='K...K...K...K...', kit2='....P.......P...', hat='..O...O...O...O.', drb='D..TK.TKD..TK.T.',
  plus=dict(tar='J.J.J.J.J.J.J.J.'))
S(K, 'Afro Rai 1', 108, '4/4', kit='K..K..K...K..K.. | K..K..K...K.....', kit2='...R..R....R..R.', hat='KKKKKKKKKKKKKKKK',
  drb='D..T..T.D.T..T..', plus=dict(clp='....C.......C...'))
S(K, 'Afro Rai 2', 104, '4/4', kit='K...K..KK...K... ', kit2='...R..R....R.R..', hat='K.KKK.KKK.KKK.KK', drb='D.kTD.T.k.D.T.k.')
S(K, 'Rai Reggaeton', 96, '4/4', kit='K...K...K...K...', kit2='...S..S....S..S.', hat='H.H.H.H.H.H.H.H.', drb='D..T..T.D..T..T.',
  plus=dict(clp='...C..C....C..C.'))
S(K, 'Rai Love 2020', 100, '4/4', kit='B......BB.....B. | B......BB...P.B.', kit2='....P.......P...', hat='H.HHH.H.H.HHH.H3',
  drb='D..T..T.D.T..TK.')
S(K, 'Chaabi Trap', 136, '4/4', kit='B.........B..... | B.....B.........', kit2='........P.......', hat='H.H.H3H.H.H.H=H.',
  drb='D.T.kTk.D.T.kTk.')
S(K, 'Gnawa Trap', 140, '4/4', kit='B.........B..... | B.....B...B.....', kit2='........P.......', hat='H..H..H.H..H..H.',
  krk='OCOOCOOCOOCOOCOO')
S(K, 'Boom Bap DZ', 90, '4/4', kit='K......KK.K..... | K......KK.....K.', kit2='....S.......S...', hat='H.H.H.H.H.H.H.H.', swing=0.4,
  drb='D...T.k.D...T.k.')
S(K, 'Rai Pop 2000', 112, '4/4', kit='K..KS..KK..KS..K', hat='H.H.H.H.H.H.HOH.', drb='D.tkT.tkD.tkT.kt', plus=dict(clp='....C.......C...'))
S(K, 'Wedding Trap', 146, '2/4', kit='B...P...', hat='H.H3H.HH', drb='D.TKD.TK | D.TKT.TK', plus=dict(clp='C...C.C.'))
