#pragma once

#include "Graphics/Shader.h"
#include "Math/Vec.h"
#include "Graphics/Color.h"
#include "Math/Mat.h"
#include "Graphics/Texture.h"

#include <memory>
#include <variant>
#include <string>
#include <vector>

namespace SnackerEngine
{

	/// Forward declaration of MaterialData: the data shared by all copies of a material
	struct MaterialData;

	class Material
	{
	public:
		/// All types that a material can store
		using Value = std::variant<float, int, Vec2f, Vec3f, Vec4f, Vec2i, Vec3i, Vec4i, Color3f, Color4f, Mat3f, Mat4f>;
	private:
		friend class AssetManager;
		friend class Renderer;
		std::shared_ptr<MaterialData> data{ nullptr };
		/// Vector keeping track of all loaded and generated materials
		inline static std::vector<std::weak_ptr<MaterialData>> allMaterials;
		/// Helper function that adds a new material to allMaterials and deletes materials that are no longer used
		static void addMaterialToAllMaterials(std::weak_ptr<MaterialData> materialData);
		/// Helper constructor
		explicit Material(std::shared_ptr<MaterialData> data)
			: data{ std::move(data) } {}
		/// Binds the material (private: Only the Renderer should bind/unbind materials)
		void bind() const;
		/// Unbinds the material (private: Only the Renderer should bind/unbind materials)
		void unbind() const;
	public:
		Material() = default;
		/// Constructor from shader
		explicit Material(const Shader& shader);
		/// Loads a Material from a material file. The file can be relative to the resource directory, or absolute.
		/// Note: Currently this is not implemented and just prints an error.
		explicit Material(const std::string& path);
		/// Sets the value of the uniform with the given name. Changes all copies of this material!
		/// Does nothing if this material is empty (created with Material()).
		void set(const std::string& name, const Value& value);
		void set(const std::string& name, const Texture& value);
		/// Checks whether this material is valid
		bool isValid() const;
		/// Returns a copy of this material that can be modified independently
		Material copy() const;
		/// Returns the shader of this material
		Shader getShader() const;
	};
}