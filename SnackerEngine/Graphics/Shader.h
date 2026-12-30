#pragma once

#include "Graphics/Color.h"
#include "Utility/Json.h"
#include "Math/Mat.h"

#include <string>
#include <memory>
#include <unordered_map>
#include <string_view>

namespace SnackerEngine
{

	/// Forward declaration of ShaderData: the data shared by all copies of a shader
	struct ShaderData;

	class Shader
	{
	private:
		friend class AssetManager;
		/// Is nullptr if the shader could not be loaded. In this case, the default shader is used
		std::shared_ptr<ShaderData> data{ nullptr };
		/// path to the default shader (relative to resource directory)
		static constexpr std::string_view defaultPath{ "shaders/basic.shader" };
		/// The default ShaderData that is used instead of invalid shaders.
		inline static std::shared_ptr<ShaderData> defaultData{ nullptr };
		/// Map storing loaded shaders to avoid compiling a shader again that is already in use.
		inline static std::unordered_map<std::string, std::weak_ptr<ShaderData>> loadedData;
		/// Returns the ID of the program on the GPU
		unsigned int getProgramID() const;
		/// Loads the default shader. Is called in AssetManager::initialize().
		static void initialize();
		/// Terminates shader handling. Is called in AssetManager::terminate().
		static void terminate();
		/// Helper function for loading shaders. Returns nullptr if the shader could not be loaded
		static std::shared_ptr<ShaderData> load(const std::string& vertexShaderPath, const std::string& fragmentShaderPath);
	public:
		Shader() = default;
		/// Load shader from a given path (relative to the resource directory or absolute)
		explicit Shader(const std::string& path)
			: data(load(path, path)) {}
		/// Load shader from two files for the vertex and fragment shader.
		Shader(const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
			: data(load(vertexShaderPath, fragmentShaderPath)) {}
		/// Binds this shader
		void bind() const;
		/// Unbinds the current shader
		static void unbind();
		/// Setting uniforms
		template<typename T>
		void setUniform(const std::string& name, const T& value) const;
		/// Set model, view and projection matrix uniforms all at once
		void setModelViewProjection(const Mat4f& model, const Mat4f& view, const Mat4f& projection) const;
		/// Returns true if this shader is valid and corresponds to a shader on the GPU
		bool isValid() const { return data != nullptr; }
	};

	/// Specializations for all supported uniform types (defined in Shader.cpp)
	template<> void Shader::setUniform<float>(const std::string& name, const float& value) const;
	template<> void Shader::setUniform<Vec2f>(const std::string& name, const Vec2f& value) const;
	template<> void Shader::setUniform<Vec3f>(const std::string& name, const Vec3f& value) const;
	template<> void Shader::setUniform<Vec4f>(const std::string& name, const Vec4f& value) const;
	template<> void Shader::setUniform<int>(const std::string& name, const int& value) const;
	template<> void Shader::setUniform<Mat3f>(const std::string& name, const Mat3f& value) const;
	template<> void Shader::setUniform<Mat4f>(const std::string& name, const Mat4f& value) const;
	template<> void Shader::setUniform<Color3f>(const std::string& name, const Color3f& value) const;
	template<> void Shader::setUniform<Color4f>(const std::string& name, const Color4f& value) const;
	template<> void Shader::setUniform<Vec2i>(const std::string& name, const Vec2i& value) const;
	template<> void Shader::setUniform<Vec3i>(const std::string& name, const Vec3i& value) const;
	template<> void Shader::setUniform<Vec4i>(const std::string& name, const Vec4i& value) const;

	bool isOfType(const nlohmann::json& json, JsonTag<Shader> tag);
	Shader parseJson(const nlohmann::json& json, JsonTag<Shader> tag);

}