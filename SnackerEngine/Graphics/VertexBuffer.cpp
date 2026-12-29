#include "Graphics/VertexBuffer.h"
#include "Core/Log.h"

#include <GL/glew.h>

namespace SnackerEngine
{
	void VertexBuffer::setDataAndFinalize(const void* data, unsigned int size)
	{
		if (glObject.isValid()) {
			warningLogger << LOGGER::BEGIN << "Tried to set data of an already valid vertexBuffer." << LOGGER::ENDL;
			return;
		}
		// Generate one buffer and set the ID.
		unsigned int id;
		glGenBuffers(1, &id);
		glObject = GLObject(GLObject::Type::BUFFER, id);
		// Bind the buffer. GL_ARRAY_BUFFER is used for vertex data!
		glBindBuffer(GL_ARRAY_BUFFER, glObject.getID());
		// glBufferData creates a new data store for the buffer object currently bound to target. 
		// Any pre-existing data store is deleted.
		// - usage is a hint to the GL implementation as to how a buffer object's data store will be accessed. 
		// This enables the GL implementation to make more intelligent decisions that may significantly 
		// impact buffer object performance. It does not, however, constrain the actual usage of the data store. 
		// usage can be broken down into two parts: first, the frequency of access (modification and usage), 
		// and second, the nature of that access. The frequency of access may be one of these:
		// STREAM : The data store contents will be modified once and used at most a few times.
		// STATIC : The data store contents will be modified once and used many times.
		// DYNAMIC : The data store contents will be modified repeatedly and used many times.
		// The nature of access must be:
		// DRAW : The data store contents are modified by the application, 
		// and used as the source for GL drawing and image specification commands.
		// TODO: add more options (not just static and dynamic draw!)
		if (storageType == VertexBufferStorageType::STATIC)
		{
			glBufferData(GL_ARRAY_BUFFER, size, data, GL_STATIC_DRAW);
		}
		else if (storageType == VertexBufferStorageType::DYNAMIC)
		{
			glBufferData(GL_ARRAY_BUFFER, size, data, GL_DYNAMIC_DRAW);
		}
		else
		{
			warningLogger << LOGGER::BEGIN << "Used unknown storage type in VertexBuffer creation." << LOGGER::ENDL;
			return;
		}
		sizeInBytes = size;
#ifdef _DEBUG
		unbind();
#endif // _DEBUG
	}

	void VertexBuffer::changeSubData(const void* data, unsigned int size, unsigned int offset)
	{
		if (glObject.isValid()) {
			if (offset + size > sizeInBytes) {
				warningLogger << LOGGER::BEGIN << "Tried to changeSubData() past end of data in VertexBuffer." << LOGGER::ENDL;
				return;
			}
			glBindBuffer(GL_ARRAY_BUFFER, glObject.getID());
			glBufferSubData(GL_ARRAY_BUFFER, offset, size, data);
		}
		else {
			warningLogger << LOGGER::BEGIN << "Tried to change data of vertex buffer which has no data on the GPU." << LOGGER::ENDL;
		}
#ifdef _DEBUG
		unbind();
#endif // _DEBUG
	}

	void VertexBuffer::bind() const
	{
		if (glObject.isValid()) {
			glBindBuffer(GL_ARRAY_BUFFER, glObject.getID());
		}
		else {
			warningLogger << LOGGER::BEGIN << "Tried to bind vertex buffer which has no data on the GPU!" << LOGGER::ENDL;
		}
	}

	void VertexBuffer::unbind()
	{
		// Unbind all Buffers!
		glBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	void VertexBuffer::setStorageType(VertexBufferStorageType storageType)
	{
		if (glObject.isValid()) {
			warningLogger << LOGGER::BEGIN << "Tried to change storage type of vertex buffer which already has data on GPU!" << LOGGER::ENDL;
		}
		else {
			this->storageType = storageType;
		}
	}
}