#include "Utility/Buffer.h"
#include "Utility/base64.h"
#include "Utility/Assertions.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace SnackerEngine
{
	/// ===============================================================================================================
	/// Helper functions
	/// ===============================================================================================================

#pragma region Helper functions
	/// Helper function that creates a string from a span. This copies data.
	static std::string byteVectorToString(std::span<const std::byte> bytes) {
		return std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size());
	}

	/// Helper function that creates a base64 encoded string from a span. This copies the data.
	static std::string byteVectorToStringBase64(std::span<const std::byte> bytes) {
		if (bytes.empty()) return std::string{};
		return base64_encode(reinterpret_cast<const unsigned char*>(bytes.data()), bytes.size());
	}

	/// Helper function that creates a json binary from a constant span. This copies the data.
	static nlohmann::json::binary_t byteVectorToBinaryJson(std::span<const std::byte> bytes) {
		std::vector<std::uint8_t> binary(bytes.size());
		// Copy data and transform byte to std::uint8_t as expected from nlohmann::json::binary.
		std::transform(bytes.begin(), bytes.end(), binary.begin(), [](std::byte b) { return std::to_integer<std::uint8_t>(b); });
		return nlohmann::json::binary(std::move(binary));
	}

	/// Helper function that locates the position of the first byte in the vector matching
	/// the given byte, similar to std::string::find_first_of(...). If the given byte is not
	/// found, std::string::npos is returned instead.
	static std::size_t find_first_of(std::span<const std::byte> bytes, std::byte byte, std::size_t offset)
	{
		for (std::size_t i = offset; i < bytes.size(); ++i) {
			if (bytes[i] == byte) return i;
		}
		return std::string::npos;
	}
	
	/// Helper function that locates the position of the first byte in the vector matching
	/// any of the given bytes.
	static std::size_t find_first_of(std::span<const std::byte> bytes, const std::vector<std::byte>& bytesCompare, std::size_t offset)
	{
		for (std::size_t i = offset; i < bytes.size(); ++i) {
			for (const auto& byte : bytesCompare) {
				if (bytes[i] == byte) return i;
			}
		}
		return std::string::npos;
	}

	/// Helper function that locates the position of the first byte in the vector not matching
	/// the given byte, similar to std::string::find_first_not_of(...). If all bytes match the 
	/// given byte, std::string::npos is returned instead.
	static std::size_t find_first_not_of(std::span<const std::byte> bytes, std::byte byte, std::size_t offset)
	{
		for (std::size_t i = offset; i < bytes.size(); ++i) {
			if (bytes[i] != byte) return i;
		}
		return std::string::npos;
	}

	/// Helper function that locates the position of the first byte in the vector not matching
	/// any of the given bytes.
	static std::size_t find_first_not_of(std::span<const std::byte> bytes, const std::vector<std::byte>& bytesCompare, std::size_t offset)
	{
		for (std::size_t i = offset; i < bytes.size(); ++i) {
			bool foundMatch = false;
			for (const auto& byte : bytesCompare) {
				if (bytes[i] == byte) {
					foundMatch = true;
					break;
				}
			}
			if (!foundMatch) return i;
		}
		return std::string::npos;
	}

	/// Helper function that clamps a requested (offset, size) pair to a range of totalSize elements.
	/// The result always describes a valid (possibly empty) sub-range.
	static std::pair<std::size_t, std::size_t> clampOffsetAndSize(std::size_t totalSize, std::size_t offset, std::size_t size)
	{
		ASSERT(offset <= totalSize);
		offset = std::min(offset, totalSize);
		size = std::min(size, totalSize - offset);
		return { offset, size };
	}

	/// Helper function that creates a new buffer by copying the bytes from the given buffer
	static Buffer copyBytes(std::span<const std::byte> bytes, std::size_t offset = 0, std::size_t size = SIZE_MAX)
	{
		const auto [clampedOffset, clampedSize] = clampOffsetAndSize(bytes.size(), offset, size);
		const auto subSpan = bytes.subspan(clampedOffset, clampedSize);
		return Buffer(std::vector<std::byte>(subSpan.begin(), subSpan.end()));
	}

	/// Helper function that compares a range of a byte vector to a string. Returns true
	/// on match and false otherwise
	static bool compare(std::span<const std::byte> bytes, const std::string& string)
	{
		if (bytes.size() != string.length()) return false;
		for (std::size_t i = 0; i < bytes.size(); ++i) {
			if (bytes[i] != static_cast<std::byte>(string[i])) return false;
		}
		return true;
	}
