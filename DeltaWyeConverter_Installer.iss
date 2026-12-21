; ============================================================
;  Inno Setup 6 script  –  Delta <-> Wye Converter Installer
;  Build with Inno Setup 6:  https://jrsoftware.org/isinfo.php
;  Run build.bat first to create DeltaWyeConverter.exe.
;  To compile: open this file in Inno Setup IDE and press F9
;              or run:  iscc DeltaWyeConverter_Installer.iss
; ============================================================

#define AppName      "Delta Wye Converter"
#define AppVersion   "1.1.3"
#define AppPublisher "Engr. APF"
#define AppExeName   "DeltaWyeConverter.exe"
#define AppID        "{{A3F8C2D1-5E6B-4A7C-9D0E-1F2B3C4D5E6F}"

[Setup]
; ----------------------------------------------------------
;  Identity & versioning
; ----------------------------------------------------------
AppId={#AppID}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
VersionInfoVersion={#AppVersion}
VersionInfoDescription={#AppName}
VersionInfoCompany={#AppPublisher}

; ----------------------------------------------------------
;  Install location  (defaults to  C:\Program Files\Delta Wye Converter)
; ----------------------------------------------------------
DefaultDirName={autopf}\{#AppName}
DisableDirPage=no
DirExistsWarning=auto

; ----------------------------------------------------------
;  Start Menu folder
; ----------------------------------------------------------
DefaultGroupName={#AppName}
DisableProgramGroupPage=no

; ----------------------------------------------------------
;  Output  –  the installer EXE is written into  installer\
; ----------------------------------------------------------
OutputDir=installer
OutputBaseFilename=DeltaWyeConverter_Setup_v{#AppVersion}
Compression=lzma2/ultra64
SolidCompression=yes
CompressionThreads=auto

; ----------------------------------------------------------
;  Visuals
; ----------------------------------------------------------
SetupIconFile=IIEE2.ico
UninstallDisplayIcon={app}\IIEE2.ico
WizardStyle=modern

; ----------------------------------------------------------
;  Privileges  –  'lowest' lets a non-admin user install to
;  their own profile; change to 'admin' if you want a
;  machine-wide install only.
; ----------------------------------------------------------
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog

; ----------------------------------------------------------
;  64-bit Windows 10 or later  (the MSYS2 UCRT64 build needs both)
; ----------------------------------------------------------
MinVersion=10.0
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

; ----------------------------------------------------------
;  Add/Remove Programs entry
; ----------------------------------------------------------
UninstallDisplayName={#AppName}
; Versions before 1.1.1 told the uninstaller to delete the whole install folder.
; Start a new uninstall log so that instruction is not kept after an upgrade.
UninstallLogMode=overwrite
AppCopyright=Copyright (C) 2026 {#AppPublisher}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
; Optional shortcuts the user can tick/untick on the wizard
Name: "desktopicon"; Description: "Create a &Desktop shortcut"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
; Main executable  (created by build.bat)
Source: "{#AppExeName}"; DestDir: "{app}"; Flags: ignoreversion

; Application icon  (stored alongside the EXE so the uninstall entry can show it)
Source: "IIEE2.ico"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
; Start Menu shortcut
Name: "{group}\{#AppName}";          Filename: "{app}\{#AppExeName}"; IconFilename: "{app}\IIEE2.ico"
Name: "{group}\Uninstall {#AppName}"; Filename: "{uninstallexe}";     IconFilename: "{app}\IIEE2.ico"

; Desktop shortcut  (only if the task was ticked)
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExeName}"; IconFilename: "{app}\IIEE2.ico"; Tasks: desktopicon

[Run]
; Offer to launch the app after installation
Filename: "{app}\{#AppExeName}"; Description: "Launch {#AppName} now"; Flags: nowait postinstall skipifsilent
