#include "Graphics/GLObject.h"
#include "Graphics/Texture.h"
#include "Utility/Json.h"
#include "Graphics/TextureDataBuffer.h"
#include "Core/Log.h"
#include "Core/Engine.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <msdfgen.h>

namespace SnackerEngine
{

	/// The data shared by all copies of a texture
	struct TextureData
	{
		/// The texture on the GPU
		GLObject glObject{ GLObject::Type::TEXTURE, 0 };
		/// The type of the texture (2D or cubemap)
		TextureType type{ TextureType::TEXTURE2D };
		/// The texture format
		TextureFormat format{};
		/// Size of the texture in pixels (for cubemaps: the size of each side)
		Vec2i size{};
		/// If true, the texture has mipmaps, which must be created again whenever the pixels change
		bool mip{ true };
		/// Path relative to the resource folder, or the given name. For cubemaps loaded from files: all six paths, separated by '|'.
		/// Empty for textures created by code
		std::string name{};
	};

	unsigned int Texture::getTextureID() const
	{
		if (data) return data->glObject.getID();
		// Use the default texture if this texture could not be loaded
		if (defaultData) return defaultData->glObject.getID();
		return 0;
	}

	void Texture::initialize()
	{
		// Load default texture!
		defaultData = Texture(std::string(defaultPath)).data;
		if (!defaultData) errorLogger << LOGGER::BEGIN << "Could not load default texture." << LOGGER::ENDL;
	}

	void Texture::terminate()
	{
		loadedData.clear();
		allTextures.clear();
		defaultData = nullptr;
	}

	//======================================================================================================
	// Helper functions for extracting GLenums
	//======================================================================================================
	
	/// Helper function that translates the TextureFormat into a Format enum
	GLenum getFormatGL(TextureFormat format)
	{
		switch (format)
		{
		case TextureFormat::R8: return GL_RED;
		case TextureFormat::RG8: return GL_RG;
		case TextureFormat::RGB8: return GL_RGB;
		case TextureFormat::RGBA8: return GL_RGBA;
		case TextureFormat::R32F: return GL_RED;
		case TextureFormat::RG32F: return GL_RG;
		case TextureFormat::RGB32F: return GL_RGB;
		case TextureFormat::RGBA32F: return GL_RGBA;
		default: return GL_RGBA;
		}
	}

	/// Helper function that translates the TextureFormat into a Type enum.
	GLenum getTypeGL(TextureFormat format)
	{
		switch (format)
		{
		case TextureFormat::R8: return GL_UNSIGNED_BYTE;
		case TextureFormat::RG8: return GL_UNSIGNED_BYTE;
		case TextureFormat::RGB8: return GL_UNSIGNED_BYTE;
		case TextureFormat::RGBA8: return GL_UNSIGNED_BYTE;
		case TextureFormat::R32F: return GL_FLOAT;
		case TextureFormat::RG32F: return GL_FLOAT;
		case TextureFormat::RGB32F: return GL_FLOAT;
		case TextureFormat::RGBA32F: return GL_FLOAT;
		default: return GL_UNSIGNED_BYTE;
		}
	}

	/// Helper function that translates the TextureFormat into a InternalFormat enum.
	GLenum getInternalFormatGL(TextureFormat format)
	{
		switch (format)
		{
		case TextureFormat::R8: return GL_R8;
		case TextureFormat::RG8: return GL_RG8;
		case TextureFormat::RGB8: return GL_RGB8;
		case TextureFormat::RGBA8: return GL_RGBA8;
		case TextureFormat::R32F: return GL_R32F;
		case TextureFormat::RG32F: return GL_RG32F;
		case TextureFormat::RGB32F: return GL_RGB32F;
		case TextureFormat::RGBA32F: return GL_RGBA32F;
		default: return GL_RGBA;
		}
	}

	std::shared_ptr<TextureData> Texture::findLoaded(const std::string& key)
	{
		auto it = loadedData.find(key);
		if (it != loadedData.end()) {
			if (auto loaded = it->second.lock()) return loaded;
		}
		// Remove entries of textures that no longer exist
		std::erase_if(loadedData, [](const auto& entry) { return entry.second.expired(); });
		return nullptr;
	}

