#include "Gui/Text/Text.h"
#include "Gui/Text/Unicode.h"
#include "Gui/Text/Font.h"
#include "Graphics/Model.h"

#include <limits>
#include <algorithm>

namespace SnackerEngine
{

	/// Helper function that computes a vector of characters from an UTF-8-encoded std::string
	/// Note: x is set to 0.0 for every character.
	static std::vector<Text::Character> decodeUTF8(const std::string& text)
	{
		std::vector<Text::Character> characters;
		unsigned int i = 0;
		while (i < text.size()) {
			std::optional<Unicode> codepoint = getNextCodepointUTF8(text, i);
			if (codepoint == '\r') continue;
			if (!codepoint) characters.push_back(Text::Character{ 0xfffd, 0.0 }); // "Missing" character
			else characters.push_back(Text::Character{ codepoint.value(), 0.0 });
		}
		return characters;
	}

	/// Helper function for computeTextLayout(...) that starts a new line
	static void startNewLine(
		std::vector<Text::Line>& lines, Text::Line& currentLine, unsigned& wordBegin,
		double lineHeight, unsigned lineBegin)
	{
		currentLine.end = lineBegin;
		lines.push_back(currentLine);
		currentLine.baselineY -= lineHeight;
		currentLine.begin = currentLine.end = lineBegin;
		wordBegin = lineBegin;
	}

	/// Helper function that computes a text layout from a vector of characters.
	static Text::Layout computeTextLayout(
		std::vector<Text::Character>&& characters, 
		const Font& font, 
		Text::ParseMode parseMode, 
		AlignmentHorizontal alignment, 
		double lineHeightMultiplier = 1.0,
		double maxLineWidth = std::numeric_limits<double>::infinity()
	)
	{
		double lineHeight = lineHeightMultiplier * font.getLineHeight();
		unsigned wordBegin = 0; // The first character of the current word
		std::vector<Text::Line> lines{};
		Text::Line currentLine{ 0.0, 0.0, 0, 0 };
		unsigned i = 0;
		while (i < characters.size()) {
			if (isNewline(characters[i].codepoint)) {
				if (i == currentLine.begin) characters[i].x = 0.0;
				else characters[i].x = characters[i - 1].x + font.getGlyph(characters[i - 1].codepoint).advance;
				startNewLine(lines, currentLine, wordBegin, lineHeight, i + 1);
			}
			else {
				// Compute position of current character
				if (i == currentLine.begin) characters[i].x = 0.0;
				else characters[i].x = characters[i - 1].x + font.getAdvance(characters[i - 1].codepoint, characters[i].codepoint);
				const bool isSpace = isWhiteSpace(characters[i].codepoint);
				// The first space after a word may stick out, all others go to the next line
				const bool canBreak = i > currentLine.begin && (!isSpace || isWhiteSpace(characters[i - 1].codepoint));
				if (parseMode != Text::ParseMode::SINGLE_LINE && canBreak) {
					// Check if the current line is too wide
					const Glyph glyph = font.getGlyph(characters[i].codepoint);
					const double right = characters[i].x + (isSpace ? glyph.advance : glyph.right);
					if (right > maxLineWidth) {
						// Compute index of first character of the new line. If the current word is too large for one
						// line (i.e. if wordBegin == currentLine.begin, the current line starts with the current word),
						// the first character of the new line is simply the current character. Otherwise it is the 
						// first character of the current word.
						unsigned lineBreak = (wordBegin > currentLine.begin) ? wordBegin : i;
						// All characters after lineBreak and before i must be shifted to the left
						const double offset = characters[lineBreak].x;
						for (unsigned j = lineBreak; j < i; ++j) characters[j].x -= offset;
						// Finish the current line
						startNewLine(lines, currentLine, wordBegin, lineHeight, lineBreak);
						continue; // check the current letter again!
					}
				}
				if (isSpace && parseMode == Text::ParseMode::WORD_BY_WORD)
					wordBegin = i + 1;
			}
			++i;
		}
		// End the current line
		currentLine.end = static_cast<unsigned>(characters.size());
		lines.push_back(currentLine);
		// Compute max line width
		double maxWidth = 0.0;
		for (Text::Line& line : lines) {
			// width is (x + right) for the last visible character
			double width = 0.0;
			for (unsigned j = line.end; j > line.begin; --j) {
				const Text::Character& character = characters[j - 1];
				if (!isWhiteSpace(character.codepoint)) {
					width = character.x + font.getGlyph(character.codepoint).right;
					break;
				}
			}
			// Temporarily store width of each line in offsetX, s.t. we dont need to 
			// introduce a new variable for each line
			if (alignment != AlignmentHorizontal::LEFT) line.offsetX = width;
			maxWidth = std::max(maxWidth, width);
		}
		// Compute line offsets
		if (alignment == AlignmentHorizontal::CENTER) {
			for (Text::Line& line : lines) line.offsetX = (maxWidth - line.offsetX) / 2.0;
		}
		else if (alignment == AlignmentHorizontal::RIGHT) {
			for (Text::Line& line : lines) line.offsetX = maxWidth - line.offsetX;
		}
		// Construct and return Layout
		return Text::Layout{ std::move(characters), std::move(lines), maxWidth };
	}

