#include "FlightSceneWidget.h"

#include <QFile>
#include <QHideEvent>
#include <QImage>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QOpenGLPaintDevice>
#include <QPainter>
#include <QShowEvent>
#include <QSurfaceFormat>
#include <QWheelEvent>
#include <QWindow>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
constexpr float Pi = 3.14159265358979323846f;
constexpr float MinCameraDistance = 2.05f;
constexpr float MaxCameraDistance = 5.8f;

} // namespace

FlightSceneWidget::FlightSceneWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    QSurfaceFormat requested;
    requested.setRenderableType(QSurfaceFormat::OpenGL);
    requested.setVersion(3, 3);
    requested.setProfile(QSurfaceFormat::CoreProfile);
    requested.setDepthBufferSize(24);
    requested.setStencilBufferSize(8);
    requested.setSamples(4);
    setFormat(requested);

    setMinimumSize(280, 220);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setCursor(Qt::OpenHandCursor);

    animationTimer_.setInterval(16);
    animationTimer_.setTimerType(Qt::PreciseTimer);
    connect(&animationTimer_, &QTimer::timeout, this, [this] {
        if (!isVisible() || (window() && window()->isMinimized())) {
            animationTimer_.stop();
            frameClock_.invalidate();
            return;
        }
        if (rotate_ && renderReady_)
            update();
    });

    refreshDiagnostics();
}

FlightSceneWidget::~FlightSceneWidget()
{
    destroying_ = true;
    cleanupGL();
}

void FlightSceneWidget::setFlight(const Flight::Route &route, double progress,
                                  bool night, bool rotate)
{
    const bool wasValid = routeSet_;
    const Flight::Route previous = route_;
    const bool nextIsValid = std::isfinite(route.origin.lat) && std::isfinite(route.origin.lon) &&
                             std::isfinite(route.destination.lat) &&
                             std::isfinite(route.destination.lon) &&
                             std::abs(route.origin.lat) <= 90.0 &&
                             std::abs(route.destination.lat) <= 90.0 &&
                             std::abs(route.origin.lon) <= 180.0 &&
                             std::abs(route.destination.lon) <= 180.0;
    const bool routeChanged = wasValid != nextIsValid ||
                              (nextIsValid && (route.id != previous.id ||
                               route.origin.lat != previous.origin.lat ||
                               route.origin.lon != previous.origin.lon ||
                               route.destination.lat != previous.destination.lat ||
                               route.destination.lon != previous.destination.lon));
    route_ = route;
    routeSet_ = nextIsValid;
    progress_ = std::isfinite(progress) ? std::clamp(progress, 0.0, 1.0) : 0.0;
    night_ = night;
    rotate_ = rotate;
    if (routeChanged)
        arcDirty_ = true;
    syncAnimationTimer();
    update();
}

void FlightSceneWidget::resetCamera()
{
    orbitYaw_ = 0.0f;
    orbitPitch_ = 0.0f;
    cameraDistance_ = 3.35f;
    update();
}

QString FlightSceneWidget::diagnostics() const
{
    return diagnostics_;
}

