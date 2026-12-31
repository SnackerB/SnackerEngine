#include "Graphics/Material.h"
#include "Core/Log.h"

#include <map>

namespace SnackerEngine
{

	/// The data shared by all copies of a material
	struct MaterialData
	{
		Shader shader{};
		std::map<std::string, Material::Value> values{};
		std::map<std::string, Texture> textures{};
	};

	Material::Material(const Shader& shader)
	{
		if (!shader.isValid()) {
			warningLogger << LOGGER::BEGIN << "Created material with invalid shader." << LOGGER::ENDL;
			return;
		}
		data = std::make_shared<MaterialData>(shader);
		// Erase references to unused materials
		std::erase_if(allMaterials, [](const auto& material) { return material.expired(); });
		allMaterials.push_back(data);
	}

	Material::Material(const std::string & path)
	{
		// TODO: Implement
		// 
		// Erase references to unused materials
		std::erase_if(allMaterials, [](const auto& material) { return material.expired(); });
		allMaterials.push_back(data);
	}

	void Material::set(const std::string & name, const Value & value)
	{
		data->values[name] = value;
	}

	void Material::set(const std::string& name, const Texture& value)
	{
		if (!isValid()) warningLogger << LOGGER::BEGIN << "Called set() on invalid material." << LOGGER::ENDL;
		else data->textures[name] = value;
	}

	bool Material::isValid() const
	{
		return data != nullptr && data->shader.isValid();
	}

	void Material::bind() const
	{
		if (!isValid()) {
			Shader().bind(); // Bind default shader
			return;
		}
		data->shader.bind();
		int slot = 0;
		// Set uniforms
		for (const auto& [name, value] : data->values) {
			std::visit([&](const auto& v) { data->shader.setUniform(name, v); }, value);
		}
		// Bind textures
		for (const auto& [name, value] : data->textures) {
			value.bind(slot);
			data->shader.setUniform<int>(name, slot++);
		}
	}

	void Material::unbind() const
	{
		if (!isValid()) {
			Shader::unbind();
			return;
		}
		data->shader.unbind();
		for (unsigned int slot = 0; slot < data->textures.size(); ++slot) {
			Texture::unbind(slot);
		}
	}

	Material Material::copy() const
	{
		if (!isValid()) {
			warningLogger << LOGGER::BEGIN << "Called copy() on invalid material." << LOGGER::ENDL;
			return Material{};
		}
		return Material(std::make_shared<MaterialData>(data->shader, data->values, data->textures));
	}

	Shader Material::getShader() const
	{
		if (!isValid()) return Shader();
		return data->shader;
	}

}