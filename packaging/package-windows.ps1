[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$BuildDir,

    [Parameter(Mandatory = $true)]
    [string]$QtBinDir
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$repositoryRoot = Split-Path -Parent $PSScriptRoot
function Resolve-WorkspacePath([string]$PathValue) {
    if ([IO.Path]::IsPathRooted($PathValue)) {
        return [IO.Path]::GetFullPath($PathValue)
    }
    return [IO.Path]::GetFullPath((Join-Path $repositoryRoot $PathValue))
}

$buildRoot = Resolve-WorkspacePath $BuildDir
$qtBin = Resolve-WorkspacePath $QtBinDir
$releaseDir = Join-Path $buildRoot 'Release'
$appExe = Join-Path $releaseDir 'FlightTimerApp.exe'
$stageDir = Join-Path $PSScriptRoot 'stage'
$outputDir = Join-Path $PSScriptRoot 'out'
$nsisVersion = '3.10'
$nsisArchiveName = "nsis-$nsisVersion.zip"
$nsisUrl = "https://downloads.sourceforge.net/project/nsis/NSIS%203/$nsisVersion/$nsisArchiveName"
# SHA-256 published for this exact NSIS ZIP by the NSIS release-data project.
$nsisSha256 = 'fcdce3229717a2a148e7cda0ab5bdb667f39d8fb33ede1da8dabc336bd5ad110'

if (-not (Test-Path -LiteralPath $appExe -PathType Leaf)) {
    throw "Release executable not found: $appExe"
}
if (-not (Test-Path -LiteralPath (Join-Path $qtBin 'windeployqt.exe') -PathType Leaf)) {
    throw "windeployqt.exe not found in: $qtBin"
}

Remove-Item -LiteralPath $stageDir, $outputDir -Recurse -Force -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force -Path $stageDir, $outputDir | Out-Null
Copy-Item -LiteralPath $appExe -Destination (Join-Path $stageDir 'FlightTimerApp.exe')

$windeployqt = Join-Path $qtBin 'windeployqt.exe'
& $windeployqt --release --compiler-runtime --dir $stageDir (Join-Path $stageDir 'FlightTimerApp.exe')
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed with exit code $LASTEXITCODE" }

$requiredQtFiles = @(
    'Qt6Core.dll',
    'Qt6Gui.dll',
    'Qt6Widgets.dll',
    'Qt6Network.dll',
    'Qt6OpenGL.dll',
    'Qt6OpenGLWidgets.dll',
    'platforms/qwindows.dll',
    'imageformats/qjpeg.dll'
)
foreach ($relativePath in $requiredQtFiles) {
    if (-not (Test-Path -LiteralPath (Join-Path $stageDir $relativePath) -PathType Leaf)) {
        throw "Qt deployment is incomplete; missing $relativePath"
    }
}

$debugDlls = @(Get-ChildItem -LiteralPath $stageDir -File -Recurse | Where-Object { $_.Name -match '^Qt6.*d\.dll$|^(MSVCP|VCRUNTIME|CONCRT).*d\.dll$' })
if ($debugDlls.Count -gt 0) {
    throw "Debug runtime DLLs were staged: $($debugDlls.FullName -join ', ')"
}

# Use only the official x64 CRT files shipped in the Visual Studio redistributable tree.
$programFilesX86 = [Environment]::GetFolderPath('ProgramFilesX86')
$vswhere = Join-Path $programFilesX86 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) { throw "vswhere.exe not found: $vswhere" }
$vsInstall = (& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1).Trim()
if (-not $vsInstall) { throw 'Could not locate the Visual Studio 2022 x64 C++ toolset' }

$msvcRoot = Join-Path $vsInstall 'VC\Redist\MSVC'
$crtCandidates = @(
    Get-ChildItem -LiteralPath $msvcRoot -Directory |
        Where-Object { $_.Name -match '^\d+\.\d+(\.\d+){0,2}$' } |
        Sort-Object { [version]$_.Name } -Descending |
        ForEach-Object { Join-Path $_.FullName 'x64\Microsoft.VC143.CRT' } |
        Where-Object { Test-Path -LiteralPath $_ -PathType Container }
)
if ($crtCandidates.Count -eq 0) { throw "Official x64 MSVC 14.3x redist files were not found under $msvcRoot" }
$crtSource = $crtCandidates[0]
Get-ChildItem -LiteralPath $crtSource -File -Filter '*.dll' | Copy-Item -Destination $stageDir -Force