	/// Helper function that creates a text model from a layout and font
	static Model computeTextModel(const Text::Layout& layout, const Font& font)
	{
		std::vector<Vec4f> vertices;
		std::vector<unsigned int> indices;
		vertices.reserve(layout.characters.size() * 4);
		indices.reserve(layout.characters.size() * 6);
		for (const Text::Line& line : layout.lines) {
			for (unsigned i = line.begin; i < line.end; i++) {
				const Text::Character& character = layout.characters[i];
				if (!isWhiteSpace(character.codepoint)) {
					// Push indices for two triangles
					const unsigned int first = static_cast<unsigned int>(vertices.size());
					indices.insert(indices.end(), { first, first + 1, first + 2, first + 2, first + 3, first });
					// Push four vertices
					Glyph glyph = font.getGlyph(character.codepoint);
					const float bottom = static_cast<float>(glyph.bottom + line.baselineY);
					const float top = static_cast<float>(glyph.top + line.baselineY);
					const float left = static_cast<float>(character.x + glyph.left + line.offsetX);
					const float right = static_cast<float>(character.x + glyph.right + line.offsetX);
					vertices.push_back(Vec4f(left, bottom, static_cast<float>(glyph.texLeft), static_cast<float>(glyph.texBottom)));
					vertices.push_back(Vec4f(left, top, static_cast<float>(glyph.texLeft), static_cast<float>(glyph.texTop)));
					vertices.push_back(Vec4f(right, top, static_cast<float>(glyph.texRight), static_cast<float>(glyph.texTop)));
					vertices.push_back(Vec4f(right, bottom, static_cast<float>(glyph.texRight), static_cast<float>(glyph.texBottom)));
				}
			}
		}
		// Create layout and model
		VertexBufferLayout vertexBufferLayout;
		vertexBufferLayout.push<Vec2f>(1);
		vertexBufferLayout.push<Vec2f>(1);
		Mesh mesh(vertexBufferLayout, VertexBuffer(vertices), IndexBuffer(indices));
		return Model(std::move(mesh));
	}

	Text::Text(const std::string& text, const Font& font, double fontSize, double maxLineWidth, double lineHeightMultiplier, ParseMode parseMode, AlignmentHorizontal alignment)
		: font{ font }, fontSize{ fontSize }, maxLineWidth{ maxLineWidth }, lineHeightMultiplier{ lineHeightMultiplier }, parseMode{ parseMode }, alignment{ alignment }
	{
		layout.characters = decodeUTF8(text);
		recompute();
	}

