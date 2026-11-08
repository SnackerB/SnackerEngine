#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace SnackerEngine
{

	/// Returns a string representation of the given value. Should be implemented for newly added
	/// types that might require being printed.
	template<typename T>
	std::string to_string(const T& val) = delete;

	/// Parses a value from the given string representation. If the string representation is invalid,
	/// std::nullopt is returned. Should be implemented for newly added types that might require
	/// being loaded from a file.
	template<typename T>
	std::optional<T> from_string(std::string_view string_view) = delete;

	template<typename T>
	class Formatter
	{
	public:
		using ToStringFunction = std::function<std::string(const T&)>;
		using FromStringFunction = std::function<std::optional<T>(std::string_view)>;
	private:
		ToStringFunction toStringFunction;
		FromStringFunction fromStringFunction;
	public:
		/// Default constructor simply uses to_string and from_string
		Formatter()
			: toStringFunction([](const T& value) { return SnackerEngine::to_string(value); }),
			fromStringFunction([](std::string_view text) { return SnackerEngine::from_string<T>(text); }) {}
		/// Explicit constructor, passing toString and fromString functions. Note: The default for fromStringFunction is SnackerEngine::from_string,
		/// which may not exist for some types.
		explicit Formatter(ToStringFunction toStringFunction, FromStringFunction fromStringFunction = [](std::string_view text) { return SnackerEngine::from_string<T>(text); })
			: toStringFunction(std::move(toStringFunction)), fromStringFunction(std::move(fromStringFunction)) {}
		std::string to_string(const T& value) const { return toStringFunction(value); }
		std::optional<T> from_string(std::string_view text) const { return fromStringFunction(text); }		
	};

	/// Factories for formatters restricting the number of digits. Default values of -1 mean
	/// "arbitrary amount of digits", i.e. the default formatters. Numbers are padded with zeros
	/// in front, and only truncated to digits if truncate = true.
	Formatter<float> makeFloatFormatter(int digitsBeforeDecimal = -1, int digitsAfterDecimal = -1, bool truncate = false);
	Formatter<double> makeDoubleFormatter(int digitsBeforeDecimal = -1, int digitsAfterDecimal = -1, bool truncate = false);
	Formatter<int> makeIntFormatter(int digits = -1, bool truncate = false);
	Formatter<unsigned int> makeUnsignedIntFormatter(int digits = -1, bool truncate = false);

	/// Specializations for standard types (defined in Formatting.cpp)
	template<> std::string to_string(const float& val);
	template<> std::string to_string(const double& val);
	template<> std::string to_string(const int& val);
	template<> std::string to_string(const long long int& val);
	template<> std::string to_string(const unsigned int& val);
	template<> std::string to_string(const std::uint8_t& val);
	template<> std::string to_string(const std::uint16_t& val);
	template<> std::string to_string(const std::size_t& val);

	template<> std::optional<float> from_string(std::string_view string_view);
	template<> std::optional<double> from_string(std::string_view string_view);
	template<> std::optional<int> from_string(std::string_view string_view);
	template<> std::optional<long long int> from_string(std::string_view string_view);
	template<> std::optional<unsigned int> from_string(std::string_view string_view);
	template<> std::optional<std::uint8_t> from_string(std::string_view string_view);
	template<> std::optional<std::uint16_t> from_string(std::string_view string_view);
	template<> std::optional<std::size_t> from_string(std::string_view string_view);

}