void FlightSceneWidget::initializeGL()
{
    const QSurfaceFormat actual = context()->format();
    const bool versionOkay = actual.majorVersion() > 3 ||
                             (actual.majorVersion() == 3 && actual.minorVersion() >= 3);
    const bool coreProfile = actual.profile() == QSurfaceFormat::CoreProfile;
    if (context()->isOpenGLES() || !versionOkay || !coreProfile) {
        const QString observed = QStringLiteral("OpenGL %1.%2, %3, profile %4%5")
                                     .arg(actual.majorVersion())
                                     .arg(actual.minorVersion())
                                     .arg(context()->isOpenGLES() ? QStringLiteral("OpenGL ES")
                                                                 : QStringLiteral("desktop OpenGL"))
                                     .arg(int(actual.profile()))
                                     .arg((!versionOkay || !coreProfile)
                                              ? QStringLiteral(" (incompatible)")
                                              : QString());
        reportError(QStringLiteral("Flight Timer needs desktop OpenGL 3.3 Core or newer. "
                                   "The current context is %1. Update the graphics driver or "
                                   "use a device with desktop OpenGL 3.3 support.")
                        .arg(observed));
        contextDetails_ = observed;
        refreshDiagnostics();
        return;
    }

    if (!initializeOpenGLFunctions()) {
        contextDetails_ = QStringLiteral("%1 %2; function table unavailable")
                              .arg(actual.majorVersion())
                              .arg(actual.minorVersion());
        reportError(QStringLiteral("Qt could not initialize the OpenGL 3.3 Core functions. "
                                   "Update the graphics driver and restart Flight Timer."));
        refreshDiagnostics();
        return;
    }
    glFunctionsReady_ = true;
    glResourcesCreated_ = true;
    connect(context(), &QOpenGLContext::aboutToBeDestroyed,
            this, &FlightSceneWidget::cleanupGL, Qt::DirectConnection);

    auto contextString = [this](GLenum name) {
        const GLubyte *text = glGetString(name);
        return text ? QString::fromLatin1(reinterpret_cast<const char *>(text))
                    : QStringLiteral("unavailable");
    };
    contextDetails_ = QStringLiteral("Desktop OpenGL %1.%2 Core; version %3; vendor %4; "
                                     "renderer %5; GLSL %6")
                          .arg(actual.majorVersion())
                          .arg(actual.minorVersion())
                          .arg(contextString(GL_VERSION), contextString(GL_VENDOR),
                               contextString(GL_RENDERER),
                               contextString(GL_SHADING_LANGUAGE_VERSION));
    sceneError_.clear();

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    if (!createProgram() || !createEarthTexture()) {
        refreshDiagnostics();
        return;
    }

    QVector<Vertex> sphereVertices;
    QVector<quint32> sphereIndices;
    constexpr int longitudeSegments = 96;
    constexpr int latitudeSegments = 64;
    sphereVertices.reserve((longitudeSegments + 1) * (latitudeSegments + 1));
    sphereIndices.reserve(longitudeSegments * latitudeSegments * 6);
    for (int latitude = 0; latitude <= latitudeSegments; ++latitude) {
        const float lat = -Pi * 0.5f + Pi * float(latitude) / float(latitudeSegments);
        const float cosLat = std::cos(lat);
        for (int longitude = 0; longitude <= longitudeSegments; ++longitude) {
            const float lon = -Pi + 2.0f * Pi * float(longitude) / float(longitudeSegments);
            const QVector3D position(cosLat * std::cos(lon), std::sin(lat),
                                     -cosLat * std::sin(lon));
            // Earth is uploaded from a vertically mirrored QImage: v=0 is south,
            // matching Flight::surfacePoint's +Y north and the catalog UV note.
            const float u = float(longitude) / float(longitudeSegments);
            const float v = float(latitude) / float(latitudeSegments);
            sphereVertices.append(makeVertex(position, position, u, v));
        }
    }
    for (int latitude = 0; latitude < latitudeSegments; ++latitude) {
        for (int longitude = 0; longitude < longitudeSegments; ++longitude) {
            const quint32 a = quint32(latitude * (longitudeSegments + 1) + longitude);
            const quint32 b = a + quint32(longitudeSegments + 1);
            const quint32 c = b + 1;
            const quint32 d = a + 1;
            // This winding faces outwards for the +Y north, +X lon=0 convention.
            sphereIndices << a << d << c << a << c << b;
        }
    }
    if (!createIndexedMesh(sphereMesh_, sphereVertices, sphereIndices)) {
        reportError(QStringLiteral("Could not allocate the Earth sphere's OpenGL buffers."));
        refreshDiagnostics();
        return;
    }

    airplaneLoaded_ = loadAirplane();
    if (!airplaneLoaded_ && sceneError_.isEmpty())
        reportError(QStringLiteral("The Earth is available, but the imported airplane did not load."));
    if (routeSet_)
        arcDirty_ = true;
    renderReady_ = true;
    refreshDiagnostics();
    syncAnimationTimer();
    update();
}

void FlightSceneWidget::resizeGL(int width, int height)
{
    const qreal ratio = devicePixelRatioF();
    if (glFunctionsReady_)
        glViewport(0, 0, qRound(width * ratio), qRound(height * ratio));
    const float aspect = float(std::max(width, 1)) / float(std::max(height, 1));
    projection_.setToIdentity();
    projection_.perspective(38.0f, aspect, 0.1f, 80.0f);
}

