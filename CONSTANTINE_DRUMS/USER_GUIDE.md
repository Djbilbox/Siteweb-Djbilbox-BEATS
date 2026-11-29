# CONSTANTINE DRUMS — User Guide

**HUMPIRE PLUGINS** · drum machine and MIDI groove player for Algerian music.

8 kits · 104 styles · 1352 MIDI patterns (13 per style) · 16 pads · 16 stereo outputs ·
VST3, AU (macOS) and standalone app, Windows and macOS. Everything is inside the plug-in: no sampler, no Kontakt,
no sample folder to install.

## 1. Install
- **Windows:** run `CONSTANTINE_DRUMS_Setup.exe` (Next / Next / Finish). The VST3 goes to
  `C:\Program Files\Common Files\VST3`, the standalone app to `C:\Program Files\HUMPIRE\CONSTANTINE DRUMS`.
- **macOS:** right-click `CONSTANTINE_DRUMS_Mac.pkg` > Open (see README_FIRST.txt).
- Rescan your plug-ins. In FL Studio: Options > Manage plugins > Find installed plugins. The plug-in is an
  **instrument** (generator) made by **HUMPIRE PLUGINS**.

## 2. The PLAYER page
1. **Kits** (left): Chaabi, Rai, Kabyle, Zorna, Diwane, Sahara, Andalusian, Producer. Choosing a kit loads its
   sounds and its default mix.
2. **Styles**: the rhythms of the kit with their original tempo and meter. Click to choose, double-click to play.
3. **Patterns**: every style has 13 patterns, like an arranger keyboard:
   - **Intro 1-3**: a count-in, a bass-drum intro with a roll, a crescendo roll with calls. They lead into the groove.
   - **Main A-D**: the groove, from the basic beat (A) to the full band with ornaments and rolls (D).
   - **Fill 1-4**: one bar (two in 2/4) of fill, then the player returns to the last Main.
   - **Break**: three unison hits then silence, then back to the groove.
   - **Ending**: a last phrase and the final hit; the player stops.
   While playing, a click **queues** the pattern: it starts at the next bar line (it blinks in gold until then).
4. **Transport**
   - **PLAY / STOP** plays inside the plug-in.
   - **SYNC DAW**: the player starts and stops with your DAW and follows its bars.
   - **DAW TEMPO**: follow the DAW tempo. Off: drag the tempo box up/down (Shift = fine, double-click = style tempo).
   - **SWING** (extra 16th-note swing), **HUMANIZE** (small timing and velocity changes, never two identical bars),
     **DYNAMICS** (how much velocity changes the level).
5. **MIDI view**: the notes of the current pattern, one row per sound, with the play head.
6. **DRAG MIDI**: drag the current pattern into your DAW playlist / piano roll / clip. **EXPORT STYLE** writes the
   13 patterns of the style as MIDI files in a folder of your choice. Files are named
   `Kit - Style - Pattern (tempo BPM).mid`; pads are on notes C1 to D#2, so they play this plug-in directly.

## 3. Playing from the keyboard or the piano roll
- **C1 to D#2** (MIDI notes 36-51) play the 16 pads, with velocity.
- **C-1 to C0** (MIDI notes 12-24) choose the pattern: C-1 Intro 1, C#-1 Intro 2, D-1 Intro 3, D#-1 Main A,
  E-1 Main B, F-1 Main C, F#-1 Main D, G-1 Fill 1, G#-1 Fill 2, A-1 Fill 3, A#-1 Fill 4, B-1 Break, C0 Ending.
  Put these notes in your piano roll to drive the arrangement from your DAW.
  (Octave names follow the C3 = middle C convention used by FL Studio and Cubase.)

## 4. The KIT page
Click a pad to hear it and select it (pad 1 is bottom left; click higher on the pad for a louder hit).
- **Volume, Pan, Tune** (±12 semitones), **Attack**, **Decay** (shortens the sound; full right = natural length),
  **Filter** (low-pass), **Reverb** (send to the room reverb).
- **Mute / Solo / Gate** — Gate: the sound stops at the end of the MIDI note.
- **Output**: Main or outputs 2-16. **Choke group**: a sound cuts the others of its group (closed hat cuts the open hat,
  closed karkabou cuts the open karkabou, a tar hit cuts the tar roll).
- **Room reverb** on the main output: Size, Damping, Low cut, High cut.

