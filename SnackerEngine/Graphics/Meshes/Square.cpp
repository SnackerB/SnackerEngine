#include "Graphics/Meshes/Square.h"

namespace SnackerEngine
{
	const static std::vector<float> vertices = {
		// positions and texCoords at the same time
		0.0, 0.0,
		1.0, 0.0,
		1.0, 1.0,
		0.0, 1.0,
	};

	const static std::vector<unsigned int> indices = {
		0, 1, 2, // triangle 0
		0, 2, 3  // triangle 1
	};

	Mesh createMeshSquare()
	{
		VertexBufferLayout layout;
		layout.push<float>(2); // positions and texCoords
		BoundingBox boundingBox{ Vec3f{ 0.0f, 0.0f, 0.0f }, Vec3f{ 1.0f, 1.0f, 0.0f } };
		return Mesh(layout, VertexBuffer(vertices), IndexBuffer(indices), boundingBox);
	}
}