void FlightSceneWidget::paintGL()
{
    if (!glFunctionsReady_ || !renderReady_) {
        drawUnavailableBackground();
        return;
    }

    // Target the GL framebuffer explicitly: QWidget::grab() can redirect a
    // widget painter to a raster device while paintGL still renders to the FBO.
    QOpenGLPaintDevice paintDevice(QSize(qRound(width() * devicePixelRatioF()),
                                        qRound(height() * devicePixelRatioF())));
    paintDevice.setDevicePixelRatio(devicePixelRatioF());
    QPainter painter(&paintDevice);
    painter.beginNativePainting();
    // Isolate direct GL commands from Qt's cached painter state.
    glViewport(0, 0, qRound(width() * devicePixelRatioF()), qRound(height() * devicePixelRatioF()));
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);

    float deltaSeconds = 0.0f;
    if (frameClock_.isValid())
        deltaSeconds = float(frameClock_.restart()) / 1000.0f;
    else
        frameClock_.start();
    deltaSeconds = std::clamp(deltaSeconds, 0.0f, 0.05f);
    if (rotate_)
        spinAngle_ = std::fmod(spinAngle_ + deltaSeconds * 0.025f, 2.0f * Pi);

    glClearColor(0.022f, 0.027f, 0.043f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (arcDirty_ && routeSet_)
        updateArcGeometry();

    glUseProgram(program_);
    const QMatrix4x4 view = viewMatrix();
    const QMatrix4x4 world = parentTransform();
    glUniformMatrix4fv(viewLocation_, 1, GL_FALSE, view.constData());
    glUniformMatrix4fv(projectionLocation_, 1, GL_FALSE, projection_.constData());
    glUniform3f(lightDirectionLocation_, -0.32f, 0.50f, 0.80f);
    if (night_) {
        glUniform3f(lightColorLocation_, 0.55f, 0.72f, 1.0f);
        glUniform1f(ambientLocation_, 0.23f);
    } else {
        glUniform3f(lightColorLocation_, 1.0f, 0.91f, 0.77f);
        glUniform1f(ambientLocation_, 0.44f);
    }
    glUniform1i(samplerLocation_, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, earthTexture_);

    drawMesh(sphereMesh_, world, QVector3D(1.0f, 1.0f, 1.0f), true);

    if (routeSet_) {
        drawMesh(arcMesh_, world, QVector3D(0.96f, 0.97f, 1.0f), false, 0.78f);

        const QVector3D origin = Flight::surfacePoint(route_.origin.lat, route_.origin.lon)
                                     .normalized() * 1.038f;
        const QVector3D destination = Flight::surfacePoint(route_.destination.lat,
                                                            route_.destination.lon)
                                          .normalized() * 1.038f;
        QMatrix4x4 marker;
        marker.translate(origin);
        marker.scale(0.022f);
        drawMesh(sphereMesh_, world * marker, QVector3D(1.0f, 0.78f, 0.25f), false, 0.9f);
        marker.setToIdentity();
        marker.translate(destination);
        marker.scale(0.022f);
        drawMesh(sphereMesh_, world * marker, QVector3D(1.0f, 0.78f, 0.25f), false, 0.9f);

        if (airplaneLoaded_ && !airplaneMeshes_.isEmpty()) {
            QVector3D planePosition = Flight::routePoint(route_, progress_);
            QVector3D up = planePosition.normalized();
            planePosition += up * 0.04f;
            QVector3D forward = Flight::routeTangent(route_, progress_);
            forward -= up * QVector3D::dotProduct(forward, up);
            if (forward.lengthSquared() < 1.0e-10f) {
                const QVector3D axis = std::abs(up.y()) < 0.9f
                                           ? QVector3D(0.0f, 1.0f, 0.0f)
                                           : QVector3D(1.0f, 0.0f, 0.0f);
                forward = QVector3D::crossProduct(axis, up);
            }
            forward.normalize();
            QVector3D right = QVector3D::crossProduct(forward, up).normalized();
            QVector3D correctedUp = QVector3D::crossProduct(right, forward).normalized();

            constexpr float airplaneScale = 0.09f;
            QMatrix4x4 airplane;
            airplane.setColumn(0, QVector4D(right * airplaneScale, 0.0f));
            airplane.setColumn(1, QVector4D(correctedUp * airplaneScale, 0.0f));
            airplane.setColumn(2, QVector4D(-forward * airplaneScale, 0.0f));
            airplane.setColumn(3, QVector4D(planePosition, 1.0f));
            const QMatrix4x4 model = world * airplane;
            for (const GpuMesh &mesh : airplaneMeshes_)
                drawMesh(mesh, model, mesh.color);
        }
    }

    // A faint outer sphere gives the globe a restrained atmospheric edge.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    QMatrix4x4 atmosphere = world;
    atmosphere.scale(1.012f);
    drawMesh(sphereMesh_, atmosphere, QVector3D(0.22f, 0.79f, 1.0f), false, 0.84f, 0.10f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    // Qt's glyph uploads use the default four-byte row alignment.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glUseProgram(0);
    // Qt does not restore depth testing when leaving native painting. Airport
    // labels are screen-space overlays and must not write or test scene depth.
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    painter.endNativePainting();

    if (routeSet_) {
        struct AirportBadge {
            QString code;
            QPointF anchor;
        };
        QVector<AirportBadge> badges;

        const auto projectAirport = [&](const Flight::Airport &airport) {
            if (airport.iata.trimmed().size() != 3)
                return;

            const QVector3D surface = Flight::surfacePoint(airport.lat, airport.lon);
            const QVector4D eyePosition = view * world * QVector4D(surface * 1.038f, 1.0f);
            const QVector3D eyeNormal = (view * world * QVector4D(surface, 0.0f)).toVector3D();
            if (QVector3D::dotProduct(eyeNormal, -eyePosition.toVector3D()) <= 0.02f)
                return;

            const QVector4D clipPosition = projection_ * eyePosition;
            if (clipPosition.w() <= 0.0f)
                return;
            const float inverseW = 1.0f / clipPosition.w();
            const float ndcX = clipPosition.x() * inverseW;
            const float ndcY = clipPosition.y() * inverseW;
            const float ndcZ = clipPosition.z() * inverseW;
            if (ndcX < -1.0f || ndcX > 1.0f || ndcY < -1.0f || ndcY > 1.0f ||
                ndcZ < -1.0f || ndcZ > 1.0f)
                return;

            const QPointF screenPosition((ndcX + 1.0f) * 0.5f * width(),
                                         (1.0f - ndcY) * 0.5f * height());
            badges.append({airport.iata.trimmed().toUpper(), screenPosition});
        };
        projectAirport(route_.origin);
        projectAirport(route_.destination);

        if (!badges.isEmpty()) {
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setRenderHint(QPainter::TextAntialiasing);

            QFont codeFont = font();
            codeFont.setPixelSize(14);
            codeFont.setWeight(QFont::Bold);
            const QFontMetricsF codeMetrics(codeFont);
            const qreal badgeHeight = 28.0;
            const QRectF safeArea = QRectF(rect()).adjusted(8.0, 8.0, -8.0, -8.0);
            QVector<QRectF> placed;

            for (const AirportBadge &badge : badges) {
                const qreal codeWidth = codeMetrics.horizontalAdvance(badge.code);
                const qreal badgeWidth = 26.0 + codeWidth;
                const qreal rightX = badge.anchor.x() + 11.0;
                const qreal leftX = badge.anchor.x() - badgeWidth - 11.0;
                const qreal aboveY = badge.anchor.y() - badgeHeight - 8.0;
                const qreal belowY = badge.anchor.y() + 8.0;
                const bool preferRight = badge.anchor.x() < width() * 0.5;
                const bool preferAbove = badge.anchor.y() > badgeHeight + 16.0;
                const qreal preferredX = preferRight ? rightX : leftX;
                const qreal alternateX = preferRight ? leftX : rightX;
                const qreal preferredY = preferAbove ? aboveY : belowY;
                const qreal alternateY = preferAbove ? belowY : aboveY;
                const QPointF candidates[] = {
                    {preferredX, preferredY}, {preferredX, alternateY},
                    {alternateX, preferredY}, {alternateX, alternateY},
                    {badge.anchor.x() - badgeWidth * 0.5, aboveY},
                    {badge.anchor.x() - badgeWidth * 0.5, belowY},
                    {badge.anchor.x() - badgeWidth * 0.5, badge.anchor.y() - 2.0 * badgeHeight - 12.0},
                    {badge.anchor.x() - badgeWidth * 0.5, badge.anchor.y() + badgeHeight + 12.0}
                };

                QRectF badgeRect;
                for (const QPointF &candidate : candidates) {
                    const qreal maxX = std::max(safeArea.left(), safeArea.right() - badgeWidth);
                    const qreal maxY = std::max(safeArea.top(), safeArea.bottom() - badgeHeight);
                    const qreal x = std::clamp(candidate.x(), safeArea.left(), maxX);
                    const qreal y = std::clamp(candidate.y(), safeArea.top(), maxY);
                    const QRectF trial(x, y, badgeWidth, badgeHeight);
                    const bool overlaps = std::any_of(placed.cbegin(), placed.cend(),
                                                       [&trial](const QRectF &other) {
                                                           return trial.intersects(other);
                                                       });
                    if (!overlaps) {
                        badgeRect = trial;
                        break;
                    }
                }
                if (badgeRect.isNull())
                    continue;
                placed.append(badgeRect);

                painter.setPen(QPen(QColor(23, 27, 36), 1.5));
                painter.setBrush(QColor(243, 217, 86));
                painter.drawRoundedRect(badgeRect, 7.0, 7.0);
                painter.setFont(codeFont);
                painter.setPen(QColor(23, 27, 36));
                const qreal codeBaseline = badgeRect.top() +
                                           (badgeHeight - codeMetrics.height()) * 0.5 +
                                           codeMetrics.ascent();
                painter.drawText(QPointF(badgeRect.left() + 13.0, codeBaseline), badge.code);
            }
        }
    }
}

void FlightSceneWidget::showEvent(QShowEvent *event)
{
    QOpenGLWidget::showEvent(event);
    QTimer::singleShot(1500, this, [this] {
        if (isVisible() && !isValid() && contextDetails_.isEmpty() && sceneError_.isEmpty()) {
            reportError(QStringLiteral("Flight Timer could not create its desktop OpenGL 3.3 Core "
                                       "context. Update the graphics driver or use a device with "
                                       "desktop OpenGL 3.3 support."));
        }
    });
    QWidget *host = window();
    if (host && host != this && observedWindow_ != host) {
        if (observedWindow_)
            observedWindow_->removeEventFilter(this);
        observedWindow_ = host;
        observedWindow_->installEventFilter(this);
    }
    syncAnimationTimer();
}

void FlightSceneWidget::hideEvent(QHideEvent *event)
{
    animationTimer_.stop();
    frameClock_.invalidate();
    QOpenGLWidget::hideEvent(event);
}

void FlightSceneWidget::changeEvent(QEvent *event)
{
    QOpenGLWidget::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange ||
        event->type() == QEvent::ParentChange)
        syncAnimationTimer();
}