foreach ($requiredRuntime in @('vcruntime140.dll', 'msvcp140.dll')) {
    if (-not (Test-Path -LiteralPath (Join-Path $stageDir $requiredRuntime) -PathType Leaf)) {
        throw "The x64 MSVC redistributable is missing $requiredRuntime"
    }
}

$assimpLicense = Join-Path $buildRoot '_deps\assimp-src\LICENSE'
if (-not (Test-Path -LiteralPath $assimpLicense -PathType Leaf)) {
    throw "Assimp FetchContent license not found: $assimpLicense"
}
$fontLicense = Join-Path $repositoryRoot 'native\assets\fonts\OFL.txt'
if (-not (Test-Path -LiteralPath $fontLicense -PathType Leaf)) {
    throw "Manrope font license not found: $fontLicense"
}

$licenseDir = Join-Path $stageDir 'licenses'
New-Item -ItemType Directory -Force -Path $licenseDir | Out-Null
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'licenses\LGPL-3.0.txt') -Destination $licenseDir
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'licenses\THIRD-PARTY-NOTICES.md') -Destination $licenseDir
Copy-Item -LiteralPath $assimpLicense -Destination (Join-Path $licenseDir 'Assimp-LICENSE.txt')
Copy-Item -LiteralPath $fontLicense -Destination (Join-Path $licenseDir 'Manrope-OFL-1.1.txt')

# Carry asset provenance and license files into the diagnostic tree, preserving
# their native/assets-relative paths. Require a notice identifying the imported
# aircraft so the model is never packaged without its provenance material.
$assetsRoot = Join-Path $repositoryRoot 'native\assets'
$assetNoticeFiles = @(
    Get-ChildItem -LiteralPath $assetsRoot -File -Recurse |
        Where-Object {
            $_.Extension -match '(?i)^\.(txt|md|rst)$' -or
            $_.Name -match '(?i)(license|licence|notice|provenance|attribution|credits|ofl)'
        }
)
$aircraftNoticeFiles = @($assetNoticeFiles | Where-Object { $_.Name -match '(?i)(airplane|aircraft|model)' })
if ($aircraftNoticeFiles.Count -eq 0) {
    foreach ($candidate in $assetNoticeFiles) {
        $candidateText = Get-Content -LiteralPath $candidate.FullName -Raw -ErrorAction SilentlyContinue
        if ($candidateText -match '(?i)airplane|aircraft|model') { $aircraftNoticeFiles += $candidate }
    }
}
if ($aircraftNoticeFiles.Count -eq 0) {
    throw "No aircraft/model provenance or license notice was found under $assetsRoot"
}
$assetNoticeRoot = Join-Path $licenseDir 'assets'
foreach ($assetNotice in $assetNoticeFiles) {
    $relativeNotice = [IO.Path]::GetRelativePath($assetsRoot, $assetNotice.FullName)
    $destination = Join-Path $assetNoticeRoot $relativeNotice
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $destination) | Out-Null
    Copy-Item -LiteralPath $assetNotice.FullName -Destination $destination -Force
}

$packagingTemp = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { [IO.Path]::GetTempPath() }
$nsisDownload = Join-Path $packagingTemp $nsisArchiveName
Invoke-WebRequest -Uri $nsisUrl -OutFile $nsisDownload
$actualNsisSha256 = (Get-FileHash -LiteralPath $nsisDownload -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualNsisSha256 -ne $nsisSha256) {
    throw "NSIS archive SHA-256 mismatch: $actualNsisSha256"
}
$nsisRoot = Join-Path $packagingTemp "nsis-$nsisVersion"
Remove-Item -LiteralPath $nsisRoot -Recurse -Force -ErrorAction SilentlyContinue
Expand-Archive -LiteralPath $nsisDownload -DestinationPath $nsisRoot -Force
$nsisInstall = Join-Path $nsisRoot "nsis-$nsisVersion"
$nsisLicense = Join-Path $nsisInstall 'COPYING'
if (-not (Test-Path -LiteralPath $nsisLicense -PathType Leaf)) { throw "NSIS COPYING file missing from $nsisInstall" }
Copy-Item -LiteralPath $nsisLicense -Destination (Join-Path $licenseDir 'NSIS-COPYING.txt')

$runtimeLicense = Get-ChildItem -LiteralPath $msvcRoot -Recurse -File -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -match '^(license|eula)(\.|$)' } |
    Select-Object -First 1
if ($runtimeLicense) {
    Copy-Item -LiteralPath $runtimeLicense.FullName -Destination (Join-Path $licenseDir "Microsoft-VCRedist-$($runtimeLicense.Name)")
}

