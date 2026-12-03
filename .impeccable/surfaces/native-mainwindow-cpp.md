---
version: 1
slug: "native-mainwindow-cpp"
primary_target: "native/MainWindow.cpp"
related_targets: ["native/MainWindow.h","native/graphics/FlightSceneWidget.cpp"]
---

Scope: native desktop Qt app; Operate mode. Full user-authorized replacement of UI and UX.
Audience: one local user starting a route-based focus session and working in another app.
Reference: official FocusFlight dark Mac film, iPad wide layout, and iPhone flow, collected 2026-12-03 under work/research/focusflight/. The reference's Mac listing is Designed for iPad / not verified for macOS; do not infer runtime behavior.

## Direction contract
THESIS: a virtual flight occupies the workspace; compact controls change with booking, flight and arrival instead of living in a permanent side column.
OWN-WORLD: charcoal/slate floating surfaces, off-white text, yellow airport identifiers and selected states, a pale ticket with dark large airport codes, a single readable sans family and measured numerals. Real scene content stays visible.
STORY: choose a route and its reference duration, keep the default real-flight duration or explicitly choose custom minutes, enter optional activity, review ticket, start, control the flight, arrive, and review local history. Recovery remains explicit.
FIRST VIEWPORT: full-window Earth/route scene, slim global navigation, left floating route list, clear duration and one booking action. Active flight replaces booking with a compact countdown panel and persistent pause/end controls. History, settings and Credits open as focused contextual panels.
FORM: user-pinned FocusFlight dark Mac reference overrides the seed assignment and catalog challengers; code-led native implementation. seed:450266e37b3a84a3.
FINISH: unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance.

Constraints: imported Tevy GLB and direct OpenGL retained; offline resources only; six catalog routes; the UI shows one “Durasi penerbangan” with the selected target, without a separate reference/custom duration display. Custom sessions are normal sessions, while Demo remains separately labelled; all supplied Credits names retained. No motivational filler or home inline statistics. Required checks cover both target sizes, empty/120-character activity, default-real/custom selection, persistence errors, renderer errors and keyboard-visible actions.
Unresolved: target Windows build/manual verification remains separate from Linux UI validation.

Finish record: independent review returned four material findings. The batch was
recaptured and independently scored resolved, disposition ship for those fixes
only. See .impeccable/review/v5.1-verdict.md. DESIGN.md and the design.json sidecar
record the implemented Qt system; Windows acceptance remains pending.
