#pragma once

#include "Graphics/GLObject.h"

#include <vector>

namespace SnackerEngine
{

	/// A VertexBuffer is a list of vertices. They are indexed by an IndexBuffer.
	class VertexBuffer {
	public:
		/// The storage type is a hint to OpenGL how the storage will most likely be used
		enum class VertexBufferStorageType
		{
			STATIC,		/// The data store contents will be set once and used many times.
			DYNAMIC		/// The data store contents will be modified repeatedly and used many times.
		};
	private:
		GLObject glObject{ GLObject::Type::BUFFER, 0 };
		/// Storage type
		VertexBufferStorageType storageType{ VertexBufferStorageType::STATIC };
		/// Size of the data in bytes
		unsigned int sizeInBytes{ 0 };
		/// Generates the buffer, Sets the data, and moves it to the GPU, finalizing this VertexBuffer object.
		/// data:	pointer to the data
		/// size:	size in bytes
		void setDataAndFinalize(const void* data, unsigned int size);
		/// Changes a part of the data on the GPU. Can only be done when the VertexBuffer object is already valid.
		/// Returns true on success. If false is returned, no data has been changed.
		/// data:	pointer to the data
		/// size:	size in bytes
		/// offset:	offset to the start of the data in bytes
		bool changeSubData(const void* data, unsigned int size, unsigned int offset);
	public:
		/// Constructor with a given storage type
		explicit VertexBuffer(VertexBufferStorageType storageType)
			: storageType{ storageType } {}
		/// Constructor using the default storage type: STATIC
		VertexBuffer() = default;
		/// Creates a VertexBuffer from a vector of vertices.
		template<typename T>
		explicit VertexBuffer(const std::vector<T>& vertices, VertexBufferStorageType storageType = VertexBufferStorageType::STATIC)
			: storageType{ storageType } {
			setDataAndFinalize(vertices);
		}
		/// Binds this VertexBuffer object
		void bind() const;
		/// Unbinds all VertexBuffer objects
		static void unbind();
		/// Changes the storage type of this VertexBuffer object. Can only be done before finalizing the VertexBuffer object
		void setStorageType(VertexBufferStorageType storageType);
		/// Generates the buffer, Sets the data, and moves it to the GPU, finalizing this VertexBuffer object.
		template<typename T>
		void setDataAndFinalize(const std::vector<T>& data) {
			setDataAndFinalize(static_cast<const void*>(data.data()), static_cast<unsigned int>(data.size() * sizeof(T)));
		}
		/// Changes a part of the data on the GPU. Can only be done when the VertexBuffer object is already valid.
		template<typename T>
		bool changeSubData(const std::vector<T>& data, unsigned int offset) {
			return changeSubData(static_cast<const void*>(data.data()), static_cast<unsigned int>(data.size() * sizeof(T)), offset);
		}
		/// Checks if this VertexBuffer object is valid and corresponds to data on the GPU
		bool isValid() const { return glObject.isValid(); }
		/// Returns the used storage type
		VertexBufferStorageType getStorageType() const { return storageType; }
		/// Returns the size of the stored data in bytes
		unsigned int getSizeInBytes() const { return sizeInBytes; }
		/// Creates an independent copy of this VertexBuffer with its own copy of the data on the GPU
		VertexBuffer copy() const;
	};

}