#include "Graphics/Shader.h"
#include "Graphics/Texture.h"
#include "AssetManager/AssetManager.h"
#include "AssetManager/MeshManager.h"
#include "AssetManager/ModelManager.h"
#include "AssetManager/MaterialManager.h"
#include "AssetManager/FontManager.h"

namespace SnackerEngine
{

	void AssetManager::initialize()
	{
		Shader::initialize();
		Texture::initialize();
		MeshManager::initialize(10);  // TODO: Variable starting size 
		ModelManager::initialize(10); // TODO: Variable starting size
		MaterialManager::initialize(10); // TODO: Variable starting size
		FontManager::initialize(10); // TODO: Variable starting size
	}

	void AssetManager::terminate()
	{
		FontManager::terminate();
		MaterialManager::terminate();
		ModelManager::terminate();
		MeshManager::terminate();
		Texture::terminate();
		Shader::terminate();
	}

}