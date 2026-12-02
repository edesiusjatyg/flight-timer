# Windows package: third-party notices

The diagnostic archive contains the Qt runtime, the Flight Timer application, the
Assimp static library linked into the application, the Microsoft Visual C++
runtime DLLs, the Manrope font, and the NSIS launcher runtime. The files next to
this notice are the license materials collected for those components. Asset
provenance and license files from `native/assets` are copied below
`licenses/assets/` with their relative paths preserved.

## Qt 6.8.3

Qt is dynamically linked. The package includes the LGPL version 3 text in
`LGPL-3.0.txt`. Qt licensing information: <https://www.qt.io/licensing/>.
Qt 6.8.3 source release: <https://download.qt.io/official_releases/qt/6.8/6.8.3/>.

### Replacing a Qt library in the diagnostic deployment

1. Extract `FlightTimer-native-win64.zip` to a writable directory.
2. Keep a copy of the extracted directory, then replace the relevant `Qt6*.dll`
   file beside `FlightTimerApp.exe`. If changing the Windows platform plugin,
   replace `platforms/qwindows.dll` as well. Use a Qt 6.8.3 MSVC 2022 x64 build
   with compatible configuration and ABI.
3. Start `FlightTimerApp.exe` from that extracted directory to exercise the
   replacement. The diagnostic directory intentionally contains the native
   deployment tree rather than only the compressed launcher.

The single-file `FlightTimer.exe` embeds its own deployment tree. Replacing a
DLL in the diagnostic directory does not rewrite that launcher.

## Assimp 5.4.3

Assimp is built statically from the v5.4.3 source fetched by the root CMake
configuration. Its upstream license is included as `Assimp-LICENSE.txt`.
Source: <https://github.com/assimp/assimp/tree/v5.4.3>.

## Manrope font

The Manrope font is included with its SIL Open Font License 1.1 text as
`Manrope-OFL-1.1.txt` and its original location's copy under `assets/fonts/`.
The copyright and author reference are recorded in that license file.

## Aircraft and texture assets

The asset provenance/license notices copied from `native/assets` are under
`assets/`. The aircraft/model notice is required by the packaging script. Any
texture provenance notice present in that directory is included there as well.

## Microsoft Visual C++ runtime

The package uses the x64 runtime DLLs from the installed Visual Studio 2022
redistributable files. Microsoft deployment guidance:
<https://learn.microsoft.com/cpp/windows/choosing-a-deployment-method>.
Where available, the corresponding runtime license/EULA file is included beside
this notice.

## NSIS 3.10

The launcher is built with NSIS 3.10. Its upstream `COPYING` file is included as
`NSIS-COPYING.txt`. Source archive and published checksum data:
<https://downloads.sourceforge.net/project/nsis/NSIS%203/3.10/nsis-3.10.zip> and
<https://nsis-dev.github.io/release-data/versions.json>.

This notice records the package components and upstream references; it does not
make a legal determination about distribution.
