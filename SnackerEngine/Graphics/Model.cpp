#include "Graphics/Model.h"
#include "Graphics/Meshes/Cube.h"
#include "AssetManager/LoaderOBJ.h"
#include "Core/ResourceDirectories.h"
#include "Core/Log.h"

namespace SnackerEngine
{

	struct ModelData
	{
		std::vector<Mesh> meshes;
		/// Path (can be relative to resource directory or absolute)
		std::string name{};
		BoundingBox boundingBox{};
	};

	void Model::initialize()
	{
		// Create default model! For now a cube.
		defaultData = std::make_shared<ModelData>(std::vector<Mesh>{ createMeshCube(true, true, false) }, "");
	}

	void Model::terminate()
	{
		loadedData.clear();
		defaultData = nullptr;
	}

	BoundingBox Model::computeBoundingBox(const std::vector<Mesh>& meshes)
	{
		BoundingBox boundingBox{};
		for (const Mesh& mesh : meshes) {
			BoundingBox boundingBoxMesh = mesh.getBoundingBox();
			if (boundingBoxMesh.isEmpty()) return BoundingBox{};
			boundingBox.add(boundingBoxMesh);
		}
		return boundingBox;
	}

	std::shared_ptr<ModelData> Model::load(const std::string& path)
	{
		// Check if model was already loaded
		auto it = loadedData.find(path);
		if (it != loadedData.end()) {
			if (auto loaded = it->second.lock()) return loaded;
		}
		// Remove entries of models that no longer exist
		std::erase_if(loadedData, [](const auto& entry) { return entry.second.expired(); });
		std::optional<std::string> fullPath = ResourceDirectories::getFullPath(path);
		if (!fullPath.has_value())  return defaultData;
		std::vector<Mesh> meshes = loadMeshesOBJ(fullPath.value());
		if (meshes.empty()) {
			warningLogger << LOGGER::BEGIN << "Loaded empty model at \"" << path << "\"." << LOGGER::ENDL;
			return defaultData;
		}
		BoundingBox boundingBox = computeBoundingBox(meshes);
		auto result = std::make_shared<ModelData>(std::move(meshes), path, std::move(boundingBox));
		loadedData[path] = result;
		return result;
	}

	Model::Model(const std::vector<Mesh>& meshes)
	{
		std::vector<Mesh> validMeshes;
		for (const Mesh& mesh : meshes) {
			if (mesh.isValid()) validMeshes.push_back(mesh);
		}
		if (!validMeshes.empty()) {
			BoundingBox boundingBox = computeBoundingBox(validMeshes);
			data = std::make_shared<ModelData>(std::move(validMeshes), "", boundingBox);
		}
	}

	BoundingBox Model::getBoundingBox() const
	{
		if (isValid()) return data->boundingBox;
		return BoundingBox{};
	}

	const std::vector<Mesh>& Model::getMeshes() const
	{
		static const std::vector<Mesh> emptyMeshes{};
		if (!data) return emptyMeshes;
		return data->meshes;
	}

}