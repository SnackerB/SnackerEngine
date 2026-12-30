#pragma once

#include <External/nlohmann_json/json.hpp>

#include <vector>
#include <string>
#include <string_view>
#include <optional>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>

namespace SnackerEngine
{
	/// Forward declaration of BufferView classes
	class BufferView;
	class ConstantBufferView;

	/// A buffer object can contain any data of any size. Basic functionality for modifying
	/// the data and creating views into the buffer is implemented.
	class Buffer
	{
	protected:
		/// The actual stored data
		std::vector<std::byte> data;
	public:
		/// Construct empty buffer
		Buffer() = default;
		/// Construct buffer of given size filled with zeros
		explicit Buffer(std::size_t size)
			: data(size) {}
		/// Construct buffer filled with given data
		explicit Buffer(std::vector<std::byte>&& data)
			: data(std::move(data)) {}
		/// Construct buffer by copying data from string.
		explicit Buffer(const std::string& data);
		/// Construct buffer by copying data from json binary
		explicit Buffer(const nlohmann::json::binary_t& data);
		/// Constructs a buffer from a base64 encoded string. Returns an empty optional if
		/// the string is not a valid base64.
		static std::optional<Buffer> fromBase64(const std::string& encodedData);
		/// Tries to store the contents of a file in a buffer. If the file is not found or could not be opened
		/// an empty optional is returned
		static std::optional<Buffer> loadFromFile(const std::filesystem::path& filename);
		/// Deleted Copy constructor and assignment operator
		Buffer(const Buffer& other) = delete;
		Buffer& operator=(const Buffer& other) = delete;
		/// Move constructor and assignment operator
		Buffer(Buffer&& other) = default;
		Buffer& operator=(Buffer&& other) = default;
		/// Returns a const ref to the data
		const std::vector<std::byte>& getData() const { return data; }
		/// Access to iterators
		std::vector<std::byte>::iterator begin() { return data.begin(); }
		std::vector<std::byte>::iterator end() { return data.end(); }
		std::vector<std::byte>::const_iterator begin() const { return data.begin(); }
		std::vector<std::byte>::const_iterator end() const { return data.end(); }
		/// Returns the size of the buffer in bytes
		std::size_t size() const { return data.size(); }
		/// Returns true if the buffer is empty
		bool empty() const { return data.empty(); }
		/// Returns a raw void pointer to the data.
		void* getDataPtr() { return data.data(); }
		const void* getDataPtr() const { return data.data(); }
		/// Returns the byte at the given index
		std::byte get(std::size_t i) const { return data[i]; }
		/// Sets the byte at the given index
		void set(std::size_t i, std::byte byte) { data[i] = byte; }
		/// Overloading of the bracket operator []
		std::byte& operator[](std::size_t i) { return data[i]; }
		const std::byte& operator[](std::size_t i) const { return data[i]; }
		/// Returns the position of the first byte that matches the given byte(s).
		/// If no such position is found, std::string::npos is returned.
		std::size_t find_first_of(std::byte byte, std::size_t offset = 0) const;
		std::size_t find_first_of(const std::vector<std::byte>& bytes, std::size_t offset = 0) const;
		/// Returns the position of the first byte that does not match the given byte(s).
		/// If no such position is found, std::string::npos is returned
		std::size_t find_first_not_of(std::byte byte, std::size_t offset = 0) const;
		std::size_t find_first_not_of(const std::vector<std::byte>& bytes, std::size_t offset = 0) const;
		/// Creates a bufferView of a part of this buffer
		BufferView getBufferView(std::size_t offset = 0, std::size_t size = SIZE_MAX);
		ConstantBufferView getBufferView(std::size_t offset = 0, std::size_t size = SIZE_MAX) const;
		/// Creates a new buffer by copying from this buffer
		Buffer copyBytes(std::size_t offset = 0, std::size_t size = SIZE_MAX) const;
		/// Returns the string that is created when interpreting each byte of the buffer
		/// as a character. This copies the data.
		std::string toString() const;
		std::string toStringBase64() const;
		/// Returns a string_view into the buffer, without copying. Resizing, destroying or assigning to the
		/// buffer invalidates the string_view.
		std::string_view toStringView() const;
		/// Returns the data of the buffer serialized to json binary data
		nlohmann::json::binary_t toJsonBinary() const;
		/// Compares the buffer to a string and returns true on match
		bool compare(const std::string& string) const;
	};

