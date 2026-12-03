# Flight Timer v5.1 implementation

## Current milestone — complete UI/UX redesign

Replace the incumbent interface with a full FocusFlight-inspired desktop design,
using its official dark Mac demo as the user's chosen visual reference. Rebuild
booking, boarding, in-flight, arrival, history/statistics, settings and Credits;
preserve the PRD's offline architecture, monotonic controller and persistence.
Verify the Linux build and rendered flows at 1280×720 and 1024×640. Record the Windows
package identity and keep manual target-machine verification separate. The goal service refused a
second goal while the existing app-completion goal is unfinished; this is the
current work milestone under that objective.

The active application is C++17 / Qt Widgets / direct desktop OpenGL under
`native/`. The superseded web source remains as reference with archived setup docs.

## Confirmed user decisions

- Preserve the route catalog and NASA Earth texture; replace the old UI with
  the user's selected FocusFlight dark Mac reference.
- Use the Tevy Twin-Jet Airliner v1 LOD1, prepared and bundled offline.
- Use the four final names/NIMs supplied by the user on 2026-12-03 in Credits.
- Use GitHub Actions for Windows builds; the user will test the resulting app.
- Delegate bounded work to GPT-6 Luna at xhigh effort.

## Implemented and built

Monotonic session controller; atomic validated local JSON and backup recovery;
profile lock/activation; direct OpenGL globe/route/markers; imported GLB plane;
local font/shaders/catalog; route, boarding, flight, landing, history, statistics,
settings and Credits screens; Windows power events; single-file NSIS packaging.

The current Windows source is the user's commit
`6fb15f83f853b416f8ab82221be1c3fc1acba337` on main.
[Run 47006522649](https://github.com/edesiusjatyg/flight-timer/actions/runs/47006522649) compiled the native app, passed core CTest and produced
the portable package. `dist/windows-v5.1/FlightTimer.exe` matches its checksum;
the diagnostic ZIP passes CRC and required runtime/asset-notice checks. Manual
Windows acceptance is still pending. The older review-branch package remains
historical in `dist/windows/`.

The Linux executable `build/native/FlightTimerApp` now contains the complete
scene-led redesign: destination cards, one flight-duration display, default original
or explicit custom minutes, a contrasting boarding pass, compact flight/arrival
controls and contextual history/settings/Credits panels. Filler copy and home
inline statistics are removed. The Tevy aircraft is bundled with provenance.

Custom targets (1–1,440 minutes) are persisted in schema 2 with the original route
snapshot. Legacy schema 1 loads with its existing original/Demo targets; the first
write preserves the previous valid file as backup. New bookings default to the
original duration. Custom flights count in normal statistics; Demo does not.

Linux CTest passed 17 core and 8 GUI checks. A focused keyboard check starts the
custom flight using Space. Captures cover both window sizes, long text and errors.
[VERIFICATION.md](VERIFICATION.md) records the evidence and remaining Windows gates.
The current redesign received an independent review and a four-fix batch. Its
verdict is **ship** for those resolved findings; the verdict and current captures
are in `docs/evidence/v5.1/`. `DESIGN.md` and `.impeccable/design.json` record the
implemented native visual system. The older v4 verdict remains historical.

## Remaining handoff gate

Manual Windows offline/clean-machine launch, GPU/driver, real session lifecycle,
sleep/resume and measured performance results are requested from the user and
remain pending. Do not mark the goal complete or infer those passes from CI.
The supplied Credits entries passed an exact-text Linux GUI check. Catalog duration provenance
limitations are recorded in [docs/CATALOG.md](docs/CATALOG.md).

The user committed and pushed the v5.1 baseline, so GitHub Actions could build
it. Comment cleanup and the concise README were applied afterward; the downloaded
Windows binary remains tied to commit 6fb15f8.