$dumpbin = Join-Path $vsInstall 'VC\Tools\MSVC'
$toolsetDir = Get-ChildItem -LiteralPath $dumpbin -Directory |
    Where-Object { $_.Name -match '^\d+\.\d+(\.\d+){0,2}$' } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (-not $toolsetDir) { throw "MSVC toolset directory not found under $dumpbin" }
$dumpbin = Join-Path $toolsetDir.FullName 'bin\Hostx64\x64\dumpbin.exe'
if (-not (Test-Path -LiteralPath $dumpbin -PathType Leaf)) { throw "dumpbin.exe not found: $dumpbin" }

$stagedFiles = @(Get-ChildItem -LiteralPath $stageDir -File -Recurse)
$assimpDlls = @($stagedFiles | Where-Object { $_.Name -match '^(assimp|zlib)[^\\]*\.dll$' })
if ($assimpDlls.Count -gt 0) { throw "Unexpected dynamic Assimp/zlib dependency: $($assimpDlls.FullName -join ', ')" }
$stagedDllByName = @{}
foreach ($file in $stagedFiles | Where-Object { $_.Extension -ieq '.dll' }) {
    $stagedDllByName[$file.Name.ToLowerInvariant()] = $file.FullName
}

$systemDirectory = Join-Path $env:WINDIR 'System32'
$checkedBinaries = @($stagedFiles | Where-Object { $_.Extension -ieq '.exe' -or $_.Extension -ieq '.dll' })
$unresolved = [Collections.Generic.List[string]]::new()
foreach ($binary in $checkedBinaries) {
    $imports = & $dumpbin /nologo /dependents $binary.FullName 2>&1
    if ($LASTEXITCODE -ne 0) { throw "dumpbin failed for $($binary.FullName)" }
    foreach ($line in $imports) {
        if ($line -match '^\s+([A-Za-z0-9_.-]+\.dll)\s*$') {
            $dependency = $Matches[1]
            $key = $dependency.ToLowerInvariant()
            if ($stagedDllByName.ContainsKey($key)) { continue }
            if ($dependency -match '^(VCRUNTIME|MSVCP|CONCRT)') {
                $unresolved.Add("$($binary.Name) -> $dependency (must be app-local)")
                continue
            }
            if ($dependency -match '^(api|ext)-ms-win-' ) { continue }
            if (Test-Path -LiteralPath (Join-Path $systemDirectory $dependency) -PathType Leaf) { continue }
            $unresolved.Add("$($binary.Name) -> $dependency")
        }
    }
}
if ($unresolved.Count -gt 0) {
    throw "Unresolved PE imports:`n$($unresolved -join "`n")"
}

$buildInfo = @(
    'Flight Timer Windows deployment diagnostics'
    'Architecture: x64'
    'Configuration: Release'
    'Generator: Visual Studio 17 2022 (x64)'
    "Qt: 6.8.3 ($qtBin)"
    'Assimp: 5.4.3, static FetchContent fallback'
    "MSVC redistributable source: $crtSource"
    "MSVC toolset version: $($toolsetDir.Name)"
    "NSIS: $nsisVersion"
    "CMake: $((cmake --version | Select-Object -First 1))"
    'The executable is unsigned unless a later signing step is added.'
) -join "`r`n"
Set-Content -LiteralPath (Join-Path $stageDir 'BUILD-INFO.txt') -Value $buildInfo -Encoding UTF8

$nativeZip = Join-Path $outputDir 'FlightTimer-native-win64.zip'
Compress-Archive -Path (Join-Path $stageDir '*') -DestinationPath $nativeZip -CompressionLevel Optimal -Force

Push-Location $PSScriptRoot
try {
    & (Join-Path $nsisInstall 'makensis.exe') /V3 'portable.nsi'
    if ($LASTEXITCODE -ne 0) { throw "makensis failed with exit code $LASTEXITCODE" }
} finally {
    Pop-Location
}

$portableExe = Join-Path $outputDir 'FlightTimer.exe'
if (-not (Test-Path -LiteralPath $portableExe -PathType Leaf)) { throw "Portable launcher not produced: $portableExe" }
$portableHash = (Get-FileHash -LiteralPath $portableExe -Algorithm SHA256).Hash.ToLowerInvariant()
Set-Content -LiteralPath "$portableExe.sha256" -Value "$portableHash  FlightTimer.exe" -Encoding ASCII

Write-Host "Portable executable: $portableExe"
Write-Host "SHA-256: $portableHash"
Write-Host "Diagnostic deployment: $nativeZip"