	/// A bufferView is a view into a (partial) buffer. Resizing, destroying or assigning to the 
	/// original buffer invalidates a BufferView.
	class BufferView
	{
	private:
		friend class ConstantBufferView;
		std::span<std::byte> view;
	public:
		/// Creates an empty view
		BufferView() = default;
		/// Creates a view of the given memory
		explicit BufferView(std::span<std::byte> view)
			: view(view) {}
		/// Iterators to the beginning and end of the view
		std::span<std::byte>::iterator begin() const { return view.begin(); }
		std::span<std::byte>::iterator end() const { return view.end(); }
		/// Returns the size of the buffer view in bytes
		std::size_t size() const { return view.size(); }
		/// Returns true if the view is empty
		bool empty() const { return view.empty(); }
		/// Returns a raw void pointer to the view
		void* getDataPtr() { return view.data(); }
		const void* getDataPtr() const { return view.data(); }
		/// Returns the byte at the given index
		std::byte get(std::size_t i) const { return view[i]; }
		/// Sets the byte at the given index
		void set(std::size_t i, std::byte byte) { view[i] = byte; }
		/// Overloading of the bracket operator []
		std::byte& operator[](std::size_t i) { return view[i]; }
		const std::byte& operator[](std::size_t i) const { return view[i]; }
		/// Returns the position of the first byte that matches the given byte(s).
		/// If no such position is found, std::string::npos is returned.
		std::size_t find_first_of(std::byte byte, std::size_t offset = 0) const;
		std::size_t find_first_of(const std::vector<std::byte>& bytes, std::size_t offset = 0) const;
		/// Returns the position of the first byte that does not match the given byte(s).
		/// If no such position is found, std::string::npos is returned
		std::size_t find_first_not_of(std::byte byte, std::size_t offset = 0) const;
		std::size_t find_first_not_of(const std::vector<std::byte>& bytes, std::size_t offset = 0) const;
		/// Creates a bufferView of a part of this bufferView
		BufferView getBufferView(std::size_t offset = 0, std::size_t size = SIZE_MAX);
		ConstantBufferView getBufferView(std::size_t offset = 0, std::size_t size = SIZE_MAX) const;
		/// Creates a new buffer by copying from this buffer
		Buffer copyBytes(std::size_t offset = 0, std::size_t size = SIZE_MAX) const;
		/// Returns the string that is created when interpreting each byte of the buffer
		/// as a character. This copies the data.
		std::string toString() const;
		std::string toStringBase64() const;
		/// Returns the data of the buffer serialized to json binary data
		nlohmann::json::binary_t toJsonBinary() const;
		/// Compares the buffer to a string and returns true on match
		bool compare(const std::string& string) const;
	};

	/// Similar to BufferView, but not allowed to modify the original buffer.
	class ConstantBufferView
	{
	private:
		std::span<const std::byte> view;
	public:
		/// Creates an empty view
		ConstantBufferView() = default;
		/// Creates a view of the given memory
		explicit ConstantBufferView(std::span<const std::byte> view)
			: view{ view } {}
		/// Creates a constant buffer view (implicitly) from a non-constant buffer view
		ConstantBufferView(const BufferView& bufferView)
			: view{ bufferView.view } {}
		/// const iterators to the beginning and end of the view
		std::span<const std::byte>::iterator begin() const { return view.begin(); }
		std::span<const std::byte>::iterator end() const { return view.end(); }
		/// Returns the size of the buffer view in bytes
		std::size_t size() const { return view.size(); }
		/// Returns true if the view is empty
		bool empty() const { return view.empty(); }
		/// Returns a raw void pointer to the data
		const void* getDataPtr() const { return view.data(); }
		/// Returns the byte at the given index
		std::byte get(std::size_t i) const { return view[i]; }
		/// Overloading of the bracket operator []
		const std::byte& operator[](std::size_t i) const { return view[i]; }
		/// Returns the position of the first byte that matches the given byte(s).
		/// If no such position is found, std::string::npos is returned.
		std::size_t find_first_of(std::byte byte, std::size_t offset = 0) const;
		std::size_t find_first_of(const std::vector<std::byte>& bytes, std::size_t offset = 0) const;
		/// Returns the position of the first byte that does not match the given byte(s).
		/// If no such position is found, std::string::npos is returned
		std::size_t find_first_not_of(std::byte byte, std::size_t offset = 0) const;
		std::size_t find_first_not_of(const std::vector<std::byte>& bytes, std::size_t offset = 0) const;
		/// Creates a bufferView of a part of this bufferView
		ConstantBufferView getBufferView(std::size_t offset = 0, std::size_t size = SIZE_MAX) const;
		/// Creates a new buffer by copying from this buffer
		Buffer copyBytes(std::size_t offset = 0, std::size_t size = SIZE_MAX) const;
		/// Returns the string that is created when interpreting each byte of the buffer
		/// as a character. This copies the data.
		std::string toString() const;
		std::string toStringBase64() const;
		/// Returns the data of the buffer serialized to json binary data
		nlohmann::json::binary_t toJsonBinary() const;
		/// Compares the buffer to a string and returns true on match
		bool compare(const std::string& string) const;
	};

}