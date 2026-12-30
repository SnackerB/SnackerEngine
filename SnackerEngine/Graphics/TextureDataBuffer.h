#pragma once

#include "Graphics/TextureFormat.h"
#include "Math/Vec.h"
#include "Utility/Buffer.h"

#include <optional>
#include <string>
#include <initializer_list>

namespace SnackerEngine
{
	
	/// Class that works as a buffer for textureData on the CPU. 
	/// Each pixel can be modified separately
	class TextureDataBuffer : public Buffer
	{
		/// The texture format
		TextureFormat format{};
		/// Size of the buffer in pixels
		Vec2i size2D{};
		/// Helper function that computes the index of the first byte of a pixel in the buffer.
		std::size_t computeIndex(const Vec2i& position) const;
		/// Helper function that sets a value starting at the given index.
		void setValue(std::size_t index, int value);
		void setValue(std::size_t index, float value);
		/// Helper function that checks and sets all channels of a pixel
		template<typename T>
		void setChannels(const Vec2i& position, std::initializer_list<T> values);
	public:
		/// Default constructor
		TextureDataBuffer() = default;
		/// Constructs a black TextureDataBuffer (all pixels set to zero) with the given format and size.
		TextureDataBuffer(TextureFormat format, const Vec2i& size);
		/// Loads an image file from a path relative to the resource directory. 
		/// Returns an empty optional if something went wrong.
		static std::optional<TextureDataBuffer> loadFromFile(const std::string& path);
		/// Tries to load texture data from the raw data stored in the buffer, as if it was directly 
		/// read from a file. Returns an empty optional if something went wrong.
		/// The name is only for error printing if loading failed.
		static std::optional<TextureDataBuffer> loadFromRawData(ConstantBufferView bufferView, const std::string& name = "");
		/// Writes this buffer to a file: .png for normal formats, .hdr for float formats. 
		/// The extension is added if it's missing.
		bool writeToFile(std::string fullPath) const;
		/// Getters
		TextureFormat getFormat() const { return format; }
		Vec2i getSize2D() const { return size2D; }
		int getWidth() const { return size2D.x; }
		int getHeight() const { return size2D.y; }
		/// Returns the same TextureDataBuffer, but flipped vertically
		TextureDataBuffer getVerticallyFlipped() const;
		/// Sets a single pixel. The type must match the format, e.g. Vec3i for RGB8 or float for R32F.
		template<typename T>
		void setPixel(const Vec2i& position, const T& value);
	};

	/// Specializations for all supported pixel types (defined in TextureDataBuffer.cpp)
	template<> void TextureDataBuffer::setPixel(const Vec2i& position, const int& value);
	template<> void TextureDataBuffer::setPixel(const Vec2i& position, const Vec2i& value);
	template<> void TextureDataBuffer::setPixel(const Vec2i& position, const Vec3i& value);
	template<> void TextureDataBuffer::setPixel(const Vec2i& position, const Vec4i& value);
	template<> void TextureDataBuffer::setPixel(const Vec2i& position, const float& value);
	template<> void TextureDataBuffer::setPixel(const Vec2i& position, const Vec2f& value);
	template<> void TextureDataBuffer::setPixel(const Vec2i& position, const Vec3f& value);
	template<> void TextureDataBuffer::setPixel(const Vec2i& position, const Vec4f& value);

}