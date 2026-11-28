#ifndef PackageDir
  #error PackageDir is required
#endif
#ifndef SetupOutput
  #error SetupOutput is required
#endif
[Setup]
AppId=NEXUS-VR-Windows-Test
AppName=NEXUS VR - Windows Test
AppVersion=0.1.6
AppPublisher=Philou Cyberpunk
AppPublisherURL=https://philippe015.github.io/NEXUS-VR/
DefaultDirName={autopf}\NEXUS VR Test
DefaultGroupName=NEXUS VR Test
UninstallDisplayIcon={app}\NexusVR.exe
OutputDir={#SetupOutput}
OutputBaseFilename=NEXUS-VR-Setup
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
MinVersion=10.0.22000
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupLogging=yes
[Languages]
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"
[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked
[Files]
Source: "{#PackageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{group}\Nexus City - Desktop"; Filename: "{app}\NexusVR.exe"; Parameters: "/Game/NexusVR/Maps/NexusCity -nohmd"; WorkingDir: "{app}"
Name: "{group}\VRTest - OpenXR"; Filename: "{app}\NexusVR.exe"; Parameters: "/Game/NexusVR/Maps/VRTest -vr"; WorkingDir: "{app}"
Name: "{group}\Uninstall NEXUS VR"; Filename: "{uninstallexe}"
Name: "{commondesktop}\Nexus City - Desktop"; Filename: "{app}\NexusVR.exe"; Parameters: "/Game/NexusVR/Maps/NexusCity -nohmd"; WorkingDir: "{app}"; Tasks: desktopicon
[Run]
Filename: "{app}\Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe"; Parameters: "/quiet /norestart"; StatusMsg: "Installing Unreal Engine prerequisites..."; Flags: waituntilterminated; Check: HasPrereq
Filename: "{app}\NexusVR.exe"; Parameters: "/Game/NexusVR/Maps/NexusCity -nohmd"; Description: "Launch Nexus City (desktop)"; WorkingDir: "{app}"; Flags: postinstall nowait skipifsilent runasoriginaluser
[Code]
function HasPrereq: Boolean;
begin
  Result := FileExists(ExpandConstant('{app}\Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe'));
end;