	std::string Text::getText(unsigned begin, unsigned end) const
	{
		std::vector<char> chars;
		end = std::min(end, static_cast<unsigned>(layout.characters.size()));
		for (unsigned i = begin; i < end; ++i) {
			appendUnicodeCharacter(chars, layout.characters[i].codepoint);
		}
		return std::string(chars.begin(), chars.end());
	}

	double Text::getBottom() const
	{
		if (layout.lines.empty()) return 0.0;
		return (layout.lines.back().baselineY + font.getDescender()) * fontSize;
	}

	void Text::setText(const std::string& text, bool recompute)
	{
		layout = Layout{ decodeUTF8(text) };
		needRecompute = true;
		if (recompute) this->recompute();
	}

	void Text::setMaxLineWidth(double maxLineWidth, bool recompute)
	{
		if (this->maxLineWidth != maxLineWidth) {
			this->maxLineWidth = maxLineWidth;
			needRecompute = true;
		}
		if (needRecompute && recompute) this->recompute();
	}

	void Text::setFontSize(double fontSize, bool recompute)
	{
		if (this->fontSize != fontSize) {
			this->fontSize = fontSize;
			needRecompute = true;
		}
		if (needRecompute && recompute) this->recompute();
	}

	void Text::setFont(const Font& font, bool recompute)
	{
		if (this->font != font) {
			this->font = font;
			needRecompute = true;
		}
		if (needRecompute && recompute) this->recompute();
	}

	void Text::setLineHeightMultiplier(double lineHeightMultiplier, bool recompute)
	{
		if (this->lineHeightMultiplier != lineHeightMultiplier) {
			this->lineHeightMultiplier = lineHeightMultiplier;
			needRecompute = true;
		}
		if (needRecompute && recompute) this->recompute();
	}

	void Text::setParseMode(ParseMode parseMode, bool recompute)
	{
		if (this->parseMode != parseMode) {
			this->parseMode = parseMode;
			needRecompute = true;
		}
		if (needRecompute && recompute) this->recompute();
	}

	void Text::setAlignment(AlignmentHorizontal alignment, bool recompute)
	{
		if (this->alignment != alignment) {
			this->alignment = alignment;
			needRecompute = true;
		}
		if (needRecompute && recompute) this->recompute();
	}

	void Text::recompute()
	{
		layout = computeTextLayout(std::move(layout.characters), font, parseMode, alignment, lineHeightMultiplier, maxLineWidth / fontSize);
		model = computeTextModel(layout, font);
		needRecompute = false;
	}

	unsigned int EditableText::getLineNumber(unsigned int characterIndex) const
	{
		for (unsigned int i = 0; i < layout.lines.size(); ++i) {
			if (characterIndex < layout.lines[i].end) return i;
		}
		return static_cast<unsigned>(layout.lines.size()) - 1;
	}

	double EditableText::computeCursorX(unsigned characterIndex, const Line& line) const
	{
		if (characterIndex < line.end) return line.offsetX + layout.characters[characterIndex].x;
		if (line.begin == line.end) return line.offsetX; // empty line
		const Character& last = layout.characters[line.end - 1];
		return line.offsetX + last.x + (isNewline(last.codepoint) ? 0.0 : font.getGlyph(last.codepoint).advance);
	}

	double EditableText::computeLineY(const Line& line) const
	{
		return line.baselineY + (font.getDescender() + font.getAscender() - font.getLineHeight() * lineHeightMultiplier) / 2.0;
	}

	EditableText::SelectionBox EditableText::computeSelectionBox(unsigned startCharacterIndex, unsigned endCharacterIndex, const Line& line) const
	{
		const double left = computeCursorX(startCharacterIndex, line);
		const double right = computeCursorX(endCharacterIndex, line);
		double bottom = computeLineY(line);
		SelectionBox result{};
		result.position = Vec2f(static_cast<float>(left * fontSize), static_cast<float>(bottom * fontSize));
		result.size = Vec2f(static_cast<float>((right - left) * fontSize), static_cast<float>(getLineHeight()));
		return result;
	}