	std::shared_ptr<TextureData> Texture::create(const Vec2i& size, TextureFormat format, bool mip, TextureType type, const std::string& name)
	{
		const bool isCubemap = type == TextureType::CUBEMAP;
		const GLenum target = isCubemap ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
		unsigned int id = 0;
		glGenTextures(1, &id);
		glBindTexture(target, id);
		// Reserve memory. A cubemap consists of six 2D images
		for (unsigned int i = 0; i < (isCubemap ? 6 : 1); ++i) {
			glTexImage2D(isCubemap ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + i : GL_TEXTURE_2D, 0, getInternalFormatGL(format),
				size.x, size.y, 0, getFormatGL(format), getTypeGL(format), nullptr);
		}
		// Set wrapping behaviour
		const GLint wrap = isCubemap ? GL_CLAMP_TO_EDGE : GL_REPEAT;
		glTexParameteri(target, GL_TEXTURE_WRAP_S, wrap);
		glTexParameteri(target, GL_TEXTURE_WRAP_T, wrap);
		glTexParameteri(target, GL_TEXTURE_WRAP_R, wrap);
		// Set filters
		if (mip) glGenerateMipmap(target);
		glTexParameteri(target, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
		glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		// Create TextureData object
		auto result = std::make_shared<TextureData>(GLObject{ GLObject::Type::TEXTURE, id }, type, format, size, mip, name);
		// Erase references to unused textures
		std::erase_if(allTextures, [](const auto& texture) { return texture.expired(); });
		// Add reference to the new texture
		allTextures.push_back(result);
#ifndef NDEBUG
		unbind();
#endif // NDEBUG
		return result;
	}

	Texture::Texture(const std::string& path, bool mip)
	{
		const std::string key = getKey(path, mip);
		data = findLoaded(key);
		if (data) return;
		auto buffer = TextureDataBuffer::loadFromFile(path);
		if (!buffer.has_value()) return;
		data = create(buffer->getSize2D(), buffer->getFormat(), mip, TextureType::TEXTURE2D, key);
		fill2D(buffer.value());
		loadedData[key] = data;
	}

	Texture::Texture(ConstantBufferView buffer, const std::string& name, bool mip)
	{
		auto textureDataBuffer = TextureDataBuffer::loadFromRawData(buffer);
		if (textureDataBuffer.has_value()) {
			data = create(
				textureDataBuffer.value().getSize2D(), textureDataBuffer.value().getFormat(),
				mip, TextureType::TEXTURE2D, name
			);
			fill2D(textureDataBuffer.value());
		}
	}

	Texture::Texture(const Vec2i& size, TextureFormat format, bool mip, TextureType type)
		: Texture()
	{
		data = create(size, format, mip, type, "");
	}

	Texture::Texture(const TextureDataBuffer& buffer, bool mip)
		: Texture()
	{
		data = create(buffer.getSize2D(), buffer.getFormat(), mip, TextureType::TEXTURE2D, "");
		fill2D(buffer);
	}

	Texture Texture::loadCubemap(const std::array<std::string, 6>& paths, bool mip)
	{
		std::string name = paths[0];
		for (std::size_t i = 1; i < 6; ++i) name += "|" + paths[i];
		const std::string key = getKey(name, mip);
		std::shared_ptr<TextureData> data = findLoaded(key);
		if (data) return Texture{ data };
		std::array<TextureDataBuffer, 6> sides;
		for (std::size_t i = 0; i < 6; ++i) {
			auto side = TextureDataBuffer::loadFromFile(paths[i]);
			if (!side.has_value()) return Texture();
			sides[i] = std::move(side.value());
		}
		data = create(sides[0].getSize2D(), sides[0].getFormat(), mip, TextureType::CUBEMAP, key);
		loadedData[key] = data;
		Texture result{ data };
		result.fillCubemap(sides);
		return result;
	}

	Texture Texture::createCubemap(const std::array<TextureDataBuffer, 6>& sides, bool mip)
	{
		std::shared_ptr<TextureData> data = create(sides[0].getSize2D(), sides[0].getFormat(), mip, TextureType::CUBEMAP, "");
		Texture result{ data };
		result.fillCubemap(sides);
		return result;
	}

	TextureType Texture::getType() const
	{
		if (data) return data->type;
		return defaultData->type;
	}

	TextureFormat Texture::getFormat() const
	{
		if (data) return data->format;
		return defaultData->format;
	}

	Vec2i Texture::getSize() const
	{
		if (data) return data->size; 
		return defaultData->size;
	}

	int Texture::getWidth() const
	{
		if (data) return data->size.x;
		return defaultData->size.x;
	}

	int Texture::getHeight() const
	{
		if (data) return data->size.y;
		return defaultData->size.y;
	}

	void Texture::bind(unsigned int slot) const
	{
		glActiveTexture(GL_TEXTURE0 + slot);
		switch (getType())
		{
		case TextureType::TEXTURE2D:
			glBindTexture(GL_TEXTURE_2D, getTextureID()); break;
		case TextureType::CUBEMAP:
			glBindTexture(GL_TEXTURE_CUBE_MAP, getTextureID());  break;
		default:
			break;
		}
	}

	void Texture::unbind()
	{
		// TODO: What to do about TEXTURE_2D vs CUBEMAP?
		glBindTexture(GL_TEXTURE_2D, 0);
		glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
	}

	void Texture::unbind(unsigned int slot)
	{
		// TODO: How to unbind at the slot?
		glBindTexture(GL_TEXTURE_2D, slot);
		glBindTexture(GL_TEXTURE_CUBE_MAP, slot);
	}

	void Texture::fill2D(const TextureDataBuffer& buffer, const Vec2i& offset)
	{
		if (!data) {
			errorLogger << LOGGER::BEGIN << "Called Texture::fill2D() on invalid texture." << LOGGER::ENDL;
			return;
		}
		if (getType() != TextureType::TEXTURE2D) {
			errorLogger << LOGGER::BEGIN << "Called Texture::fill2D() on texture of invalid type." << LOGGER::ENDL;
			return;
		}
		if (getFormat() != buffer.getFormat()) {
			errorLogger << LOGGER::BEGIN << "Format mismatch in Texture::fill2D()." << LOGGER::ENDL;
			return;
		}
		bind();
		glTexSubImage2D(
			GL_TEXTURE_2D, 0, offset.x, offset.y, buffer.getWidth(), buffer.getHeight(),
			getFormatGL(buffer.getFormat()), getTypeGL(buffer.getFormat()), buffer.getDataPtr()
		);
		if (data->mip) glGenerateMipmap(GL_TEXTURE_2D);
#ifndef NDEBUG
		unbind();
#endif // NDEBUG
	}

	void Texture::fillCubemap(const std::array<TextureDataBuffer, 6>& sides)
	{
		if (!data) {
			errorLogger << LOGGER::BEGIN << "Called Texture::fillCubemap() on invalid texture." << LOGGER::ENDL;
			return;
		}
		if (getType() != TextureType::CUBEMAP) {
			errorLogger << LOGGER::BEGIN << "Called Texture::fillCubemap() on texture of invalid type." << LOGGER::ENDL;
			return;
		}
		bool success = true;
		for (unsigned int i = 0; i < 6; ++i) {
			if (getFormat() != sides[i].getFormat()) {
				errorLogger << LOGGER::BEGIN << "Format mismatch in Texture::fillCubemap(): side " << i << "." << LOGGER::ENDL;
				success = false;
			}
			if (getSize() != sides[i].getSize2D()) {
				errorLogger << LOGGER::BEGIN << "Size mismatch in Texture::fillCubemap(): side " << i << "." << LOGGER::ENDL;
				success = false;
			}
		}
		if (!success) return;
		bind();
		for (unsigned int i = 0; i < 6; ++i) {
			// Our images start with the bottom row, but cubemaps expect the top row first
			const TextureDataBuffer side = sides[i].getVerticallyFlipped();
			glTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, 0, 0, getWidth(), getHeight(),
				getFormatGL(getFormat()), getTypeGL(getFormat()), side.getDataPtr());
		}
		if (data->mip) glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
#ifndef NDEBUG
		unbind();
#endif // NDEBUG
	}

