# Flight Timer v4 implementation

PRD v4 is the active scope. The C++17 / Qt Widgets application lives under
`native/`; the older Next.js implementation remains only as reference.

## Confirmed decisions

- Keep the route catalog, NASA Earth texture and existing dark navy/cyan direction.
- Credits contains four name/NIM placeholders, explicitly requested by the user.
  Real names will be entered later; final-name acceptance is deferred.
- GitHub Actions builds Windows. The user will test the resulting executable.

## Implemented

- Monotonic controller, validated local JSON store, backups/recovery and profile lock.
- Direct OpenGL renderer, imported GLB airplane, Earth texture and local font/shaders.
- Desktop route/boarding/flight/landing/history/settings/Credits screens.
- Windows power notifications, single-instance activation and portable packaging.

## Actual verification so far

Full root CMake Release build passed on Fedora 42, GCC15.2.1, Qt6.8.3, Assimp5.4.3.
Core Qt Test: 14 passed, 0 failed. GUI Qt Test: 5 passed, 0 failed, including imported
model, route/boarding flow, Credits during session, history filter, long activity
panel-width regression, actual process recovery and single-instance checks.

Actual Linux scene: desktop OpenGL4.5 Core, Mesa25.1.9 llvmpipe, GLSL4.50, imported
GLB seven meshes. Screens captured at1280x720 and1024x640. Visual review is in
progress; passing automated tests does not establish final visual acceptance.

Windows CI and manual Windows offline/GPU/power/FPS validation remain pending.
See VERIFICATION.md and docs/WINDOWS-TEST.md for acceptance evidence and gaps.

## Catalog provenance

OurAirports IATA/coordinates checked on2026-12-02. Durations remain the values
explicitly selected in the PRD. The old airline URLs no longer exposed the cited
duration evidence during the latest check; docs/CATALOG.md records that limitation.
