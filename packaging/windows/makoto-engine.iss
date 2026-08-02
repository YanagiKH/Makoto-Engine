#ifndef SourceDir
  #error SourceDir must point to the CMake install staging directory
#endif
#ifndef OutputDir
  #define OutputDir "."
#endif
#ifndef Version
  #define Version "1.0.0"
#endif

[Setup]
AppId={{A3D1D49A-264C-4A07-9C68-6B01EC31BBD6}
AppName=Makoto Engine
AppVersion={#Version}
AppPublisher=YanagiKH
AppPublisherURL=https://github.com/YanagiKH/Makoto-Engine
AppSupportURL=https://github.com/YanagiKH/Makoto-Engine/issues
AppUpdatesURL=https://github.com/YanagiKH/Makoto-Engine/releases
DefaultDirName={autopf}\Makoto Engine
DefaultGroupName=Makoto Engine
DisableProgramGroupPage=yes
LicenseFile={#SourceDir}\share\doc\MakotoEngine\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=Makoto-Engine-{#Version}-Windows-x64-Setup
Compression=lzma2/ultra64
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
UninstallDisplayName=Makoto Engine {#Version}
ChangesEnvironment=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "addtopath"; Description: "Add Makoto Engine tools to PATH"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Registry]
Root: HKLM; Subkey: "SYSTEM\CurrentControlSet\Control\Session Manager\Environment"; ValueType: expandsz; ValueName: "Path"; ValueData: "{olddata};{app}\bin"; Tasks: addtopath; Check: NeedsPathEntry

[Icons]
Name: "{group}\Makoto Engine Doctor"; Filename: "{app}\bin\makoto-doctor.exe"; Parameters: "doctor"
Name: "{group}\Documentation"; Filename: "{app}\share\doc\MakotoEngine\README.md"
Name: "{group}\Uninstall Makoto Engine"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\bin\makoto-doctor.exe"; Parameters: "doctor"; Description: "Verify the installation"; Flags: postinstall runascurrentuser skipifsilent

[Code]
function NeedsPathEntry: Boolean;
var
  CurrentPath: String;
begin
  if not RegQueryStringValue(HKLM,
    'SYSTEM\CurrentControlSet\Control\Session Manager\Environment', 'Path', CurrentPath) then
    CurrentPath := '';
  Result := Pos(';' + ExpandConstant('{app}\bin') + ';', ';' + CurrentPath + ';') = 0;
end;

