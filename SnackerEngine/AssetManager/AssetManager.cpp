#include "Graphics/Shader.h"
#include "Graphics/Texture.h"
#include "Graphics/Model.h"
#include "AssetManager/AssetManager.h"
#include "AssetManager/MaterialManager.h"
#include "AssetManager/FontManager.h"

namespace SnackerEngine
{

	void AssetManager::initialize()
	{
		Shader::initialize();
		Texture::initialize();
		Model::initialize();
		MaterialManager::initialize(10); // TODO: Variable starting size
		FontManager::initialize(10); // TODO: Variable starting size
	}

	void AssetManager::terminate()
	{
		FontManager::terminate();
		MaterialManager::terminate();
		Model::terminate();
		Texture::terminate();
		Shader::terminate();
	}

}