#include "Graphics/Renderer.h"
#include "Core/Log.h"
#include "Utility/Assertions.h"
#include "Graphics/Window.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

namespace SnackerEngine
{

#ifndef NDEBUG
	/// This callback is called by OpenGL directly inside the function that caused the message
	static void GLAPIENTRY onMessageGL(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam)
	{
		if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
		if (type == GL_DEBUG_TYPE_ERROR) {
			errorLogger << LOGGER::BEGIN << "OpenGL: " << message << LOGGER::ENDL;
			ASSERT(false);
		}
		else warningLogger << LOGGER::BEGIN << "OpenGL: " << message << LOGGER::ENDL;
	}
#endif // NDEBUG

	bool Renderer::initialize(bool vSync)
	{
		// Make the window's context current
		glfwMakeContextCurrent(Window::activeWindow);
		// Initialize glew
		if (glewInit() != GLEW_OK)
		{
			errorLogger << LOGGER::BEGIN << "Glew could not be initialized!" << LOGGER::ENDL;
			return false;
		}
#ifndef NDEBUG
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallback(&onMessageGL, nullptr);
#endif // NDEBUG
		// Enable Multisampling
		glEnable(GL_MULTISAMPLE);
		// Print out version
		infoLogger << LOGGER::BEGIN << "Running on GL version " << glGetString(GL_VERSION) << LOGGER::ENDL;
		// Enable depth testing
		glEnable(GL_DEPTH_TEST);
		// Make cubemaps seamless
		glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
		// Enable blending
		enableBlending();
		// Enable/disable vSync
		setVSync(vSync);
		// The rows of our images have no gaps
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // when uploading
		glPixelStorei(GL_PACK_ALIGNMENT, 1); // when reading back
		// Successfully initialized!
		return true;
	}

	void Renderer::clear()
	{
		glClearColor(static_cast<GLclampf>(clearColor.r), static_cast<GLclampf>(clearColor.g), static_cast<GLclampf>(clearColor.b), 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		// TODO: When adding support for the stencil buffer, add GL_STENCIL_BUFFER_BIT to glClear
	}

	void Renderer::setClearColor(const Color3f& clearColor)
	{
		Renderer::clearColor = clearColor;
	}

	void Renderer::setCamera(const Mat4f& viewMatrix, const Mat4f& projectionMatrix)
	{
		Renderer::viewMatrix = viewMatrix;
		Renderer::projectionMatrix = projectionMatrix;
	}

	void Renderer::swapBuffers()
	{
		glfwSwapBuffers(Window::activeWindow);
	}

	void Renderer::changeViewPort(const Vec2i& viewPort)
	{
		glViewport(0, 0, viewPort.x, viewPort.y);
	}

	void Renderer::enableDepthTesting()
	{
		glEnable(GL_DEPTH_TEST);
	}

	void Renderer::disableDepthTesting()
	{
		glDisable(GL_DEPTH_TEST);
	}

	void Renderer::enableBlending()
	{
		glEnable(GL_BLEND);
		// TODO: Make the blend function / blend mode variable!
		glBlendFuncSeparate(
			GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, // color
			GL_ONE, GL_ONE_MINUS_SRC_ALPHA        // alpha
		);
	}

	void Renderer::disableBlending()
	{
		glDisable(GL_BLEND);
	}

	void Renderer::enableScissorTest(const Vec2i& position, const Vec2i& size)
	{
		glEnable(GL_SCISSOR_TEST);
		glScissor(position.x, position.y, size.x, size.y);
	}

	void Renderer::enableScissorTest(const Vec4i& clippingBox)
	{
		glEnable(GL_SCISSOR_TEST);
		glScissor(clippingBox.x, clippingBox.y, clippingBox.z, clippingBox.w);
	}

	void Renderer::disableScissorTest()
	{
		glDisable(GL_SCISSOR_TEST);
	}

	void Renderer::setVSync(bool enable)
	{
		isEnabledVSync = enable;
		glfwSwapInterval(enable ? 1 : 0);
	}

	void Renderer::draw(const Model& model, const Material& material, const Mat4f& modelMatrix)
	{
		material.bind();
		material.getShader().setModelViewProjection(modelMatrix, viewMatrix, projectionMatrix);
		draw(model);
#ifndef NDEBUG
		material.unbind();
#endif // NDEBUG
	}

	void Renderer::draw(const Model& model)
	{
		for (const auto& mesh : model.getMeshes()) {
			if (!mesh.isValid()) continue;
			mesh.bind();
			// TODO: Add other draw modes than Triangles. E.g. lines would be useful for drawing collision boxes.
			glDrawElements(GL_TRIANGLES, mesh.getIndexBuffer().getCount(), GL_UNSIGNED_INT, 0);
#ifndef NDEBUG
			Mesh::unbind();
#endif // NDEBUG
		}
	}

}