bool FlightSceneWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == observedWindow_ && event->type() == QEvent::WindowStateChange)
        syncAnimationTimer();
    return QOpenGLWidget::eventFilter(watched, event);
}

void FlightSceneWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        dragging_ = true;
        lastDragPosition_ = event->position();
        setCursor(Qt::ClosedHandCursor);
        event->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(event);
}

void FlightSceneWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (dragging_ && (event->buttons() & Qt::LeftButton)) {
        const QPointF current = event->position();
        const QPointF delta = current - lastDragPosition_;
        lastDragPosition_ = current;
        orbitYaw_ += float(delta.x()) * 0.008f;
        orbitPitch_ = std::clamp(orbitPitch_ + float(delta.y()) * 0.008f,
                                 -1.35f, 1.35f);
        update();
        event->accept();
        return;
    }
    QOpenGLWidget::mouseMoveEvent(event);
}

void FlightSceneWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        dragging_ = false;
        setCursor(Qt::OpenHandCursor);
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void FlightSceneWidget::wheelEvent(QWheelEvent *event)
{
    const float steps = float(event->angleDelta().y()) / 120.0f;
    if (!qFuzzyIsNull(steps)) {
        cameraDistance_ = std::clamp(cameraDistance_ * std::pow(0.88f, steps),
                                     MinCameraDistance, MaxCameraDistance);
        update();
        event->accept();
        return;
    }
    QOpenGLWidget::wheelEvent(event);
}

