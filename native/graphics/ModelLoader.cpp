#include "ModelLoader.h"

#include <QMatrix3x3>
#include <QMatrix4x4>

#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <algorithm>
#include <limits>
#include <utility>

namespace FlightGraphics {
namespace {

QMatrix4x4 toQtMatrix(const aiMatrix4x4 &m)
{
    return QMatrix4x4(m.a1, m.a2, m.a3, m.a4,
                      m.b1, m.b2, m.b3, m.b4,
                      m.c1, m.c2, m.c3, m.c4,
                      m.d1, m.d2, m.d3, m.d4);
}

QVector3D toQtVector(const aiVector3D &v)
{
    return QVector3D(v.x, v.y, v.z);
}

QVector3D materialColor(const aiScene *scene, unsigned int materialIndex)
{
    aiColor4D color(0.86f, 0.89f, 0.93f, 1.0f);
    if (materialIndex < scene->mNumMaterials) {
        const aiMaterial *material = scene->mMaterials[materialIndex];
        if (aiGetMaterialColor(material, AI_MATKEY_BASE_COLOR, &color) != AI_SUCCESS) {
            aiGetMaterialColor(material, AI_MATKEY_COLOR_DIFFUSE, &color);
        }
    }
    return QVector3D(color.r, color.g, color.b);
}

void appendNode(const aiScene *scene, const aiNode *node,
                const QMatrix4x4 &parentTransform,
                QVector<ModelMesh> &output)
{
    const QMatrix4x4 transform = parentTransform * toQtMatrix(node->mTransformation);
    const QMatrix3x3 normalTransform = transform.normalMatrix();

    for (unsigned int nodeMesh = 0; nodeMesh < node->mNumMeshes; ++nodeMesh) {
        const unsigned int meshIndex = node->mMeshes[nodeMesh];
        if (meshIndex >= scene->mNumMeshes)
            continue;

        const aiMesh *source = scene->mMeshes[meshIndex];
        if (!source || !source->HasPositions() || !source->HasNormals())
            continue;

        ModelMesh mesh;
        mesh.color = materialColor(scene, source->mMaterialIndex);
        mesh.positions.reserve(int(source->mNumVertices));
        mesh.normals.reserve(int(source->mNumVertices));
        for (unsigned int i = 0; i < source->mNumVertices; ++i) {
            mesh.positions.append(transform.map(toQtVector(source->mVertices[i])));
            const QVector3D sourceNormal = toQtVector(source->mNormals[i]);
            QVector3D normal(normalTransform(0, 0) * sourceNormal.x() +
                                 normalTransform(0, 1) * sourceNormal.y() +
                                 normalTransform(0, 2) * sourceNormal.z(),
                             normalTransform(1, 0) * sourceNormal.x() +
                                 normalTransform(1, 1) * sourceNormal.y() +
                                 normalTransform(1, 2) * sourceNormal.z(),
                             normalTransform(2, 0) * sourceNormal.x() +
                                 normalTransform(2, 1) * sourceNormal.y() +
                                 normalTransform(2, 2) * sourceNormal.z());
            if (normal.lengthSquared() > 1.0e-12f)
                normal.normalize();
            else
                normal = QVector3D(0.0f, 1.0f, 0.0f);
            mesh.normals.append(normal);
        }

        for (unsigned int faceIndex = 0; faceIndex < source->mNumFaces; ++faceIndex) {
            const aiFace &face = source->mFaces[faceIndex];
            if (face.mNumIndices != 3)
                continue;
            for (unsigned int corner = 0; corner < 3; ++corner) {
                if (face.mIndices[corner] < source->mNumVertices)
                    mesh.indices.append(face.mIndices[corner]);
            }
        }
        if (!mesh.positions.isEmpty() && !mesh.indices.isEmpty())
            output.append(std::move(mesh));
    }

    for (unsigned int child = 0; child < node->mNumChildren; ++child)
        appendNode(scene, node->mChildren[child], transform, output);
}

} // namespace

bool ModelLoader::loadGlb(const QByteArray &bytes, QVector<ModelMesh> &meshes,
                          QString &error)
{
    meshes.clear();
    if (bytes.isEmpty()) {
        error = QStringLiteral("The bundled airplane GLB resource is empty.");
        return false;
    }

    Assimp::Importer importer;
    constexpr unsigned int flags = aiProcess_Triangulate |
                                   aiProcess_SortByPType |
                                   aiProcess_GenSmoothNormals |
                                   aiProcess_ValidateDataStructure;
    const aiScene *scene = importer.ReadFileFromMemory(
        bytes.constData(), size_t(bytes.size()), flags, "glb");
    if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE)) {
        error = QStringLiteral("Assimp could not import the bundled airplane GLB: %1")
                    .arg(QString::fromUtf8(importer.GetErrorString()));
        return false;
    }

    appendNode(scene, scene->mRootNode, QMatrix4x4(), meshes);
    if (meshes.isEmpty()) {
        error = QStringLiteral("The airplane GLB imported without any triangle meshes.");
        return false;
    }

    QVector3D minimum(std::numeric_limits<float>::max(),
                      std::numeric_limits<float>::max(),
                      std::numeric_limits<float>::max());
    QVector3D maximum(std::numeric_limits<float>::lowest(),
                      std::numeric_limits<float>::lowest(),
                      std::numeric_limits<float>::lowest());
    for (const ModelMesh &mesh : meshes) {
        for (const QVector3D &position : mesh.positions) {
            minimum.setX(std::min(minimum.x(), position.x()));
            minimum.setY(std::min(minimum.y(), position.y()));
            minimum.setZ(std::min(minimum.z(), position.z()));
            maximum.setX(std::max(maximum.x(), position.x()));
            maximum.setY(std::max(maximum.y(), position.y()));
            maximum.setZ(std::max(maximum.z(), position.z()));
        }
    }
    const QVector3D extent = maximum - minimum;
    const float longestSide = std::max({extent.x(), extent.y(), extent.z()});
    if (!(longestSide > 1.0e-5f)) {
        meshes.clear();
        error = QStringLiteral("The airplane GLB has degenerate bounds and cannot be scaled.");
        return false;
    }

    // Keep the asset's nose direction (-Z) and normalize its longest dimension.
    // The scene scales this normalized model to a small, readable globe-relative size.
    const QVector3D center = (minimum + maximum) * 0.5f;
    const float scale = 3.2f / longestSide;
    for (ModelMesh &mesh : meshes) {
        for (QVector3D &position : mesh.positions)
            position = (position - center) * scale;
    }

    error.clear();
    return true;
}

} // namespace FlightGraphics
