#include "Utility/Formatting.h"

#include <charconv>
#include <format>

namespace SnackerEngine
{
	/// ===============================================================================================================
	/// Some to_string / from_string implementations for default values
	/// ===============================================================================================================

#pragma region to_string and from_string
	template<>
	std::string to_string(const float& val)
	{
		return std::format("{}", val);
	}

	template<>
	std::string to_string(const double& val)
	{
		return std::format("{}", val);
	}

	template<>
	std::string to_string(const int& val)
	{
		return std::to_string(val);
	}

	template<>
	std::string to_string(const long long int& val)
	{
		return std::to_string(val);
	}

	template<>
	std::string to_string(const unsigned int& val)
	{
		return std::to_string(val);
	}

	template<>
	std::string to_string(const std::uint8_t& val)
	{
		return std::to_string(val);
	}

	template<>
	std::string to_string(const std::uint16_t& val)
	{
		return std::to_string(val);
	}

	template<>
	std::string to_string(const std::size_t& val)
	{
		return std::to_string(val);
	}

	/// Helper function for implementing from_string
	template<typename T>
	static std::optional<T> fromStringHelper(std::string_view string_view)
	{
		T value{};
		std::from_chars_result result = std::from_chars(string_view.data(), string_view.data() + string_view.size(), value);
		if (result.ec != std::errc{} || result.ptr != string_view.data() + string_view.size())
			return std::nullopt;
		return value;
	}

	template<>
	std::optional<float> from_string(std::string_view string_view)
	{
		return fromStringHelper<float>(string_view);
	}

	template<>
	std::optional<double> from_string(std::string_view string_view)
	{
		return fromStringHelper<double>(string_view);
	}

	template<>
	std::optional<int> from_string(std::string_view string_view)
	{
		return fromStringHelper<int>(string_view);
	}

	template<>
	std::optional<long long int> from_string(std::string_view string_view)
	{
		return fromStringHelper<long long int>(string_view);
	}

	template<>
	std::optional<unsigned int> from_string(std::string_view string_view)
	{
		return fromStringHelper<unsigned int>(string_view);
	}

	template<>
	std::optional<std::uint8_t> from_string(std::string_view string_view)
	{
		return fromStringHelper<std::uint8_t>(string_view);
	}

	template<>
	std::optional<std::uint16_t> from_string(std::string_view string_view)
	{
		return fromStringHelper<std::uint16_t>(string_view);
	}

	template<>
	std::optional<std::size_t> from_string(std::string_view string_view)
	{
		return fromStringHelper<std::size_t>(string_view);
	}
#pragma endregion

	/// ===============================================================================================================
	/// Formatter implementations
	/// ===============================================================================================================
	
#pragma region Formatters

	/// Pads the integer digits in text[start, end) with leading zeros up to the given number of digits.
	/// If truncate is true, additional leading digits are removed. digits <= 0 means "no restriction".
	static void adjustIntegerDigits(std::string& text, std::size_t start, std::size_t end, int digits, bool truncate)
	{
		if (digits <= 0) return;
		const std::size_t current = end - start;
		const std::size_t wanted = static_cast<std::size_t>(digits);
		if (current < wanted) text.insert(start, wanted - current, '0');
		else if (truncate && current > wanted) text.erase(start, current - wanted);
	}

	/// Shortest representation without exponent
	template<typename T>
	static std::string toFixedStringHelper(T value)
	{
		char buffer[400]; // enough for every double
		const std::to_chars_result result = std::to_chars(buffer, buffer + sizeof(buffer), value, std::chars_format::fixed);
		return std::string(buffer, result.ptr);
	}

	template<typename T>
	static std::string floatingPointToString(T value, int digitsBeforeDecimal, int digitsAfterDecimal, bool truncate)
	{
		if (digitsBeforeDecimal < 0 && digitsAfterDecimal < 0) return SnackerEngine::to_string(value);
		// Fixed number of decimals (rounded), or shortest representation if unrestricted
		std::string result = digitsAfterDecimal >= 0
			? std::format("{:.{}f}", value, digitsAfterDecimal)
			: toFixedStringHelper(value);
		const std::size_t signLength = (!result.empty() && result[0] == '-') ? 1 : 0;
		const std::size_t pointPosition = result.find('.');
		const std::size_t integerEnd = pointPosition == std::string::npos ? result.size() : pointPosition;
		adjustIntegerDigits(result, signLength, integerEnd, digitsBeforeDecimal, truncate);
		return result;
	}

	Formatter<float> makeFloatFormatter(int digitsBeforeDecimal, int digitsAfterDecimal, bool truncate)
	{
		if (digitsBeforeDecimal < 0 && digitsAfterDecimal < 0) return Formatter<float>();
		return Formatter<float>([digitsBeforeDecimal, digitsAfterDecimal, truncate](const float& value) {
			return floatingPointToString(value, digitsBeforeDecimal, digitsAfterDecimal, truncate);
			});
	}

	Formatter<double> makeDoubleFormatter(int digitsBeforeDecimal, int digitsAfterDecimal, bool truncate)
	{
		if (digitsBeforeDecimal < 0 && digitsAfterDecimal < 0) return Formatter<double>();
		return Formatter<double>([digitsBeforeDecimal, digitsAfterDecimal, truncate](const double& value) {
			return floatingPointToString(value, digitsBeforeDecimal, digitsAfterDecimal, truncate);
			});
	}

	Formatter<int> makeIntFormatter(int digits, bool truncate)
	{
		return Formatter<int>([digits, truncate](const int& value) {
			std::string result = SnackerEngine::to_string(value);
			adjustIntegerDigits(result, value < 0 ? 1 : 0, result.size(), digits, truncate);
			return result;
			});
	}

	Formatter<unsigned int> makeUnsignedIntFormatter(int digits, bool truncate)
	{
		return Formatter<unsigned int>([digits, truncate](const unsigned int& value) {
			std::string result = SnackerEngine::to_string(value);
			adjustIntegerDigits(result, 0, result.size(), digits, truncate);
			return result;
			});
	}

}