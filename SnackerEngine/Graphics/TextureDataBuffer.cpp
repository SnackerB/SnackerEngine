#include "Graphics/TextureDataBuffer.h"
#include "Core/Log.h"
#include "Core/Engine.h"

#include <cstring>
#include <type_traits>

#define STB_IMAGE_IMPLEMENTATION
#include "External/stb_image/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "External/stb_image/stb_image_write.h"

namespace SnackerEngine
{

	std::size_t TextureDataBuffer::computeIndex(const Vec2i& position) const
	{
		return (static_cast<std::size_t>(position.y) * size2D.x + position.x) * format.getBytesPerPixel();
	}

	void TextureDataBuffer::setValue(std::size_t index, int value)
	{
		data[index] = static_cast<std::byte>(value);
	}

	void TextureDataBuffer::setValue(std::size_t index, float value)
	{
		std::memcpy(&data[index], &value, sizeof(float));
	}

	template<typename T>
	void TextureDataBuffer::setChannels(const Vec2i& position, std::initializer_list<T> values)
	{
#ifndef NDEBUG
		if (position.x < 0 || position.x >= size2D.x || position.y < 0 || position.y >= size2D.y) {
			warningLogger << LOGGER::BEGIN << "Tried to set pixel in TextureDataBuffer of size " << size2D << " at position " << position << ", which is out of bounds." << LOGGER::ENDL;
			return;
		}
		const bool isFloat = std::is_same_v<T, float>;
		if (values.size() != getNumberOfChannels(format) || isFloat != (getBytesPerChannel(format) == 4)) {
			warningLogger << LOGGER::BEGIN << "Tried to set pixel in TextureDataBuffer with a value that doesn't match the format!" << LOGGER::ENDL;
			return;
		}
#endif // NDEBUG
		std::size_t index = computeIndex(position);
		for (T value : values) {
			setValue(index, value);
			index += format.getBytesPerChannel();
		}
	}

	TextureDataBuffer::TextureDataBuffer(TextureFormat format, const Vec2i& size)
		: Buffer(format.getBytesPerPixel() * size.x* size.y), format{ format }, size2D{ size } {}

	std::optional<TextureDataBuffer> TextureDataBuffer::loadFromFile(const std::string& path)
	{
		std::optional<std::string> fullPath = Engine::getFullPath(path);
		if (!fullPath.has_value()) return {};
		std::optional<Buffer> buffer = Buffer::loadFromFile(fullPath.value());
		if (!buffer.has_value()) {
			warningLogger << LOGGER::BEGIN << "Could not load texture file at \"" << fullPath.value() << "\"." << LOGGER::ENDL;
			return {};
		}
		auto result = loadFromRawData(buffer.value().getBufferView());
		if (!result.has_value()) warningLogger << LOGGER::BEGIN << "This error occurred while trying to load texture file at \"" << fullPath.value() << "\"." << LOGGER::ENDL;
		return result;
	}

	std::optional<TextureDataBuffer> TextureDataBuffer::loadFromRawData(ConstantBufferView bufferView, const std::string& name)
	{
		// Important so the image gets loaded the way OpenGL expects.
		stbi_set_flip_vertically_on_load_thread(true);
		// Check whether the texture is HDR
		const int len = static_cast<int>(bufferView.size());
		bool isHDR = stbi_is_hdr_from_memory(static_cast<const stbi_uc*>(bufferView.getDataPtr()), len);
		// Try to load the texture
		int width{}, height{}, nrComponents{};
		void* data = nullptr;
		if (isHDR) {
			data = stbi_loadf_from_memory(static_cast<const stbi_uc*>(bufferView.getDataPtr()), len, &width, &height, &nrComponents, 0);
		}
		else {
			data = stbi_load_from_memory(static_cast<const stbi_uc*>(bufferView.getDataPtr()), len, &width, &height, &nrComponents, 0);
		}
		if (!data) {
			if (name.empty()) warningLogger << LOGGER::BEGIN << "Failed to load TextureDataBuffer from raw data: " << stbi_failure_reason() << LOGGER::ENDL;
			else warningLogger << LOGGER::BEGIN << "Failed to load TextureDataBuffer \"" << name << "\" from raw data: " << stbi_failure_reason() << LOGGER::ENDL;
			return {};
		}
		// Determine format
		TextureFormat format{};
		switch (nrComponents)
		{
		case 1: format = isHDR ? TextureFormat::R32F : TextureFormat::R8; break;
		case 2: format = isHDR ? TextureFormat::RG32F : TextureFormat::RG8; break;
		case 3: format = isHDR ? TextureFormat::RGB32F : TextureFormat::RGB8; break;
		case 4: format = isHDR ? TextureFormat::RGBA32F : TextureFormat::RGBA8; break;
		default:
		{
			warningLogger << LOGGER::BEGIN << "Encountered invalid nrComponents = " << nrComponents << " while trying to load TextureDataBuffer from raw data." << LOGGER::ENDL;
			stbi_image_free(data);
			return {};
		}
		}
		TextureDataBuffer result(format, Vec2i(width, height));
		std::memcpy(result.getDataPtr(), data, result.size());
		// Free data
		stbi_image_free(data);
		// Loaded successfully!
		return result;
	}

