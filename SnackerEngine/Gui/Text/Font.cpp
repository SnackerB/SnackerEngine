
#include "Gui/Text/Font.h"
#include "Core/Log.h"
#include "Core/ResourceDirectories.h"

#include <msdfgen.h>
#include <msdfgen-ext.h>
#include <msdf-atlas-gen.h>
#include <unordered_set>
#include <filesystem>

namespace SnackerEngine
{

	/// specifies the parameters of the atlas generator
	/// 1st template argument: pixel type of buffer for individual glyphs depends on generator function
	/// 2nd template argument: number of atlas color channels
	/// 3rd template argument: function to generate bitmaps for individual glyphs
	/// 4th template argument: class that stores the atlas bitmap
	using AtlasGenerator = msdf_atlas::ImmediateAtlasGenerator<float, 3, msdf_atlas::msdfGenerator, msdf_atlas::BitmapAtlasStorage<msdf_atlas::byte, 3>>;
	using DynamicAtlas = msdf_atlas::DynamicAtlas<AtlasGenerator>;

	/// Pointer to the FreeTypeHandle object used for loading fonts
	static std::shared_ptr<msdfgen::FreetypeHandle> freeTypeLibrary;

	/// The data shared by all copies of a font
	struct FontData
	{
		// All FontData objects have a shared_ptr to the same freeTypeHandle.
		// When the last font is destructed, freeType is terminated as well!
		// Note: freetypeHandle should stay at the top of the struct, then it is destructed last.
		std::shared_ptr<msdfgen::FreetypeHandle> freetypeHandle;
		// Each font has a pointer to its own font handle. FontData deletes all copy and move
		// constructors and operators, so this pointer never gets stale. The fontHandle is destroyed
		// in the destructor of FontData.
		msdfgen::FontHandle* fontHandle{ nullptr };
		/// msdf texture
		Texture msdfTexture;
		/// File path of the font
		std::string path{};
		/// parameters used in msdf generation
		double maxCornerAngle{ 3.0 };
		double glyphScale{ 48.0 };
		double pixelRange{ 6.0 };
		double miterLimit{ 1.0 };
		/// Unicode symbol that is used as a replacement for missing/unknown characters
		Unicode missingCharacterReplacement{};
		/// msdf atlas
		DynamicAtlas dynamicAtlas{};
		/// Vector of glyphs, stores important geometry information about each glyph
		std::vector<msdf_atlas::GlyphGeometry> glyphs{};
		/// Font geometry object, used to access specific glyphs
		msdf_atlas::FontGeometry fontGeometry{ &glyphs };
		/// Set of Unicode symbols that are represented by the "missing" symbol,
		/// ie. symbols that could not be loaded with this font
		std::unordered_set<Unicode> missingCharacters{};

	private:
		/// Helper function that returns part of the font texture as a TextureDataBuffer
		TextureDataBuffer getTextureDataBufferPartial(const Vec2i& offset, const Vec2i& size);
		/// Helper function that returns the full font texture as a TextureDataBuffer
		TextureDataBuffer getTextureDataBuffer();
		/// Helper function that loads the default character set. Call for new fonts.
		void loadDefaultCharset();
		/// Helper function that adds a new glyph to the atlas. Called by getGlyph().
		/// Returns true on success
		bool addNewGlyph(Unicode codepoint);
		/// Helper function that chooses the character displayed for missing characters. Call for new fonts.
		void setupMissingCharacterReplacement();
		/// Loads already existing fontData from a file. Returns true on success. Path can be relative to
		/// resource directory or absolute.
		bool loadExistingFontData(const std::string& path);
		/// Writes this fontData to a file. Returns true on success. Path can be relative to
		/// resource directory or absolute.
		bool writeToFile(const std::string& fontDataPath);

