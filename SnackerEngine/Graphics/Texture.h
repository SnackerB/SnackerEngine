#pragma once

#include "Math/Vec.h"
#include "Utility/Buffer.h"
#include "Utility/Json.h"
#include "Graphics/TextureFormat.h"
#include "Graphics/TextureDataBuffer.h"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <array>

namespace SnackerEngine
{

	/// Forward declaration of TextureData: the data shared by all copies of a texture
	struct TextureData;

	/// Implemented texture types
	enum class TextureType { TEXTURE2D, CUBEMAP };

	class Texture {
		friend class AssetManager;
		friend class FrameBuffer;
		std::shared_ptr<TextureData> data{ nullptr };
		const TextureData& getTextureData() const;
		/// path to the default texture (relative to resource directory)
		static constexpr std::string_view defaultPath{ "textures/special/missing.png" };
		/// The default TextureData that is used instead of invalid textures.
		inline static std::shared_ptr<TextureData> defaultData2D{ nullptr };
		inline static std::shared_ptr<TextureData> defaultDataCubemap{ nullptr };
		/// Map storing loaded textures to avoid loading a texture again that is already in use.
		/// The keys are the texture path, and for textures without mipmaps, path + "|nomip"
		/// For cubemaps loaded from files: all six paths, separated by '|' (optionally + "|nomip").
		inline static std::unordered_map<std::string, std::weak_ptr<TextureData>> loadedData;
		/// Vector keeping track of all loaded and generated textures.
		inline static std::vector<std::weak_ptr<TextureData>> allTextures;
		/// Returns the ID of the texture on the GPU
		unsigned int getTextureID() const;
		/// Creates the default textures. Is called in AssetManager::initialize().
		static void initialize();
		/// Terminates texture handling. Is called in AssetManager::terminate().
		static void terminate();
		/// Helper constructor
		explicit Texture(std::shared_ptr<TextureData> data)
			: data{ std::move(data) } {}
		/// Helper function that computes the key for loadedData
		static std::string getKey(const std::string& name, bool mip) { return mip ? name : name + "|nomip"; }
		/// Helper function that looks for a loaded texture. Returns nullptr if there is none
		static std::shared_ptr<TextureData> findLoaded(const std::string& key);
		/// Helper function that creates an empty texture on the GPU
		static std::shared_ptr<TextureData> create(const Vec2i& size, TextureFormat format, bool mip, TextureType type, const std::string& name = "");		
	public:
		Texture();
		/// Loads a 2D texture from a file. Mipmaps are smaller copies of the image. Use mip = true if the texture can be
		/// shown much smaller than its real size (e.g. on 3D objects), otherwise it flickers. Use mip = false if it's always
		/// shown at about its real size or larger. Mipmaps need about 1/3 more memory.
		/// The file can be relative to the resource directory, or absolute.
		static Texture load2D(const std::string& path, bool mip = true);
		/// Loads a 2D texture from a buffer. The buffer should contain raw data as if it was read from a file.
		/// The name is only used for messages and for the list of all textures
		static Texture load2DFromRawData(ConstantBufferView buffer, const std::string& name = "", bool mip = true);
		/// Creates an empty 2D texture with the given size and format.
		static Texture create2D(const Vec2i& size, TextureFormat format = TextureFormat::RGB8, bool mip = true);
		/// Creates a 2D texture from the given TextureDataBuffer
		static Texture create2D(const TextureDataBuffer& buffer, bool mip = true);
		/// Loads a cubemap from six square images. Order: right (+x), left (-x), top (+y), bottom (-y), front (+z), back (-z).
		static Texture loadCubemap(const std::array<std::string, 6>& paths, bool mip = true);
		/// Creates an empty cubemap texture with the given size and format.
		static Texture createCubemap(int size, TextureFormat format = TextureFormat::RGB8, bool mip = true);
		/// Creates a cubemap from six square TextureDataBuffers, in the same order as in loadCubemap().
		static Texture createCubemap(const std::array<TextureDataBuffer, 6>& sides, bool mip = true);
		/// Getters
		TextureType getType() const;
		TextureFormat getFormat() const;
		Vec2i getSize() const;
		int getWidth() const;
		int getHeight() const;
		/// Checks whether this texture is valid and corresponds to actual data on the GPU
		bool isValid() const { return data != nullptr && data != defaultData2D && data != defaultDataCubemap; }
		/// Binds this texture to the given slot
		void bind(unsigned int slot = 0) const;
		/// Unbinds the texture in the slot that was used last
		static void unbind();
		/// Unbinds the texture in the given slot
		static void unbind(unsigned int slot);
		/// Fills a part of this texture, starting at the given offset. The format must match.
		/// Returns false if something went wrong.
		bool fill2D(const TextureDataBuffer& buffer, const Vec2i& offset = Vec2i{});
		/// Fills this cubemap. Format and size must match. Returns false if something went wrong.
		bool fillCubemap(const std::array<TextureDataBuffer, 6>& sides);
		/// Transfers the data from the GPU to the CPU, creating a 2D TextureDataBuffer.
		/// This is slow and should not be called every frame, only when it is necessary.
		TextureDataBuffer getTextureDataBuffer2D(unsigned int mipLevel = 0) const;
		/// Writes this texture to a file. Path can be relative to the resource directory, or absolute.	
		bool writeToFile(const std::string& path) const;
		/// Copies one texture into another texture with a given offset. Returns false if something went wrong.
		static bool copyTexture2D(const Texture& source, Texture& target, const Vec2i& offset = Vec2i{});
	};

	bool isOfType(const nlohmann::json& json, JsonTag<Texture> tag);
	Texture parseJson(const nlohmann::json& json, JsonTag<Texture> tag);

}