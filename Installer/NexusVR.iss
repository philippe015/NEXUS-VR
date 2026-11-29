#ifndef PackageDir
  #error PackageDir is required
#endif
#ifndef SetupOutput
  #error SetupOutput is required
#endif
#ifndef AppVersion
  #define AppVersion "0.1.6"
#endif
#if AppVersion == "0.1.7"
  #define VrPreview
#endif
[Setup]
#ifdef VrPreview
AppId=NEXUS-VR-017-VR-Test-2
DefaultDirName={autopf}\NEXUS VR 017 Test 2
DefaultGroupName=NEXUS VR 017 Test 2
#else
AppId=NEXUS-VR-Windows-Test
DefaultDirName={autopf}\NEXUS VR Test
DefaultGroupName=NEXUS VR Test
#endif
AppName=NEXUS VR - Préversion expérimentale
AppVersion={#AppVersion}
AppPublisher=Philou Cyberpunk
AppPublisherURL=https://philippe015.github.io/NEXUS-VR/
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
#ifdef VrPreview
Name: "{group}\NEXUS VR"; Filename: "{app}\NexusLauncher.exe"; WorkingDir: "{app}"
Name: "{group}\Nexus City - VR"; Filename: "{app}\NexusLauncher.exe"; WorkingDir: "{app}"
Name: "{group}\Nexus City - Desktop"; Filename: "{app}\NexusLauncher.exe"; Parameters: "--desktop"; WorkingDir: "{app}"
Name: "{group}\VRTest - OpenXR"; Filename: "{app}\NexusLauncher.exe"; Parameters: "--vrtest"; WorkingDir: "{app}"
Name: "{group}\Uninstall NEXUS VR"; Filename: "{uninstallexe}"
Name: "{commondesktop}\NEXUS VR 017 Test 2"; Filename: "{app}\NexusLauncher.exe"; WorkingDir: "{app}"; Tasks: desktopicon
#else
Name: "{group}\Nexus City - Desktop"; Filename: "{app}\NexusVR.exe"; Parameters: "/Game/NexusVR/Maps/NexusCity -nohmd"; WorkingDir: "{app}"
Name: "{group}\VRTest - OpenXR"; Filename: "{app}\NexusVR.exe"; Parameters: "/Game/NexusVR/Maps/VRTest -vr"; WorkingDir: "{app}"
Name: "{group}\Uninstall NEXUS VR"; Filename: "{uninstallexe}"
Name: "{commondesktop}\Nexus City - Desktop"; Filename: "{app}\NexusVR.exe"; Parameters: "/Game/NexusVR/Maps/NexusCity -nohmd"; WorkingDir: "{app}"; Tasks: desktopicon
#endif
[Run]
Filename: "{app}\Engine\Extras\Redist\en-us\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "Installing Microsoft Visual C++ x64 runtime..."; Flags: waituntilterminated
#ifdef VrPreview
Filename: "{app}\NexusLauncher.exe"; Description: "Ouvrir le lanceur NEXUS VR"; WorkingDir: "{app}"; Flags: postinstall nowait skipifsilent runasoriginaluser
#else
Filename: "{app}\NexusVR.exe"; Parameters: "/Game/NexusVR/Maps/NexusCity -nohmd"; Description: "Launch Nexus City (desktop)"; WorkingDir: "{app}"; Flags: postinstall nowait skipifsilent runasoriginaluser
#endif