	public:
		/// Constructor
		FontData() = default;
		/// We delete both copy and move constructors and operators, s.t. pointers never become stale
		FontData(const FontData& other) = delete;
		FontData(FontData&& other) = delete;
		FontData& operator=(const FontData& other) = delete;
		FontData& operator=(FontData&& other) = delete;
		/// Destructor
		~FontData()
		{
			if (fontHandle) msdfgen::destroyFont(fontHandle);
		}	
		/// Loads a font from a path. The path can be relative to the resource directory or absolute.
		/// To avoid recreating glyphs everytime the font is loaded, fontData can be written to a file. 
		/// The path to a stored fontData can optionally be passed to this function.
		/// Check isValid() to find out whether the loading worked.
		FontData(const std::string& path, const std::string& fontDataPath = "");
		/// Returns the requested Glyph. If the glyph wasn't loaded before, it is added to the atlas.
		Glyph getGlyph(Unicode codepoint);
		/// Whether this FontData object is valid
		bool isValid() const { return fontHandle != nullptr; }
		/// Checks whether the given codepoint is loaded
		bool isValidCodepoint(Unicode codepoint) const;
	};

	TextureDataBuffer FontData::getTextureDataBufferPartial(const Vec2i& offset, const Vec2i& size)
	{
		TextureDataBuffer buffer(TextureFormat::RGB8, size);
		msdfgen::BitmapRef<msdf_atlas::byte, 3> target(static_cast<msdf_atlas::byte*>(buffer.getDataPtr()), size.x, size.y);
		dynamicAtlas.atlasGenerator().atlasStorage().get(offset.x, offset.y, target);
		return buffer;
	}

	TextureDataBuffer FontData::getTextureDataBuffer()
	{
		// We need this to get the storage width and height.
		const msdfgen::BitmapConstRef<msdf_atlas::byte, 3> storage = dynamicAtlas.atlasGenerator().atlasStorage();
		return getTextureDataBufferPartial(Vec2i{}, Vec2i(storage.width, storage.height));
	}

	void FontData::loadDefaultCharset()
	{
		msdf_atlas::Charset charset = msdf_atlas::Charset::ASCII;
		// Latin-1: ä ö ü ß é ñ ...
		for (Unicode c = 0xa1; c <= 0xff; ++c) charset.add(c);
		// € – — ‘ ’ ‚ “ ” „ • … and two replacement symbols
		for (Unicode c : { 0x20ac, 0x2013, 0x2014, 0x2018, 0x2019, 0x201a, 0x201c, 0x201d, 0x201e, 0x2022, 0x2026, 0x25a1, 0xfffd }) charset.add(c);
		// Load a set of character glyphs:
		// The second argument can be ignored unless you mix different font sizes in one atlas.
		// In the third argument, you can specify a charset.
		// To load specific glyph indices, use loadGlyphs instead.
		fontGeometry.loadCharset(fontHandle, 1.0, charset, true, false);

		// Apply MSDF edge coloring. See edge-coloring.h for other coloring strategies.
		for (msdf_atlas::GlyphGeometry& glyph : glyphs) {
			glyph.edgeColoring(&msdfgen::edgeColoringInkTrap, maxCornerAngle, 0);
			glyph.wrapBox(glyphScale, pixelRange / glyphScale, miterLimit);
		}
		dynamicAtlas.atlasGenerator().setThreadCount(8); // Use multiple threads to speed up loading
		dynamicAtlas.add(glyphs.data(), static_cast<int>(glyphs.size()), true);
		msdfTexture = Texture::create2D(getTextureDataBuffer(), false);
	}

