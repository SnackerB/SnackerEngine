#pragma once

#include <optional>
#include <string>
#include <sstream>
#include <vector>
#include <cwctype>

namespace SnackerEngine
{
	using Unicode = unsigned int;

	/// Helper function that returns the next codepoint and advances the position.
	/// The string should be encoded in UTF8 format
	std::optional<Unicode> getNextCodepointUTF8(const std::string& text, unsigned int& position);

	/// Helper function that returns true if the given codepoint is considered a whitespace character
	inline bool isWhiteSpace(const Unicode& codepoint)
	{
		return
			codepoint == 0x0020 ||	// space
			codepoint == 0x0009 ||	// tab
			codepoint == 0x0085 ||	// newline
			codepoint == 0x000A;	// newline
	}

	/// Helper function that resturns true if the given codepoint is the space character
	inline bool isSpaceCharacter(const Unicode& codepoint)
	{
		return codepoint == 0x0020;
	}

	/// Helper function that returns true if the given codepoint is the newline character '\n'
	inline bool isNewline(const Unicode& codepoint)
	{
		return
			codepoint == 0x0085 ||
			codepoint == 0x000A;
	}

	/// Helper function that returns the 'newline' codepoint
	inline Unicode getNewlineCodepoint()
	{
		return 0x0A;
	}

	/// Creates a UTF8 encoded string from a std::u8string
	std::string encodeUTF8(std::u8string input);

	/// Converts a vector of unciode characters to an UTF8 encoded string
	std::string encodeUTF8(const std::vector<Unicode>& codepoints);

	/// Appends the UTF8 representation of the given codepoint to the chars vector
	void appendUnicodeCharacter(std::vector<char>& charsUTF8, const Unicode& codepoint);

	/// Returns true if the given unicode character is an alphabetic character
	inline bool isAlpha(const Unicode& codepoint) 
	{
		if (codepoint > USHRT_MAX) return false;
		return std::iswalpha(static_cast<wint_t>(codepoint));
	}

	/// Returns true if the given unicode character is a numeric character
	inline bool isNumeric(const Unicode& codepoint)
	{
		return std::isdigit(static_cast<int>(codepoint));
	}

	/// Returns true if the given unicode character is alphanumeric
	inline bool isAlphaNumeric(const Unicode& codepoint)
	{
		if (codepoint > USHRT_MAX) return false;
		return std::iswalnum(static_cast<wint_t>(codepoint));
	}
}