#pragma endregion

	/// ===============================================================================================================
	/// Buffer
	/// ===============================================================================================================

#pragma region Buffer
	Buffer::Buffer(const std::string& data)
		: data{}
	{
		if (data.empty()) return;
		this->data.resize(data.length());
		std::memcpy(this->data.data(), data.data(), data.size());
	}

	Buffer::Buffer(const nlohmann::json::binary_t& data)
		: Buffer(data.size())
	{
		if (data.empty()) return;
		std::memcpy(this->data.data(), data.data(), data.size());
	}

	std::optional<Buffer> Buffer::fromBase64(const std::string& encodedData)
	{
		try {
			return Buffer(base64_decode_to_byte_vector(encodedData));
		}
		catch (const std::runtime_error&) { // Invalid character
			return std::nullopt;
		}
		catch (const std::out_of_range&) { // Truncated input
			return std::nullopt;
		}
	}

	// Uses modified code from https://stackoverflow.com/questions/5778155/how-do-i-copy-the-contents-of-a-file-into-virtual-memory
	std::optional<Buffer> Buffer::loadFromFile(const std::filesystem::path& filename)
	{
		// Open file at the end
		std::ifstream file(filename, std::ios::binary | std::ios::ate);
		if (!file) return std::nullopt;
		// Get file size (use offset, since file is opened at the end)
		const std::streamoff length = file.tellg();
		if (length < 0) return std::nullopt;
		// Move stream to file beginning
		file.seekg(0, std::ios::beg);
		// Copy data
		Buffer buffer(static_cast<std::size_t>(length));
		if (length > 0 && !file.read(reinterpret_cast<char*>(buffer.data.data()), length)) return std::nullopt; // Return nullopt if read fails.
		return buffer;
	}

	std::size_t Buffer::find_first_of(std::byte byte, std::size_t offset) const
	{
		return SnackerEngine::find_first_of(data, byte, offset);
	}

	std::size_t Buffer::find_first_of(const std::vector<std::byte>& bytes, std::size_t offset) const
	{
		return SnackerEngine::find_first_of(data, bytes, offset);
	}

	std::size_t Buffer::find_first_not_of(std::byte byte, std::size_t offset) const
	{
		return SnackerEngine::find_first_not_of(data, byte, offset);
	}

	std::size_t Buffer::find_first_not_of(const std::vector<std::byte>& bytes, std::size_t offset) const
	{
		return SnackerEngine::find_first_not_of(data, bytes, offset);
	}

	BufferView Buffer::getBufferView(std::size_t offset, std::size_t size)
	{
		return BufferView(data).getBufferView(offset, size);
	}

	ConstantBufferView Buffer::getBufferView(std::size_t offset, std::size_t size) const
	{
		return ConstantBufferView(data).getBufferView(offset, size);
	}

	Buffer Buffer::copyBytes(std::size_t offset, std::size_t size) const
	{
		return SnackerEngine::copyBytes(data, offset, size);
	}

	std::string Buffer::toString() const
	{
		return SnackerEngine::byteVectorToString(data);
	}

	std::string Buffer::toStringBase64() const
	{
		return SnackerEngine::byteVectorToStringBase64(data);
	}

	std::string_view Buffer::toStringView() const
	{
		return std::string_view(static_cast<const char*>(getDataPtr()), size());
	}

	nlohmann::json::binary_t Buffer::toJsonBinary() const
	{
		return SnackerEngine::byteVectorToBinaryJson(data);
	}

	bool Buffer::compare(const std::string& string) const
	{
		return SnackerEngine::compare(data, string);
	}
