# Flight Timer

<!-- impeccable:product-schema 1 -->

## Platform

Native Windows desktop. Qt Widgets; not a web wrapper or mobile app.

## Stack

C++17, Qt 6 Widgets, direct desktop OpenGL 3.3 Core / GLSL 330, Assimp, CMake.
PRD v4 replaces the legacy Next.js/PostgreSQL architecture.

## Users and purpose

One local user runs a focus session as a virtual flight on a real route. Route
reference duration determines normal focus time; a labelled 60-second demo is
available for the university graphics presentation.

## Operating context

All required screens work offline from first launch. Sessions continue while
working in another application or minimizing the window; closing or sleeping
pauses them. Reopening waits for explicit resume. Data lives in a stable Windows
application-data directory, separately from the portable executable.

## Capabilities and constraints

PRD.md v4 is the acceptance authority. The renderer must load an imported airplane
mesh, use direct OpenGL buffers/shaders/draw calls, and share progress from one
monotonic session controller. Reliable local saves, recovery, history, statistics,
camera controls, settings, and Credits are required. Distribution is one portable
FlightTimer.exe; Windows build uses GitHub Actions and user-performed testing.

## Brand commitments

Keep Flight Timer's existing dark navy/cyan visual direction, dominant Earth
scene, boarding-pass metaphor and Indonesian controls. Adapt the existing flow
to a horizontal desktop layout with minimum size 1024 × 640.

## Evidence on hand

Legacy React/CSS screens and local NASA Earth texture. Six catalog routes and
airline source metadata inherited from the previous implementation. Those sources
must not be described as freshly verified without checking them.

## Open content

The user explicitly requests four placeholder name/NIM rows for Credits and will
replace them later. Do not invent identities or claim the final-name check passed.

## Accessibility

Labelled forms, visible keyboard focus, readable contrast, text status alongside
color, keyboard navigation, and scrollable long content.
