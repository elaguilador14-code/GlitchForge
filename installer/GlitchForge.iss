[Setup]
AppName=GlitchForge
AppVersion=1.2.0
AppPublisher=GlitchForge
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=GlitchForge-Installer
Compression=lzma
SolidCompression=yes
Uninstallable=yes
CreateUninstallRegKey=yes
UninstallFilesDir={commoncf64}\VST3\GlitchForge-uninstall

[Files]
Source: "..\build\GlitchForge_artefacts\Release\VST3\GlitchForge.vst3\*"; \
  DestDir: "{commoncf64}\VST3\GlitchForge.vst3"; Flags: recursesubdirs ignoreversion

[Messages]
FinishedLabel=GlitchForge se instalo en la carpeta VST3 del sistema. Abre Reaper o Audition y escanea plugins.
