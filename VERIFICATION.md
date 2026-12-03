# Native verification — PRD v5.1

The current v5.1 native application is built on Linux. A portable Windows package
exists for older v4 source only; **v5.1 Windows build and manual acceptance remain pending**. No clean-machine,
offline Windows, physical GPU, sleep/resume, or target FPS pass is claimed.

## Windows artifact

- Source commit: `0d69eaf890ad2e11f21a2668577d7f21768f9a94` on
  `codex/flight-timer-v4-native`; main was not merged or changed.
- [Successful Windows build and packaging run](https://github.com/edesiusjatyg/flight-timer/actions/runs/46842394410).
- [Portable package](https://github.com/edesiusjatyg/flight-timer/actions/runs/46842394410/artifacts/15585417307),
  containing `FlightTimer.exe` and its checksum.
- [Native deployment and test reports](https://github.com/edesiusjatyg/flight-timer/actions/runs/46842394410/artifacts/15585189967).
- Local copies: `dist/windows/FlightTimer.exe`, `FlightTimer.exe.sha256`,
  `FlightTimer-native-win64.zip`, and `BUILD-INFO.txt` (ignored build artifacts).
- Executable size: **18,274,224 bytes**.
- Executable SHA-256:
  `c75332c4b62e96802e5da05d9131e34abb16466ecc1889d4dd83593b93c3549f`.

The downloaded executable matches its supplied checksum. ZIP integrity, the native
AMD64 PE header, and required Qt/CRT/platform/JPEG files were checked. The native
deployment contains 72 files. These are package inspections, not Windows UI runs.
Artifacts are retained by GitHub for 30 days from 2026-12-02; the local build output
also remains in the workspace.

The linked Windows executable predates the complete v5 redesign, final Credits,
and Tevy airplane replacement. It must not be presented as the current build.

## Current v5.1 Linux evidence

The complete FocusFlight-inspired interface, final Credits and Tevy aircraft are
compiled into `build/native/FlightTimerApp`. Core and GUI CTest targets pass
(17 core / 8 GUI checks, counting Qt Test initialization and cleanup). Captures
at 1280×720 and 1024×640, plus renderer diagnostics, are in
`work/verification/focusflight-redesign/tevy-final/`. Those tests use temporary
profiles and controlled time; they do not establish target-machine Windows behavior.

The model preparation is reproducible: a fresh dependency install and conversion
of the pinned publisher download reproduced the bundled SHA-256
`62b7b0979784f49efec79700c55be902846f040d30a52663eafc96bf3e1de87e`.
Close-up renders using the same Assimp loader are under `work/model-review/tevy/`.
[AIRPLANE_LICENSE.md](native/assets/AIRPLANE_LICENSE.md) records source and adaptations.

## Build environment

Windows CI: Windows Server 2022 runner, Visual Studio 2022 x64, MSVC
19.44.35230.0 (toolset 14.44.35207), Windows SDK 10.0.26100.0, Qt 6.8.3
`win64_msvc2022_64`, CMake 3.31.6, static Assimp 5.4.3 and NSIS 3.10.
The app and core tests compiled and CTest passed before packaging. The executable
is unsigned. NSIS's official ZIP is retained with a checked SHA-256 because the
hosted runner received a mismatching response from the remote mirror.

Linux: full Release build with GCC 15.2.1, Qt 6.8.3, CMake 3.31.6 and Assimp 5.4.3.
Tests use temporary profiles and a controlled clock; they do not establish
Windows power-event or driver behavior. The current test source exercises the
v5 destination cards, boarding activity entry and new contextual panels.

## Executed behavioral checks

- Catalog durations, long countdown formatting, known geographic points, route
  endpoints/tangents, coincident and antipodal route handling.
- Duplicate starts, pause/resume without paused-time accrual, completion clamping,
  long normal flights, partial cancellation statistics and demo exclusion.
- Five-second checkpoints, startup recovery as paused, close preparation, suspend
  and conservative recovery after a missed suspend notification.
- Failed start/resume/checkpoint/cancel/completion saves and stable session retries.
- Invalid state/schema, newer-schema refusal, damaged primary/backup, preservation
  before reset, and failure of backup/primary replacement stages.
- Real route-picker/boarding UI, default original/custom (1–1,440 minutes) selection,
  unified “Durasi penerbangan” display, 60-second controlled-clock demo flow, normal/demo
  history filtering, Credits preserving session identity/progress, and long activity
  text without widening the panels.
- Custom target validation, pause/reload/completion, normal statistics, legacy schema-1
  migration with backup preservation, and schema-2 mode validation. Keyboard start
  uses Space after explicit Qt window activation in the fixed-size Linux harness.
- Failure UI with empty/nonempty activities: explicit unsaved state, visible retry,
  disabled next action and stable statistics after successful retry.
- Actual Linux processes: stale running checkpoint recovery; second launch exits
  without another state revision; killed-process lock recovery; paths/working
  directories containing spaces and non-ASCII characters.
- A requested compatibility context was actually returned as OpenGL 4.5
  Compatibility. The renderer rejected it with the 3.3 Core requirement; the
  session advanced 15 seconds, paused through the UI, and saved on close.

Failure injection tests application ordering and recovery; it does not simulate a
real hardware failure or promise durability during power loss.

## Rendering and visual evidence

The running Linux renderer reported desktop **OpenGL 4.5 Core**, Mesa 25.1.9
llvmpipe, GLSL 4.50, loaded Earth texture and **78 imported GLB meshes**.
Current evidence covers both desktop window sizes. It includes booking, boarding,
running/paused/arrival states, history, settings, exact Credits, 120-character
activity content, failed saves and an actual rejected compatibility context.
The original v5.1 review identified four material fixes: clipped booking duration,
weak keyboard focus, raw save-failure copy and duplicate scene-error copy. All
four were fixed, recaptured and independently scored resolved with disposition
**ship**, limited to those findings. See the current
[visual verdict](docs/evidence/v5.1/visual-verdict.md) and
[evidence](docs/evidence/v5.1/README.md). The older verdict outside that directory
applies only to the superseded v4 interface. Neither verdict proves Windows readiness.

## Acceptance evidence map

| ID | Developer evidence | Remaining target-machine evidence |
| --- | --- | --- |
| AC-01 | Native startup/local profile implemented; package produced | Windows first launch offline |
| AC-02 | Deployment DLL inventory and AMD64 app inspected | Run without developer dependencies |
| AC-03 | Local texture/font/shaders/catalog/model loaded on Linux | All resources on Windows offline |
| AC-04 | Direct draw calls; actual desktop Core context on Linux | Actual Windows context/driver |
| AC-05 | Tevy GLB import, 78 material-split meshes rendered on Linux | Packaged model display on Windows |
| AC-06 | Shaders, texture, transforms, light and perspective implemented | Windows demonstration/code walkthrough |
| AC-07 | Destination-card/boarding UI; default original/custom choice; one selected flight duration, minimum 18px | Windows UI smoke check |
| AC-08 | 400-minute duration/format arithmetic passed | Long-duration display smoke check |
| AC-09 | Duplicate starts/retries preserve one active session | Windows double-click smoke check |
| AC-10 | Route endpoint/tangent math and rendered progress captures | Windows visual 0/50/100% check |
| AC-11 | Orbit/zoom/reset/light controls implemented; preferences tested | Camera and light interaction on Windows |
| AC-12 | Controlled-clock pause/resume and paused capture passed | Windows real-time pause check |
| AC-13 | Controller independent of repaint/minimize | Actual minimize/background run |
| AC-14 | Controller close saving and startup recovery tested | Running close/reopen on Windows |
| AC-15 | Checkpoint recovery and real Linux killed-process checks | Windows force-kill/restart |
| AC-16 | Controller suspend/resume methods tested | Actual Windows sleep/hibernate events |
| AC-17 | Monotonic timing; calendar used only for metadata/ETA | Change Windows calendar clock |
| AC-18 | Completion/cancellation/statistics/retry checks passed | Windows end-to-end smoke check |
| AC-19 | Atomic-write failures and failure/retry UI tested | Windows save-error smoke if feasible |
| AC-20 | Corruption/backup/schema/reset preservation tests passed | Windows recovery UI smoke |
| AC-21 | Real Linux second process cannot write profile | Windows activation behavior |
| AC-22 | Controlled 60-second demo and stats exclusion passed | Real 60-second Windows demo |
| AC-23 | NSIS single-file package built; checksum verified | Offline extract/launch/cleanup on Windows |
| AC-24 | Stable application/profile identity and route snapshots | Replace executable and retain profile |
| AC-25 | Actual Linux compatibility-context rejection plus timer/pause/save continuity passed | Windows incompatible-context behavior |
| AC-26 | Both window sizes captured; keyboard controls checked; target FPS unmeasured | Measured ≥30 FPS with device/method recorded |
| AC-27 | Supplied final names/NIMs and Credits navigation verified in current Linux GUI | Rebuilt Windows package and navigation check |
| AC-28 | All active features/resources local; no HTTP runtime client | Whole-app offline first launch on Windows |
| AC-29 | Credits navigation keeps same running session/progress in GUI test | Windows navigation smoke check |

The user has agreed to test Windows; v5 first needs a fresh Windows package. Record their observations
in [docs/WINDOWS-TEST.md](docs/WINDOWS-TEST.md). Until those results exist, the goal
remains active and the Windows acceptance gates above remain unverified.

Historical web results are archived in
[docs/LEGACY-VERIFICATION.md](docs/LEGACY-VERIFICATION.md); they do not validate the native app.
