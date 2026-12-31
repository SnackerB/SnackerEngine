#pragma once

#include "Math/Vec.h"
#include "Graphics/Model.h"
#include "Graphics/Material.h"
#include "Graphics/Color.h"

namespace SnackerEngine
{
	/// This is the main class for rendering everything.
	/// Note that it is a fully static class that cannot be constructed
	class Renderer
	{
		friend class Engine;
		/// Clear color
		inline static Color3f clearColor{};
		/// Whether vSync is turned on
		inline static bool isEnabledVSync = true;
		/// Camera matrices used by draw()
		inline static Mat4f viewMatrix = Mat4f::Identity();
		inline static Mat4f projectionMatrix = Mat4f::Identity();
		/// Initializes the Renderer. Also initializes glew. GLFW must be initialized before calling, i.e. 
		/// Window::initialize() must be called first. Returns true on success and false if something went wrong. 
		/// Called by Engine::initialize.
		static bool initialize(bool vSync);
	public:
		/// Deleted constructor: this is a purely static class!
		Renderer() = delete;
		/// Clears the screen
		static void clear();
		/// Sets clear color
		static void setClearColor(const Color3f& clearColor);
		/// Sets the view and projection matrices (i.e., the camera!)
		static void setCamera(const Mat4f& viewMatrix, const Mat4f& projectionMatrix);
		/// Swaps the front and back buffer. Should be called everytime after Rendering!
		static void swapBuffers();
		/// Changes the viewPort. Should e.g. be called after every window resize.
		static void changeViewPort(const Vec2i& viewPort);
		/// Enables depth testing
		static void enableDepthTesting();
		/// Disables depth testing
		static void disableDepthTesting();
		/// Enables blending
		static void enableBlending();
		/// Disables blending
		static void disableBlending();
		/// Enables the scissor test (rectangle clipping)
		static void enableScissorTest(const Vec2i& position, const Vec2i& size);
		static void enableScissorTest(const Vec4i& clippingBox);
		/// Disables scissor test
		static void disableScissorTest();
		/// Enables or disables vSync. Only call while Engine is running.
		static void setVSync(bool enable);
		/// Returns whether vSync is enabled
		static bool getVSync() { return isEnabledVSync; }
		/// Draws a model with the given material and modelMatrix
		static void draw(const Model& model, const Material& material, const Mat4f& modelMatrix);
		/// Draws a given model, with shaders, textures etc. already bound.
		/// Note: This will be removed in the future.
		static void draw(const Model& model);
	};
}