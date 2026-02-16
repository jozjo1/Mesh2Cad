#include <gtest/gtest.h>
#include "core/mesh/MeshData.h"

using namespace m2c;

class MeshDataTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create a simple cube mesh
        mesh.vertices = {
            // Front face
            {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0},
            // Back face
            {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}
        };

        // 12 triangles for 6 faces of cube
        mesh.faces = {
            // Front (z=0)
            {{0, 1, 2}}, {{0, 2, 3}},
            // Back (z=1)
            {{4, 6, 5}}, {{4, 7, 6}},
            // Left (x=0)
            {{0, 3, 7}}, {{0, 7, 4}},
            // Right (x=1)
            {{1, 5, 6}}, {{1, 6, 2}},
            // Bottom (y=0)
            {{0, 4, 5}}, {{0, 5, 1}},
            // Top (y=1)
            {{3, 2, 6}}, {{3, 6, 7}}
        };
    }

    MeshData mesh;
};

TEST_F(MeshDataTest, VertexAndFaceCount) {
    EXPECT_EQ(mesh.vertexCount(), 8u);
    EXPECT_EQ(mesh.faceCount(), 12u);
}

TEST_F(MeshDataTest, FaceNormal) {
    Vec3f n = mesh.faceNormal(0);  // Front face triangle (0,1,2) winding gives +Z
    // Cross product of edges (1,0,0)×(0,1,0) = (0,0,1)
    EXPECT_NEAR(n.z(), 1.0f, 0.01f);
}

TEST_F(MeshDataTest, FaceArea) {
    float area = mesh.faceArea(0);
    EXPECT_NEAR(area, 0.5f, 0.01f);  // Half of unit square
}

TEST_F(MeshDataTest, ComputeVolume) {
    float volume = mesh.computeVolume();
    EXPECT_NEAR(volume, 1.0f, 0.01f);  // Unit cube
}

TEST_F(MeshDataTest, ComputeArea) {
    float area = mesh.computeArea();
    EXPECT_NEAR(area, 6.0f, 0.01f);  // 6 unit square faces
}

TEST_F(MeshDataTest, BoundingBox) {
    Vec3f minPt, maxPt;
    mesh.computeBoundingBox(minPt, maxPt);
    EXPECT_NEAR(minPt.x(), 0.0f, 0.001f);
    EXPECT_NEAR(minPt.y(), 0.0f, 0.001f);
    EXPECT_NEAR(minPt.z(), 0.0f, 0.001f);
    EXPECT_NEAR(maxPt.x(), 1.0f, 0.001f);
    EXPECT_NEAR(maxPt.y(), 1.0f, 0.001f);
    EXPECT_NEAR(maxPt.z(), 1.0f, 0.001f);
}

TEST_F(MeshDataTest, BuildAdjacency) {
    mesh.buildAdjacency();
    EXPECT_TRUE(mesh.adjacencyBuilt);
    EXPECT_EQ(mesh.vertexFaces.size(), 8u);
    EXPECT_EQ(mesh.faceNeighbors.size(), 12u);

    // Each vertex of a cube touches 3 faces (in our triangulation, each vertex touches at least 3)
    for (const auto& vf : mesh.vertexFaces) {
        EXPECT_GE(vf.size(), 3u);
    }
}

TEST_F(MeshDataTest, DihedralAngle) {
    mesh.buildAdjacency();
    // Two adjacent triangles on the same cube face should have 0 dihedral angle
    float angle = mesh.dihedralAngle(0, 1);  // Both on front face
    EXPECT_NEAR(angle, 0.0f, 0.01f);
}

TEST_F(MeshDataTest, Clear) {
    mesh.buildAdjacency();
    mesh.clear();
    EXPECT_EQ(mesh.vertexCount(), 0u);
    EXPECT_EQ(mesh.faceCount(), 0u);
    EXPECT_FALSE(mesh.adjacencyBuilt);
}
