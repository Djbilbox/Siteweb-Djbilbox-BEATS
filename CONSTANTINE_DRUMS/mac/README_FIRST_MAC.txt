CONSTANTINE DRUMS - HUMPIRE PLUGINS (macOS)
==========================================

INSTALL (macOS 10.15 or later, Intel and Apple Silicon)
1. Right-click CONSTANTINE_DRUMS_Mac.pkg and choose "Open", then "Open" again.
   (Double-clicking may show "cannot be opened because the developer cannot be verified" - this is Apple's
   standard notice for software that is not distributed through the App Store. Right-click > Open is safe.)
   If it still refuses: System Settings > Privacy & Security > scroll down > "Open Anyway".
2. Follow the installer. It installs:
   - CONSTANTINE DRUMS.component (Audio Unit)  ->  /Library/Audio/Plug-Ins/Components
   - CONSTANTINE DRUMS.vst3                    ->  /Library/Audio/Plug-Ins/VST3
   - CONSTANTINE DRUMS.app (standalone)        ->  /Applications
3. Restart your DAW and rescan plug-ins. In Logic Pro: Plug-In Manager > Reset & Rescan Selection.
   The plug-in is an instrument (Audio Units > HUMPIRE PLUGINS > CONSTANTINE DRUMS).

If a plug-in is blocked on first load, run this once in Terminal:
   sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/Components/CONSTANTINE DRUMS.component" "/Library/Audio/Plug-Ins/VST3/CONSTANTINE DRUMS.vst3" "/Applications/CONSTANTINE DRUMS.app"

UNINSTALL: delete the three items listed above.

8 kits, 104 styles, 1352 MIDI patterns - see USER_GUIDE.md.
