Unicode true
RequestExecutionLevel user
SilentInstall silent
SilentUnInstall silent
SetCompress force
SetCompressor /SOLID lzma
SetCompressorDictSize 32
SetOverwrite on
AutoCloseWindow true
ShowInstDetails hide

Name "Flight Timer Portable"
OutFile "out\FlightTimer.exe"

Section "Run Flight Timer"
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File /r "stage\*.*"

  ClearErrors
  ExecWait '"$PLUGINSDIR\FlightTimerApp.exe"' $0
  IfErrors launch_failed
  IntCmp $0 0 launch_succeeded child_failed child_failed

launch_succeeded:
  StrCpy $1 0
  Goto launch_done

child_failed:
  SetSilent normal
  MessageBox MB_ICONEXCLAMATION|MB_OK "Flight Timer exited with code $0. If startup failed, extract FlightTimer-native-win64.zip and launch FlightTimerApp.exe to inspect the deployment."
  StrCpy $1 $0
  Goto launch_done

launch_failed:
  SetSilent normal
  MessageBox MB_ICONSTOP|MB_OK "Flight Timer could not start from its temporary runtime. Re-download FlightTimer.exe, or extract FlightTimer-native-win64.zip and launch FlightTimerApp.exe to inspect dependencies."
  StrCpy $1 1

launch_done:
  SetOutPath "$TEMP"
  RMDir /r "$PLUGINSDIR"
  SetErrorLevel $1
SectionEnd