	bool FontData::addNewGlyph(Unicode codepoint)
	{
		if (!fontHandle) return false;
		// Load the glyph
		msdf_atlas::GlyphGeometry glyph;
		if (!glyph.load(fontHandle, fontGeometry.getGeometryScale(), codepoint)) return false;
		// Apply MSDF edge coloring. See edge-coloring.h for other coloring strategies.
		glyph.edgeColoring(&msdfgen::edgeColoringInkTrap, maxCornerAngle, 0);
		// Finalize glyph box size based on the parameters
		glyph.wrapBox(glyphScale, pixelRange / glyphScale, miterLimit);
		// Add glyphs to atlas - invokes the underlying atlas generator
		// Adding multiple glyphs at once may improve packing efficiency.
		DynamicAtlas::ChangeFlags change = dynamicAtlas.add(&glyph, 1);
		// Add glyph to fontGeometry as well so that we can look it up in the future
		fontGeometry.addGlyph(glyph);

		if (change & DynamicAtlas::RESIZED) {
			// The image has grown: create a larger texture and keep all existing letters
			const msdfgen::BitmapConstRef<msdf_atlas::byte, 3> storage = dynamicAtlas.atlasGenerator().atlasStorage();
			Texture newTexture = Texture::create2D(Vec2i(storage.width, storage.height), TextureFormat::RGB8, false);
			Texture::copyTexture2D(msdfTexture, newTexture);
			msdfTexture = newTexture;
		}
		// Put the new letter into the texture
		if (!glyph.isWhitespace()) {
			Vec2i offset{};
			Vec2i size{};
			glyph.getBoxRect(offset.x, offset.y, size.x, size.y);
			msdfTexture.fill2D(getTextureDataBufferPartial(offset, size), offset);
		}
		return true;
	}

	void FontData::setupMissingCharacterReplacement()
	{
		if (isValidCodepoint(0x25a1) || addNewGlyph(0x25a1)) missingCharacterReplacement = 0x25a1; // White square
		else if (isValidCodepoint(0xfffd) || addNewGlyph(0xfffd)) missingCharacterReplacement = 0xfffd; // Black diamond with question mark
		else if (isValidCodepoint(0x25ab) || addNewGlyph(0x25ab)) missingCharacterReplacement = 0x25ab; // White square small
		else if (isValidCodepoint(0x3f) || addNewGlyph(0x3f)) missingCharacterReplacement = 0x3f; // Question mark 
		else errorLogger << LOGGER::BEGIN << "Could not load a codepoint for replacing invalid codepoints using font \"" << path << "\"." << LOGGER::ENDL;
	}

	bool FontData::loadExistingFontData(const std::string& fontDataPath)
	{
		std::optional<nlohmann::json> data = ResourceDirectories::readJson(fontDataPath);
		if (!data.has_value()) return false;
		// Load metrics
		fontGeometry.loadMetrics(fontHandle, 1.0);
		try {
			const auto& atlas = data.value()["atlas"];
			// The file was created with other settings, so its picture doesn't fit any more
			if (atlas["size"] != glyphScale || atlas["distanceRange"] != pixelRange) return false;
			// Resize font atlas
			dynamicAtlas.atlasGenerator().resize(atlas["width"], atlas["height"]);
			// Add glyphs one by one
			for (const auto& it : data.value()["glyphs"]) {
				// Load the glyph
				Unicode codepoint = it["unicode"];
				msdf_atlas::GlyphGeometry glyph;
				if (!glyph.load(fontHandle, fontGeometry.getGeometryScale(), codepoint)) {
					warningLogger << LOGGER::BEGIN << "Could not load glyph with codepoint " << codepoint << " for font \"" << this->path << "\"." << LOGGER::ENDL;
					return false;
				}
				// Advance not matching means the font file got replaced and doesn't match anymore!
				if (std::abs(glyph.getAdvance() - it["advance"].get<double>()) > 1e-6) return false;
				glyph.edgeColoring(&msdfgen::edgeColoringInkTrap, maxCornerAngle, 0);
				// Finalize glyph box size based on the parameters
				glyph.wrapBox(glyphScale, pixelRange / glyphScale, miterLimit);
				// Add glyph to fontGeometry as well so that we can look it up in the future
				fontGeometry.addGlyph(glyph);
			}
		}
		catch (...) {
			warningLogger << LOGGER::BEGIN << "Error parsing the JSON file at " << fontDataPath << ". Falling back to default behaviour for loading font \"" << path << "\"." << LOGGER::ENDL;
			return false;
		}
		dynamicAtlas.add(glyphs.data(), static_cast<unsigned int>(glyphs.size()), true, false);
		// Load texture
		msdfTexture = Texture::load2D(fontDataPath + ".png", false);
		if (msdfTexture.isValid()) return true;
		return false;
	}

