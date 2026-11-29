"""Writes USER_GUIDE.md (English) and GUIDE_FR.md from the rhythm book, so the style lists never drift."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from styles import KITS, STYLES, ROLES

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
n_styles = len(STYLES)
n_patterns = n_styles * 13


def note_name(n):
    names = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
    return names[n % 12] + str(n // 12 - 2)


def kit_tables(lang):
    out = []
    for k in KITS:
        styles = [s for s in STYLES if s['kit'] == k['name']]
        out.append(f"### {k['name']} kit ({len(styles)} styles)\n")
        out.append(f"_{k['desc']}_\n")
        pads = ', '.join(f"{i + 1} {ROLES[r][1]} ({note_name(36 + i)})" for i, r in enumerate(k['pads']))
        out.append(('**Pads:** ' if lang == 'en' else '**Pads :** ') + pads + '\n')
        out.append('| Style | Tempo | Meter |' if lang == 'en' else '| Style | Tempo | Mesure |')
        out.append('|---|---|---|')
        for s in styles:
            out.append(f"| {s['name']} | {s['bpm']} BPM | {s['meter']} |")
        out.append('')
    return '\n'.join(out)


EN = f"""# CONSTANTINE DRUMS — User Guide

**HUMPIRE PLUGINS** · drum machine and MIDI groove player for Algerian music.

{len(KITS)} kits · {n_styles} styles · {n_patterns} MIDI patterns (13 per style) · 16 pads · 16 stereo outputs ·
VST3, AU (macOS) and standalone app, Windows and macOS. Everything is inside the plug-in: no sampler, no Kontakt,
no sample folder to install.

## 1. Install
- **Windows:** run `CONSTANTINE_DRUMS_Setup.exe` (Next / Next / Finish). The VST3 goes to
  `C:\\Program Files\\Common Files\\VST3`, the standalone app to `C:\\Program Files\\HUMPIRE\\CONSTANTINE DRUMS`.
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
{{TABLES}}

## 8. Support
HUMPIRE PLUGINS — https://humpireplugins.netlify.app
"""

FR = f"""# CONSTANTINE DRUMS — Guide (français)

**HUMPIRE PLUGINS** · boîte à rythmes et lecteur de grooves MIDI pour la musique algérienne.

{len(KITS)} kits · {n_styles} styles · {n_patterns} motifs MIDI (13 par style) · 16 pads · 16 sorties stéréo ·
VST3, AU (macOS) et application autonome, Windows et macOS. Tout est dans le plugin : pas de Kontakt, pas de
dossier de samples à installer.

## Utilisation rapide
1. Page **PLAYER** : choisis un **kit** (Chaabi, Rai, Kabyle, Zorna, Diwane, Sahara, Andalusian, Producer), puis un
   **style** (double-clic pour jouer).
2. Les 13 motifs : **Intro 1-3**, **Main A-D** (du rythme de base A à l'orchestre complet D), **Fill 1-4**,
   **Break**, **Ending**. Pendant la lecture, le motif choisi démarre à la mesure suivante (il clignote en doré).
3. **SYNC DAW** : démarre/arrête avec ton logiciel. **DAW TEMPO** : suit le tempo du logiciel (sinon fais glisser la
   case tempo ; double-clic = tempo du style). **SWING**, **HUMANIZE**, **DYNAMICS**.
4. **DRAG MIDI** : glisse le motif dans FL Studio / Ableton… **EXPORT STYLE** : enregistre les 13 fichiers MIDI du style.
5. Clavier : **C1 à D#2** jouent les 16 pads ; **C-1 à C0** choisissent les motifs (C-1 = Intro 1 … C0 = Ending).
6. Page **KIT** : clique un pad pour l'écouter ; réglages Volume, Pan, Tune, Attack, Decay, Filter, Reverb, Mute, Solo,
   Gate, sortie et groupe de coupure (choke). Réverbe de salle : Size, Damping, Low cut, High cut.
7. Page **MIXER** : 16 tranches avec sortie, pan, envoi réverbe, fader et vumètre. Active les sorties 2-16 dans ton
   logiciel pour envoyer chaque pad sur sa propre piste.

## Kits et styles
{{TABLES}}
"""

open(os.path.join(root, 'USER_GUIDE.md'), 'w', encoding='utf-8').write(EN.replace('{TABLES}', kit_tables('en')))
open(os.path.join(root, 'GUIDE_FR.md'), 'w', encoding='utf-8').write(FR.replace('{TABLES}', kit_tables('fr')))
print('guides written:', n_styles, 'styles')