FlightSceneWidget::Vertex FlightSceneWidget::makeVertex(const QVector3D &position,
                                                        const QVector3D &normal,
                                                        float u, float v)
{
    Vertex result{};
    result.position[0] = position.x();
    result.position[1] = position.y();
    result.position[2] = position.z();
    result.normal[0] = normal.x();
    result.normal[1] = normal.y();
    result.normal[2] = normal.z();
    result.uv[0] = u;
    result.uv[1] = v;
    return result;
}

bool FlightSceneWidget::createProgram()
{
    QFile vertexFile(QStringLiteral(":/assets/shaders/flight.vert"));
    QFile fragmentFile(QStringLiteral(":/assets/shaders/flight.frag"));
    if (!vertexFile.open(QIODevice::ReadOnly) || !fragmentFile.open(QIODevice::ReadOnly)) {
        reportError(QStringLiteral("A bundled GLSL shader is missing. Check the Qt resource file "
                                   "and rebuild Flight Timer."));
        return false;
    }
    const QByteArray vertexSource = vertexFile.readAll();
    const QByteArray fragmentSource = fragmentFile.readAll();

    auto compile = [this](GLenum kind, const QByteArray &source,
                          const QString &label) -> GLuint {
        const GLuint shader = glCreateShader(kind);
        if (!shader) {
            reportError(QStringLiteral("OpenGL could not allocate the %1 shader.").arg(label));
            return 0;
        }
        const GLchar *sourcePointer = source.constData();
        const GLint sourceLength = source.size();
        glShaderSource(shader, 1, &sourcePointer, &sourceLength);
        glCompileShader(shader);
        GLint compiled = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (compiled != GL_TRUE) {
            GLint logLength = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
            QByteArray log(std::max(logLength, 1), '\0');
            GLsizei written = 0;
            glGetShaderInfoLog(shader, GLsizei(log.size()), &written, log.data());
            glDeleteShader(shader);
            reportError(QStringLiteral("The %1 GLSL 330 shader did not compile: %2")
                            .arg(label, QString::fromUtf8(log.constData(), written).trimmed()));
            return 0;
        }
        return shader;
    };

    const GLuint vertexShader = compile(GL_VERTEX_SHADER, vertexSource,
                                        QStringLiteral("vertex"));
    if (!vertexShader)
        return false;
    const GLuint fragmentShader = compile(GL_FRAGMENT_SHADER, fragmentSource,
                                           QStringLiteral("fragment"));
    if (!fragmentShader) {
        glDeleteShader(vertexShader);
        return false;
    }

    program_ = glCreateProgram();
    if (!program_) {
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        reportError(QStringLiteral("OpenGL could not allocate the scene shader program."));
        return false;
    }
    glAttachShader(program_, vertexShader);
    glAttachShader(program_, fragmentShader);
    glLinkProgram(program_);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint linked = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLint logLength = 0;
        glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &logLength);
        QByteArray log(std::max(logLength, 1), '\0');
        GLsizei written = 0;
        glGetProgramInfoLog(program_, GLsizei(log.size()), &written, log.data());
        glDeleteProgram(program_);
        program_ = 0;
        reportError(QStringLiteral("The GLSL 330 scene shaders could not link: %1")
                        .arg(QString::fromUtf8(log.constData(), written).trimmed()));
        return false;
    }

    modelLocation_ = glGetUniformLocation(program_, "uModel");
    viewLocation_ = glGetUniformLocation(program_, "uView");
    projectionLocation_ = glGetUniformLocation(program_, "uProjection");
    normalLocation_ = glGetUniformLocation(program_, "uNormalMatrix");
    lightDirectionLocation_ = glGetUniformLocation(program_, "uLightDirection");
    lightColorLocation_ = glGetUniformLocation(program_, "uLightColor");
    ambientLocation_ = glGetUniformLocation(program_, "uAmbient");
    baseColorLocation_ = glGetUniformLocation(program_, "uBaseColor");
    useTextureLocation_ = glGetUniformLocation(program_, "uUseTexture");
    emissiveLocation_ = glGetUniformLocation(program_, "uEmissive");
    alphaLocation_ = glGetUniformLocation(program_, "uAlpha");
    samplerLocation_ = glGetUniformLocation(program_, "uEarthTexture");

    if (modelLocation_ < 0 || viewLocation_ < 0 || projectionLocation_ < 0 ||
        normalLocation_ < 0 || baseColorLocation_ < 0 || useTextureLocation_ < 0) {
        reportError(QStringLiteral("The linked scene shader is missing required uniforms."));
        return false;
    }
    return true;
}

