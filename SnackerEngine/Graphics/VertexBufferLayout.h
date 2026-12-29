#pragma once

#include <vector>

namespace SnackerEngine
{
	struct VertexBufferElement
	{
		enum class Type
		{
			FLOAT,
			UNSIGNED_INT,
			UNSIGNED_BYTE
		};
		/// The type of this VertexBufferElement
		Type type{ Type::FLOAT };
		/// The number of elements of the above type
		unsigned int count{ 0 };
		/// if true, this maps eg. integers to the range [-1, 1] (or [0, 1] if they're unsigned).
		/// True is only used for unsigned char.
		bool normalized{ false };

		/// Helper function that can be used to determine the size of a given type
		static unsigned int getSizeOfType(Type type);
	};

	class VertexBufferLayout
	{
	private:
		/// Vector of VertexBufferElement objects
		std::vector<VertexBufferElement> elements{};
		/// Size of one vertex in bytes
		unsigned int stride{ 0 };
	public:
		// New data types can be defined in the .cpp file, if this is necessary!
		// Currently supported types: 
		//		float, unsigned int, unsigned char, Vec2<unsigned int>,
		//		Vec3<unsigned int>, Vec2f, Vec3f
		template<typename T>
		void push(unsigned int count);

		const inline std::vector<VertexBufferElement>& getElements() const { return elements; }
		const inline unsigned int getStride() const { return stride; }
	};
}