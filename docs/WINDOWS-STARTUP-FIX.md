# Windows startup guard — v5.1.1

A real launch check of the v5.1 portable executable on the Windows Server 2022
runner reproduced native exit 0xc0000005. Qt's WGL log showed that the system
Microsoft Basic Render Driver exposed only legacy desktop OpenGL 1.1; Qt could
not create the GL widget's wrapper texture. With the bundled software DLL the
same executable reached the home screen and exited normally, but that old
software renderer only exposes 3.0 and cannot satisfy the 3.3 Core scene baseline.

The fix probes the requested desktop context before constructing the GL widget
on Windows. Unsupported contexts use a plain QWidget scene placeholder with an
explicit driver message. Booking, history, settings, Credits and the independent
session controller remain available; GL camera resets are disabled. Supported
3.3 Core contexts retain the existing renderer and imported aircraft.

The Windows workflow now launches the actual packaged EXE, verifies the booking
screen, closes the native window and portable launcher, checks both exit codes
and verifies local profile creation. It publishes the actual JSON result with
the diagnostics. This is a startup/regression check, not a physical GPU, FPS,
sleep/resume or whole-app offline certification.