bool FlightSceneWidget::createEarthTexture()
{
    QFile resource(QStringLiteral(":/assets/earth.jpg"));
    if (!resource.open(QIODevice::ReadOnly)) {
        reportError(QStringLiteral("The bundled Earth texture :/assets/earth.jpg is missing. "
                                   "Check the Qt resource file and rebuild Flight Timer."));
        return false;
    }
    QImage image = QImage::fromData(resource.readAll());
    if (image.isNull()) {
        reportError(QStringLiteral("The bundled Earth texture could not be decoded. "
                                   "Restore public/earth.jpg and rebuild Flight Timer."));
        return false;
    }
    image = image.mirrored(false, true).convertToFormat(QImage::Format_RGBA8888);

    glGenTextures(1, &earthTexture_);
    if (!earthTexture_) {
        reportError(QStringLiteral("OpenGL could not allocate the Earth texture."));
        return false;
    }
    glBindTexture(GL_TEXTURE_2D, earthTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, image.width(), image.height(),
                 0, GL_RGBA, GL_UNSIGNED_BYTE, image.constBits());
    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);
    return true;
}

bool FlightSceneWidget::loadAirplane()
{
    airplaneLoaded_ = false;
    importedMeshCount_ = 0;
    QFile resource(QStringLiteral(":/assets/airplane.glb"));
    if (!resource.open(QIODevice::ReadOnly)) {
        reportError(QStringLiteral("The imported airplane model :/assets/airplane.glb is missing. "
                                   "Run scripts/create-airplane.py and rebuild Flight Timer."));
        return false;
    }

    QVector<FlightGraphics::ModelMesh> imported;
    QString error;
    if (!FlightGraphics::ModelLoader::loadGlb(resource.readAll(), imported, error)) {
        reportError(QStringLiteral("Could not import the bundled airplane GLB: %1").arg(error));
        return false;
    }

    QVector<GpuMesh> uploaded;
    uploaded.reserve(imported.size());
    for (const FlightGraphics::ModelMesh &source : imported) {
        QVector<Vertex> vertices;
        vertices.reserve(source.positions.size());
        for (int i = 0; i < source.positions.size(); ++i) {
            const QVector3D normal = i < source.normals.size()
                                         ? source.normals[i]
                                         : QVector3D(0.0f, 1.0f, 0.0f);
            vertices.append(makeVertex(source.positions[i], normal));
        }
        GpuMesh mesh;
        mesh.color = source.color;
        if (!createIndexedMesh(mesh, vertices, source.indices)) {
            if (mesh.vao)
                glDeleteVertexArrays(1, &mesh.vao);
            if (mesh.vertexBuffer)
                glDeleteBuffers(1, &mesh.vertexBuffer);
            if (mesh.indexBuffer)
                glDeleteBuffers(1, &mesh.indexBuffer);
            for (GpuMesh &created : uploaded) {
                glDeleteVertexArrays(1, &created.vao);
                glDeleteBuffers(1, &created.vertexBuffer);
                glDeleteBuffers(1, &created.indexBuffer);
            }
            reportError(QStringLiteral("OpenGL could not upload an imported airplane mesh."));
            return false;
        }
        uploaded.append(mesh);
    }

    airplaneMeshes_ = std::move(uploaded);
    importedMeshCount_ = airplaneMeshes_.size();
    return true;
}