## 5. The MIXER page
16 channel strips: output, pan, reverb send, fader with level meter, mute and solo.
**Multi-output:** enable the extra outputs of the plug-in in your DAW (FL Studio: wrapper > Processing / Outputs; Ableton:
an extra audio track with "Audio From" set to the plug-in output; Cubase: activate outputs in the instrument rack),
then choose the output of each pad.

## 6. Sounds
Real recorded percussion (derbouka strokes dum/tek/ka/slap/pop, bendir with its snare, tar, hand claps, tbel, guellal
drums, congas, wood block, zil, a modern drum kit) with velocity layers and round robins, cut from public-domain
recordings and processed for each kit (clay derbouka for chaabi and andalusian music, bendir with snare rattle,
tbel tuning, small room). Karkabou (iron castanets) and the 808 kick are synthesised.
Every stroke is slightly different (round robin, layer jitter, a few cents of pitch), so loops never sound mechanical.

## 7. Kits and styles
### Chaabi kit (13 styles)

_Algiers chaabi orchestra: clay derbouka, tar, bendir, hand claps_

**Pads:** 1 Derbouka Dum (C1), 2 Derbouka Tek (C#1), 3 Derbouka Ka (D1), 4 Derbouka Slap (D#1), 5 Derbouka Pop (E1), 6 Tar Hit (F1), 7 Tar Jingle (F#1), 8 Tar Roll (G1), 9 Bendir Dum (G#1), 10 Bendir Tak (A1), 11 Hand Claps (A#1), 12 Clap (B1), 13 Zil (C2), 14 Wood Block (C#2)

| Style | Tempo | Meter |
|---|---|---|
| Chaabi 1 | 108 BPM | 4/4 |
| Chaabi 2 | 112 BPM | 4/4 |
| Chaabi Slow | 84 BPM | 4/4 |
| Berouali | 148 BPM | 2/4 |
| Chaabi Wedding | 132 BPM | 2/4 |
| Chaabi 6/8 | 104 BPM | 6/8 |
| Hawzi | 96 BPM | 4/4 |
| Aroubi | 120 BPM | 2/4 |
| Medh | 100 BPM | 4/4 |
| Qacida Slow | 76 BPM | 4/4 |
| Chaabi Fast | 138 BPM | 4/4 |
| Chaabi Modern | 110 BPM | 4/4 |
| Chaabi Bounce | 102 BPM | 4/4 |

### Rai kit (14 styles)

_Oran rai: derbouka with the drum machine, congas and claps of the 80s and 90s_

**Pads:** 1 Kick (C1), 2 Snare (C#1), 3 Rim (D1), 4 Hi-Hat (D#1), 5 Open Hat (E1), 6 Crash (F1), 7 Derbouka Dum (F#1), 8 Derbouka Tek (G1), 9 Derbouka Ka (G#1), 10 Derbouka Slap (A1), 11 Hand Claps (A#1), 12 Clap (B1), 13 Conga (C2), 14 Conga High (C#2), 15 Conga Slap (D2), 16 Tar Jingle (D#2)

| Style | Tempo | Meter |
|---|---|---|
| Rai 1 | 112 BPM | 4/4 |
| Rai 2 | 104 BPM | 4/4 |
| Rai Wahrani | 116 BPM | 4/4 |
| Rai Love | 98 BPM | 4/4 |
| Rai Pop 90s | 108 BPM | 4/4 |
| Rai Dance | 124 BPM | 4/4 |
| Rai 6/8 | 100 BPM | 6/8 |
| Rai Slow | 86 BPM | 4/4 |
| Rai Gasba | 104 BPM | 6/8 |
| Rai Fast | 132 BPM | 4/4 |
| Rai Mariage | 128 BPM | 2/4 |
| Rai Funk | 104 BPM | 4/4 |
| Rai Reggae | 88 BPM | 4/4 |
| Rai Disco | 118 BPM | 4/4 |

### Kabyle kit (13 styles)

_Kabylie: bendir, derbouka, tar, tbel and the women's hand claps_

**Pads:** 1 Bendir Dum (C1), 2 Bendir Tak (C#1), 3 Bendir Mute (D1), 4 Bendir Edge (D#1), 5 Derbouka Dum (E1), 6 Derbouka Tek (F1), 7 Derbouka Ka (F#1), 8 Derbouka Slap (G1), 9 Tar Hit (G#1), 10 Tar Jingle (A1), 11 Tar Roll (A#1), 12 Hand Claps (B1), 13 Clap (C2), 14 Tbel Dum (C#2), 15 Tbel Tak (D2), 16 Zil (D#2)

| Style | Tempo | Meter |
|---|---|---|
| Kabyle 1 | 126 BPM | 2/4 |
| Kabyle 2 | 132 BPM | 2/4 |
| Kabyle 6/8 | 112 BPM | 6/8 |
| Kabyle 6/8 Fast | 138 BPM | 6/8 |
| Urar | 140 BPM | 2/4 |
| Kabyle Slow | 90 BPM | 4/4 |
| Kabyle Dance | 150 BPM | 2/4 |
| Kabyle Pop | 112 BPM | 4/4 |
| Kabyle Tbel | 124 BPM | 2/4 |
| Kabyle Chaabi | 108 BPM | 4/4 |
| Kabyle Bendir | 118 BPM | 6/8 |
| Kabyle 3/4 | 100 BPM | 3/4 |
| Kabyle Modern | 120 BPM | 4/4 |

### Zorna kit (13 styles)

_Wedding zorna bands of Setif, the Aures and the high plains: tbel, bendir, derbouka_

**Pads:** 1 Tbel Dum (C1), 2 Tbel Tak (C#1), 3 Bendir Dum (D1), 4 Bendir Tak (D#1), 5 Bendir Mute (E1), 6 Bendir Edge (F1), 7 Derbouka Dum (F#1), 8 Derbouka Tek (G1), 9 Derbouka Ka (G#1), 10 Derbouka Slap (A1), 11 Tar Hit (A#1), 12 Tar Jingle (B1), 13 Tar Roll (C2), 14 Hand Claps (C#2), 15 Clap (D2), 16 Zil (D#2)

| Style | Tempo | Meter |
|---|---|---|
| Staifi 1 | 128 BPM | 2/4 |
| Staifi 2 | 134 BPM | 2/4 |
| Staifi Fast | 152 BPM | 2/4 |
| Chaoui | 118 BPM | 2/4 |
| Chaoui 6/8 | 112 BPM | 6/8 |
| Rahaba | 104 BPM | 6/8 |
| Naili | 116 BPM | 6/8 |
| Zorna Tbel | 126 BPM | 2/4 |
| Fantasia | 120 BPM | 2/4 |
| Aroubi Zorna | 118 BPM | 2/4 |
| Reggada | 132 BPM | 2/4 |
| Henna Night | 110 BPM | 4/4 |
| Procession | 100 BPM | 4/4 |

### Diwane kit (12 styles)

_Algerian gnawa (diwane): karkabou, tbel, bendir, guellal and claps_

**Pads:** 1 Karkabou Open (C1), 2 Karkabou Closed (C#1), 3 Tbel Dum (D1), 4 Tbel Tak (D#1), 5 Bendir Dum (E1), 6 Bendir Tak (F1), 7 Bendir Mute (F#1), 8 Hand Claps (G1), 9 Clap (G#1), 10 Guellal Dum (A1), 11 Guellal Tak (A#1), 12 Tinde (B1), 13 Tar Hit (C2), 14 Tar Jingle (C#2), 15 Derbouka Dum (D2), 16 Derbouka Tek (D#2)

| Style | Tempo | Meter |
|---|---|---|
| Diwane 1 | 104 BPM | 12/8 |
| Diwane 2 | 112 BPM | 12/8 |
| Diwane Fast | 132 BPM | 12/8 |
| Diwane Slow | 84 BPM | 12/8 |
| Diwane Trance | 120 BPM | 12/8 |
| Boussaadia | 116 BPM | 12/8 |
| Diwane 4/4 | 100 BPM | 4/4 |
| Diwane Lila | 92 BPM | 12/8 |
| Diwane Hadra | 126 BPM | 12/8 |
| Karkabou Solo | 110 BPM | 12/8 |
| Ganga | 118 BPM | 2/4 |
| Diwane Guellal | 108 BPM | 12/8 |

### Sahara kit (13 styles)

_Sahara and the south-west: guellal, tinde, bendir, karkabou, claps_

**Pads:** 1 Guellal Dum (C1), 2 Guellal Tak (C#1), 3 Tinde (D1), 4 Bendir Dum (D#1), 5 Bendir Tak (E1), 6 Bendir Mute (F1), 7 Bendir Edge (F#1), 8 Hand Claps (G1), 9 Clap (G#1), 10 Karkabou Open (A1), 11 Karkabou Closed (A#1), 12 Derbouka Dum (B1), 13 Derbouka Tek (C2), 14 Tar Hit (C#2), 15 Tar Jingle (D2), 16 Zil (D#2)

| Style | Tempo | Meter |
|---|---|---|
| Allaoui 1 | 138 BPM | 2/4 |
| Allaoui 2 | 146 BPM | 2/4 |
| Ahellil | 88 BPM | 6/8 |
| Tinde 1 | 108 BPM | 6/8 |
| Tinde 2 | 118 BPM | 6/8 |
| Tergui | 112 BPM | 6/8 |
| Sahraoui 6/8 | 120 BPM | 6/8 |
| Sahraoui 2/4 | 124 BPM | 2/4 |
| Baroud | 112 BPM | 2/4 |
| Saharan Hadra | 128 BPM | 6/8 |
| Guellal Groove | 116 BPM | 4/4 |
| Bechar | 120 BPM | 6/8 |
| Gourara Fast | 140 BPM | 6/8 |

### Andalusian kit (12 styles)

_Andalusian nouba of Tlemcen, Algiers and Constantine: clay derbouka, tar, zil_

**Pads:** 1 Derbouka Dum (C1), 2 Derbouka Tek (C#1), 3 Derbouka Ka (D1), 4 Derbouka Slap (D#1), 5 Derbouka Pop (E1), 6 Tar Hit (F1), 7 Tar Jingle (F#1), 8 Tar Roll (G1), 9 Bendir Dum (G#1), 10 Bendir Tak (A1), 11 Zil (A#1), 12 Clap (B1), 13 Wood Block (C2), 14 Hand Claps (C#2)

| Style | Tempo | Meter |
|---|---|---|
| Msaddar | 70 BPM | 4/4 |
| Btaihi | 80 BPM | 4/4 |
| Derj | 96 BPM | 4/4 |
| Insiraf | 110 BPM | 6/8 |
| Khlass | 140 BPM | 6/8 |
| Zendani | 120 BPM | 2/4 |
| Malouf | 92 BPM | 4/4 |
| Gharnati | 88 BPM | 4/4 |
| Hawzi Andalous | 100 BPM | 4/4 |
| Nouba Fast | 150 BPM | 2/4 |
| Andalous 3/4 | 96 BPM | 3/4 |
| Mjenba | 108 BPM | 4/4 |

### Producer kit (14 styles)

_Rai trap, DZ drill, afro rai and house: 808, drums and real derbouka_

**Pads:** 1 808 (C1), 2 Kick (C#1), 3 Snare (D1), 4 Clap (D#1), 5 Rim (E1), 6 Hi-Hat (F1), 7 Open Hat (F#1), 8 Crash (G1), 9 Derbouka Dum (G#1), 10 Derbouka Tek (A1), 11 Derbouka Ka (A#1), 12 Shaker (B1), 13 Tar Jingle (C2), 14 Hand Claps (C#2), 15 Karkabou Open (D2), 16 Karkabou Closed (D#2)

| Style | Tempo | Meter |
|---|---|---|
| Rai Trap 1 | 140 BPM | 4/4 |
| Rai Trap 2 | 150 BPM | 4/4 |
| DZ Drill 1 | 142 BPM | 4/4 |
| DZ Drill 2 | 144 BPM | 4/4 |
| Rai House | 124 BPM | 4/4 |
| Afro Rai 1 | 108 BPM | 4/4 |
| Afro Rai 2 | 104 BPM | 4/4 |
| Rai Reggaeton | 96 BPM | 4/4 |
| Rai Love 2020 | 100 BPM | 4/4 |
| Chaabi Trap | 136 BPM | 4/4 |
| Gnawa Trap | 140 BPM | 4/4 |
| Boom Bap DZ | 90 BPM | 4/4 |
| Rai Pop 2000 | 112 BPM | 4/4 |
| Wedding Trap | 146 BPM | 2/4 |


## 8. Support
HUMPIRE PLUGINS — https://humpireplugins.netlify.app
