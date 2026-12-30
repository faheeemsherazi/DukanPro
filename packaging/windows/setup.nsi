Unicode true
Target amd64-unicode
RequestExecutionLevel user
SetCompressor /SOLID lzma
Name "DukanPro"
OutFile "DukanPro-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\DukanPro"
Icon "DukanPro.ico"
UninstallIcon "DukanPro.ico"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\DukanPro"
!include "MUI2.nsh"
!define MUI_ICON "DukanPro.ico"
!define MUI_UNICON "DukanPro.ico"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\DukanPro.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Section "DukanPro"
  SetOutPath "$INSTDIR"
  File /r "payload\*.*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$DESKTOP\DukanPro.lnk" "$INSTDIR\DukanPro.exe"
  CreateShortcut "$SMPROGRAMS\DukanPro.lnk" "$INSTDIR\DukanPro.exe"
  WriteRegStr HKCU "${KEY}" "DisplayName" "DukanPro"
  WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\DukanPro.exe"
  WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd
Section "Uninstall"
  Delete "$DESKTOP\DukanPro.lnk"
  Delete "$SMPROGRAMS\DukanPro.lnk"
  !include "remove-files.nsh"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${KEY}"
SectionEnd
