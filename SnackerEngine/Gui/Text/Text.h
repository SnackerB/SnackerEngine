#pragma once

#include "Gui/Text/Unicode.h"
#include "Utility/Alignment.h"
#include "Gui/Text/Font.h"
#include "Graphics/Model.h"
#include "Math/Vec.h"

#include <vector>
#include <string>
#include <limits>

namespace SnackerEngine
{

	class Text
	{
	public:
		/// Structs used for computing character positions
		struct Character
		{
			Unicode codepoint{};
			/// Where the letter starts in its line
			double x = 0.0;
		};
		struct Line
		{
			double baselineY = 0.0;
			/// Offset used for x alignment of lines
			double offsetX = 0.0;
			/// Indices into the character vector. The line is [begin, end).
			unsigned begin = 0;
			unsigned end = 0;
		};
		struct Layout
		{
			std::vector<Character> characters{};
			std::vector<Line> lines{ Line{} };
			double width = 0.0;
		};

		/// Enum for deciding how a text is constructed
		enum class ParseMode
		{
			WORD_BY_WORD,	/// The parser tries to not split words and moves them to the next line if they are too long
			CHARACTERS,		/// The parser does not care about words and just parses each character
			SINGLE_LINE,	/// Same as characters, but only breaks lines at '\n'
		};
	protected:
		Layout layout;
		Model model{};
		Font font{};
		double fontSize = 0.0; // in pt
		double maxLineWidth = std::numeric_limits<double>::infinity(); // in pt
		double lineHeightMultiplier = 1.0;
		ParseMode parseMode = ParseMode::WORD_BY_WORD;
		AlignmentHorizontal alignment = AlignmentHorizontal::LEFT;
		/// Whether the model needs a recompute. Helper for making the setters foolproof.
		bool needRecompute = false;
	public:
		/// Default constructor
		Text() = default;
		Text(const std::string& text, const Font& font, double fontSize, double maxLineWidth = std::numeric_limits<double>::infinity(), double lineHeightMultiplier = 1.0, ParseMode parseMode = ParseMode::WORD_BY_WORD, AlignmentHorizontal alignment = AlignmentHorizontal::LEFT);
		virtual ~Text() = default;
		Text(const Text&) = default;
		Text(Text&&) = default;
		Text& operator=(const Text&) = default;
		Text& operator=(Text&&) = default;
		/// Getters. All lengths are in pt.
		const Font& getFont() const { return font; }
		double getFontSize() const { return fontSize; }
		double getMaxLineWidth() const { return maxLineWidth; }
		double getTextWidth() const { return layout.width * fontSize; }
		double getTextHeight() const { return getTop() - getBottom(); }
		double getLineHeight() const { return font.getLineHeight() * lineHeightMultiplier * fontSize; }
		Vec2d getTextSize() const { return Vec2d(getTextWidth(), getTextHeight()); }
		/// Returns the text, UTF-8 encoded. Note: This computes the text from layout.characters.
		std::string getText() const { return getText(0, static_cast<unsigned>(layout.characters.size())); }
		/// Returns the characters in [begin, end)
		std::string getText(unsigned begin, unsigned end) const;
		const Model& getModel() const { return model; }
		ParseMode getParseMode() const { return parseMode; }
		AlignmentHorizontal getAlignment() const { return alignment; }
		/// Returns the y coordinate of the top of the text (in pt)
		/// The 0 coordinate is the baseline of the first character
		double getTop() const { return font.getAscender() * fontSize; }
		/// Returns the y coordinate of the bottom of the text (in pt)
		/// The 0 coordinate is the baseline of the first character
		double getBottom() const;
		/// Returns the x coordinate of the left-most point in the text (in pt)
		double getLeft() const { return 0.0; }
		/// Returns the x coordinate of the right-most point in the text (in pt)
		double getRight() const { return getTextWidth(); }
		/// Returns the number of characters
		std::size_t getNumCharacters() const { return layout.characters.size(); }
		/// Note: All setters below recompute the text. To change several values at once, 
		/// set recompute to false and call recompute() at the end.
		/// Until then, sizes and positions may be wrong.
		void setText(const std::string& text, bool recompute = true);
		void setMaxLineWidth(double maxLineWidth, bool recompute = true);
		void setFontSize(double fontSize, bool recompute = true);
		void setFont(const Font& font, bool recompute = true);
		void setLineHeightMultiplier(double lineHeightMultiplier, bool recompute = true);
		void setParseMode(ParseMode parseMode, bool recompute = true);
		void setAlignment(AlignmentHorizontal alignment, bool recompute = true);
		/// Recomputes the text model
		virtual void recompute();
	};

