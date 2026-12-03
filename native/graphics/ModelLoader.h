#pragma once

#include <QByteArray>
#include <QColor>
#include <QString>
#include <QVector>
#include <QVector3D>

namespace FlightGraphics {

struct ModelMesh {
    QVector<QVector3D> positions;
    QVector<QVector3D> normals;
    QVector<quint32> indices;
    QVector3D color = QVector3D(0.85f, 0.88f, 0.91f);
};

class ModelLoader final {
public:
    // Imports a self-contained binary glTF (GLB) buffer through Assimp.
    // Node transforms are baked into the returned mesh data.
    static bool loadGlb(const QByteArray &bytes, QVector<ModelMesh> &meshes,
                        QString &error);
};

} // namespace FlightGraphics
