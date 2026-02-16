#include "DeviationMap.h"
#include <cmath>
#include <algorithm>

namespace m2c {

Vec3f DeviationMap::colorForDeviation(float deviation) const {
    // Normalize deviation to [0, 1] range based on max deviation
    float maxD = std::max(std::abs(maxDeviation), 0.001f);
    float normalized = std::clamp(std::abs(deviation) / maxD, 0.0f, 1.0f);

    // Blue (0) -> Green (0.33) -> Yellow (0.66) -> Red (1.0)
    if (normalized < 0.33f) {
        float t = normalized / 0.33f;
        return Vec3f(0.0f, t, 1.0f - t);  // Blue to Green
    } else if (normalized < 0.66f) {
        float t = (normalized - 0.33f) / 0.33f;
        return Vec3f(t, 1.0f, 0.0f);  // Green to Yellow
    } else {
        float t = (normalized - 0.66f) / 0.34f;
        return Vec3f(1.0f, 1.0f - t, 0.0f);  // Yellow to Red
    }
}

} // namespace m2c
