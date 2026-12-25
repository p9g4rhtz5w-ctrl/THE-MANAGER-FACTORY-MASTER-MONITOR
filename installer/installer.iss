[Setup]
AppName=THE MANAGER FACTORY STUDIO MASTER
AppVersion=1.0.0
AppPublisher=The Manager Factory Studios
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
OutputDir=Output
OutputBaseFilename=StudioMaster-1.0.0-Windows64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallFilesDir={commonpf64}\The Manager Factory\Studio Master

[Files]
Source: "..\build\StudioMaster_artefacts\Release\VST3\THE MANAGER FACTORY STUDIO MASTER.vst3\*"; DestDir: "{commoncf64}\VST3\THE MANAGER FACTORY STUDIO MASTER.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
