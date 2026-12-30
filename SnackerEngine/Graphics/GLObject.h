#pragma once

#include <utility>

namespace SnackerEngine
{

	/// Class owning an OpenGL object (buffers, vertex arrays, ...). Deletes the object in the destructor.
	/// Can be moved, but not copied. An ID of 0 means that there is no object.
	/// The intended use is that any class representing a low-level OpenGL concept (like buffers, vertex arrays,
	/// textures, etc.) owns one GLObject member of the matching type.
	class GLObject
	{
	public:
		/// The type of the object, decides how it is deleted
		enum class Type {
			BUFFER,
			VERTEX_ARRAY,
			FRAME_BUFFER,
			RENDER_BUFFER,
			PROGRAM,
			TEXTURE,
		};
	private:
		Type type{ Type::BUFFER };
		unsigned int id{ 0 };
		/// Deletes the object, if there is one
		void deleteObject();
	public:
		/// Constructors
		GLObject() = default;
		GLObject(Type type, unsigned int id) : type{ type }, id{ id } {}
		/// Destructor
		~GLObject() { deleteObject(); }
		/// Move constructor and assignment operator
		GLObject(GLObject&& other) noexcept : type{ other.type }, id{ std::exchange(other.id, 0) } {}
		GLObject& operator=(GLObject&& other) noexcept
		{
			if (this != &other) {
				deleteObject();
				type = other.type;
				id = std::exchange(other.id, 0);
			}
			return *this;
		}
		/// Deleted copy constructor and assignment operator
		GLObject(const GLObject& other) = delete;
		GLObject& operator=(const GLObject& other) = delete;
		/// Getters
		unsigned int getID() const { return id; }
		bool isValid() const { return id != 0; }
	};

}