	TextureDataBuffer Texture::getTextureDataBuffer2D(unsigned int mipLevel) const
	{
		TextureDataBuffer buffer(getFormat(), getSize());
		bind();
		glGetTexImage(GL_TEXTURE_2D, mipLevel, getFormatGL(getFormat()), getTypeGL(getFormat()), (void*)buffer.getDataPtr());
		return buffer;
	}

	bool Texture::writeToFile(const std::string& path, bool relativeToResourcePath) const
	{
		if (relativeToResourcePath) {
			std::optional<std::string> fullPath = Engine::getFullPath(path);
			if (!fullPath.has_value()) return false;
			return getTextureDataBuffer2D().writeToFile(fullPath.value());
		}
		else return getTextureDataBuffer2D().writeToFile(path);
	}

	void Texture::copyTexture2D(const Texture& source, Texture& target, const Vec2i& offset)
	{
		if (!source.data || !target.data) {
			warningLogger << LOGGER::BEGIN << "Called Texture::copyTexture2D() with an invalid texture." << LOGGER::ENDL;
			return;
		}
		if (source.getType() != TextureType::TEXTURE2D || target.getType() != TextureType::TEXTURE2D || source.getFormat() != target.getFormat()) {
			warningLogger << LOGGER::BEGIN << "Texture::copyTexture2D() needs two 2D textures with the same format." << LOGGER::ENDL;
			return;
		}
		const Vec2i size = source.getSize();
		if (offset.x < 0 || offset.y < 0 || offset.x + size.x > target.getSize().x || offset.y + size.y > target.getSize().y) {
			warningLogger << LOGGER::BEGIN << "The source doesn't fit into the target in Texture::copyTexture2D()." << LOGGER::ENDL;
			return;
		}
		glCopyImageSubData(source.getTextureID(), GL_TEXTURE_2D, 0, 0, 0, 0,
			target.getTextureID(), GL_TEXTURE_2D, 0, offset.x, offset.y, 0, size.x, size.y, 1);
		if (target.data->mip) {
			target.bind();
			glGenerateMipmap(GL_TEXTURE_2D);
#ifndef NDEBUG
			unbind();
#endif // NDEBUG
		}
	}