bool FlightSceneWidget::createIndexedMesh(GpuMesh &mesh,
                                          const QVector<Vertex> &vertices,
                                          const QVector<quint32> &indices)
{
    if (vertices.isEmpty() || indices.isEmpty() ||
        indices.size() > std::numeric_limits<GLsizei>::max())
        return false;

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vertexBuffer);
    glGenBuffers(1, &mesh.indexBuffer);
    if (!mesh.vao || !mesh.vertexBuffer || !mesh.indexBuffer) {
        if (mesh.vao)
            glDeleteVertexArrays(1, &mesh.vao);
        if (mesh.vertexBuffer)
            glDeleteBuffers(1, &mesh.vertexBuffer);
        if (mesh.indexBuffer)
            glDeleteBuffers(1, &mesh.indexBuffer);
        mesh = {};
        return false;
    }

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(vertices.size() * qsizetype(sizeof(Vertex))),
                 vertices.constData(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.indexBuffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 GLsizeiptr(indices.size() * qsizetype(sizeof(quint32))),
                 indices.constData(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, GLsizei(sizeof(Vertex)),
                          reinterpret_cast<const void *>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, GLsizei(sizeof(Vertex)),
                          reinterpret_cast<const void *>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, GLsizei(sizeof(Vertex)),
                          reinterpret_cast<const void *>(offsetof(Vertex, uv)));
    glBindVertexArray(0);
    mesh.indexCount = GLsizei(indices.size());
    return true;
}

