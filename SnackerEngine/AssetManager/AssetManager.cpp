#include "Graphics/Shader.h"
#include "Graphics/Texture.h"
#include "Graphics/Model.h"
#include "Gui/Text/Font.h"
#include "AssetManager/AssetManager.h"

namespace SnackerEngine
{

	void AssetManager::initialize()
	{
		Shader::initialize();
		Texture::initialize();
		Model::initialize();
		Font::initialize();
	}

	void AssetManager::terminate()
	{
		Font::terminate();
		Model::terminate();
		Texture::terminate();
		Shader::terminate();
	}

}