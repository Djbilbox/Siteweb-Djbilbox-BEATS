; Windows installer for CONSTANTINE DRUMS (Inno Setup 6): Next / Next / Finish wizard.
; usage: ISCC.exe /DBinDir=<folder with 'CONSTANTINE DRUMS.vst3' and 'CONSTANTINE DRUMS.exe'> /DOutDir=<out> ConstantineDrums.iss
; Wizard images: make_art.py (art\).

#define AppName "CONSTANTINE DRUMS"
#define AppVersion "1.0.0"
#define Publisher "HUMPIRE PLUGINS"
#ifndef BinDir
  #define BinDir "C:\work\ar_bin"
#endif
#ifndef OutDir
  #define OutDir "C:\work\ar_release"
#endif

[Setup]
AppId={{44600649-EFED-4911-AA33-8F2134C5F2B7}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName}
AppPublisher={#Publisher}
AppPublisherURL=https://humpireplugins.netlify.app
AppSupportURL=https://humpireplugins.netlify.app
DefaultDirName={autopf}\HUMPIRE\{#AppName}
DefaultGroupName=HUMPIRE
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE.md
OutputDir={#OutDir}
OutputBaseFilename=CONSTANTINE_DRUMS_Setup
UninstallDisplayIcon={app}\{#AppName}.exe
UninstallDisplayName={#AppName}
Compression=lzma2/ultra64
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern dark
WizardSizePercent=110
WizardImageFile=art\wizard_164x314.bmp,art\wizard_192x386.bmp,art\wizard_246x459.bmp,art\wizard_273x556.bmp,art\wizard_328x604.bmp,art\wizard_355x700.bmp,art\wizard_410x797.bmp
WizardSmallImageFile=art\small_55x58.bmp,art\small_64x68.bmp,art\small_83x80.bmp,art\small_92x97.bmp,art\small_110x106.bmp,art\small_119x123.bmp,art\small_138x140.bmp
WizardImageStretch=no
WizardImageBackColor=$0A0907

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"

[Types]
Name: "full"; Description: "{cm:TypeFull}"
Name: "custom"; Description: "{cm:TypeCustom}"; Flags: iscustom

[Components]
Name: "vst3"; Description: "{cm:CompVst3}"; Types: full custom; Flags: fixed
Name: "app"; Description: "{cm:CompApp}"; Types: full

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Components: app

[Files]
Source: "{#BinDir}\{#AppName}.vst3\*"; DestDir: "{commoncf64}\VST3\{#AppName}.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#BinDir}\{#AppName}.exe"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "..\USER_GUIDE.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\GUIDE_FR.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppName}.exe"; Components: app
Name: "{group}\{#AppName} - User Guide"; Filename: "{app}\USER_GUIDE.md"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppName}.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppName}.exe"; Description: "{cm:LaunchProgram,{#AppName}}"; Components: app; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\{#AppName}.vst3"

[CustomMessages]
en.TypeFull=Full installation (VST3 plug-in + standalone app)
en.TypeCustom=Custom installation
en.CompVst3=VST3 plug-in (for FL Studio, Ableton Live, Cubase, Studio One, Reaper...)
en.CompApp=Standalone app (play without a DAW)
en.FinishedExtra=CONSTANTINE DRUMS is installed.%n%nRescan your plug-ins in your DAW: it is an instrument by HUMPIRE PLUGINS.
fr.TypeFull=Installation complète (plugin VST3 + application autonome)
fr.TypeCustom=Installation personnalisée
fr.CompVst3=Plugin VST3 (FL Studio, Ableton Live, Cubase, Studio One, Reaper...)
fr.CompApp=Application autonome (jouer sans logiciel)
fr.FinishedExtra=CONSTANTINE DRUMS est installé.%n%nRelancez le scan des plugins dans votre logiciel : c'est un instrument de HUMPIRE PLUGINS.

[Messages]
en.WelcomeLabel2=This will install [name/ver] on your computer: a drum machine and MIDI groove player with 8 kits, 104 Algerian styles and 1352 MIDI patterns, as a VST3 plug-in and a standalone app.%n%nIt is recommended that you close your DAW before continuing.
fr.WelcomeLabel2=Cet assistant va installer [name/ver] : une boîte à rythmes et un lecteur de grooves MIDI avec 8 kits, 104 styles algériens et 1352 motifs MIDI, en plugin VST3 et en application autonome.%n%nFermez votre logiciel de musique avant de continuer.

[Code]
procedure CurPageChanged(CurPageID: Integer);
begin
  if CurPageID = wpFinished then
    WizardForm.FinishedLabel.Caption := ExpandConstant('{cm:FinishedExtra}');
end;
