#include "Gui/Text/Unicode.h"
#include <vector>

namespace SnackerEngine
{

	/// Helper function for getNextCodepointUTF8(...) that checks whether the byte k places after the 
	/// current one belongs to the same character.
	static bool isContinuation(const std::string& text, unsigned int position, unsigned int k) {
		return position + k < text.size() && (text[position + k] & 0b11000000) == 0b10000000;
	}

	std::optional<Unicode> getNextCodepointUTF8(const std::string& text, unsigned int& position)
	{
		const char* c = &text.at(position);
		if (!(*c & 0b10000000)) {
			position++;
			return static_cast<Unicode>(*c & 0b01111111);
		}
		// At least two chars
		if ((*c & 0b11100000) == 0b11000000 && isContinuation(text, position, 1)) {
			position += 2;
			return (static_cast<Unicode>(*c & 0b00011111) << 6) |
				static_cast<Unicode>(*(c + 1) & 0b00111111);
		}
		// At least three chars
		if ((*c & 0b11110000) == 0b11100000 && isContinuation(text, position, 1) && isContinuation(text, position, 2)) {
			position += 3;
			return (static_cast<Unicode>(*c & 0b00001111) << 12) |
				(static_cast<Unicode>(*(c + 1) & 0b00111111) << 6) |
				static_cast<Unicode>(*(c + 2) & 0b00111111);
		}
		// Four chars
		if ((*c & 0b11111000) == 0b11110000 && isContinuation(text, position, 1) && isContinuation(text, position, 2) && isContinuation(text, position, 3)) {
			position += 4;
			return (static_cast<Unicode>(*c & 0b00000111) << 18) |
				(static_cast<Unicode>(*(c + 1) & 0b00111111) << 12) |
				(static_cast<Unicode>(*(c + 2) & 0b00111111) << 6) |
				static_cast<Unicode>(*(c + 3) & 0b00111111);
		}
		// Invalid or cut off: skip one byte
		++position;
		return std::nullopt;
	}

	std::string encodeUTF8(std::u8string input)
	{
		return std::string(input.begin(), input.end());
	}

	/*
	void appendUnicodeCharacter(std::stringstream& ss, const Unicode& codepoint)
	{
		std::vector<char> chars;
		if (codepoint < 128) {
			// one UTF8 character
			ss << (static_cast<char>(codepoint));
		}
		else if (codepoint < 2048) {
			// two UTF8 characters
			ss << (static_cast<char>(0b11000000) | static_cast<char>((0b11111000000 & codepoint) >> 6));
			ss << (static_cast<char>(0b10000000) | static_cast<char>(0b111111 & codepoint));
		}
		else if (codepoint	< 65536) {
			// three UTF8 characters
			ss << (static_cast<char>(0b11100000) | static_cast<char>((0b1111000000000000 & codepoint) >> 12));
			ss << (static_cast<char>(0b10000000) | static_cast<char>((0b111111000000 & codepoint) >> 6));
			ss << (static_cast<char>(0b10000000) | static_cast<char>(0b111111 & codepoint));
		}
		else {
			// four UTF8 characters
			ss << (static_cast<char>(0b11100000) | static_cast<char>((0b111000000000000000000 & codepoint) >> 18));
			ss << (static_cast<char>(0b10000000) | static_cast<char>((0b111111000000000000 & codepoint) >> 12));
			ss << (static_cast<char>(0b10000000) | static_cast<char>((0b111111000000 & codepoint) >> 6));
			ss << (static_cast<char>(0b10000000) | static_cast<char>(0b111111 & codepoint));
		}
	}
	*/

	std::string encodeUTF8(const std::vector<Unicode>& codepoints)
	{
		std::vector<char> chars;
		for (const auto& codepoint : codepoints)
		{
			appendUnicodeCharacter(chars, codepoint);
		}
		return std::string(chars.begin(), chars.end());
	}

	void appendUnicodeCharacter(std::vector<char>& charsUTF8, const Unicode& codepoint)
	{
		if (codepoint < 128) {
			// one UTF8 character
			charsUTF8.push_back(static_cast<char>(codepoint));
		}
		else if (codepoint < 2048) {
			// two UTF8 characters
			charsUTF8.push_back(static_cast<char>(0b11000000) | static_cast<char>((0b11111000000 & codepoint) >> 6));
			charsUTF8.push_back(static_cast<char>(0b10000000) | static_cast<char>(0b111111 & codepoint));
		}
		else if (codepoint < 65536) {
			// three UTF8 characters
			charsUTF8.push_back(static_cast<char>(0b11100000) | static_cast<char>((0b1111000000000000 & codepoint) >> 12));
			charsUTF8.push_back(static_cast<char>(0b10000000) | static_cast<char>((0b111111000000 & codepoint) >> 6));
			charsUTF8.push_back(static_cast<char>(0b10000000) | static_cast<char>(0b111111 & codepoint));
		}
		else {
			// four UTF8 characters
			charsUTF8.push_back(static_cast<char>(0b11110000) | static_cast<char>((0b111000000000000000000 & codepoint) >> 18));
			charsUTF8.push_back(static_cast<char>(0b10000000) | static_cast<char>((0b111111000000000000 & codepoint) >> 12));
			charsUTF8.push_back(static_cast<char>(0b10000000) | static_cast<char>((0b111111000000 & codepoint) >> 6));
			charsUTF8.push_back(static_cast<char>(0b10000000) | static_cast<char>(0b111111 & codepoint));
		}
	}
}