# Flight Timer

<!-- impeccable:product-schema 1 -->

## Platform

Native Windows desktop. Qt Widgets; not a web wrapper or mobile app.

## Stack

C++17, Qt 6 Widgets, direct desktop OpenGL 3.3 Core / GLSL 330, Assimp, CMake.
PRD v5 retains the native architecture introduced in v4 and replaces the UI/UX with the user-selected FocusFlight dark Mac direction.

## Users and purpose

One local user runs a focus session as a virtual flight on a real route. Route
reference duration determines focus time by default; users may explicitly choose
custom minutes (1–1,440). A labelled 60-second demo is
available for the university graphics presentation.

## Operating context

All required screens work offline from first launch. Sessions continue while
working in another application or minimizing the window; closing or sleeping
pauses them. Reopening waits for explicit resume. Data lives in a stable Windows
application-data directory, separately from the portable executable.

## Capabilities and constraints

PRD.md v5 is the acceptance authority. The renderer must load an imported airplane
mesh, use direct OpenGL buffers/shaders/draw calls, and share progress from one
monotonic session controller. Reliable local saves, recovery, history, statistics,
camera controls, settings, and Credits are required. Distribution is one portable
FlightTimer.exe; Windows build uses GitHub Actions and user-performed testing.

## Brand commitments

The user requested a complete UI/UX redesign on 2026-12-03, heavily referencing
FocusFlight, and selected its dark Mac appearance. Replace the previous layout
and navy/cyan component system. Use a scene-led wide desktop workspace, compact
floating controls, airport/duration selection and a contrasting boarding pass.
Keep concise Indonesian controls, minimal copy, and minimum size 1024 × 640.
New sessions default to the reference flight duration, including after a custom
session. Present only the selected duration under “Durasi penerbangan”; the
original route duration remains internal catalog/session metadata.

## Evidence on hand

Legacy React/CSS screens and local NASA Earth texture. Six catalog routes and
airline source metadata inherited from the previous implementation. Those sources
must not be described as freshly verified without checking them.

## Credits

The user supplied the four final names and NIMs on 2026-12-03. They are bundled
in `native/assets/credits.json` and verified in the rebuilt Linux interface.
The current v5.1 Windows package bundles these entries; manual Windows checks remain pending.

## Accessibility

Labelled forms, visible keyboard focus, readable contrast, text status alongside
color, keyboard navigation, and scrollable long content.
