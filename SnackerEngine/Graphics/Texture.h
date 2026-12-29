#pragma once

#include "Math/Vec.h"
#include "Utility/Buffer.h"
#include "Utility/Json.h"

namespace SnackerEngine
{

	/// Forward declaration of TextureData: the data shared by all copies of a texture
	struct TextureData;

	/// Forward declaration of TextureDataBuffer. TODO
	class TextureDataBuffer;

	class Texture {
	public:
		/// Implemented texture types
		enum class TextureType { TEXTURE2D, CUBEMAP };
		/// Implemented texture formats. Each format defines which channels are present and
		/// how many bits are used per channel (8: whole numbers from 0 to 255, 32F: floats (hdr))
		enum class TextureFormat { R8, RG8, RGB8, RGBA8, R32F, RG32F, RGB32F, RGBA32F };
	private:
		friend class AssetManager;
		/// Is nullptr if the texture could not be loaded. In this case, the default texture is used
		std::shared_ptr<TextureData> data{ nullptr };
		/// path to the default texture (relative to resource directory)
		static constexpr std::string_view defaultPath{ "textures/special/missing.png" };
		/// The default TextureData that is used instead of invalid textures.
		inline static std::shared_ptr<TextureData> defaultData{ nullptr };
		/// Map storing loaded textures to avoid loading a texture again that is already in use.
		inline static std::unordered_map<std::string, std::weak_ptr<TextureData>> loadedData;
		/// Returns the ID of the texture on the GPU
		unsigned int getTextureID() const;
		/// Loads the default texture. Is called in AssetManager::initialize().
		static void initialize();
		/// Terminates texture handling. Is called in AssetManager::terminate().
		static void terminate();
	public:
		//// Default constructor
		Texture();
		/// Copy constructor and assignment operator
		Texture& operator=(const Texture& other) noexcept;
		Texture(const Texture& other) noexcept;
		/// Binds this texture to the given slot
		void bind(unsigned int slot = 0) const;
		/// Unbinds all textures
		static void unbind();
		/// Returns the size of this texture
		Vec2i getSize() const;
		/// Checks wether this texture is validand corresponds to actual data on the GPU
		bool isValid() const;
		/// returns the texture ID
		TextureID getTextureID() const { return textureID; };
		
		/// Destructor
		~Texture();
		//==================================================================================================
		/// Special constructors
		//==================================================================================================
		/// Tries to load a texture from a given path. Looks relative to the resources directory
		/// Returns the texture and true if successfull, and the missingTexture and false if not.
		static std::pair<Texture, bool> Load2D(const std::string& path, const bool& persistent = false);
		/// Tries to load a texture from a given buffer holding the raw data, as if the raw data was
		/// read from a file. The filename is necessary because of the ending of the image file. Returns
		/// the texture and true if successfull, and the missingTexture and false if not
		static std::pair<Texture, bool> Load2DFromRawData(const ConstantBufferView& buffer, const std::string& fileName);
		/// Creates a new 2D texture with the given dimensions and dataFormat. 
		static Texture Create2D(const Vec2i& dimensions,
			const TextureDataFormat& dataFormat = TextureDataFormat::RGB, const bool& mip = true);
		/// Creates a new 2D floating point (hdr) texture with the given dimensions and dataFormat. Uses a higher precision
		static Texture CreateFloat2D(const Vec2i& dimensions,
			const TextureDataFormat& dataFormat = TextureDataFormat::RGB, const bool& mip = true);
		/// Creates a new cubemap texture with the given dimensions and dataFormat. 
		static Texture CreateFloatCubemap(const Vec2i& dimensions,
			const TextureDataFormat& dataFormat = TextureDataFormat::RGB, const bool& mip = true);
		static Texture CreateFromBuffer(TextureDataBuffer& buffer, const bool& mip = true);
		//==================================================================================================
		// Functions manipulating the texture
		//==================================================================================================
		/// Fills this texture with the given data. The data must match the textures size and dataType
		void fill2D(TextureDataBuffer& textureDataBuffer, const bool& mip = true);
		/// Fills this texture with the given data, placed at a given offset vector. The data must match the textures size and dataType
		void fill2D(TextureDataBuffer& textureDataBuffer, const Vec2i& offset, const bool& mip = true);
		/// Copies one texture to another one with a given offset
		static void copyTexture2D(const Texture& source, Texture& target, const Vec2i& offset = Vec2i{});
		//==================================================================================================
		// Miscellaneous
		//==================================================================================================
		bool saveInFile(const std::string& path, const bool& relativeToResourcePath = true);
	};

	bool isOfType(const nlohmann::json& json, JsonTag<Texture> tag);
	Texture parseJson(const nlohmann::json& json, JsonTag<Texture> tag);
}