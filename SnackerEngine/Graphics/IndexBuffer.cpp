#include "Graphics/IndexBuffer.h"
#include "Core/Log.h"

#include <GL/glew.h>

namespace SnackerEngine
{

	void IndexBuffer::bind() const
	{
		if (glObject.isValid()) {
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, glObject.getID());
		}
		else {
			warningLogger << LOGGER::BEGIN << "Tried to bind uninitialized IndexBuffer." << LOGGER::ENDL;
		}
	}

	void IndexBuffer::unbind()
	{
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	}

	void IndexBuffer::setIndices(const std::vector<unsigned int>& indices)
	{
		if (glObject.isValid()) {
			warningLogger << LOGGER::BEGIN << "Tried to set indices of an already valid IndexBuffer." << LOGGER::ENDL;
			return;
		}
		static_assert(sizeof(unsigned int) == sizeof(GLuint));
		unsigned int id = 0;
		glGenBuffers(1, &id);
		glObject = GLObject(GLObject::Type::BUFFER, id);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, glObject.getID());
		// GL_ELEMENT_ARRAY_BUFFER for indices. STATIC_DRAW: see VertexBuffer header!
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
		indexCount = static_cast<unsigned int>(indices.size());
#ifndef NDEBUG
		unbind();
#endif // NDEBUG
	}

	IndexBuffer IndexBuffer::copy() const
	{
		IndexBuffer result;
		if (!isValid()) return result;
		// Create a buffer of the same size, then copy the data directly on the GPU
		result.setIndices(std::vector<unsigned int>(indexCount));
		glBindBuffer(GL_COPY_READ_BUFFER, glObject.getID());
		glBindBuffer(GL_COPY_WRITE_BUFFER, result.glObject.getID());
		glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, 0, 0, indexCount * sizeof(unsigned int));
#ifndef NDEBUG
		glBindBuffer(GL_COPY_READ_BUFFER, 0);
		glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
#endif // NDEBUG
		return result;
	}

}