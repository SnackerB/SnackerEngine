#include "Graphics/VertexArray.h"
#include "Core/Log.h"

#include <GL/glew.h>

namespace SnackerEngine
{
	
	void VertexArray::bind() const
	{
		if (glObject.isValid()) {
			glBindVertexArray(glObject.getID());
		}
		else {
			warningLogger << LOGGER::BEGIN << "Tried to bind invalid VertexArray." << LOGGER::ENDL;
		}
	}

	void VertexArray::unbind()
	{
		glBindVertexArray(0);
	}

	void VertexArray::bindBuffer(const VertexBuffer& buffer)
	{
		if (glObject.isValid()) {
			warningLogger << LOGGER::BEGIN << "Tried to bind buffer to an already initialized VertexArray." << LOGGER::ENDL;
			return;
		}
		// Generate new vertexArray
		unsigned int id = 0;
		glGenVertexArrays(1, &id);
		glObject = GLObject(GLObject::Type::VERTEX_ARRAY, id);
		// Bind it and the buffer
		glBindVertexArray(glObject.getID());
		buffer.bind();
		// go through layout and call VertexAttribPointer with the correct parameters
		const auto& elements = layout.getElements();
		unsigned int offset = 0;
		for (unsigned int i = 0; i < elements.size(); i++)
		{
			const auto& element = elements[i];
			glEnableVertexAttribArray(i);
			unsigned int elementType = GL_FLOAT;
			switch (element.type)
			{
			case VertexBufferElement::Type::FLOAT: elementType = GL_FLOAT; break;
			case VertexBufferElement::Type::UNSIGNED_INT: elementType = GL_UNSIGNED_INT; break;
			case VertexBufferElement::Type::UNSIGNED_BYTE: elementType = GL_UNSIGNED_BYTE; break;
			default:
				elementType = GL_FLOAT; break;
			}
			glVertexAttribPointer(i, element.count, elementType,
				element.normalized, layout.getStride(), reinterpret_cast<const void*>(static_cast<std::size_t>(offset)));
			offset += element.count * VertexBufferElement::getSizeOfType(element.type);
		}
#ifndef NDEBUG
		unbind();
		VertexBuffer::unbind();
#endif // NDEBUG
	}

	void VertexArray::bindBuffer(const VertexBuffer& buffer, const VertexBufferLayout& layout)
	{
		if (glObject.isValid()) {
			warningLogger << LOGGER::BEGIN << "Tried to bind buffer to an already initialized VertexArray." << LOGGER::ENDL;
			return;
		}
		this->layout = layout;
		bindBuffer(buffer);
	}
}