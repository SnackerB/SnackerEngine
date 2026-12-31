#include "Graphics/Meshes/Plane.h"

namespace SnackerEngine
{

	const static std::vector<float> positions = {
		0.0, 0.0, 0.0,
		0.0, 1.0, 0.0,
		1.0, 1.0, 0.0,
		1.0, 0.0, 0.0,
	};

	const static std::vector<unsigned int> indices = {
		0, 2, 1, 
		0, 3, 2
	};

	const static std::vector<float> texCoords = {
		0.0, 0.0,
		0.0, 1.0,
		1.0, 1.0,
		1.0, 0.0,
	};

	const static std::vector<float> normals = {
		0.0, 0.0, 1.0,
		0.0, 0.0, 1.0,
		0.0, 0.0, 1.0,
		0.0, 0.0, 1.0,
	};

	const static std::vector<float> tangents = {
		1.0, 0.0, 0.0,
		1.0, 0.0, 0.0,
		1.0, 0.0, 0.0,
		1.0, 0.0, 0.0,
	};

	Mesh createMeshPlane()
	{
		VertexBufferLayout layout;
		unsigned int totalVertexDataSize = static_cast<unsigned int>(positions.size());
		layout.push<float>(3); // positions
		totalVertexDataSize += static_cast<unsigned int>(texCoords.size());
		layout.push<float>(2); // texCoords
		totalVertexDataSize += static_cast<unsigned int>(normals.size());
		layout.push<float>(3); // normals
		totalVertexDataSize += static_cast<unsigned int>(tangents.size());
		layout.push<float>(3); // tangents
		
		std::vector<float> vertices;
		vertices.reserve(totalVertexDataSize);
		for (unsigned int i = 0; i < 4; ++i) {
			vertices.push_back(positions[i * 3]);
			vertices.push_back(positions[i * 3 + 1]);
			vertices.push_back(positions[i * 3 + 2]);
			vertices.push_back(texCoords[i * 2]);
			vertices.push_back(texCoords[i * 2 + 1]);
			vertices.push_back(normals[i * 3]);
			vertices.push_back(normals[i * 3 + 1]);
			vertices.push_back(normals[i * 3 + 2]);
			vertices.push_back(tangents[i * 3]);
			vertices.push_back(tangents[i * 3 + 1]);
			vertices.push_back(tangents[i * 3 + 2]);
		}
		BoundingBox boundingBox{ Vec3f{ 0.0f, 0.0f, 0.0f }, Vec3f{ 1.0f, 1.0f, 0.0f } };
		return Mesh(layout, VertexBuffer(vertices), IndexBuffer(indices), boundingBox);
	}
}