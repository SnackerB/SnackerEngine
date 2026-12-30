#include "Graphics/VertexBufferLayout.h"
#include "Math/Vec.h"
#include "Utility/Assertions.h"

namespace SnackerEngine
{
	unsigned int VertexBufferElement::getSizeOfType(VertexBufferElement::Type type)
	{
		switch (type)
		{
		case Type::FLOAT: return 4;
		case Type::UNSIGNED_INT: return 4;
		case Type::UNSIGNED_BYTE: return 1;
		default:
			ASSERT(false);
			break;
		}
		return 0;
	}

	template<>
	void VertexBufferLayout::push<float>(unsigned int count)
	{
		elements.push_back({ VertexBufferElement::Type::FLOAT, count, false });
		stride += count * VertexBufferElement::getSizeOfType(VertexBufferElement::Type::FLOAT);
	}

	template<>
	void VertexBufferLayout::push<Vec2f>(unsigned int count)
	{
		elements.push_back({ VertexBufferElement::Type::FLOAT, count * 2, false });
		stride += count * 2 * VertexBufferElement::getSizeOfType(VertexBufferElement::Type::FLOAT);
	}

	template<>
	void VertexBufferLayout::push<Vec3f>(unsigned int count)
	{
		elements.push_back({ VertexBufferElement::Type::FLOAT, count * 3, false });
		stride += count * 3 * VertexBufferElement::getSizeOfType(VertexBufferElement::Type::FLOAT);
	}

	template<>
	void VertexBufferLayout::push<unsigned int>(unsigned int count)
	{
		elements.push_back({ VertexBufferElement::Type::UNSIGNED_INT, count, false });
		stride += count * VertexBufferElement::getSizeOfType(VertexBufferElement::Type::UNSIGNED_INT);
	}

	template<>
	void VertexBufferLayout::push<Vec2<unsigned int>>(unsigned int count)
	{
		elements.push_back({ VertexBufferElement::Type::UNSIGNED_INT, count * 2, false });
		stride += count * 2 * VertexBufferElement::getSizeOfType(VertexBufferElement::Type::UNSIGNED_INT);
	}

	template<>
	void VertexBufferLayout::push<Vec3<unsigned int>>(unsigned int count)
	{
		elements.push_back({ VertexBufferElement::Type::UNSIGNED_INT, count * 3, false });
		stride += count * 3 * VertexBufferElement::getSizeOfType(VertexBufferElement::Type::UNSIGNED_INT);
	}

	// unsigned chars are bytes!
	template<>
	void VertexBufferLayout::push<unsigned char>(unsigned int count)
	{
		elements.push_back({ VertexBufferElement::Type::UNSIGNED_BYTE, count, true });
		stride += count * VertexBufferElement::getSizeOfType(VertexBufferElement::Type::UNSIGNED_BYTE);
	}
}