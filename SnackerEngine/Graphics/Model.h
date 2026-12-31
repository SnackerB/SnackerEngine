#pragma once

#include "Graphics/Mesh.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace SnackerEngine
{

	/// Forward declaration of ModelData: the data shared by all copies of a model
	struct ModelData;

	class Model
	{
	private:
		friend class AssetManager;
		/// Is nullptr if this model is empty. If a file could not be loaded, this is the default model
		std::shared_ptr<ModelData> data{ nullptr };
		/// The default model (a cube) that is shown if a file could not be loaded
		inline static std::shared_ptr<ModelData> defaultData{ nullptr };
		/// Map storing loaded models to avoid loading a model again that is already in use.
		inline static std::unordered_map<std::string, std::weak_ptr<ModelData>> loadedData;
		/// Creates the default model. Is called in AssetManager::initialize().
		static void initialize();
		/// Terminates model handling. Is called in AssetManager::terminate().
		static void terminate();
		/// Helper function that computes the model bounding box from the bounding boxes of the meshes.
		/// Bounding box is empty if one of the meshes has none.
		static BoundingBox computeBoundingBox(const std::vector<Mesh>& meshes);
		/// Helper function for loading models. Returns the default model if the file could not be loaded
		static std::shared_ptr<ModelData> load(const std::string& path);
	public:
		/// Creates an empty model
		Model() = default;
		/// Loads a model from a file (".obj"). Path can be relative to the resource directory, or absolute.
		explicit Model(const std::string& path)
			: data{ load(path) } {}
		/// Creates a model from one or more meshes. Empty meshes are ignored
		Model(const std::vector<Mesh>& meshes);
		Model(const Mesh& mesh)
			: Model(std::vector<Mesh>{ mesh }) {}
		/// Returns true if this model contains at least one mesh and is not the default model
		bool isValid() const { return data != nullptr && data != defaultData; }
		/// Returns the bounding box of the model. Note: Currently this is recomputed each call
		/// from the bounding boxes of the meshes.
		BoundingBox getBoundingBox() const;
		/// Returns the meshes of this model. Is empty if this model is empty
		const std::vector<Mesh>& getMeshes() const;
	};
}