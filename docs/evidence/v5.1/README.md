# v5.1 Linux evidence

These captures come from the rebuilt Qt 6.8.3 app and current local working tree,
not the published v4 Windows executable. `ctest-summary.txt` and
`linux-qt-6.8.3-tests.txt` record 17 core / 8 GUI checks, including Qt Test setup
and cleanup. The GUI exercises actual 1280×720 and 1024×640 client layouts.
Profiles are temporary, time is controlled, and long W-only activities are test
content. The focused boarding capture shows the button used to start with Space;
the fixed-size harness explicitly activates the Qt window before that check.

`renderer.txt` reports the actual Core context and 78 material-split aircraft
meshes. The incompatible-context capture intentionally shows the rejected scene
and available session controls. `tevy-import-closeup.png` uses the production
Assimp loader with a development preview camera/shader to inspect the converted
asset; it is not an additional app screen.

The UI uses one “Durasi penerbangan” value. Custom and original durations share
normal statistics, while Demo remains separately labelled. Source/asset license
and checksum records are in `native/assets/AIRPLANE_LICENSE.md` and `ASSETS.md`.

Windows offline launch, physical GPU performance, sleep/resume, remain unverified. A current
portable package has now been built and inspected. See `docs/WINDOWS-TEST.md`.

`visual-review.md` records the four material findings; `visual-verdict.md` scores
all four resolved with disposition ship, limited to that fix batch. Booking
duration stays pinned, keyboard focus is explicit, and failure banners use one
concise Indonesian message. No Windows readiness is implied.

`windows-package.json`, `windows-ctest.log` and `windows-build.log` record the
current GitHub Actions build from user commit 6fb15f8. Core CTest passed and the
downloaded portable executable matches its checksum. Package inspection is
separate from the pending manual Windows checks.