#pragma endregion

	/// ===============================================================================================================
	/// BufferView
	/// ===============================================================================================================

#pragma region BufferView
	std::size_t BufferView::find_first_of(std::byte byte, std::size_t offset) const
	{
		return SnackerEngine::find_first_of(view, byte, offset);
	}

	std::size_t BufferView::find_first_of(const std::vector<std::byte>& bytes, std::size_t offset) const
	{
		return SnackerEngine::find_first_of(view, bytes, offset);
	}

	std::size_t BufferView::find_first_not_of(std::byte byte, std::size_t offset) const
	{
		return SnackerEngine::find_first_not_of(view, byte, offset);
	}

	std::size_t BufferView::find_first_not_of(const std::vector<std::byte>& bytes, std::size_t offset) const
	{
		return SnackerEngine::find_first_not_of(view, bytes, offset);
	}

	BufferView BufferView::getBufferView(std::size_t offset, std::size_t size)
	{
		const auto [clampedOffset, clampedSize] = clampOffsetAndSize(view.size(), offset, size);
		return BufferView(view.subspan(clampedOffset, clampedSize));
	}

	ConstantBufferView BufferView::getBufferView(std::size_t offset, std::size_t size) const
	{
		return ConstantBufferView(*this).getBufferView(offset, size);
	}

	Buffer BufferView::copyBytes(std::size_t offset, std::size_t size) const
	{
		return SnackerEngine::copyBytes(view, offset, size);
	}

	std::string BufferView::toString() const
	{
		return byteVectorToString(view);
	}

	std::string BufferView::toStringBase64() const
	{
		return byteVectorToStringBase64(view);
	}

	nlohmann::json::binary_t BufferView::toJsonBinary() const
	{
		return byteVectorToBinaryJson(view);
	}

	bool BufferView::compare(const std::string& string) const
	{
		return SnackerEngine::compare(view, string);
	}
#pragma endregion

	/// ===============================================================================================================
	/// ConstantBufferView
	/// ===============================================================================================================
	
#pragma region ConstantBufferView
	std::size_t ConstantBufferView::find_first_of(std::byte byte, std::size_t offset) const
	{
		return SnackerEngine::find_first_of(view, byte, offset);
	}

	std::size_t ConstantBufferView::find_first_of(const std::vector<std::byte>& bytes, std::size_t offset) const
	{
		return SnackerEngine::find_first_of(view, bytes, offset);
	}

	std::size_t ConstantBufferView::find_first_not_of(std::byte byte, std::size_t offset) const
	{
		return SnackerEngine::find_first_not_of(view, byte, offset);
	}

	std::size_t ConstantBufferView::find_first_not_of(const std::vector<std::byte>& bytes, std::size_t offset) const
	{
		return SnackerEngine::find_first_not_of(view, bytes, offset);
	}

	ConstantBufferView ConstantBufferView::getBufferView(std::size_t offset, std::size_t size) const
	{
		const auto [clampedOffset, clampedSize] = clampOffsetAndSize(view.size(), offset, size);
		return ConstantBufferView(view.subspan(clampedOffset, clampedSize));
	}

	Buffer ConstantBufferView::copyBytes(std::size_t offset, std::size_t size) const
	{
		return SnackerEngine::copyBytes(view, offset, size);
	}

	std::string ConstantBufferView::toString() const
	{
		return byteVectorToString(view);
	}

	std::string ConstantBufferView::toStringBase64() const
	{
		return byteVectorToStringBase64(view);
	}

	nlohmann::json::binary_t ConstantBufferView::toJsonBinary() const
	{
		return byteVectorToBinaryJson(view);
	}

	bool ConstantBufferView::compare(const std::string& string) const
	{
		return SnackerEngine::compare(view, string);
	}
#pragma endregion

}
