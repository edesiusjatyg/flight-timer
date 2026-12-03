# Windows portable build and manual test record

The GitHub Actions workflow builds the x64 Release application on `windows-2022`
with Visual Studio 2022, Qt 6.8.3 (`win64_msvc2022_64`), CMake 3.31.6, static
Assimp 5.4.3, and NSIS 3.10. The workflow runs CTest and packages
`FlightTimer.exe` with the Qt deployment, MSVC runtime, plugins, and license
materials embedded. It also uploads a native deployment ZIP for diagnosis and a
SHA-256 file for the single-file executable. GUI tests are disabled in hosted CI
because the runner does not guarantee a desktop OpenGL 3.3 display; CTest runs
the core test target and the workflow preserves its report.

No Windows manual run is claimed by this document. Record the actual result and
machine details below after testing the downloaded artifact.

## Package to test

Current v5.1 package, including the redesign, final Credits, Tevy model and
custom-duration selection:

- [Portable package](https://github.com/edesiusjatyg/flight-timer/actions/runs/47006522649/artifacts/15673386841)
- [Successful build](https://github.com/edesiusjatyg/flight-timer/actions/runs/47006522649)
- Source: `6fb15f83f853b416f8ab82221be1c3fc1acba337`
- SHA-256: `83b9f503c1dda4665a20e29c408e2bdf2b6857655eaf4e4ce41a1a6f8db19fb3`
- [Diagnostic deployment](https://github.com/edesiusjatyg/flight-timer/actions/runs/47006522649/artifacts/15673156139)
- Local executable: `dist/windows-v5.1/FlightTimer.exe`

The executable's checksum and native x64/runtime inventory were checked after
download. CI success does not establish the manual checks below.

## Test machine

- Artifact/workflow run:
- Windows edition, version, and build:
- GPU:
- GPU driver:
- OpenGL vendor / renderer / version / GLSL version reported by Flight Timer:
- Test date:
- `FlightTimer.exe` SHA-256:
- Signature status: unsigned unless a signing step has been added; record any
  SmartScreen or antivirus response that actually appeared.

## Portable launch and dependency checks

- [ ] Download the `FlightTimer-portable-windows-x64` artifact and verify its
  checksum with `Get-FileHash .\FlightTimer.exe -Algorithm SHA256` against the
  provided `.sha256` file.
- [ ] Copy only `FlightTimer.exe` to a path containing spaces and non-ASCII
  characters, such as a directory under the Desktop. Launch it as a standard
  user without Qt, Visual Studio, or a C++ redistributable installed.
- [ ] To exercise the native app's `--data-dir` option, extract
  `FlightTimer-native-win64.zip` and launch `FlightTimerApp.exe` directly with
  `--data-dir <writable-test-directory>`. The single-file launcher does not
  forward command-line arguments.
- [ ] Disconnect the network before first launch. Confirm the app reaches the
  home screen and the globe, aircraft, shader, font, icon, and route catalog
  load without an internet connection.
- [ ] Confirm there is no dependency download or installer prompt and no admin
  elevation request.
- [ ] Start a session, then open `FlightTimer.exe` a second time. Confirm the
  existing session/window is activated or the app follows its documented
  single-instance behavior, without creating a second profile writer.
- [ ] Close the app normally while a session is running, launch it again, and
  confirm the session is paused and can be resumed.
- [ ] Confirm the profile remains in the stable Windows app-data location and
  is not stored in the temporary extracted runtime directory.
- [ ] After every launch has exited, check that the launcher’s temporary
  extraction directory is cleaned up. Note any files Windows kept locked.

## OpenGL and focus-flow checks

- [ ] Confirm the reported context is desktop OpenGL 3.3 Core or newer and is
  not OpenGL ES. Record the exact values above.
- [ ] At 1280 × 720, measure the scene frame rate during a representative
  flight and record the FPS, GPU, driver, and measurement method above. The
  target is at least 30 FPS; do not mark it passed without a measurement.
- [ ] Confirm the imported aircraft model, Earth texture, route, lighting,
  camera controls, and aircraft movement render correctly.
- [ ] Run a short/demo session. Check start, pause, resume, cancellation,
  completion, history, and the displayed elapsed time.
- [ ] Confirm booking defaults to the original flight duration. Select a custom
  duration and finish a one-minute session. Confirm “Durasi penerbangan” shows
  the selected value and the session counts in normal statistics. Sesi baru
  must select the original duration again.
- [ ] Close/reopen a paused custom session; confirm its target and mode survive.
  When updating from v4, confirm existing schema 1 history still loads.
- [ ] Minimize the app and use another program; confirm focus time continues.
- [ ] Put Windows to sleep during a session, resume the computer, and confirm
  the session remains paused without gaining sleep time.
- [ ] Change the Windows clock while paused/running and confirm focus duration
  remains based on elapsed monotonic time.
- [ ] Open Credits and confirm the four supplied final
  names and NIMs below.
  Open and close Credits during a session and confirm session state remains correct.
- [ ] Restart Windows and confirm the saved profile and history remain usable.

## Results

| Check | Pass / fail / not tested | Notes or evidence |
| --- | --- | --- |
| First launch offline |  |  |
| Single-file dependency-free launch |  |  |
| Path with spaces and non-ASCII characters |  |  |
| Native `--data-dir` diagnostic launch |  |  |
| OpenGL 3.3 Core context |  |  |
| 1280 × 720 scene FPS (target ≥30) |  |  |
| Model, texture, route, and shader |  |  |
| Timer, pause, close/reopen, and persistence |  |  |
| Original/custom duration, default and saved mode |  |  |
| Second launch / single instance |  |  |
| Sleep/resume |  |  |
| Credits content and navigation |  |  |
| Temporary extraction cleanup |  |  |
| SmartScreen / antivirus behavior |  |  |

Attach screenshots or logs where useful. A successful CI build and CTest run do
not by themselves establish the Windows offline, GPU, sleep/resume, or
single-file acceptance criteria.

## Credits status

The current source and rebuilt Linux app contain the supplied final entries:

- Edesius Jaty Giovanni - 245150200111021
- Alia Atikah Sana - 245150207111053
- Bagas Aditha Pratama - 245150207111030
- Yoga Kurniawan - 245150200111012

The Linux GUI passed an exact-text check. The current Windows artifact bundles these entries; their Windows display and
navigation still need a manual check.
