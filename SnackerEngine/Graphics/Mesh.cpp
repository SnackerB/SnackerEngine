#include "Graphics/Mesh.h"

namespace SnackerEngine
{

	/// The data shared by all copies of a shader
	struct MeshData
	{
		VertexArray vertexArray{};
		IndexBuffer indexBuffer{};
		VertexBuffer vertexBuffer{};
	};

	const MeshData& Mesh::getMeshData() const
	{
		/// Only used if there is no default mesh
		static const MeshData emptyData{};
		if (data) return *data;
		return emptyData;
	}

	const VertexArray& Mesh::getVertexArray() const
	{
		return getMeshData().vertexArray;
	}

	const IndexBuffer& Mesh::getIndexBuffer() const
	{
		return getMeshData().indexBuffer;
	}

	const VertexBuffer& Mesh::getVertexBuffer() const
	{
		return getMeshData().vertexBuffer;
	}

	Mesh::Mesh(const VertexBufferLayout& layout, VertexBuffer vertexBuffer, IndexBuffer indexBuffer)
		: data{ std::make_shared<MeshData>(VertexArray(layout), vertexBuffer, indexBuffer) }
	{
		data->vertexArray.bindBuffer(data->vertexBuffer);
		// Should I check for valid?
	}

	void Mesh::bind() const
	{
		data->vertexArray.bind();
		data->indexBuffer.bind();
		data->vertexBuffer.bind();
	}

	void Mesh::unbind()
	{
		VertexArray::unbind();
		IndexBuffer::unbind();
		VertexBuffer::unbind();
	}

	bool Mesh::isValid() const
	{
		return data != nullptr;
	}

	Mesh Mesh::copy() const
	{
		if (!isValid()) return Mesh();
		return Mesh(data->vertexArray.getLayout(), data->vertexBuffer.copy(), data->indexBuffer.copy());
	}

}