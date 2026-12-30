#pragma once

#include "Graphics/Mesh.h"
#include "Math/Vec.h"

#include <string>
#include <vector>

namespace SnackerEngine
{

	struct Vertex
	{
		Vec3f position;
		Vec2f texCoords;
		Vec3f normal;
	};

	struct MeshSource
	{
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;
	};

	std::vector<MeshSource> loadMeshSourcesFromOBJ(const std::string& fullPath);

	std::vector<Mesh> constructMeshesFromMeshSources(const std::vector<MeshSource>& meshSources);

	std::vector<Mesh> loadMeshesOBJ(const std::string& fullPath);

}