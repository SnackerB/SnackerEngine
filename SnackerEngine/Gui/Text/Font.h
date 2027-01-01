#pragma once

#include "Graphics/Texture.h"
#include "Gui/Text/Unicode.h"
#include "Gui/Text/Glyph.h"

#include <string>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace SnackerEngine
{

	/// Forward declaration of FontData: the data shared by all copies of a font
	struct FontData;

	class Font
	{
	private:
		friend class AssetManager;
		std::shared_ptr<FontData> data{ nullptr };
		FontData& getFontData() const;
		/// path to the default font (relative to resource directory)
		static constexpr std::string_view defaultPath{ "fonts/arial.ttf" };
		/// The default FontData that is used instead of invalid fonts.
		inline static std::shared_ptr<FontData> defaultData{ nullptr };
		/// Map storing loaded fonts to avoid loading a font again that is already in use.
		inline static std::unordered_map<std::string, std::weak_ptr<FontData>> loadedData{};
		/// Whether new fonts are loaded persistently (get put into persistentFonts)
		inline static bool loadPersistently{ false };
		/// Vector keeping track of all fonts marked persistent
		inline static std::vector<std::shared_ptr<FontData>> persistentFonts{};
		/// Creates the default font. Is called in AssetManager::initialize().
		static void initialize();
		/// Terminates font handling. Is called in AssetManager::terminate().
		static void terminate();
		/// Helper function that looks for a loaded font. Returns nullptr if there is none
		static std::shared_ptr<FontData> findLoaded(const std::string& key);
	public:
		Font() = default;
		/// Load font from a path. The path can be relative to the resource directory, or absolute.
		explicit Font(const std::string& path);
		/// Returns the glyph with the given codepoint
		Glyph getGlyph(Unicode codepoint) const;
		/// Returns the advance distance between two specific glyphs (kerning)
		double getAdvance(Unicode first, Unicode second) const;
		/// Returns the pixel range of this font
		double getPixelRange() const;
		/// Returns true if this font is valid and corresponds to a msdf texture on the GPU
		bool isValid() const;
		/// Comparison of two fonts
		bool operator==(const Font& other) const = default;
		/// Decides whether new fonts are loaded persistently from now on.
		static void setLoadPersistently(bool persistent) { loadPersistently = persistent; }
		/// Returns the dimensions of the msdf texture
		Vec2i getMsdfDims() const;
		/// Returns the distance between the baselines of two lines, relative to the font size.
		/// This is the letter height (ascender - descender) plus the line gap of the font.
		double getLineHeight() const;
		/// Returns the ascender height, relative to the font size.
		double getAscender() const;
		/// Returns the descender height, relative to the font size.
		double getDescender() const;
		/// Returns the msdf texture
		Texture getMsdfTexture() const;
	};
	
	bool isOfType(const nlohmann::json& json, JsonTag<Font> tag);
	Font parseJson(const nlohmann::json& json, JsonTag<Font> tag);
}