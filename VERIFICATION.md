# Native verification — PRD v4

Status: implementation and integration in progress. This is a record of executed
checks, not a declaration that all PRD requirements have passed.

## Executed

- Fedora 42, GCC 15.2.1, Qt 6.8.3, CMake 3.31.6, Ninja 1.11.1.
- Core-only native build in an isolated temporary CMake project: passed.
- Qt core test suite: **14 passed, 0 failed**, including init/cleanup:
  - Catalog durations, long HH:MM:SS formatting, geography and degenerate routes.
  - Start guard, pause/resume, completion clamping and final-state stability.
  - Long normal flights, cancellation time, completed distances/cities, demo exclusion.
  - Five-second checkpoints, recovery as paused and close saving.
  - Suspend/resume and conservative recovery after a missed suspend notification.
  - Failed checkpoint/start/resume/cancel writes and stable retries.
  - Preferences sharing the same clock without double counting.
  - Invalid schema/state, newer schema refusal, corrupt primary/backup, explicit reset.
  - Backup and primary replacement failures preserving a recoverable valid snapshot.
- Static review found and fixed acceptance of a cancelled session at full duration.
- OurAirports IATA/coordinate comparison completed; see docs/CATALOG.md for details
  and the limitation of inherited airline duration sources.

Failure injection at the LocalStore atomic-write boundary verifies application
ordering and recovery. It does not simulate a real hardware failure or prove
filesystem durability during power loss.

## Pending integration

- Full application build using the root CMake project.
- Actual direct OpenGL context, shader compilation and imported GLB rendering.
- Qt screen flow checks, keyboard controls, screenshots at 1280×720 and 1024×640.
- Real-process close/reopen, second-launch activation and crash recovery.
- GitHub Actions Windows build and portable executable generation.

## Windows/manual acceptance still required

The user will test the downloadable executable. Record results in
[docs/WINDOWS-TEST.md](docs/WINDOWS-TEST.md): clean-machine offline first launch,
all dependencies/resources, actual GPU/driver/context, sleep/resume, clock changes,
second launch, Unicode paths, persistence after restart, and measured ≥30 FPS on
the demonstration machine. Linux results do not pass these Windows criteria.

Four Credits name/NIM placeholders are intentional per the user's later
instruction; real-name acceptance is deferred until those values are supplied.

## Acceptance evidence map

| PRD criteria | Evidence / remaining work |
| --- | --- |
| AC-01–03, AC-23, AC-28 | Native resource/package work in progress; Windows offline first launch pending |
| AC-04–06, AC-10–11, AC-25–26 | Renderer integration and visual/GPU checks pending |
| AC-07–09 | Catalog, long duration and duplicate-start core tests passed; UI check pending |
| AC-12 | Deterministic pause/resume core test passed; visual freeze check pending |
| AC-13 | Desktop minimize/background test pending |
| AC-14–15 | Controller close/checkpoint recovery passed; actual process checks pending |
| AC-16–17 | Controlled-clock/power recovery core checks passed; Windows OS events pending |
| AC-18–20 | Completion/cancel/save-failure/recovery core checks passed; UI errors pending |
| AC-21 | Lock/IPC implemented; process activation check pending |
| AC-22 | 60-second controlled-clock demo/exclusion passed; UI demo pending |
| AC-24 | Stable profile identity implemented; packaged executable update check pending |
| AC-27, AC-29 | Four placeholders explicitly requested; Credits UI/session checks pending |

Historical web verification is retained separately in
[docs/LEGACY-VERIFICATION.md](docs/LEGACY-VERIFICATION.md).
