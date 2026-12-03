# Native verification — PRD v5.1

The v5.1 native application is built on Linux and Windows. The current portable
Windows package was produced successfully by GitHub Actions. Manual Windows
acceptance remains pending: no offline clean-machine, physical GPU, sleep/resume
or measured target FPS pass is claimed.

## Windows artifact

- Source: `6fb15f83f853b416f8ab82221be1c3fc1acba337` on `main`, committed and pushed by the user.
- [Successful build and packaging run](https://github.com/edesiusjatyg/flight-timer/actions/runs/47006522649).
- [Portable package](https://github.com/edesiusjatyg/flight-timer/actions/runs/47006522649/artifacts/15673386841).
- [Native deployment and test diagnostics](https://github.com/edesiusjatyg/flight-timer/actions/runs/47006522649/artifacts/15673156139).
- Local executable: `dist/windows-v5.1/FlightTimer.exe`.
- Executable size: **18,548,100 bytes**.
- SHA-256: `83b9f503c1dda4665a20e29c408e2bdf2b6857655eaf4e4ce41a1a6f8db19fb3`.

The supplied checksum matches the downloaded executable. The diagnostic ZIP's
CRC check passes; its application is AMD64 and the required Qt/CRT/platform/JPEG
files and Tevy license notice are present. Windows core CTest passed before
packaging; hosted CI does not run the OpenGL GUI tests. These are build/package
checks, not a Windows UI run. The launcher is unsigned. Artifact retention is
30 days from 2026-12-03.

This build includes the redesign, final Credits, Tevy airplane, custom-duration
choice and unified Durasi penerbangan display. The subsequent source cleanup removes comments and shortens README; it is
separate from this executable, which remains tied to commit 6fb15f8.
The older v4 package in `dist/windows/` remains historical.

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

Windows CI uses Windows Server 2022, Visual Studio 2022 x64, Qt 6.8.3
`win64_msvc2022_64`, CMake 3.31.6, static Assimp 5.4.3 and NSIS 3.10.
The current build log reports MSBuild 17.14.60. The NSIS tool archive is pinned
and its checksum is checked before use. Reports are under
`docs/evidence/v5.1/windows-*.log` and `windows-package.json`.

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
| AC-27 | Supplied final names/NIMs and Credits navigation verified in current Linux GUI | Windows Credits content and navigation check |
| AC-28 | All active features/resources local; no HTTP runtime client | Whole-app offline first launch on Windows |
| AC-29 | Credits navigation keeps same running session/progress in GUI test | Windows navigation smoke check |

The user has agreed to test Windows; the current v5.1 package is ready for manual Windows testing. Record their observations
in [docs/WINDOWS-TEST.md](docs/WINDOWS-TEST.md). Until those results exist, the app-completion
goal remains incomplete and the Windows acceptance gates above remain unverified.

Historical web results are archived in
[docs/LEGACY-VERIFICATION.md](docs/LEGACY-VERIFICATION.md); they do not validate the native app.

## Comment and README cleanup

After the successful Windows build, explanatory project-code comments were
removed and README was reduced to short usage instructions. Compiler directives,
string contents, licenses and asset notices remain intact. The rebuilt Linux app
passed the same 17 core / 8 GUI checks; `work/verification/comment-cleanup/` holds
the capture set. These source cleanup changes are separate from the binary built from commit 6fb15f8.
