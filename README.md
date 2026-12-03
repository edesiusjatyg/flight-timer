# Flight Timer

An offline Windows focus timer: choose a real route and follow an imported 3D
plane around a textured Earth while you work. The active implementation is
**PRD v5: C++17, Qt 6 Widgets, and direct desktop OpenGL 3.3 Core**, with a
full UI/UX redesign referencing FocusFlight's dark Mac appearance.

No account, server, database, API key, or internet connection is needed at runtime.
Old Next.js sources remain as reference; documentation is archived in
[docs/LEGACY-WEB.md](docs/LEGACY-WEB.md). npm commands do not build this app.

## Run on Windows

The [published Windows package](https://github.com/edesiusjatyg/flight-timer/actions/runs/46842394410/artifacts/15585417307)
is the older v4 build, before the v5 redesign, final Credits and replacement plane.
The current source needs a new Windows build. For that older package, extract the ZIP and run `FlightTimer.exe` as a
normal user. The launcher extracts its bundled runtime to a unique temporary
folder, waits for the app, then cleans up. It installs no developer dependencies.

Requirements: Windows x64 compatible with Qt 6.8.3, and a GPU driver providing
**desktop OpenGL 3.3 Core or newer**. OpenGL ES does not meet the target. Drivers
are supplied by Windows/the hardware vendor. The executable is unsigned.
[Windows test record](docs/WINDOWS-TEST.md) separates manual checks from CI success.

## Use

1. Choose an origin and a destination card directly on the booking screen.
2. Choose the original duration or custom minutes under **Durasi penerbangan**,
   then **Pesan penerbangan**. Review the boarding
   pass and optionally enter an activity or select **Mode Demo**.
3. Choose **Mulai penerbangan**. Pause, resume, or confirm cancellation through
   the flight controls. The active session's duration stays fixed.
4. Drag to rotate, wheel to zoom, and reset the camera or change lighting using
   controls/settings. Camera actions do not change focus time.
5. Open history for results and statistics. Demo history is separate.

For the presentation, explicitly select **Mode Demo** on the boarding pass. It lasts
60 active seconds and never adds to normal statistics. Credits is available before
and during flights. The four final names and NIMs supplied by the team are bundled
in `native/assets/credits.json` and included in the current Linux build. The linked
Windows artifact predates the current redesign and needs rebuilding.

Booking defaults to **Penerbangan asli**. Choose **Custom** for
1–1,440 minutes. The UI uses one label, **Durasi penerbangan**, and shows the
selected duration throughout the flight. Custom sessions count in normal statistics. Starting a new
session selects the original flight duration again. Demo remains a separate
60-second option and never counts in normal statistics.

## Data and lifecycle

The controller uses monotonic time. Minimizing and using another app keep a
session running. Closing freezes time and saves paused before exit; failed saves
keep the app open for retry. Windows suspend notifications freeze and save;
resume remains paused. If the suspend notification was missed, resume uses the
last checkpoint conservatively. Actual Windows power-event behavior requires
checks on the target machine.

Running checkpoints are saved every five seconds. Crash/force-kill recovery
restores paused and never adds time while the app was closed. A crash can lose
roughly one checkpoint interval plus I/O/system delays.

Data lives in `QStandardPaths::AppDataLocation/app-data`, with stable organization
and application identity `FlightTimer` / `FlightTimer`. **Pengaturan** shows the
absolute folder and can open it. Data is separate from the executable, working
directory, and extraction folder. A profile lock permits one writer; a second
launch requests activation through local IPC.

- `state.json`: schema, revision, sessions, active-session ID, and preferences.
  Schema 2 records `duration_mode` and the target; legacy schema 1 sessions load
  as original-duration flights (or their existing Demo mode).
- `state.backup.json`: previous valid snapshot.
- `.corrupt-*` / `.preserved-*`: originals retained during recovery/reset.

Writes use `QSaveFile` with direct-write fallback disabled. Recovery validates
backup data. When neither copy works, reset needs an explicit decision and
preserves the files. Newer schemas produce a compatibility error. Atomic
replacement does not guarantee protection against hardware failure.

To move progress, close the app and copy the data folder into the new computer's
corresponding folder, first backing up its existing profile. Moving only the exe
does not move history. Updating the executable retains the same profile identity.

## Build

Windows baseline: Qt **6.8.3 win64_msvc2022_64**, Visual Studio 2022 C++ x64,
CMake **3.31.6**, Assimp **5.4.3**, NSIS **3.10**. Use one MSVC kit throughout.
The workflow obtains dependencies, tests core behavior, deploys Qt/CRT libraries,
and creates the portable package with a SHA-256 checksum.
The unmodified NSIS 3.10 compiler ZIP is bundled under `packaging/tools` and its
checksum is checked before use; the build does not depend on a launcher mirror.

From a Visual Studio developer shell with Qt installed:

```powershell
cmake -S . -B build/native -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/msvc2022_64"
cmake --build build/native --config Release --parallel 2
ctest --test-dir build/native -C Release --output-on-failure
./packaging/package-windows.ps1 -BuildDir build/native -QtBinDir "C:/Qt/6.8.3/msvc2022_64/bin"
```

If Assimp is not installed, CMake downloads a source archive pinned by commit and
SHA-256, then builds the glTF importer statically. Developer dependency downloads
need internet; runtime does not. Packaging verifies staged PE imports.

For Linux development checks (distribution remains Windows):

```sh
cmake -S . -B build/native -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build/native --parallel 2
ctest --test-dir build/native --output-on-failure
./build/native/FlightTimerApp --data-dir /tmp/flighttimer-development-profile
```

On an OpenGL-capable display, configure `-DFLIGHT_GUI_TESTS=ON` for UI/renderer
checks. `FLIGHT_TEST_ARTIFACTS` selects their screenshot folder. Core tests use a
controlled clock and temporary profiles. GUI tests are optional because hosted
Windows CI does not establish a compatible physical GPU/driver.

## Source map

- `native/main.cpp`: desktop context request, lock, activation, Windows power
  events, startup recovery.
- `native/graphics/FlightSceneWidget.cpp`: direct buffers, shaders, texture
  mapping, camera, lighting and draw calls.
- `native/graphics/ModelLoader.cpp`: Assimp GLB import and node transforms.
- `native/core/Types.cpp`: coordinates, route interpolation/tangents, distances,
  JSON validation, and statistics.
- `native/core/SessionController.cpp`: sole owner of focus time and transitions.
- `native/core/LocalStore.cpp`: atomic persistence and recovery.
- `native/MainWindow.cpp`: screens driven by controller snapshots.
- `native/assets/`, `native/shaders/`, `native/resources.qrc`: local resources.

[ASSETS.md](ASSETS.md) records provenance. [Catalog notes](docs/CATALOG.md) distinguish
inherited durations from the airport check. [VERIFICATION.md](VERIFICATION.md)
records actual native results and remaining checks; [IMPLEMENTATION.md](IMPLEMENTATION.md)
tracks the migration. A successful developer build does not prove offline Windows
packaging.

## AI development

Codex and delegated agents assisted with implementation, asset authoring, tests,
and review. The team must understand and demonstrate the rendering/transformation
code and record the Windows behavior it verifies. AI-generated code and PRD
requirements are not evidence that acceptance checks have passed.
