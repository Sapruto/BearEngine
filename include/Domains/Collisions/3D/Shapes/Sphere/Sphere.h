#pragma once

#include "../../Core/BaseShape.h"
#include "Math/Vector/Vector3.h"

namespace Collisions {
    struct Sphere : public BaseShape {
        Vector3f point{};
        float radius = 1.0f;

        Sphere() = default;
        Sphere(Vector3f point_, float radius_) : point(point_), radius(radius_) {}
    };
}