	bool FontData::writeToFile(const std::string& fontDataPath)
	{
		if (!isValid()) return false;
		std::string fullPath = ResourceDirectories::getFullPathForWriting(fontDataPath);
		bool success = msdf_atlas::exportJSON(
			&fontGeometry, 1, glyphScale, pixelRange, msdfTexture.getSize().x,
			msdfTexture.getSize().y, msdf_atlas::ImageType::MSDF, msdf_atlas::YDirection::TOP_DOWN,
			fullPath.c_str(), true
		);
		if (!success) return false;
		success = msdfTexture.writeToFile(fontDataPath + ".png");
		return success;
	}

	FontData::FontData(const std::string& path, const std::string& fontDataPath)
	{
		// Load font
		this->path = path;
		freetypeHandle = freeTypeLibrary;
		if (!freetypeHandle) return;
		std::optional<std::string> fullPath = ResourceDirectories::getFullPath(path);
		if (!fullPath.has_value()) return;
		fontHandle = msdfgen::loadFont(freetypeHandle.get(), fullPath.value().c_str());
		if (!fontHandle) {
			warningLogger << LOGGER::BEGIN << "font could not be loaded at " << path << LOGGER::ENDL;
			return;
		}
		// Try to load existing font data
		bool success = !fontDataPath.empty() && loadExistingFontData(fontDataPath);
		if (!success) {
			// Reset atlas
			glyphs.clear();
			fontGeometry = msdf_atlas::FontGeometry(&glyphs);
			dynamicAtlas = DynamicAtlas();
			// Load default charset
			loadDefaultCharset();
			if (!fontDataPath.empty()) {
				// Save the font, st. it can be loaded faster next time!
				bool success = writeToFile(fontDataPath);
				if (!success) warningLogger << LOGGER::BEGIN << "Failed to write font \"" << path << "\" to file for faster loading." << LOGGER::ENDL;
			}
		}
		setupMissingCharacterReplacement();
	}

	Glyph FontData::getGlyph(Unicode codepoint)
	{
		if (codepoint == '\t') {
			// Most fonts have no tab: use four spaces instead!
			Glyph tab = getGlyph(' ');
			tab.advance *= 4.0;
			return tab;
		}
		const msdf_atlas::GlyphGeometry* glyph = fontGeometry.getGlyph(codepoint);
		if (glyph == nullptr) {
			// The requested glyph is not in the atlas yet. Add it!
			if (missingCharacters.find(codepoint) != missingCharacters.end()) {
				// We tried to load this glyph before and it was not possible
				glyph = fontGeometry.getGlyph(missingCharacterReplacement);
			}
			// try to add the new codepoint
			else if (addNewGlyph(codepoint)) {
				// glyph was added successfully, we need to load it again
				glyph = fontGeometry.getGlyph(codepoint);
			}
			else {
				// glyph could not be loaded
				// Use the missing character replacement symbol instead and print warning
				glyph = fontGeometry.getGlyph(missingCharacterReplacement);
				missingCharacters.insert(codepoint);
				warningLogger << LOGGER::BEGIN << "Could not load codepoint " << codepoint << " from font \"" << path << "\"." << LOGGER::ENDL;
			}
		}
		if (glyph == nullptr) {
			return Glyph();
		}
		// Now we have loaded our glyph
		return Glyph(*glyph);
	}

