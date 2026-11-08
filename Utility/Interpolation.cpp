#include "Utility/Interpolation.h"

#include <cmath>
#include <limits>
#include <type_traits>

namespace SnackerEngine
{
	template<typename T>
	static T roundFromDouble(double value)
	{
		static_assert(std::is_arithmetic_v<T>, "roundFromDouble requires an arithmetic type!");
		if constexpr (std::is_floating_point_v<T>) {
			return static_cast<T>(value);
		}
		else {
			constexpr double lowest = static_cast<double>(std::numeric_limits<T>::lowest());
			constexpr double highest = static_cast<double>(std::numeric_limits<T>::max());
			if (value <= lowest) return std::numeric_limits<T>::lowest();
			if (value >= highest) return std::numeric_limits<T>::max();
			return static_cast<T>(std::round(value));
		}
	}

	template<>
	int interpolate(const int& a, const int& b, double percentage)
	{
		return roundFromDouble<int>(static_cast<double>(a) + ((static_cast<double>(b) - static_cast<double>(a)) * percentage));
	}

	template<>
	unsigned int interpolate(const unsigned int& a, const unsigned int& b, double percentage)
	{
		return roundFromDouble<unsigned int>(static_cast<double>(a) + ((static_cast<double>(b) - static_cast<double>(a)) * percentage));
	}

	template<>
	float interpolate(const float& a, const float& b, double percentage)
	{
		return roundFromDouble<float>(static_cast<double>(a) + ((static_cast<double>(b) - static_cast<double>(a)) * percentage));
	}

	template<>
	double interpolate(const double& a, const double& b, double percentage)
	{
		return a + (b - a) * percentage;
	}
}