void FlightSceneWidget::updateArcGeometry()
{
    arcDirty_ = false;
    arcVertices_.clear();
    arcIndices_.clear();
    if (!routeSet_)
        return;

    constexpr int segments = 128;
    constexpr int sides = 7;
    constexpr float tubeRadius = 0.0045f;
    arcVertices_.reserve((segments + 1) * sides);
    arcIndices_.reserve(segments * sides * 6);
    for (int i = 0; i <= segments; ++i) {
        const double t = double(i) / double(segments);
        const QVector3D center = Flight::routePoint(route_, t);
        const QVector3D up = center.normalized();
        QVector3D tangent = Flight::routeTangent(route_, t);
        tangent -= up * QVector3D::dotProduct(tangent, up);
        if (tangent.lengthSquared() < 1.0e-12f)
            tangent = QVector3D::crossProduct(QVector3D(0.0f, 1.0f, 0.0f), up);
        tangent.normalize();
        QVector3D side = QVector3D::crossProduct(tangent, up).normalized();
        if (side.lengthSquared() < 1.0e-12f)
            side = QVector3D(1.0f, 0.0f, 0.0f);

        for (int j = 0; j < sides; ++j) {
            const float angle = 2.0f * Pi * float(j) / float(sides);
            const QVector3D normal = (up * std::cos(angle) + side * std::sin(angle)).normalized();
            arcVertices_.append(makeVertex(center + normal * tubeRadius, normal,
                                           float(i) / float(segments),
                                           float(j) / float(sides)));
        }
    }
    for (int i = 0; i < segments; ++i) {
        for (int j = 0; j < sides; ++j) {
            const quint32 a = quint32(i * sides + j);
            const quint32 b = quint32(i * sides + (j + 1) % sides);
            const quint32 c = quint32((i + 1) * sides + (j + 1) % sides);
            const quint32 d = quint32((i + 1) * sides + j);
            arcIndices_ << a << b << c << a << c << d;
        }
    }

    if (!glFunctionsReady_ || arcVertices_.isEmpty())
        return;
    if (!arcMesh_.vao) {
        if (!createIndexedMesh(arcMesh_, arcVertices_, arcIndices_))
            reportError(QStringLiteral("OpenGL could not allocate the route arc buffers."));
        return;
    }

    glBindVertexArray(arcMesh_.vao);
    glBindBuffer(GL_ARRAY_BUFFER, arcMesh_.vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(arcVertices_.size() * qsizetype(sizeof(Vertex))),
                 arcVertices_.constData(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, arcMesh_.indexBuffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 GLsizeiptr(arcIndices_.size() * qsizetype(sizeof(quint32))),
                 arcIndices_.constData(), GL_DYNAMIC_DRAW);
    glBindVertexArray(0);
    arcMesh_.indexCount = GLsizei(arcIndices_.size());
}

void FlightSceneWidget::drawMesh(const GpuMesh &mesh, const QMatrix4x4 &model,
                                 const QVector3D &color, bool textured,
                                 float emissive, float alpha)
{
    if (!mesh.vao || mesh.indexCount <= 0)
        return;
    const QMatrix3x3 normal = model.normalMatrix();
    glUniformMatrix4fv(modelLocation_, 1, GL_FALSE, model.constData());
    glUniformMatrix3fv(normalLocation_, 1, GL_FALSE, normal.constData());
    glUniform3f(baseColorLocation_, color.x(), color.y(), color.z());
    glUniform1i(useTextureLocation_, textured ? GL_TRUE : GL_FALSE);
    glUniform1f(emissiveLocation_, emissive);
    glUniform1f(alphaLocation_, alpha);
    glBindVertexArray(mesh.vao);
    glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void FlightSceneWidget::cleanupGL()
{
    animationTimer_.stop();
    frameClock_.invalidate();
    if (!glResourcesCreated_) {
        renderReady_ = false;
        return;
    }

    QOpenGLContext *glContext = context();
    if (glContext && glContext->isValid() && glFunctionsReady_) {
        makeCurrent();
        releaseGpuResources();
        doneCurrent();
    } else {
        program_ = 0;
        earthTexture_ = 0;
        sphereMesh_ = {};
        arcMesh_ = {};
        airplaneMeshes_.clear();
        airplaneLoaded_ = false;
    }
    if (glContext)
        disconnect(glContext, &QOpenGLContext::aboutToBeDestroyed,
                   this, &FlightSceneWidget::cleanupGL);
    glResourcesCreated_ = false;
    glFunctionsReady_ = false;
    renderReady_ = false;
    airplaneLoaded_ = false;
    importedMeshCount_ = 0;
    contextDetails_.clear();
    refreshDiagnostics();
}

void FlightSceneWidget::releaseGpuResources()
{
    auto deleteMesh = [this](GpuMesh &mesh) {
        if (mesh.vao)
            glDeleteVertexArrays(1, &mesh.vao);
        if (mesh.vertexBuffer)
            glDeleteBuffers(1, &mesh.vertexBuffer);
        if (mesh.indexBuffer)
            glDeleteBuffers(1, &mesh.indexBuffer);
        mesh = {};
    };

    deleteMesh(sphereMesh_);
    deleteMesh(arcMesh_);
    for (GpuMesh &mesh : airplaneMeshes_)
        deleteMesh(mesh);
    airplaneMeshes_.clear();
    if (earthTexture_)
        glDeleteTextures(1, &earthTexture_);
    if (program_)
        glDeleteProgram(program_);
    earthTexture_ = 0;
    program_ = 0;
    modelLocation_ = viewLocation_ = projectionLocation_ = normalLocation_ = -1;
    lightDirectionLocation_ = lightColorLocation_ = ambientLocation_ = -1;
    baseColorLocation_ = useTextureLocation_ = emissiveLocation_ = alphaLocation_ = -1;
    samplerLocation_ = -1;
}

void FlightSceneWidget::reportError(const QString &message)
{
    if (sceneError_ == message)
        return;
    sceneError_ = message;
    emit sceneError(message);
    refreshDiagnostics();
    update();
}

void FlightSceneWidget::refreshDiagnostics()
{
    QString current = contextDetails_.isEmpty()
                          ? QStringLiteral("Waiting for a desktop OpenGL 3.3 Core context")
                          : contextDetails_;
    if (renderReady_ && airplaneLoaded_ && importedMeshCount_ > 0) {
        current += QStringLiteral("; Earth texture loaded; Assimp airplane GLB loaded (%1 meshes)")
                       .arg(importedMeshCount_);
    } else if (renderReady_) {
        current += QStringLiteral("; Earth texture loaded; incomplete scene: airplane model unavailable");
    } else if (glFunctionsReady_) {
        current += QStringLiteral("; scene resources are not ready");
    }
    if (!sceneError_.isEmpty())
        current += QStringLiteral("; scene error: ") + sceneError_;
    if (diagnostics_ == current)
        return;
    diagnostics_ = current;
    if (!destroying_)
        emit diagnosticsChanged(diagnostics_);
}

void FlightSceneWidget::syncAnimationTimer()
{
    const bool canAnimate = rotate_ && renderReady_ && isVisible() &&
                            (!window() || !window()->isMinimized());
    if (canAnimate) {
        if (!animationTimer_.isActive()) {
            frameClock_.start();
            animationTimer_.start();
        }
    } else {
        animationTimer_.stop();
        frameClock_.invalidate();
    }
}

QMatrix4x4 FlightSceneWidget::parentTransform() const
{
    QMatrix4x4 transform;
    const float originLongitude = routeSet_
                                      ? float(route_.origin.lon * double(Pi) / 180.0)
                                      : 0.0f;
    transform.rotate(8.0f, 1.0f, 0.0f, 0.0f);
    transform.rotate(-90.0f - originLongitude * 180.0f / Pi +
                          spinAngle_ * 180.0f / Pi,
                      0.0f, 1.0f, 0.0f);
    transform.rotate(1.5f, 0.0f, 0.0f, 1.0f);
    return transform;
}

QMatrix4x4 FlightSceneWidget::viewMatrix() const
{
    const float cosPitch = std::cos(orbitPitch_);
    const QVector3D camera(cameraDistance_ * cosPitch * std::sin(orbitYaw_),
                           cameraDistance_ * std::sin(orbitPitch_),
                           cameraDistance_ * cosPitch * std::cos(orbitYaw_));
    QMatrix4x4 view;
    view.lookAt(camera, QVector3D(0.0f, 0.0f, 0.0f), QVector3D(0.0f, 1.0f, 0.0f));
    return view;
}

void FlightSceneWidget::drawUnavailableBackground()
{
    QPainter painter(this);
    painter.fillRect(rect(), QColor(QStringLiteral("#07111b")));
    // The host window presents one actionable error; keep this background clear.
}