	/// An EditableText object does everything a Text object does, but has additional member variables
	/// and functions that can be used to control the cursor position and add/remove characters
	class EditableText : public Text
	{
	public:
		/// Struct that is used as a return type for getSelectionBoxes().
		struct SelectionBox
		{
			/// position of the lower left corner of the selection box, in pt
			Vec2f position;
			/// size of the selection box, in pt
			Vec2f size;
		};
	private:
		/// Index of the character which currently comes after the cursor
		unsigned cursorPosIndex = 0;
		/// index of one end of a text selection. Text selection goes from selectionIndex to cursorPosIndex
		unsigned selectionIndex = 0;
		/// Position of the cursor, in em
		Vec2f cursorPos{ 0.0f, 0.0f };
		float cursorWidth = 0.0f; // in em
		/// Helper function that finds the line number of the given character
		unsigned int getLineNumber(unsigned int characterIndex) const;
		/// Helper function that computes the x position (in em) of the cursor in front of the given 
		/// character. characterIndex may be at most line.end (= right edge of the line).
		double computeCursorX(unsigned characterIndex, const Line& line) const;
		/// Helper function that computes the bottom of the given line (in em)
		double computeLineBottom(const Line& line) const;
		/// Helper function used in getSelectionBoxes(), which computes the selection box for two
		/// characters [startCharacterIndex, endCharacterIndex) in the same line. It assumes the range
		/// is not empty.
		SelectionBox computeSelectionBox(unsigned startCharacterIndex, unsigned endCharacterIndex, const Line& line) const;
		/// Helper function that computes the cursor position (in em) in front of the given character.
		/// characterIndex may be at most characters.size() (= end of the text).
		Vec2f computeCursorPosition(unsigned characterIndex) const;
		/// Helper function that finds the character index where the current word ends (to the right of cursorPosIndex). 
		/// This is the index up to which Ctrl+Right moves and Ctrl+Delete deletes (exclusive).
		unsigned findWordEnd() const;
		/// Helper function that finds the character index where the current word begins (starting from cursorPosIndex).
		/// This is the index up to which Ctrl+Left moves and Ctrl+Backspace deletes.
		unsigned findWordBegin() const;
		/// Helper function that deletes the current selection. Returns false if nothing was selected.
		bool deleteSelection();
		/// Helper function for inputAtCursor() that inserts a vector of characters at the current cursorPos
		void insertAtCursor(const std::vector<Character>& newCharacters);
	public:
		EditableText() = default;
		EditableText(const std::string& text, const Font& font, double fontSize, double maxLineWidth, float cursorWidth, double lineHeightMultiplier = 1.0, ParseMode parseMode = ParseMode::WORD_BY_WORD, AlignmentHorizontal alignment = AlignmentHorizontal::LEFT);
		/// Sets the cursor position
		/// index: index of the unicode character in front of which the cursor is shown. Indices start at zero
		/// If moveSelection is set to false, a selection will be made/changed (eg. use when pressing shift)
		void setCursorPos(unsigned int characterIndex, bool moveSelection = true);
		/// Sets the cursor position to be as close as possible to the given 2D (mouse) position
		/// If moveSelection is set to false, a selection will be made/changed (eg. use when holding down the mouse)
		void computeCursorPosFromMousePos(Vec2d mousePos, bool moveSelection = true);
		/// Moves the cursor one character to the left
		/// If moveSelection is set to false, a selection will be made/changed (eg. use when pressing shift)
		void moveCursorToLeft(bool moveSelection = true);
		/// Moves the cursor one character to the right
		/// If moveSelection is set to false, a selection will be made/changed (eg. use when pressing shift)
		void moveCursorToRight(bool moveSelection = true);
		/// Moves the cursor to the beginning of the current/last word
		/// If moveSelection is set to false, a selection will be made/changed (eg. use when pressing shift)
		void moveCursorToLeftWordBeginning(bool moveSelection = true);
		/// Moves the cursor to the end of the current/next word. 
		/// If moveSelection is set to false, a selection will be made/changed (eg. use when pressing shift)
		void moveCursorToRightWordEnd(bool moveSelection = true);
		/// Sets the selectionIndex to the cursorPosIndex
		void setSelectionIndexToCursor() { selectionIndex = cursorPosIndex; }
		/// Computes and returns a vector of selection boxes using the current selection.
		/// Lengths are in pt.
		std::vector<SelectionBox> getSelectionBoxes() const;
		/// Returns the lower left corner of the cursor, in pt.
		Vec2f getCursorPos() const { return Vec2f(cursorPos.x - cursorWidth, cursorPos.y) * static_cast<float>(fontSize); }
		/// Inputs a unicode character at the current cursor position. If a selection
		/// was made, it is replaced by the character instead.
		void inputAtCursor(Unicode codepoint) { insertAtCursor({ { codepoint } }); }
		/// Inputs the given UTF-8 encoded string at the current cursor position. If a selection
		/// was made, it is replaced by the string instead.
		void inputAtCursor(const std::string& text);
		/// Inputs the 'line break' or 'newline' unicode character at the current cursor position
		void inputNewlineAtCursor() { inputAtCursor(getNewlineCodepoint()); }
		/// Deletes all characters in [beginIndex, endIndex)
		void deleteCharacters(unsigned int beginIndex, unsigned int endIndex);
		/// Deletes the character before the current cursor pos. 
		/// If something is selected, this is deleted instead
		void deleteCharacterBeforeCursor();
		/// Deletes the complete word before the current cursor pos.
		/// If something is selected, this is deleted instead
		void deleteWordBeforeCursor();
		/// Deletes the character after the current cursor pos. 
		/// If something is selected, this is deleted instead
		void deleteCharacterAfterCursor();
		/// Deletes the complete word after the current cursor pos.
		/// If something is selected, this is deleted instead
		void deleteWordAfterCursor();
		/// Returns the size of the cursor. Lengths are in pt.
		Vec2f getCursorSize() const { return Vec2f(getCursorWidth(), getCursorHeight()); }
		float getCursorWidth() const { return cursorWidth * static_cast<float>(fontSize); }
		float getCursorHeight() const { return static_cast<float>(getLineHeight()); }
		/// Returns the currently selected text
		std::string getSelectedText() const;
		/// Sets the cursor width (in em)
		void setCursorWidth(float cursorWidth) { this->cursorWidth = cursorWidth; }
		/// Returns true if the selectionIndex is different from the cursor index, ie. if a selection
		/// selecting > 0 characters is currently active
		bool isSelecting() const { return cursorPosIndex != selectionIndex; }
		/// Recomputes the text model
		void recompute() override;
	};

}