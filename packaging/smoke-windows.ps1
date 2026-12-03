param([Parameter(Mandatory=$true)][string]$ExePath)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
# Test the bundled runtime without the build machine's Qt plugin configuration.
Remove-Item Env:QT_PLUGIN_PATH,Env:QML2_IMPORT_PATH,Env:QT_ROOT_DIR -ErrorAction SilentlyContinue
$env:PATH=(($env:PATH -split ';') | Where-Object {$_ -notmatch '[\\/]Qt[\\/]'}) -join ';'
$exe=(Resolve-Path $ExePath).Path
$launcher=Start-Process -FilePath $exe -PassThru
$native=$null
for($i=0;$i -lt 40;$i++) {
    Start-Sleep -Seconds 1
    $native=Get-Process FlightTimerApp -ErrorAction SilentlyContinue | Select-Object -First 1
    if($native) {$native.Refresh(); if($native.MainWindowHandle -ne 0) {break}}
    $launcher.Refresh()
    if($launcher.HasExited) {throw "Launcher exited before the application opened: $($launcher.ExitCode)"}
}
if(-not $native -or $native.MainWindowHandle -eq 0) {throw 'Native window did not open'}
Start-Sleep -Seconds 3
$native.Refresh()
if($native.HasExited) {throw 'Application crashed after startup'}
$window=[System.Windows.Automation.AutomationElement]::FromHandle($native.MainWindowHandle)
$elements=$window.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)
$names=@($elements | ForEach-Object {$_.Current.Name} | Where-Object {$_})
New-Item -ItemType Directory -Force packaging/test-results | Out-Null
$names | Out-File packaging/test-results/launch-ui.txt -Encoding utf8
if(($names -join "`n") -notmatch 'Pilih tujuan') {throw 'Booking/home screen is missing'}
$sceneUnavailable=(($names -join "`n") -match 'Scene tidak tersedia')
# Get-Process opens no persistent handle by default. Retain one before exit,
# otherwise .NET can return a null ExitCode after the short-lived child closes.
$nativeHandle=$native.Handle
if(-not $native.CloseMainWindow()) {throw 'Could not request normal close'}
if(-not $native.WaitForExit(15000)) {throw 'Native app failed to close'}
if(-not $launcher.WaitForExit(15000)) {throw 'Launcher failed to close'}
$profile=Join-Path $env:APPDATA 'FlightTimer/FlightTimer/app-data/state.json'
if(-not (Test-Path $profile)) {throw 'Profile was not saved'}
$state=Get-Content $profile -Raw | ConvertFrom-Json
$report=[ordered]@{
    source_commit=$env:GITHUB_SHA
    os=(Get-CimInstance Win32_OperatingSystem).Caption
    exe_sha256=(Get-FileHash $exe -Algorithm SHA256).Hash.ToLowerInvariant()
    home_screen_found=$true
    native_exit_code=$native.ExitCode
    launcher_exit_code=$launcher.ExitCode
    profile_created=$true
    schema_version=$state.schema_version
    scene_unavailable=$sceneUnavailable
    scope='Actual packaged launcher startup, home UI, normal close and local save. Physical GPU/FPS and sleep remain untested.'
}
$report | ConvertTo-Json | Out-File packaging/test-results/windows-launch-report.json -Encoding utf8
$report | ConvertTo-Json
if($native.ExitCode -ne 0 -or $launcher.ExitCode -ne 0) {throw 'Nonzero exit code'}
