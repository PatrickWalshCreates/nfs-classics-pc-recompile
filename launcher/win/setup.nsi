; SPDX-License-Identifier: GPL-3.0-or-later
; The Windows setup program: puts the launcher and its kit in the player's own programs folder; no administrator needed.
; tools/make_win_setup.sh runs it: makensis -DVERSION=... -DAPP=<folder> -DOUT=<file> setup.nsi
Unicode true
!include MUI2.nsh
!include x64.nsh
!include WinVer.nsh
!include FileFunc.nsh
!define NAME "Need for Speed Classics"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\NeedForSpeedClassics"
Name "${NAME}"
OutFile "${OUT}"
; always this folder: updating and uninstalling delete kit and ui in it, so it is never one the player chose
InstallDir "$LOCALAPPDATA\Programs\${NAME}"
RequestExecutionLevel user
SetCompressor /SOLID lzma
SetCompressorDictSize 64
ManifestDPIAware true
BrandingText "${NAME} ${VERSION}. Holds no game code or data."
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${NAME}"
VIAddVersionKey "FileDescription" "${NAME} setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "GPL-3.0-or-later"

!define MUI_ICON "launcher.ico"
!define MUI_UNICON "launcher.ico"
!define MUI_WELCOMEPAGE_TITLE "${NAME} ${VERSION}"
!define MUI_WELCOMEPAGE_TEXT "This puts the launcher on your PC.$\r$\n$\r$\nThe five games are not in it: the launcher builds each one from your own disc, once, and then it opens like any other program.$\r$\n$\r$\nHave an older version? Install over it. Your games and saves stay."
!define MUI_FINISHPAGE_RUN "$INSTDIR\${NAME}.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Open ${NAME}"
!define MUI_FINISHPAGE_TEXT "It's also in your Start menu: press the Windows key and type ${NAME}."
; the finish page's second box, used for the desktop icon
!define MUI_FINISHPAGE_SHOWREADME ""
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Put an icon on the desktop"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION DesktopIcon
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!define MUI_UNCONFIRMPAGE_TEXT_TOP "This removes the launcher. The games you built and your saves stay, in $LOCALAPPDATA\Need for Speed Classics PC. Delete that folder too if you want them gone."
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Function DesktopIcon
  SetOutPath "$INSTDIR"
  CreateShortCut "$DESKTOP\${NAME}.lnk" "$INSTDIR\${NAME}.exe"
FunctionEnd

!macro CloseLauncher un
Function ${un}CloseLauncher
  StrCpy $1 0
  again:
  FindWindow $0 "NfsClassicsLauncher"
  IntCmp $0 0 closed
  IntOp $1 $1 + 1
  IntCmp $1 20 closed
  SendMessage $0 ${WM_CLOSE} 0 0 /TIMEOUT=30000
  Sleep 500
  Goto again
  closed:
FunctionEnd
!macroend
!insertmacro CloseLauncher ""
!insertmacro CloseLauncher "un."

Function .onInit
  ${IfNot} ${RunningX64}
  ${OrIfNot} ${AtLeastWin10}
    MessageBox MB_OK|MB_ICONSTOP "${NAME} needs 64-bit Windows 10 or 11." /SD IDOK
    Abort
  ${EndIf}
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\${NAME}"
FunctionEnd

Section
  Call CloseLauncher
  SetOutPath "$INSTDIR"
  RMDir /r "$INSTDIR\kit"
  RMDir /r "$INSTDIR\ui"
  File /r "${APP}/*.*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateDirectory "$SMPROGRAMS\${NAME}"
  CreateShortCut "$SMPROGRAMS\${NAME}\${NAME}.lnk" "$INSTDIR\${NAME}.exe"
  WriteRegStr HKCU "${KEY}" "DisplayName" "${NAME}"
  WriteRegStr HKCU "${KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\${NAME}.exe"
  WriteRegStr HKCU "${KEY}" "Publisher" "PatrickWalshCreates"
  WriteRegStr HKCU "${KEY}" "URLInfoAbout" "https://github.com/PatrickWalshCreates/nfs-classics-pc-recompile"
  WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  IntFmt $0 "0x%08X" $0
  WriteRegDWORD HKCU "${KEY}" "EstimatedSize" "$0"
SectionEnd

Section "Uninstall"
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\${NAME}"
  Call un.CloseLauncher
  RMDir /r "$INSTDIR\kit"
  RMDir /r "$INSTDIR\ui"
  Delete "$INSTDIR\${NAME}.exe"
  Delete "$INSTDIR\WebView2Loader.dll"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\${NAME}\${NAME}.lnk"
  RMDir "$SMPROGRAMS\${NAME}"
  Delete "$DESKTOP\${NAME}.lnk"
  DeleteRegKey HKCU "${KEY}"
SectionEnd
