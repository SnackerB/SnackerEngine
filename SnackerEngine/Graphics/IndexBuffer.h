#pragma once

#include "Graphics/GLObject.h"

#include <vector>

namespace SnackerEngine {

	/// An IndexBuffer holds a set of indices into a VertexBuffer. It defines which points form triangles.
	class IndexBuffer {
		GLObject glObject{ GLObject::Type::BUFFER, 0 };
		/// Counts how many indices are stored
		unsigned int indexCount{ 0 };
	public:
		/// Standard constructor
		IndexBuffer() = default;
		explicit IndexBuffer(const std::vector<unsigned int>& indices) { setIndices(indices); }
		/// Binds this IndexBuffer object
		void bind() const;
		/// Unbinds all IndexBuffer objects
		static void unbind();
		/// Sets the indices of this buffer
		void setIndices(const std::vector<unsigned int>& indices);
		/// Checks if this IndexBuffer object is valid and corresponds to data on the GPU
		bool isValid() const { return glObject.isValid(); }
		/// Returns the number of indices stored in this IndexBuffer object
		unsigned int getCount() const { return indexCount; }
		/// Creates an independent copy of this IndexBuffer with its own copy of the data on the GPU
		IndexBuffer copy() const;
	};

}