#include "Math/Vec.h"

namespace SnackerEngine
{	
	template <typename VecT, unsigned N>
	static std::string vecToStringHelper(const VecT& vec)
	{
		std::string result = "(";
		for (unsigned i = 0; i < N; ++i) {
			result += SnackerEngine::to_string(vec[i]);
			if (i < N - 1) result += ", ";
		}
		return result + ")";
	}
	template<> std::string to_string(const Vec2i& val) { return vecToStringHelper<Vec2i, 2>(val); }
	template<> std::string to_string(const Vec3i& val) { return vecToStringHelper<Vec3i, 3>(val); }
	template<> std::string to_string(const Vec4i& val) { return vecToStringHelper<Vec4i, 4>(val); }
	template<> std::string to_string(const Vec2f& val) { return vecToStringHelper<Vec2f, 2>(val); }
	template<> std::string to_string(const Vec3f& val) { return vecToStringHelper<Vec3f, 3>(val); }
	template<> std::string to_string(const Vec4f& val) { return vecToStringHelper<Vec4f, 4>(val); }
	template<> std::string to_string(const Vec2d& val) { return vecToStringHelper<Vec2d, 2>(val); }
	template<> std::string to_string(const Vec3d& val) { return vecToStringHelper<Vec3d, 3>(val); }
	template<> std::string to_string(const Vec4d& val) { return vecToStringHelper<Vec4d, 4>(val); }
	
	template<> Vec2i interpolate(const Vec2i& a, const Vec2i& b, double percentage)
	{
		return Vec2i(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage));
	}
	template<> Vec3i interpolate(const Vec3i& a, const Vec3i& b, double percentage)
	{
		return Vec3i(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage), interpolate(a.z, b.z, percentage));
	}
	template<> Vec4i interpolate(const Vec4i& a, const Vec4i& b, double percentage)
	{
		return Vec4i(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage), interpolate(a.z, b.z, percentage), interpolate(a.w, b.w, percentage));
	}
	
	template<> Vec2f interpolate(const Vec2f& a, const Vec2f& b, double percentage)
	{
		return Vec2f(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage));
	}
	template<> Vec3f interpolate(const Vec3f& a, const Vec3f& b, double percentage)
	{
		return Vec3f(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage), interpolate(a.z, b.z, percentage));
	}
	template<> Vec4f interpolate(const Vec4f& a, const Vec4f& b, double percentage)
	{
		return Vec4f(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage), interpolate(a.z, b.z, percentage), interpolate(a.w, b.w, percentage));
	}
	
	template<> Vec2d interpolate(const Vec2d& a, const Vec2d& b, double percentage)
	{
		return Vec2d(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage));
	}
	template<> Vec3d interpolate(const Vec3d& a, const Vec3d& b, double percentage)
	{
		return Vec3d(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage), interpolate(a.z, b.z, percentage));
	}
	template<> Vec4d interpolate(const Vec4d& a, const Vec4d& b, double percentage)
	{
		return Vec4d(interpolate(a.x, b.x, percentage), interpolate(a.y, b.y, percentage), interpolate(a.z, b.z, percentage), interpolate(a.w, b.w, percentage));
	}
	
}