#pragma once

#include "Graphics/VertexBufferLayout.h"
#include "Graphics/VertexBuffer.h"
#include "Graphics/GLObject.h"

namespace SnackerEngine
{

	/// A VertexArray contains information on how the vertices are stored in a VertexBuffer, e.g. the dimension
	/// of the vertex vectors.
	class VertexArray {
		GLObject glObject{ GLObject::Type::VERTEX_ARRAY, 0 };
		/// The layout of this VertexArray object
		VertexBufferLayout layout{};
	public:
		/// Default constructor. A buffer and layout should be bound to finalize the VertexArray object before using it
		VertexArray() = default;
		/// Constructor using a layout. A buffer should be bound to finalize the VertexArray object before using it
		explicit VertexArray(const VertexBufferLayout& layout)
			: layout{ layout } {}
		/// Constructor using a layout and a buffer. Will directly be valid and usable!
		VertexArray(const VertexBufferLayout& layout, const VertexBuffer& vb)
			: layout{ layout } { bindBuffer(vb); }
		/// Binds this VertexArray object
		void bind() const;
		/// Unbinds all VertexArray objects
		static void unbind();
		/// Binds a buffer to this VertexArray object and finalizes it. A layout should already be specified
		void bindBuffer(const VertexBuffer& buffer);
		/// Specifies a layout and binds a buffer, finalizing this VertexArray object
		void bindBuffer(const VertexBuffer& buffer, const VertexBufferLayout& layout);
		/// Getters
		bool isValid() const { return glObject.isValid(); }
		const VertexBufferLayout& getLayout() const { return layout; }
	};

}