[Setup]
AppName=TScanPlus
AppVersion=1.04
AppPublisher=TSMART
DefaultDirName={autopf}\TScanPlus
DefaultGroupName=TScanPlus
OutputDir=d:\ePTO_total\eVCUDiagAgent\installer\output
OutputBaseFilename=TScanPlus_setup
Compression=lzma
SolidCompression=yes
PrivilegesRequired=admin
SetupIconFile=d:\ePTO_total\eVCUDiagAgent\eVCUDiagAgent\res\eVCUDiagAgent.ico

[Languages]
Name: "korean"; MessagesFile: "compiler:Languages\Korean.isl"

[Files]
Source: "d:\ePTO_total\eVCUDiagAgent\eVCUDiagAgent\x64\Release\TScanPlus.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\TScanPlus"; Filename: "{app}\TScanPlus.exe"
Name: "{commondesktop}\TScanPlus"; Filename: "{app}\TScanPlus.exe"

[Run]
Filename: "{app}\TScanPlus.exe"; Description: "TScanPlus 실행"; Flags: nowait postinstall skipifsilent
