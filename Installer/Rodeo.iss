; Inno Setup script for Rodeo (Windows VST3 + standalone). Build: iscc /DAppVersion=0.1.0 /DBuildDir=..\build Installer\Rodeo.iss
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef BuildDir
  #define BuildDir "..\build"
#endif
#ifndef ArtDir
  #define Art BuildDir + "\HybridPolySynth_artefacts\Release"
#else
  #define Art ArtDir
#endif
; optional: /DSoundsDir=C:\path\to\sounds adds the factory sounds (see Tools\build_installer_with_sounds.bat)

[Setup]
AppId={{B7C1E2A4-5D3F-4B6A-9E21-0A1B2C3D4E5F}
AppName=Rodeo
AppVersion={#AppVersion}
AppPublisher=Newgen Circuits
DefaultDirName={autopf}\Newgen Circuits\Rodeo
DefaultGroupName=Newgen Circuits
DisableProgramGroupPage=yes
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
OutputDir=..\installer-out
OutputBaseFilename=Rodeo-{#AppVersion}-Windows-Setup
Compression=lzma2
SolidCompression=yes
PrivilegesRequired=admin
UninstallDisplayName=Rodeo by Newgen Circuits
WizardStyle=modern

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plug-in"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone application"; Types: full
#ifdef SoundsDir
Name: "sounds"; Description: "Factory sounds"; Types: full custom
#endif

[Files]
Source: "{#Art}\VST3\Rodeo.vst3\*"; DestDir: "{commoncf64}\VST3\Rodeo.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion; Components: vst3
Source: "{#Art}\Standalone\Rodeo.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone

#ifdef SoundsDir
[Dirs]
Name: "{commonappdata}\Newgen Circuits\Rodeo\Sounds"; Permissions: users-modify; Components: sounds
[Files]
Source: "{#SoundsDir}\*"; DestDir: "{commonappdata}\Newgen Circuits\Rodeo\Sounds"; Excludes: "manifest_backup*,*.bak,User,User\*"; Flags: recursesubdirs createallsubdirs ignoreversion; Components: sounds
#endif

[Icons]
Name: "{group}\Rodeo"; Filename: "{app}\Rodeo.exe"; Components: standalone
Name: "{group}\Uninstall Rodeo"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\Rodeo.exe"; Description: "Start Rodeo"; Flags: postinstall nowait skipifsilent unchecked; Components: standalone
