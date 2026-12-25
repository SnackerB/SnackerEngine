#pragma once

#include <cstddef>
#include <functional>
#include <numbers>
#include <utility>

namespace SnackerEngine
{	
	/// Index into a 2-dimensional array in row-major order
	constexpr std::size_t indexInto2DArray(std::size_t x, std::size_t y, std::size_t w)
	{
		return y * w + x;
	}
	
	template<typename T>
	/// Degrees to radians
	T degToRad(const T& angleDeg)
	{
		return angleDeg * T(std::numbers::pi / 180.0);
	}
	
	template<typename T>
	/// Radians to degrees
	T radToDeg(const T& angleRad)
	{
		return angleRad / T(std::numbers::pi / 180.0);
	}
	
	template<typename T>
	/// points (unit of measurement for font size) to meters
	T pointsToMeters(const T& points)
	{
		return points * T(0.000352778);
	}
	
	template<typename T>
	/// points (unit of measurement for font size) to inches
	T pointsToInches(const T& points)
	{
		return points / T(72);
	}
	
	template<typename T>
	/// inches to points (unit of measurement for font size)
	T inchesToPoints(const T& inches)
	{
		return inches * T(72);
	}
	
	template<typename T>
	T pointsToPixels(const T& points)
	{
		return static_cast<T>(static_cast<double>(points) * (4.0 / 3.0));
	}
	
	template<typename T>
	T pixelsToPoints(const T& pixels)
	{
		return static_cast<T>(static_cast<double>(pixels) / (4.0 / 3.0));
	}
	
	/// Struct that can be used for standard library templates using hashing when one wants to hash pairs of integers
	struct Pairhash final {
	public:
		template <typename T1, typename T2>
		std::size_t operator()(const std::pair<T1, T2>& x) const
		{
			auto temp = std::hash<T1>()(x.first);
			return (temp << 1) + temp + std::hash<T2>()(x.second);
		}
	};
	
}