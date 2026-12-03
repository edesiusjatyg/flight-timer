# Flight scene renderer

`FlightSceneWidget` is a Qt `QOpenGLWidget` that requests desktop OpenGL 3.3 Core and validates the created context before initializing `QOpenGLFunctions_3_3_Core`. It compiles the GLSL 330 files from Qt resources, creates its buffers and Earth texture only with a current context, and reports the actual GL version, vendor, renderer, GLSL version, and imported airplane mesh count through `diagnostics()`.

The Earth, arc, airport markers, and airplane use one parent globe transform. Coordinates follow `Flight::surfacePoint`: `+Y` is north, longitude zero lies on `+X`, and east longitudes extend toward `-Z`. The Earth UVs use `u=(longitude+180)/360`; the source image is vertically mirrored at upload so `v=(latitude+90)/180` puts the poles and markers in agreement. The selected route origin is rotated toward the camera. Orbit drag, bounded wheel zoom, reset, day/night lighting, and optional globe rotation are handled by the widget. Rotation uses a clamped frame delta and its repaint timer runs only while the scene is visible and rotation is enabled.

`setFlight()` accepts the controller's route progress snapshot. It does not own, advance, or persist focus time. Great-circle positions and tangents come from `Flight::routePoint` and `Flight::routeTangent`, so route, markers, and airplane all follow the same geography. The imported airplane's `-Z` nose axis is aligned to the route tangent; its model center is lifted slightly above the route to keep the fuselage clear of the Earth at the endpoints.

`ModelLoader` sends the bundled `:/assets/airplane.glb` bytes to Assimp's memory importer, traverses the node tree while composing each node transform, applies the inverse-transpose normal matrix, and reads triangle indices and material base colors. It centers and scales the saved model to a 3.2-unit longest dimension. The model is the user-selected Tevy Twin-Jet Airliner v1 LOD1, converted by `scripts/airplane/prepare.mjs`; provenance, build-time adaptations, hashes and CC0 terms are in `native/assets/AIRPLANE_LICENSE.md`. There is no procedural airplane fallback in the renderer.

Qt resources use the common `:/assets/...` prefix. The resource collection includes the parent-provided `routes.json` and `credits.json`, `earth.jpg`, the airplane GLB, both scene shaders, and the Manrope variable font at `:/assets/fonts/Manrope.ttf` with its full OFL license at `:/assets/fonts/OFL.txt`.

The renderer releases its VAOs, VBOs, EBOs, texture, and shader program when the context is about to be destroyed, then recreates them in the next `initializeGL()`. Context, shader, texture, or model errors are exposed as `sceneError` and diagnostics while leaving the rest of the application and its session controller independent of scene success.

Airport badges use an explicit `QOpenGLPaintDevice` targeting the framebuffer,
with direct GL drawing bracketed by native-painting calls. The renderer restores
buffer, depth and pixel-unpack state before Qt draws the badges. This also keeps
widget captures consistent with the scene. The main window owns the single
visible scene-error banner; diagnostic detail stays in Renderer and tooltips.