	Vec2f EditableText::computeCursorPosition(unsigned characterIndex) const
	{
		const Line& line = layout.lines[getLineNumber(characterIndex)];
		return Vec2f(static_cast<float>(computeCursorX(characterIndex, line)), static_cast<float>(computeLineY(line)));
	}

	unsigned EditableText::findWordEnd() const
	{
		const auto& characters = layout.characters;
		unsigned index = cursorPosIndex;
		if (index < characters.size() && isNewline(characters[index].codepoint)) return index + 1;
		while (index < characters.size() && isAlphaNumeric(characters[index].codepoint)) ++index;
		while (index < characters.size() && !isAlphaNumeric(characters[index].codepoint) && !isNewline(characters[index].codepoint)) ++index;
		return index;
	}

	unsigned EditableText::findWordBegin() const
	{
		if (cursorPosIndex == 0) return 0;
		const auto& characters = layout.characters;
		unsigned index = cursorPosIndex - 1;
		// Directly after a line break: only go back over the line break
		if (isNewline(characters[index].codepoint)) return index;
		// Skip spaces and punctuation before the cursor, but stop at a line break
		while (index > 0 && !isAlphaNumeric(characters[index].codepoint) && !isNewline(characters[index].codepoint)) --index;
		// Dont skip a newline
		if (isNewline(characters[index].codepoint)) return index + 1;
		// Go to the beginning of the word
		while (index > 0 && isAlphaNumeric(characters[index - 1].codepoint)) --index;
		return index;
	}

	bool EditableText::deleteSelection()
	{
		if (!isSelecting()) return false;
		deleteCharacters(std::min(cursorPosIndex, selectionIndex), std::max(cursorPosIndex, selectionIndex));
		return true;
	}

	EditableText::EditableText(const std::string& text, const Font& font, double fontSize, double maxLineWidth, float cursorWidth, double lineHeightMultiplier, ParseMode parseMode, AlignmentHorizontal alignment)
		: Text(text, font, fontSize, maxLineWidth, lineHeightMultiplier, parseMode, alignment), cursorWidth(cursorWidth)
	{
		setCursorPos(0);
	}

	void EditableText::setCursorPos(unsigned int characterIndex, bool moveSelection)
	{
		cursorPosIndex = std::min(characterIndex, static_cast<unsigned>(layout.characters.size()));
		cursorPos = computeCursorPosition(cursorPosIndex);
		if (moveSelection) {
			setSelectionIndexToCursor();
		}
	}

	void EditableText::computeCursorPosFromMousePos(Vec2d mousePos, bool moveSelection)
	{
		mousePos = mousePos / fontSize;
		// Above the text: go to the beginning
		if (mousePos.y > layout.lines[0].baselineY + font.getAscender()) {
			setCursorPos(0, moveSelection);
			return;
		}
		// Find line
		const double descender = font.getDescender();
		unsigned lineNumber = 0;
		while (lineNumber < layout.lines.size() && mousePos.y < layout.lines[lineNumber].baselineY + descender) ++lineNumber;
		// Below the text: go to the end
		if (lineNumber == layout.lines.size()) {
			setCursorPos(static_cast<unsigned>(layout.characters.size()), moveSelection);
			return;
		}
		// line.end already belongs to the next line, except in the last line
		const Line& line = layout.lines[lineNumber];
		const bool isLastLine = lineNumber + 1 == layout.lines.size();
		const unsigned lastIndex = isLastLine ? line.end : line.end - 1;
		// Find the closest cursor position
		unsigned index = line.begin;
		while (index < lastIndex && mousePos.x >(computeCursorX(index, line) + computeCursorX(index + 1, line)) / 2.0) ++index;
		setCursorPos(index, moveSelection);
	}

	void EditableText::moveCursorToLeft(bool moveSelection)
	{
		if (cursorPosIndex != 0) setCursorPos(cursorPosIndex - 1, moveSelection);
		if (moveSelection) setSelectionIndexToCursor();
	}

