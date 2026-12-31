#include "Graphics/Mesh.h"

namespace SnackerEngine
{

	/// The data shared by all copies of a mesh
	struct MeshData
	{
		VertexArray vertexArray{};
		IndexBuffer indexBuffer{};
		VertexBuffer vertexBuffer{};
		BoundingBox boundingBox{};
	};

	const VertexArray& Mesh::getVertexArray() const
	{
		return data->vertexArray;
	}

	const IndexBuffer& Mesh::getIndexBuffer() const
	{
		return data->indexBuffer;
	}

	VertexBuffer& Mesh::getVertexBuffer() const
	{
		return data->vertexBuffer;
	}

	Mesh::Mesh(const VertexBufferLayout& layout, VertexBuffer vertexBuffer, IndexBuffer indexBuffer, BoundingBox boundingBox)
	{
		if (vertexBuffer.getSizeInBytes() == 0 || indexBuffer.getCount() == 0) return;
		data = std::make_shared<MeshData>(VertexArray(layout), std::move(indexBuffer), std::move(vertexBuffer), std::move(boundingBox));
		data->vertexArray.bindBuffer(data->vertexBuffer);
	}

	void Mesh::bind() const
	{
		data->vertexArray.bind();
		// We need to bind the indexBuffer: Creating a new mesh changes the index buffer 
		// of the  vertex array that is bound at that moment.
		data->indexBuffer.bind();
	}

	void Mesh::unbind()
	{
		VertexArray::unbind();
		IndexBuffer::unbind();
	}

	void Mesh::setBoundingBox(BoundingBox boundingBox)
	{
		if (data) data->boundingBox = boundingBox;
	}

	bool Mesh::isValid() const
	{
		return data != nullptr;
	}

	BoundingBox Mesh::getBoundingBox() const
	{
		if (isValid()) return data->boundingBox;
		return BoundingBox{};
	}

	Mesh Mesh::copy() const
	{
		if (!isValid()) return Mesh();
		return Mesh(data->vertexArray.getLayout(), data->vertexBuffer.copy(), data->indexBuffer.copy(), data->boundingBox);
	}

}