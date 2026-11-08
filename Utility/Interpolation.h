#pragma once

namespace SnackerEngine
{
	
	/// Interpolates linearly between two values with the given percentage.
	template<typename T>
	T interpolate(const T& a, const T& b, double percentage);

	/// Specializations for standard types (defined in Interpolation.cpp)
	template<> int interpolate(const int& a, const int& b, double percentage);
	template<> unsigned int interpolate(const unsigned int& a, const unsigned int& b, double percentage);
	template<> float interpolate(const float& a, const float& b, double percentage);
	template<> double interpolate(const double& a, const double& b, double percentage);

}