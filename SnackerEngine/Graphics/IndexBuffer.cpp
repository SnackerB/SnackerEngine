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
		// TODO: maybe add more allowed modes (like DYNAMIC_DRAW)
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
		indexCount = static_cast<unsigned int>(indices.size());
#ifdef _DEBUG
		unbind();
#endif // _DEBUG
	}
}