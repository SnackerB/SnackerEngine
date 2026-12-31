#include "Math/BoundingBox.h"

#include <algorithm>

namespace SnackerEngine
{

	void BoundingBox::add(const Vec3f& point)
	{
		min = Vec3f(std::min(min.x, point.x), std::min(min.y, point.y), std::min(min.z, point.z));
		max = Vec3f(std::max(max.x, point.x), std::max(max.y, point.y), std::max(max.z, point.z));
	}
	
	void BoundingBox::add(const BoundingBox & other)
	{
		min = Vec3f(std::min(min.x, other.min.x), std::min(min.y, other.min.y), std::min(min.z, other.min.z));
		max = Vec3f(std::max(max.x, other.max.x), std::max(max.y, other.max.y), std::max(max.z, other.max.z));
	}

}