	void EditableText::moveCursorToRight(bool moveSelection)
	{
		if (cursorPosIndex != layout.characters.size()) setCursorPos(cursorPosIndex + 1, moveSelection);
		if (moveSelection) setSelectionIndexToCursor();
	}

	void EditableText::moveCursorToLeftWordBeginning(bool moveSelection)
	{
		setCursorPos(findWordBegin(), moveSelection);
	}

	void EditableText::moveCursorToRightWordEnd(bool moveSelection)
	{
		setCursorPos(findWordEnd(), moveSelection);
	}

	std::vector<EditableText::SelectionBox> EditableText::getSelectionBoxes() const
	{
		std::vector<SelectionBox> result;
		// Start with the lower of the two indices
		unsigned startIndex = std::min(static_cast<unsigned>(layout.characters.size()), std::min(cursorPosIndex, selectionIndex));
		unsigned endIndex = std::min(static_cast<unsigned>(layout.characters.size()), std::max(cursorPosIndex, selectionIndex));
		if (startIndex == endIndex) return result;
		// Go through all lines. Exit early when we hit endIndex.
		for (const Line& line : layout.lines) {
			if (line.begin >= endIndex) break;
			if (line.end > startIndex)
				result.push_back(computeSelectionBox(std::max(line.begin, startIndex), std::min(line.end, endIndex), line));
		}
		return result;
	}

	void EditableText::inputAtCursor(Unicode codepoint)
	{
		deleteSelection();
		layout.characters.insert(layout.characters.begin() + cursorPosIndex, { codepoint, 0.0 });
		recompute();
		setCursorPos(cursorPosIndex + 1);
		setSelectionIndexToCursor();
	}

	void EditableText::inputAtCursor(const std::string & text)
	{
		deleteSelection();
		const std::vector<Character> newCharacters = decodeUTF8(text);
		layout.characters.insert(layout.characters.begin() + cursorPosIndex, newCharacters.begin(), newCharacters.end());
		cursorPosIndex += static_cast<unsigned>(newCharacters.size());
		recompute(); // also updates the cursor position
		setSelectionIndexToCursor();
	}

	void EditableText::deleteCharacters(unsigned int beginIndex, unsigned int endIndex)
	{
		endIndex = std::min(endIndex, static_cast<unsigned>(layout.characters.size()));
		if (beginIndex >= endIndex) return;
		if (cursorPosIndex >= endIndex) cursorPosIndex -= endIndex - beginIndex;
		else if (cursorPosIndex > beginIndex) cursorPosIndex = beginIndex;
		layout.characters.erase(layout.characters.begin() + beginIndex, layout.characters.begin() + endIndex);
		recompute();
		setSelectionIndexToCursor();
	}

	void EditableText::deleteCharacterBeforeCursor()
	{
		if (!deleteSelection() && cursorPosIndex > 0) {
			deleteCharacters(cursorPosIndex - 1, cursorPosIndex);
		}
	}

	void EditableText::deleteWordBeforeCursor()
	{
		if (!deleteSelection()) deleteCharacters(findWordBegin(), cursorPosIndex);
	}

	void EditableText::deleteCharacterAfterCursor()
	{
		if (!deleteSelection() && cursorPosIndex < layout.characters.size()) {
			deleteCharacters(cursorPosIndex, cursorPosIndex + 1);
		}
	}

	void EditableText::deleteWordAfterCursor()
	{
		if (!deleteSelection()) deleteCharacters(cursorPosIndex, findWordEnd());
	}

	std::string EditableText::getSelectedText() const
	{
		return getText(
			std::min(cursorPosIndex, selectionIndex), 
			std::max(cursorPosIndex, selectionIndex)
		);
	}

	void EditableText::recompute()
	{
		Text::recompute(); // layout, model and needRecompute
		cursorPosIndex = std::min(cursorPosIndex, static_cast<unsigned int>(layout.characters.size()));
		selectionIndex = std::min(selectionIndex, static_cast<unsigned>(layout.characters.size()));
		setCursorPos(cursorPosIndex, false);
	}

}