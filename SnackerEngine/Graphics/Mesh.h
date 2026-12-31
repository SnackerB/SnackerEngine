#pragma once

#include "Graphics/VertexBuffer.h"
#include "Graphics/VertexArray.h"
#include "Graphics/IndexBuffer.h"
#include "Math/BoundingBox.h"

#include <memory>

namespace SnackerEngine
{

	/// Forward declaration of MeshData: the data shared by all copies of a mesh
	struct MeshData;

	class Mesh
	{
	private:
		friend class Renderer;
		std::shared_ptr<MeshData> data{ nullptr };
		/// Getters
		const VertexArray& getVertexArray() const;
		const IndexBuffer& getIndexBuffer() const;
		VertexBuffer& getVertexBuffer() const;
		/// Binds this mesh
		void bind() const;
		/// Unbinds the currently bound mesh
		static void unbind();
		/// Helper function that sets the bounding box of this mesh (called currently in changeVertices()).
		void setBoundingBox(BoundingBox boundingBox);
	public:
		Mesh() = default;
		/// Creates a mesh from a vertex buffer and an index buffer. Each vertex must match the layout.
		Mesh(const VertexBufferLayout& layout, VertexBuffer vertexBuffer, IndexBuffer indexBuffer, BoundingBox boundingBox = {});
		/// Returns true if this Mesh object is valid and corresponds to data stored on the GPU
		bool isValid() const;
		/// Getters
		BoundingBox getBoundingBox() const;
		/// Returns true if both meshes share the same data on the GPU. The actual data is not compared.
		bool operator==(const Mesh& other) const = default;
		/// Creates an independent copy of this mesh with its own copy of the data on the GPU
		Mesh copy() const;
		/// Changes a part of the vertices, starting at the given vertex. The number of vertices can't be changed.
		/// Note: Changes all meshes that share the same data! Use copy() first if you don't want that.
		/// If the caller wants to keep the bounding box, they should pass the new bounding box.
		template<typename T>
		void changeVertices(const std::vector<T>& vertices, unsigned int firstVertex = 0, BoundingBox boundingBox = {})
		{
			if (!isValid()) return;
			if (getVertexBuffer().changeSubData(vertices, firstVertex * getVertexArray().getLayout().getStride()))
				setBoundingBox(boundingBox);
		}
	};

}