	bool FontData::isValidCodepoint(Unicode codepoint) const
	{
		return fontGeometry.getGlyph(codepoint) != nullptr;
	}

	FontData& Font::getFontData() const
	{
		static FontData emptyFontData{};
		if (data) return *data;
		else if (defaultData) return *defaultData;
		else return emptyFontData;
	}

	/// Helper function that takes a string in the format "directory1/directory2/directory3/data.suffix" and returns
	/// a string of the format "directory1/directory2/directory3/loaded/data"
	static std::string getLoadedFontPath(const std::string& path) {
		const std::filesystem::path fontPath(path);
		return (fontPath.parent_path() / "loaded" / fontPath.stem()).generic_string();
	}

	void Font::initialize()
	{
		// Initialize freetype
		msdfgen::FreetypeHandle* handle = msdfgen::initializeFreetype();
		// Create shared ptr and set destructor to call msdfgen::deinitializeFreetype.
		if (handle) freeTypeLibrary = std::shared_ptr<msdfgen::FreetypeHandle>(handle, msdfgen::deinitializeFreetype);
		else errorLogger << LOGGER::BEGIN << "Could not initialize FreeType." << LOGGER::ENDL;
		// Load default font
		defaultData = Font(std::string(defaultPath)).data;
		if (!defaultData) warningLogger << LOGGER::BEGIN << "Failed to load default font." << LOGGER::ENDL;
	}

	void Font::terminate()
	{
		loadedData.clear();
		persistentFonts.clear();
		defaultData = nullptr;
		freeTypeLibrary = nullptr;
	}

	std::shared_ptr<FontData> Font::findLoaded(const std::string & key)
	{
		auto it = loadedData.find(key);
		if (it != loadedData.end()) {
			if (auto loaded = it->second.lock()) return loaded;
		}
		// Remove entries of fonts that no longer exist
		std::erase_if(loadedData, [](const auto& entry) { return entry.second.expired(); });
		return nullptr;
	}

	Font::Font(const std::string& path)
	{
		data = findLoaded(path);
		if (data) return;
		auto loaded = std::make_shared<FontData>(path, getLoadedFontPath(path));
		if (!loaded->isValid()) return;
		data = loaded;
		loadedData[path] = data;
		if (loadPersistently) persistentFonts.push_back(data);
	}

	Glyph Font::getGlyph(Unicode codepoint) const
	{
		return getFontData().getGlyph(codepoint);
	}

	double Font::getAdvance(Unicode first, Unicode second) const
	{
		FontData& fontData = getFontData();
		if (!fontData.fontHandle) return 0.0;
		double kerning = 0.0;
		msdfgen::getKerning(kerning, fontData.fontHandle, first, second);
		return fontData.getGlyph(first).advance + kerning * fontData.fontGeometry.getGeometryScale();
	}

	double Font::getPixelRange() const
	{
		return getFontData().pixelRange;
	}

	bool Font::isValid() const
	{
		return data != nullptr;
	}

	Vec2i Font::getMsdfDims() const
	{
		return getFontData().msdfTexture.getSize();
	}

	double Font::getLineHeight() const
	{
		return getFontData().fontGeometry.getMetrics().lineHeight;
	}

	double Font::getAscender() const
	{
		return getFontData().fontGeometry.getMetrics().ascenderY;
	}

	double Font::getDescender() const
	{
		return getFontData().fontGeometry.getMetrics().descenderY;
	}

	Texture Font::getMsdfTexture() const
	{
		return getFontData().msdfTexture;
	}

	bool isOfType(const nlohmann::json& json, JsonTag<Font> tag)
	{
		return json.is_string() && 
			(std::string(json).ends_with(".ttf") || std::string(json).ends_with(".otf") || std::string(json).ends_with(".TTF"));
	}

	Font parseJson(const nlohmann::json& json, JsonTag<Font> tag)
	{
		return Font(parseJson(json, JsonTag<std::string>{}));
	}

}