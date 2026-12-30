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
		/// Path (can be relative to resource directory or absolute), or the given name. 
		std::string name{};
	};

	void Model::initialize()
	{
		// Create default model! For now a cube.
		defaultData = std::make_shared<ModelData>(std::vector<Mesh>{ createMeshCube(false, false, false) }, "");
	}

	void Model::terminate()
	{
		loadedData.clear();
	}

	std::shared_ptr<ModelData> Model::load(const std::string& path)
	{
		// Check if model was already loaded
		auto it = loadedData.find(path);
		if (it != loadedData.end()) {
			if (auto loaded = it->second.lock()) return loaded;
		}
		// Remove entries of textures that no longer exist
		std::erase_if(loadedData, [](const auto& entry) { return entry.second.expired(); });
		std::optional<std::string> fullPath = ResourceDirectories::getFullPath(path);
		if (!fullPath.has_value()) return nullptr;
#ifdef _DEBUG
		std::vector<Mesh> meshes = loadModelOBJ(path, true);
#else
		std::vector<Mesh> meshes = loadModelOBJ(path);
#endif // _DEBUG
		if (meshes.empty()) {
			warningLogger << LOGGER::BEGIN << "Loaded empty model at \"" << path << "\"." << LOGGER::ENDL;
			return nullptr;
		}
		return std::make_shared<ModelData>(meshes, "");
	}

	Model::Model(const std::vector<Mesh>& meshes)
		: data{ std::make_shared<ModelData>(meshes, "") } {}

	const std::vector<Mesh>& Model::getMeshes() const
	{
		if (!data) return {};
		return data->meshes;
	}

}