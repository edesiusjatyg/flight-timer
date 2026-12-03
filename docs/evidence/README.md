# Verification artifacts

These are developer-machine results, not a Windows hardware acceptance record.

Current redesign evidence is in [v5.1](v5.1/README.md). Files listed below are
historical v4 evidence and do not approve the v5.1 interface or aircraft.

- `linux-home.png`, `linux-flight.png`, `linux-save-failure.png`: live native Qt
  captures at the labelled desktop sizes, refreshed with Qt 6.9.3. Profiles are
  temporary; sessions use a controlled clock and synthetic activity text.
- `linux-renderer.txt`: actual Linux context and imported-model diagnostics.
- `linux-qt-6.8.3-tests.txt`: the earlier successful root CTest child output.
- `linux-qt-6.8.3-final-tests.txt`: fresh root CTest output, 14 core and 7 GUI
  checks including initialization/cleanup. The added compatibility-context test
  is local and does not change the published app executable.
- `linux-non-core-context.png`: actual OpenGL 4.5 Compatibility context rejected
  by the renderer while a session remains usable and saved after 15 seconds.
- `linux-qt-6.9.3-gui-tests.txt`: successful replay with the system Qt runtime.
- `visual-verdict.md`: independent approval of the four identified UI fixes only.
- `windows-package.json`: source/run/artifact identity and verified executable hash.

The Windows package is built with Qt 6.8.3. Screenshots from Linux do not prove
Windows font metrics, GPU/driver behavior, offline launch or sleep/resume. Use
`docs/WINDOWS-TEST.md` for the user's observations before closing those gates.