	bool isOfType(const nlohmann::json& json, JsonTag<Texture> tag)
	{
		if (json.is_string()) return true;
		if (json.is_array()) {
			if (json.size() != 6) return false;
			for (unsigned int i = 0; i < 6; ++i) if (!json[i].is_string()) return false;
			return true;
		}
		if (json.is_object()) {
			if (json.size() != 6) return false;
			if (!json.contains("right") || !json["right"].is_string()) return false;
			if (!json.contains("left") || !json["left"].is_string()) return false;
			if (!json.contains("top") || !json["top"].is_string()) return false;
			if (!json.contains("bottom") || !json["bottom"].is_string()) return false;
			if (!json.contains("front") || !json["front"].is_string()) return false;
			if (!json.contains("back") || !json["back"].is_string()) return false;
			return true;
		}
		return false;
	}

	Texture parseJson(const nlohmann::json& json, JsonTag<Texture> tag)
	{
		if (json.is_string()) return Texture(parseJson(json, JsonTag<std::string>{}));
		if (json.is_array()) {
			std::array<std::string, 6> paths;
			for (unsigned int i = 0; i < 6; ++i) paths[i] = parseJson(json[i], JsonTag<std::string>{});
			return Texture::loadCubemap(paths);
		}
		if (json.is_object()) {
			return Texture::loadCubemap(
				{
					parseJson(json["right"], JsonTag<std::string>{}),
					parseJson(json["left"], JsonTag<std::string>{}),
					parseJson(json["top"], JsonTag<std::string>{}),
					parseJson(json["bottom"], JsonTag<std::string>{}),
					parseJson(json["front"], JsonTag<std::string>{}),
					parseJson(json["back"], JsonTag<std::string>{})
				}
			);
		}
	}

}