#include <gtest/gtest.h>
#include "core/mesh/MeshImporter.h"

using namespace m2c;

TEST(MeshImporterTest, SupportedExtensions) {
    EXPECT_TRUE(MeshImporter::isSupported(".stl"));
    EXPECT_TRUE(MeshImporter::isSupported(".obj"));
    EXPECT_TRUE(MeshImporter::isSupported(".ply"));
    EXPECT_TRUE(MeshImporter::isSupported(".fbx"));
    EXPECT_TRUE(MeshImporter::isSupported(".gltf"));
    EXPECT_TRUE(MeshImporter::isSupported(".glb"));
    EXPECT_TRUE(MeshImporter::isSupported(".3mf"));
    EXPECT_TRUE(MeshImporter::isSupported(".amf"));
    EXPECT_TRUE(MeshImporter::isSupported(".wrl"));
    EXPECT_TRUE(MeshImporter::isSupported(".x3d"));
    EXPECT_TRUE(MeshImporter::isSupported(".off"));
}

TEST(MeshImporterTest, UnsupportedExtension) {
    EXPECT_FALSE(MeshImporter::isSupported(".xyz"));
    EXPECT_FALSE(MeshImporter::isSupported(".doc"));
}

TEST(MeshImporterTest, CaseInsensitive) {
    EXPECT_TRUE(MeshImporter::isSupported(".STL"));
    EXPECT_TRUE(MeshImporter::isSupported(".Obj"));
    EXPECT_TRUE(MeshImporter::isSupported("stl"));
}

TEST(MeshImporterTest, FileNotFound) {
    MeshImporter importer;
    auto result = importer.import("nonexistent_file.stl");
    EXPECT_TRUE(result.isError());
    EXPECT_EQ(result.error().code, Error::Code::FileNotFound);
}