	bool TextureDataBuffer::writeToFile(std::string fullPath) const
	{
		const std::string extension = format.isFloat() ? ".hdr" : ".png";
		if (!std::filesystem::path(fullPath).has_extension()) fullPath = fullPath + extension;
		if (!fullPath.ends_with(extension)) {
			warningLogger << LOGGER::BEGIN << "Could not write texture to \"" << fullPath << "\": the file extension must be " << extension << " for this format." << LOGGER::ENDL;
			return false;
		}
		// Our images start with the bottom row, image files with the top row
		stbi_flip_vertically_on_write(true);
		unsigned int channels = format.getNumberOfChannels();
		int success = format.isFloat()
			? stbi_write_hdr(fullPath.c_str(), size2D.x, size2D.y, channels, static_cast<const float*>(getDataPtr()))
			: stbi_write_png(fullPath.c_str(), size2D.x, size2D.y, channels, getDataPtr(), size2D.x * channels);
		if (!success) warningLogger << LOGGER::BEGIN << "Could not write texture to \"" << fullPath << "\"." << LOGGER::ENDL;
		return success != 0;
	}

	TextureDataBuffer TextureDataBuffer::getVerticallyFlipped() const
	{
		TextureDataBuffer result(format, size2D);
		const std::size_t rowSize = static_cast<std::size_t>(size2D.x) * format.getBytesPerPixel();
		for (int y = 0; y < size2D.y; ++y) {
			std::memcpy(&result.data[(size2D.y - 1 - y) * rowSize], &data[y * rowSize], rowSize);
		}
		return result;
	}

	template<>
	void TextureDataBuffer::setPixel(const Vec2i& position, const int& value)
	{
		setChannels<int>(position, { value });
	}

	template<>
	void TextureDataBuffer::setPixel(const Vec2i& position, const Vec2i& value)
	{
		setChannels<int>(position, { value.x, value.y });
	}

	template<>
	void TextureDataBuffer::setPixel(const Vec2i& position, const Vec3i& value)
	{
		setChannels<int>(position, { value.x, value.y, value.z });
	}

	template<>
	void TextureDataBuffer::setPixel(const Vec2i& position, const Vec4i& value)
	{
		setChannels<int>(position, { value.x, value.y, value.z, value.w });
	}

	template<>
	void TextureDataBuffer::setPixel(const Vec2i& position, const float& value) 
	{
		setChannels<float>(position, { value });
	}

	template<>
	void TextureDataBuffer::setPixel(const Vec2i& position, const Vec2f& value)
	{
		setChannels<float>(position, { value.x, value.y });
	}

	template<>
	void TextureDataBuffer::setPixel(const Vec2i& position, const Vec3f& value)
	{
		setChannels<float>(position, { value.x, value.y, value.z });
	}

	template<>
	void TextureDataBuffer::setPixel(const Vec2i& position, const Vec4f& value)
	{
		setChannels<float>(position, { value.x, value.y, value.z, value.w });
	}

}