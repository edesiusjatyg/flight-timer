#pragma once

#include "ModelLoader.h"
#include "../core/Types.h"

#include <QElapsedTimer>
#include <QEvent>
#include <QMatrix4x4>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLWidget>
#include <QPointer>
#include <QPointF>
#include <QTimer>

#include <QVector>

class QHideEvent;
class QMouseEvent;
class QShowEvent;
class QWheelEvent;

class FlightSceneWidget final : public QOpenGLWidget,
                                protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    explicit FlightSceneWidget(QWidget *parent = nullptr);
    ~FlightSceneWidget() override;

    void setFlight(const Flight::Route &route, double progress,
                   bool night, bool rotate);
    void resetCamera();
    QString diagnostics() const;

signals:
    void sceneError(const QString &message);
    void diagnosticsChanged(const QString &diagnostics);

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    struct Vertex {
        float position[3];
        float normal[3];
        float uv[2];
    };

    struct GpuMesh {
        GLuint vao = 0;
        GLuint vertexBuffer = 0;
        GLuint indexBuffer = 0;
        GLsizei indexCount = 0;
        QVector3D color = QVector3D(0.86f, 0.89f, 0.93f);
    };

    bool createProgram();
    bool createEarthTexture();
    bool loadAirplane();
    static Vertex makeVertex(const QVector3D &position, const QVector3D &normal,
                             float u = 0.0f, float v = 0.0f);
    bool createIndexedMesh(GpuMesh &mesh, const QVector<Vertex> &vertices,
                           const QVector<quint32> &indices);
    void updateArcGeometry();
    void drawMesh(const GpuMesh &mesh, const QMatrix4x4 &model,
                  const QVector3D &color, bool textured = false,
                  float emissive = 0.0f, float alpha = 1.0f);
    void cleanupGL();
    void releaseGpuResources();
    void reportError(const QString &message);
    void refreshDiagnostics();
    void syncAnimationTimer();
    QMatrix4x4 parentTransform() const;
    QMatrix4x4 viewMatrix() const;
    void drawUnavailableBackground();

    GLuint program_ = 0;
    GLuint earthTexture_ = 0;
    GLint modelLocation_ = -1;
    GLint viewLocation_ = -1;
    GLint projectionLocation_ = -1;
    GLint normalLocation_ = -1;
    GLint lightDirectionLocation_ = -1;
    GLint lightColorLocation_ = -1;
    GLint ambientLocation_ = -1;
    GLint baseColorLocation_ = -1;
    GLint useTextureLocation_ = -1;
    GLint emissiveLocation_ = -1;
    GLint alphaLocation_ = -1;
    GLint samplerLocation_ = -1;

    GpuMesh sphereMesh_;
    GpuMesh arcMesh_;
    QVector<GpuMesh> airplaneMeshes_;
    QVector<Vertex> arcVertices_;
    QVector<quint32> arcIndices_;
    int importedMeshCount_ = 0;

    QMatrix4x4 projection_;
    QTimer animationTimer_;
    QElapsedTimer frameClock_;
    QString diagnostics_;
    QString sceneError_;
    QString contextDetails_;
    Flight::Route route_;
    double progress_ = 0.0;
    float spinAngle_ = 0.0f;
    float orbitYaw_ = 0.0f;
    float orbitPitch_ = 0.0f;
    float cameraDistance_ = 3.35f;
    QPointF lastDragPosition_;
    QPointer<QWidget> observedWindow_;
    bool routeSet_ = false;
    bool night_ = true;
    bool rotate_ = false;
    bool arcDirty_ = false;
    bool glFunctionsReady_ = false;
    bool glResourcesCreated_ = false;
    bool renderReady_ = false;
    bool airplaneLoaded_ = false;
    bool dragging_ = false;
    bool destroying_ = false;
};
