#include "Utility/AnimationFunctions.h"

#include <cmath>
#include <numbers>

namespace SnackerEngine
{

	namespace AnimationFunction
	{
		// Implementations taken from https://easings.net
		double linear(double x)
		{
			return x;
		}

		double easeInOutSine(double x)
		{
			return -(std::cos(std::numbers::pi * x) - 1) / 2;
		}

		double easeInOutQuad(double x)
		{
			return x < 0.5 ? 2 * x * x : 1 - std::pow(-2 * x + 2, 2) / 2;
		}

		double easeInOutCubic(double x)
		{
			return x < 0.5 ? 4 * x * x * x : 1 - std::pow(-2 * x + 2, 3) / 2;
		}

		double easeInOutExponential(double x)
		{
			return x == 0
				? 0
				: x == 1
				? 1
				: x < 0.5 ? std::pow(2, 20 * x - 10) / 2
				: (2 - std::pow(2, -20 * x + 10)) / 2;
		}

		double easeOutElastic(double x)
		{
			constexpr double c4 = (2.0 * std::numbers::pi) / 3.0;
			return x == 0
				? 0
				: x == 1
				? 1
				: std::pow(2.0, -10.0 * x) * std::sin((x * 10.0 - 0.75) * c4) + 1.0;
		}

		double easeOutBounce(double x)
		{
			constexpr double n1 = 7.5625;
			constexpr double d1 = 2.75;

			if (x < 1 / d1) {
				return n1 * x * x;
			}
			else if (x < 2 / d1) {
				x -= 1.5 / d1;
				return n1 * x * x + 0.75;
			}
			else if (x < 2.5 / d1) {
				x -= 2.25 / d1;
				return n1 * x * x + 0.9375;
			}
			else {
				x -= 2.625 / d1;
				return n1 * x * x + 0.984375;
			}
		}

	}

	bool isOfType(const nlohmann::json& json, JsonTag<AnimationFunction::AnimationFunction>)
	{
		return json.is_string() && (
			json == "ANIMATION_FUNCTION_LINEAR" ||
			json == "ANIMATION_FUNCTION_EASE_IN_OUT_SINE" ||
			json == "ANIMATION_FUNCTION_EASE_IN_OUT_QUAD" ||
			json == "ANIMATION_FUNCTION_EASE_IN_OUT_CUBIC" ||
			json == "ANIMATION_FUNCTION_EASE_IN_OUT_EXPONENTIAL" ||
			json == "ANIMATION_FUNCTION_EASE_OUT_ELASTIC" ||
			json == "ANIMATION_FUNCTION_EASE_OUT_BOUNCE"
			);
	}

	AnimationFunction::AnimationFunction parseJson(const nlohmann::json& json, JsonTag<AnimationFunction::AnimationFunction>)
	{
		if (json == "ANIMATION_FUNCTION_LINEAR") {
			return AnimationFunction::linear;
		}
		else if (json == "ANIMATION_FUNCTION_EASE_IN_OUT_SINE") {
			return AnimationFunction::easeInOutSine;
		}
		else if (json == "ANIMATION_FUNCTION_EASE_IN_OUT_QUAD") {
			return AnimationFunction::easeInOutQuad;
		}
		else if (json == "ANIMATION_FUNCTION_EASE_IN_OUT_CUBIC") {
			return AnimationFunction::easeInOutCubic;
		}
		else if (json == "ANIMATION_FUNCTION_EASE_IN_OUT_EXPONENTIAL") {
			return AnimationFunction::easeInOutExponential;
		}
		else if (json == "ANIMATION_FUNCTION_EASE_OUT_ELASTIC") {
			return AnimationFunction::easeOutElastic;
		}
		else if (json == "ANIMATION_FUNCTION_EASE_OUT_BOUNCE") {
			return AnimationFunction::easeOutBounce;
		}
		return AnimationFunction::linear;
	}

}