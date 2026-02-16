#include "MeshImporter.h"
#include "common/Logger.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <algorithm>
#include <filesystem>

namespace m2c {

Result<std::shared_ptr<MeshData>> MeshImporter::import(const std::string& filePath) {
    namespace fs = std::filesystem;

    if (!fs::exists(filePath)) {
        return Result<std::shared_ptr<MeshData>>::failure(
            {Error::Code::FileNotFound, "File not found: " + filePath, ""});
    }

    M2C_LOG_INFO("Importing mesh: {}", filePath);

    Assimp::Importer importer;
    const unsigned int flags =
        aiProcess_Triangulate |
        aiProcess_JoinIdenticalVertices |
        aiProcess_GenSmoothNormals |
        aiProcess_FixInfacingNormals |
        aiProcess_RemoveComponent |
        aiProcess_SortByPType;

    // Remove non-mesh data to save memory
    importer.SetPropertyInteger(AI_CONFIG_PP_RVC_FLAGS,
        aiComponent_TEXCOORDS | aiComponent_COLORS |
        aiComponent_TANGENTS_AND_BITANGENTS | aiComponent_ANIMATIONS |
        aiComponent_LIGHTS | aiComponent_CAMERAS);

    const aiScene* scene = importer.ReadFile(filePath, flags);

    if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE)) {
        std::string err = importer.GetErrorString();
        M2C_LOG_ERROR("Assimp import failed: {}", err);
        return Result<std::shared_ptr<MeshData>>::failure(
            {Error::Code::ImportFailed, "Failed to import: " + err, ""});
    }

    auto mesh = std::make_shared<MeshData>();
    mesh->sourcePath = filePath;
    mesh->sourceFormat = fs::path(filePath).extension().string();

    // Count total vertices and faces across all meshes
    size_t totalVerts = 0;
    size_t totalFaces = 0;
    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        totalVerts += scene->mMeshes[i]->mNumVertices;
        totalFaces += scene->mMeshes[i]->mNumFaces;
    }

    mesh->vertices.reserve(totalVerts);
    mesh->faces.reserve(totalFaces);
    mesh->normals.reserve(totalVerts);

    // Merge all sub-meshes into a single mesh
    Index vertexOffset = 0;
    for (unsigned int mi = 0; mi < scene->mNumMeshes; ++mi) {
        const aiMesh* aiM = scene->mMeshes[mi];

        // Only process triangle meshes
        if (!(aiM->mPrimitiveTypes & aiPrimitiveType_TRIANGLE)) {
            continue;
        }

        // Vertices
        for (unsigned int vi = 0; vi < aiM->mNumVertices; ++vi) {
            const auto& v = aiM->mVertices[vi];
            mesh->vertices.push_back(Vec3f(v.x, v.y, v.z));

            if (aiM->HasNormals()) {
                const auto& n = aiM->mNormals[vi];
                mesh->normals.push_back(Vec3f(n.x, n.y, n.z));
            }
        }

        // Faces
        for (unsigned int fi = 0; fi < aiM->mNumFaces; ++fi) {
            const aiFace& face = aiM->mFaces[fi];
            if (face.mNumIndices != 3) continue;  // skip non-triangles

            Triangle tri;
            tri.v[0] = face.mIndices[0] + vertexOffset;
            tri.v[1] = face.mIndices[1] + vertexOffset;
            tri.v[2] = face.mIndices[2] + vertexOffset;
            mesh->faces.push_back(tri);
        }

        vertexOffset += aiM->mNumVertices;
    }

    if (mesh->faces.empty()) {
        return Result<std::shared_ptr<MeshData>>::failure(
            {Error::Code::InvalidMesh, "No triangle faces found in file", ""});
    }

    // Ensure normals exist (Assimp should have generated them)
    if (mesh->normals.size() != mesh->vertices.size()) {
        mesh->normals.clear();  // Will be computed by MeshAnalyzer
    }

    M2C_LOG_INFO("Imported: {} vertices, {} faces", mesh->vertexCount(), mesh->faceCount());
    return Result<std::shared_ptr<MeshData>>::success(mesh);
}

bool MeshImporter::isSupported(const std::string& extension) {
    auto exts = supportedExtensions();
    std::string lower = extension;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    if (!lower.empty() && lower[0] != '.') lower = "." + lower;
    return std::find(exts.begin(), exts.end(), lower) != exts.end();
}

std::vector<std::string> MeshImporter::supportedExtensions() {
    return {
        ".stl", ".obj", ".ply", ".fbx",
        ".gltf", ".glb", ".3mf", ".amf",
        ".wrl", ".x3d", ".off", ".3ds",
        ".dae", ".blend"
    };
}

} // namespace m2c
