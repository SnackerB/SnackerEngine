#pragma once

#include "Graphics/Mesh.h"
#include "Math/Vec.h"
#include "Math/BoundingBox.h"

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
		std::string materialName;
		BoundingBox boundingBox;
	};

	/// Everything that is stored in a model file, before it's uploaded to the GPU
	struct ModelSource
	{
		std::vector<MeshSource> meshSources;
		// Note: materialFiles are relative to the folder of the OBJ file
		std::vector<std::string> materialFiles;
	};

	ModelSource loadModelSourceFromOBJ(const std::string& fullPath);

	std::vector<Mesh> constructMeshesFromMeshSources(const std::vector<MeshSource>& meshSources);

	std::vector<Mesh> loadMeshesOBJ(const std::string& fullPath);

}