#pragma once

#include "Math/Vec.h"

#include <limits>

namespace SnackerEngine
{

    struct BoundingBox
    {
        Vec3f min{ std::numeric_limits<float>::infinity() }; // smallest x, y, z
        Vec3f max{ -std::numeric_limits<float>::infinity() }; // largest x, y, z

        // Adds a point to the bounding box, increasing its size if necessary.
        void add(const Vec3f& point);
        // Adds another box to this bounding box, increasing the size of this box if necessary.
        void add(const BoundingBox& other);
        bool isEmpty() const { return min.x > max.x; }
    };

}