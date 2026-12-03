---
name: Flight Timer
description: Native desktop flight workspace inspired by the selected dark Mac reference.
colors:
  scene: "#06070b"
  window: "#0c1018"
  panel: "rgba(29, 34, 45, 0.964706)"
  navigation: "rgba(23, 28, 38, 0.937255)"
  text: "#f3f4f7"
  muted: "#b8bfcc"
  accent: "#f3d956"
  accent-ink: "#171b24"
  focus: "#ffe167"
  control: "#363d4b"
  control-hover: "#485163"
  control-pressed: "#272e3a"
  control-border: "#596171"
  input: "#151c28"
  primary: "#eeeff1"
  primary-ink: "#141923"
  ticket: "#eeede7"
  ticket-ink: "#20232b"
  error: "#3b3023"
  error-border: "#9a7949"
typography:
  timer:
    fontFamily: "Manrope, sans-serif"
    fontSize: "45px"
    fontWeight: 550
  ticket-route:
    fontFamily: "Manrope, sans-serif"
    fontSize: "34px"
    fontWeight: 650
  duration:
    fontFamily: "Manrope, sans-serif"
    fontSize: "28px"
    fontWeight: 600
  headline:
    fontFamily: "Manrope, sans-serif"
    fontSize: "25px"
    fontWeight: 650
  route:
    fontFamily: "Manrope, sans-serif"
    fontSize: "22px"
    fontWeight: 600
  flight-duration:
    fontFamily: "Manrope, sans-serif"
    fontSize: "18px"
  body:
    fontFamily: "Manrope, sans-serif"
    fontSize: "14px"
  label:
    fontFamily: "Manrope, sans-serif"
    fontSize: "13px"
rounded:
  panel: "20px"
  navigation: "22px"
  button: "18px"
  ticket: "16px"
  route: "12px"
  input: "10px"
  checkbox: "8px"
spacing:
  tight: "7px"
  regular: "11px"
  action: "18px"
  page: "20px"
  canvas: "24px"
components:
  button-primary:
    backgroundColor: "{colors.primary}"
    textColor: "{colors.primary-ink}"
    rounded: "{rounded.button}"
    padding: "8px 14px"
  button-secondary:
    backgroundColor: "{colors.control}"
    textColor: "{colors.text}"
    rounded: "{rounded.button}"
    padding: "8px 14px"
  route-selected:
    backgroundColor: "{colors.accent}"
    textColor: "{colors.accent-ink}"
    rounded: "{rounded.route}"
    padding: "9px 13px"
  input:
    backgroundColor: "{colors.input}"
    textColor: "{colors.text}"
    rounded: "{rounded.input}"
    padding: "8px 10px"
  ticket:
    backgroundColor: "{colors.ticket}"
    textColor: "{colors.ticket-ink}"
    rounded: "{rounded.ticket}"
    padding: "22px 20px"
  navigation:
    backgroundColor: "{colors.navigation}"
    textColor: "{colors.text}"
    rounded: "{rounded.navigation}"
    padding: "3px 18px"
  demo-checkbox:
    textColor: "#dfe3ed"
    rounded: "{rounded.checkbox}"
    padding: "3px"
  flight-progress:
    backgroundColor: "#46505f"
    height: "6px"
  floating-panel:
    backgroundColor: "{colors.panel}"
    textColor: "{colors.text}"
    rounded: "{rounded.panel}"
    padding: "18px 20px 20px"
---

# Design System: Flight Timer

## Overview

**Creative North Star: "Dark Flight Workspace"**

The user selected FocusFlight's dark Mac appearance. This native Qt application
uses a visible 3D scene, charcoal contextual panels, yellow selection states and
a pale boarding ticket. The scene provides the depth; controls stay restrained.

**Key Characteristics:**

- A full-window Earth, route and imported aircraft.
- Compact panels that change with the current task.
- Concise Indonesian labels, values and necessary recovery messages.

## Colors

Primary action surfaces are pale with dark text. Yellow identifies selected
routes, progress, airport badges and keyboard focus. Charcoal controls and slate
borders sit above the near-black scene. The boarding ticket uses its own pale
surface and dark ink. Errors use a warm dark surface with a visible border.

**The Selection Rule.** Keep selection, keyboard focus and error states readable
through shape or text as well as color.

## Typography

Manrope is loaded from the bundled font in `native/main.cpp`; Qt QSS defines the
pixel sizes above. The timer is the largest functional value, followed by ticket
airport codes and booking duration. Active flight duration remains at least 18px.
Optional activities wrap with safe break opportunities; the saved text is intact.

## Layout

This is a desktop system, verified at 1024×640 and 1280×720 client sizes. The scene
fills the window. Outer margins are 24px; navigation starts 18px from the top and
is 46px tall. Context panels begin below it, with task-dependent width and height.
Booking and boarding actions remain outside scrolling content. The selected
booking duration and its mode/input are pinned with the booking action.

**The Pinned Action Rule.** Long content must scroll while the selected booking
duration and primary session actions stay readable and reachable.

## Elevation & Depth

Depth comes from the rendered globe, lighting, route and Tevy aircraft. Panels
use translucent charcoal, thin borders and tonal separation. There are no added
drop shadows or simulated material effects. Camera motion changes the scene;
it does not advance the session clock.

## Shapes

Panels and navigation have broad rounded corners. Buttons are pill-like, the
boarding ticket has a softer rectangular silhouette, and form fields use smaller
corners. Progress uses a narrow rounded track. Use the observed radius tokens
instead of adding another corner family.

## Components

Primary buttons use pale fill and dark text; secondary buttons use slate. Secondary
buttons have distinct hover and pressed states; disabled controls stay muted.
Focus uses a 3px yellow border on
buttons, a dark border on a selected yellow route, and 2px outlines on fields
and checkboxes. Focus styling must survive checked and primary variant rules.

The booking mode defaults to Penerbangan asli; Custom reveals the minute input.
Both use one label, Durasi penerbangan, and only the selected target is displayed.
The boarding ticket, flight and history carry that same duration presentation.
Demo remains explicitly labelled. Error banners show one concise recovery
message; technical details belong in tooltips or Renderer diagnostics.

**The Single Duration Rule.** Display the selected flight duration without a
second reference/custom duration value or a repeated mode label during flight.

## Do's and Don'ts

### Do:

- Do preserve the visible scene and contextual panel hierarchy.
- Do keep booking duration and primary actions visible at minimum window size.
- Do retain visible keyboard focus on every interactive variant.
- Do bundle scene assets and fonts, with provenance recorded in ASSETS.md.

### Don't:

- Don't add motivational quotes, decorative descriptions or home statistics.
- Don't introduce separate reference/custom duration labels in the session flow.
- Don't display raw technical errors twice across the scene and status panel.
- Don't infer Windows acceptance from Linux captures or automated tests.
