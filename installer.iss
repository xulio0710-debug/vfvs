[Setup]
AppName=VFCS
AppVersion=1.0.0
AppPublisher=Prod Gebe
DefaultDirName={commoncf64}\VST3\VFCS.vst3
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
MinVersion=10.0
OutputBaseFilename=VFCS_1.0.0_Setup

[Files]
Source: "{#Source}\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion
