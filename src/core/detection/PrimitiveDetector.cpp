#include "PrimitiveDetector.h"
#include "common/Logger.h"
#include <random>
#include <cmath>
#include <algorithm>
#include <unordered_set>
#include <Eigen/Dense>

#ifdef M2C_HAS_OPENMP
#include <omp.h>
#endif

namespace m2c {

// Adaptive RANSAC: compute required iterations for a given confidence level.
// N = log(1 - p) / log(1 - w^s) where p=confidence, w=inlierRatio, s=sampleSize
static int adaptiveRansacLimit(float inlierRatio, int sampleSize, double confidence = 0.99) {
    double w = std::max(0.01, static_cast<double>(inlierRatio));
    double denom = std::log(1.0 - std::pow(w, sampleSize));
    if (std::abs(denom) < 1e-15) return 1;  // Perfect fit
    double n = std::log(1.0 - confidence) / denom;
    return std::max(1, static_cast<int>(std::ceil(n)));
}

Result<std::vector<ShapeCandidate>> PrimitiveDetector::detect(
    const MeshData& mesh,
    const SegmentationResult& segmentation,
    const DetectionConfig& config,
    ProgressReporter* progress)
{
    int totalRegions = segmentation.regionCount();
    std::vector<ShapeCandidate> results(totalRegions);

    // Parallelize region processing — each region is independent
#ifdef M2C_HAS_OPENMP
    #pragma omp parallel for schedule(dynamic)
#endif
    for (int ri = 0; ri < totalRegions; ++ri) {
        const auto& region = segmentation.regions[ri];

        // Extract unique points and normals from region (deduplicated)
        std::unordered_set<Index> vertexSet;
        for (Index fi : region.faceIndices) {
            const auto& f = mesh.faces[fi];
            for (int j = 0; j < 3; ++j) {
                vertexSet.insert(f.v[j]);
            }
        }

        std::vector<Vec3d> points;
        std::vector<Vec3d> normals;
        points.reserve(vertexSet.size());
        normals.reserve(vertexSet.size());
        for (Index vi : vertexSet) {
            points.push_back(mesh.vertices[vi].cast<double>());
            if (mesh.hasNormals()) {
                normals.push_back(mesh.normals[vi].cast<double>());
            }
        }

        if (points.size() < 3) {
            ShapeCandidate candidate;
            candidate.regionId = ri;
            candidate.type = SurfaceType::Freeform;
            results[ri] = candidate;
            continue;
        }

        // Try each primitive type and select the best
        std::vector<ShapeCandidate> candidates;

        if (config.detectPlanes) {
            auto c = detectPlane(points, normals, config.ransacDistanceThreshold, config.ransacMaxIterations);
            if (c.inlierRatio >= config.minInlierRatio) {
                c.regionId = ri;
                candidates.push_back(c);
            }
        }

        if (config.detectSpheres && points.size() >= 4) {
            auto c = detectSphere(points, normals, config.ransacDistanceThreshold, config.ransacMaxIterations);
            if (c.inlierRatio >= config.minInlierRatio) {
                c.regionId = ri;
                candidates.push_back(c);
            }
        }

        if (config.detectCylinders && points.size() >= 6) {
            auto c = detectCylinder(points, normals, config.ransacDistanceThreshold, config.ransacMaxIterations);
            if (c.inlierRatio >= config.minInlierRatio) {
                c.regionId = ri;
                candidates.push_back(c);
            }
        }

        if (config.detectCones && points.size() >= 6) {
            auto c = detectCone(points, normals, config.ransacDistanceThreshold, config.ransacMaxIterations);
            if (c.inlierRatio >= config.minInlierRatio) {
                c.regionId = ri;
                candidates.push_back(c);
            }
        }

        if (candidates.empty()) {
            ShapeCandidate candidate;
            candidate.regionId = ri;
            candidate.type = SurfaceType::Freeform;
            results[ri] = candidate;
            M2C_LOG_DEBUG("Region {}: Freeform (no primitive matched)", ri);
        } else {
            auto best = selectBestCandidate(candidates, static_cast<int>(points.size()));
            best.regionId = ri;
            results[ri] = best;
            M2C_LOG_INFO("Region {}: {} (inlier={:.1f}%, RMS={:.4f})",
                ri, surfaceTypeName(best.type), best.inlierRatio * 100.0f, best.rmsError);
        }
    }

    // Report progress after parallel loop (can't do per-iteration in parallel safely)
    if (progress) progress->report(1.0f, "Detection complete");
    return Result<std::vector<ShapeCandidate>>::success(results);
}

ShapeCandidate PrimitiveDetector::detectPlane(
    const std::vector<Vec3d>& points, const std::vector<Vec3d>& normals,
    float threshold, int maxIter)
{
    ShapeCandidate best;
    best.type = SurfaceType::Plane;
    best.inlierRatio = 0.0f;

    std::mt19937 rng(42);
    std::uniform_int_distribution<size_t> dist(0, points.size() - 1);
    const double threshD = static_cast<double>(threshold);

    for (int iter = 0; iter < maxIter; ++iter) {
        // Pick 3 random points
        size_t i0 = dist(rng), i1 = dist(rng), i2 = dist(rng);
        if (i0 == i1 || i1 == i2 || i0 == i2) continue;

        Vec3d v1 = points[i1] - points[i0];
        Vec3d v2 = points[i2] - points[i0];
        Vec3d normal = v1.cross(v2);
        double len = normal.norm();
        if (len < 1e-12) continue;
        normal /= len;

        // Count inliers
        int inliers = 0;
        for (const auto& p : points) {
            double d = std::abs(normal.dot(p - points[i0]));
            if (d < threshD) ++inliers;
        }

        float ratio = static_cast<float>(inliers) / points.size();
        if (ratio > best.inlierRatio) {
            best.inlierRatio = ratio;
            best.params = PlaneParams{points[i0], normal};

            // Adaptive RANSAC: check if we have enough iterations
            int required = adaptiveRansacLimit(best.inlierRatio, 3);
            if (iter >= required) break;
        }

        // Early termination if very good fit
        if (best.inlierRatio > 0.99f) break;
    }

    // Refine: least-squares fit using all inliers
    if (best.inlierRatio > 0.0f) {
        const auto& planeParams = std::get<PlaneParams>(best.params);
        std::vector<Vec3d> inlierPts;
        for (const auto& p : points) {
            double d = std::abs(planeParams.normal.dot(p - planeParams.point));
            if (d < threshD) inlierPts.push_back(p);
        }

        if (inlierPts.size() >= 3) {
            // Compute centroid
            Vec3d centroid = Vec3d::Zero();
            for (const auto& p : inlierPts) centroid += p;
            centroid /= static_cast<double>(inlierPts.size());

            // PCA to find best-fit normal
            Eigen::MatrixXd centered(inlierPts.size(), 3);
            for (size_t i = 0; i < inlierPts.size(); ++i) {
                centered.row(i) = (inlierPts[i] - centroid).transpose();
            }
            Eigen::JacobiSVD<Eigen::MatrixXd> svd(centered, Eigen::ComputeThinV);
            Vec3d refinedNormal = svd.matrixV().col(2);

            best.params = PlaneParams{centroid, refinedNormal};
            best.rmsError = computeRMS(points, best);
        }
    }

    return best;
}

ShapeCandidate PrimitiveDetector::detectSphere(
    const std::vector<Vec3d>& points, const std::vector<Vec3d>& normals,
    float threshold, int maxIter)
{
    ShapeCandidate best;
    best.type = SurfaceType::Sphere;
    best.inlierRatio = 0.0f;

    std::mt19937 rng(43);
    std::uniform_int_distribution<size_t> dist(0, points.size() - 1);
    const double threshD = static_cast<double>(threshold);

    for (int iter = 0; iter < maxIter; ++iter) {
        // Pick 4 random points
        size_t idx[4];
        for (int i = 0; i < 4; ++i) idx[i] = dist(rng);
        if (idx[0] == idx[1] || idx[0] == idx[2] || idx[0] == idx[3] ||
            idx[1] == idx[2] || idx[1] == idx[3] || idx[2] == idx[3]) continue;

        // Solve for sphere center: |p - c|^2 = r^2
        // Linearize: 2*(p1-p0)^T * c = |p1|^2 - |p0|^2
        Eigen::Matrix3d A;
        Eigen::Vector3d b;
        for (int i = 0; i < 3; ++i) {
            Vec3d diff = points[idx[i + 1]] - points[idx[0]];
            A.row(i) = 2.0 * diff.transpose();
            b(i) = points[idx[i + 1]].squaredNorm() - points[idx[0]].squaredNorm();
        }

        if (std::abs(A.determinant()) < 1e-12) continue;
        Vec3d center = A.colPivHouseholderQr().solve(b);
        double radius = (points[idx[0]] - center).norm();

        if (radius < 1e-6 || radius > 1e6) continue;

        // Count inliers
        int inliers = 0;
        for (const auto& p : points) {
            double d = std::abs((p - center).norm() - radius);
            if (d < threshD) ++inliers;
        }

        float ratio = static_cast<float>(inliers) / points.size();
        if (ratio > best.inlierRatio) {
            best.inlierRatio = ratio;
            best.params = SphereParams{center, radius};

            int required = adaptiveRansacLimit(best.inlierRatio, 4);
            if (iter >= required) break;
        }

        if (best.inlierRatio > 0.99f) break;
    }

    if (best.inlierRatio > 0.0f) {
        best.rmsError = computeRMS(points, best);
    }

    return best;
}

ShapeCandidate PrimitiveDetector::detectCylinder(
    const std::vector<Vec3d>& points, const std::vector<Vec3d>& normals,
    float threshold, int maxIter)
{
    ShapeCandidate best;
    best.type = SurfaceType::Cylinder;
    best.inlierRatio = 0.0f;

    if (normals.size() != points.size()) return best;

    std::mt19937 rng(44);
    std::uniform_int_distribution<size_t> dist(0, points.size() - 1);
    const double threshD = static_cast<double>(threshold);

    for (int iter = 0; iter < maxIter; ++iter) {
        // Pick 2 points with normals
        size_t i0 = dist(rng), i1 = dist(rng);
        if (i0 == i1) continue;

        // Axis direction from cross product of normals
        Vec3d axisDir = normals[i0].cross(normals[i1]);
        double axisLen = axisDir.norm();
        if (axisLen < 1e-8) continue;
        axisDir /= axisLen;

        // Project points onto plane perpendicular to axis
        // Find center of the circle in 2D
        Vec3d p0proj = points[i0] - points[i0].dot(axisDir) * axisDir;
        Vec3d p1proj = points[i1] - points[i1].dot(axisDir) * axisDir;
        Vec3d n0proj = normals[i0] - normals[i0].dot(axisDir) * axisDir;
        Vec3d n1proj = normals[i1] - normals[i1].dot(axisDir) * axisDir;

        double n0len = n0proj.norm();
        double n1len = n1proj.norm();
        if (n0len < 1e-8 || n1len < 1e-8) continue;
        n0proj /= n0len;
        n1proj /= n1len;

        // Intersect two lines (point + t*normal) to find circle center
        // Solve: p0proj + t0*n0proj = p1proj + t1*n1proj
        Eigen::Matrix2d M;
        M(0, 0) = n0proj.x(); M(0, 1) = -n1proj.x();
        M(1, 0) = n0proj.y(); M(1, 1) = -n1proj.y();
        Eigen::Vector2d rhs;
        rhs(0) = p1proj.x() - p0proj.x();
        rhs(1) = p1proj.y() - p0proj.y();

        if (std::abs(M.determinant()) < 1e-12) continue;
        Eigen::Vector2d t = M.colPivHouseholderQr().solve(rhs);

        Vec3d axisPoint = p0proj + t(0) * n0proj;
        double radius = (p0proj - axisPoint).norm();

        if (radius < 1e-6 || radius > 1e6) continue;

        // Count inliers
        int inliers = 0;
        for (const auto& p : points) {
            double d = pointToCylinderDistance(p, {axisPoint, axisDir, radius});
            if (d < threshD) ++inliers;
        }

        float ratio = static_cast<float>(inliers) / points.size();
        if (ratio > best.inlierRatio) {
            best.inlierRatio = ratio;
            best.params = CylinderParams{axisPoint, axisDir, radius};

            int required = adaptiveRansacLimit(best.inlierRatio, 2);
            if (iter >= required) break;
        }

        if (best.inlierRatio > 0.99f) break;
    }

    if (best.inlierRatio > 0.0f) {
        best.rmsError = computeRMS(points, best);
    }

    return best;
}

ShapeCandidate PrimitiveDetector::detectCone(
    const std::vector<Vec3d>& points, const std::vector<Vec3d>& normals,
    float threshold, int maxIter)
{
    ShapeCandidate best;
    best.type = SurfaceType::Cone;
    best.inlierRatio = 0.0f;

    if (normals.size() != points.size()) return best;

    std::mt19937 rng(45);
    std::uniform_int_distribution<size_t> dist(0, points.size() - 1);
    const double threshD = static_cast<double>(threshold);

    for (int iter = 0; iter < maxIter; ++iter) {
        // Pick 3 points with normals
        size_t i0 = dist(rng), i1 = dist(rng), i2 = dist(rng);
        if (i0 == i1 || i1 == i2 || i0 == i2) continue;

        // Apex is the intersection of lines p + t*n for three points
        // Solve: p0 + t0*n0 = p1 + t1*n1 (overdetermined system)
        Eigen::MatrixXd A(6, 4);
        Eigen::VectorXd b(6);

        // p0 + t0*n0 = apex => apex - t0*n0 = p0
        A.block<3, 3>(0, 0) = Eigen::Matrix3d::Identity();
        A.block<3, 1>(0, 3) = -normals[i0];
        b.segment<3>(0) = points[i0];

        A.block<3, 3>(3, 0) = Eigen::Matrix3d::Identity();
        A.block<3, 1>(3, 3) = -normals[i1];
        b.segment<3>(3) = points[i1];

        Eigen::VectorXd sol = A.colPivHouseholderQr().solve(b);
        Vec3d apex = sol.head<3>();

        // Compute axis from apex to centroid of the three points
        Vec3d centroid = (points[i0] + points[i1] + points[i2]) / 3.0;
        Vec3d axisDir = (centroid - apex);
        double axisLen = axisDir.norm();
        if (axisLen < 1e-8) continue;
        axisDir /= axisLen;

        // Half angle from one of the points
        Vec3d toP = points[i0] - apex;
        double toPLen = toP.norm();
        if (toPLen < 1e-8) continue;
        double cosHalf = std::abs(toP.dot(axisDir)) / toPLen;
        if (cosHalf < 0.01 || cosHalf > 0.999) continue;
        double halfAngle = std::acos(std::clamp(cosHalf, 0.0, 1.0));

        // Count inliers
        int inliers = 0;
        for (const auto& p : points) {
            double d = pointToConeDistance(p, {apex, axisDir, halfAngle});
            if (d < threshD) ++inliers;
        }

        float ratio = static_cast<float>(inliers) / points.size();
        if (ratio > best.inlierRatio) {
            best.inlierRatio = ratio;
            best.params = ConeParams{apex, axisDir, halfAngle};

            int required = adaptiveRansacLimit(best.inlierRatio, 3);
            if (iter >= required) break;
        }

        if (best.inlierRatio > 0.99f) break;
    }

    if (best.inlierRatio > 0.0f) {
        best.rmsError = computeRMS(points, best);
    }

    return best;
}

ShapeCandidate PrimitiveDetector::detectTorus(
    const std::vector<Vec3d>& points, const std::vector<Vec3d>& normals,
    float threshold, int maxIter)
{
    // Torus detection is significantly more complex
    // Using a simplified approach: assume axis direction from normal PCA,
    // then fit major/minor radii

    ShapeCandidate best;
    best.type = SurfaceType::Torus;
    best.inlierRatio = 0.0f;

    if (normals.size() != points.size() || points.size() < 10) return best;

    // Estimate axis direction from normal distribution
    Vec3d normalMean = Vec3d::Zero();
    for (const auto& n : normals) normalMean += n;
    normalMean /= static_cast<double>(normals.size());

    Eigen::MatrixXd normalMatrix(normals.size(), 3);
    for (size_t i = 0; i < normals.size(); ++i) {
        normalMatrix.row(i) = (normals[i] - normalMean).transpose();
    }
    Eigen::JacobiSVD<Eigen::MatrixXd> svd(normalMatrix, Eigen::ComputeThinV);

    // The axis of the torus is the direction of least variance in normals
    // (normals of a torus span a plane perpendicular to the axis)
    Vec3d axisDir = svd.matrixV().col(2);

    // Center: project all points onto the axis, find midpoint
    Vec3d centroid = Vec3d::Zero();
    for (const auto& p : points) centroid += p;
    centroid /= static_cast<double>(points.size());

    Vec3d center = centroid;  // Simplified: use centroid as center

    // Major radius: average distance from center in the plane perpendicular to axis
    double majorRadiusSum = 0.0;
    for (const auto& p : points) {
        Vec3d toP = p - center;
        Vec3d projected = toP - toP.dot(axisDir) * axisDir;
        majorRadiusSum += projected.norm();
    }
    double majorRadius = majorRadiusSum / points.size();

    // Minor radius: average distance from the major circle
    double minorRadiusSum = 0.0;
    for (const auto& p : points) {
        Vec3d toP = p - center;
        Vec3d projected = toP - toP.dot(axisDir) * axisDir;
        double projLen = projected.norm();
        if (projLen < 1e-10) continue;
        Vec3d circlePoint = center + majorRadius * (projected / projLen);
        minorRadiusSum += (p - circlePoint).norm();
    }
    double minorRadius = minorRadiusSum / points.size();

    if (majorRadius < minorRadius || minorRadius < 1e-6) return best;

    // Count inliers
    const double threshD = static_cast<double>(threshold);
    int inliers = 0;
    for (const auto& p : points) {
        Vec3d toP = p - center;
        Vec3d projected = toP - toP.dot(axisDir) * axisDir;
        double projLen = projected.norm();
        double dist = std::abs(std::sqrt((projLen - majorRadius) * (projLen - majorRadius) +
            std::pow(toP.dot(axisDir), 2)) - minorRadius);
        if (dist < threshD) ++inliers;
    }

    best.inlierRatio = static_cast<float>(inliers) / points.size();
    best.params = TorusParams{center, axisDir, majorRadius, minorRadius};
    best.rmsError = computeRMS(points, best);

    return best;
}

ShapeCandidate PrimitiveDetector::selectBestCandidate(
    const std::vector<ShapeCandidate>& candidates, int numPoints)
{
    // BIC = n * ln(RSS/n) + k * ln(n)
    // Lower BIC is better
    ShapeCandidate best;
    double bestBIC = std::numeric_limits<double>::max();

    for (auto& c : candidates) {
        double n = static_cast<double>(numPoints);
        double k = static_cast<double>(primitiveParamCount(c.type));
        double rss = static_cast<double>(c.rmsError * c.rmsError * numPoints);
        if (rss < 1e-20) rss = 1e-20;
        double bic = n * std::log(rss / n) + k * std::log(n);

        if (bic < bestBIC) {
            bestBIC = bic;
            best = c;
            best.bicScore = static_cast<float>(bic);
        }
    }

    return best;
}

float PrimitiveDetector::computeRMS(const std::vector<Vec3d>& points,
                                      const ShapeCandidate& candidate) {
    double sumSq = 0.0;
    for (const auto& p : points) {
        double d = 0.0;
        if (candidate.type == SurfaceType::Plane) {
            d = pointToPlaneDistance(p, std::get<PlaneParams>(candidate.params));
        } else if (candidate.type == SurfaceType::Sphere) {
            d = pointToSphereDistance(p, std::get<SphereParams>(candidate.params));
        } else if (candidate.type == SurfaceType::Cylinder) {
            d = pointToCylinderDistance(p, std::get<CylinderParams>(candidate.params));
        } else if (candidate.type == SurfaceType::Cone) {
            d = pointToConeDistance(p, std::get<ConeParams>(candidate.params));
        }
        sumSq += d * d;
    }
    return static_cast<float>(std::sqrt(sumSq / points.size()));
}

double PrimitiveDetector::pointToPlaneDistance(const Vec3d& point, const PlaneParams& plane) {
    return std::abs(plane.normal.dot(point - plane.point));
}

double PrimitiveDetector::pointToSphereDistance(const Vec3d& point, const SphereParams& sphere) {
    return std::abs((point - sphere.center).norm() - sphere.radius);
}

double PrimitiveDetector::pointToCylinderDistance(const Vec3d& point, const CylinderParams& cyl) {
    Vec3d d = point - cyl.axisPoint;
    Vec3d along = d.dot(cyl.axisDir) * cyl.axisDir;
    Vec3d perp = d - along;
    return std::abs(perp.norm() - cyl.radius);
}

double PrimitiveDetector::pointToConeDistance(const Vec3d& point, const ConeParams& cone) {
    Vec3d d = point - cone.apex;
    double dLen = d.norm();
    if (dLen < 1e-12) return 0.0;
    double cosAngle = std::abs(d.dot(cone.axisDir)) / dLen;
    double expectedCos = std::cos(cone.halfAngle);
    // Distance from point to cone surface
    double sinHalf = std::sin(cone.halfAngle);
    double projOnAxis = d.dot(cone.axisDir);
    Vec3d radialVec = d - projOnAxis * cone.axisDir;
    double radialDist = radialVec.norm();
    double expectedRadial = std::abs(projOnAxis) * std::tan(cone.halfAngle);
    return std::abs(radialDist - expectedRadial) * sinHalf;
}

} // namespace m2c
