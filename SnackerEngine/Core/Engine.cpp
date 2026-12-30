#include "Core/Engine.h"
#include "Core/ResourceDirectories.h"
#include "AssetManager/AssetManager.h"
#include "Graphics/Renderer.h"
#include "Core/Log.h"
#include "Utility/Timer.h"
#include "Gui/GuiManager.h"
#include "Graphics/Window.h"

#include <GLFW/glfw3.h>
#include <cmath>
#include <thread>

namespace SnackerEngine
{
	void Engine::callbackKeyboard(GLFWwindow* window, int key, int scancode, int action, int mods)
	{
		if (activeScene)
		{
			activeScene->callbackKeyboard(key, scancode, action, mods);
		}
	}

	void Engine::callbackMouseButton(GLFWwindow* window, int button, int action, int mods)
	{
		if (activeScene)
		{
			activeScene->callbackMouseButton(button, action, mods);
		}
	}

	void Engine::callbackMouseMotion(GLFWwindow* window, double xpos, double ypos)
	{
		if (activeScene)
		{
			activeScene->callbackMouseMotion(Vec2d(xpos, ypos));
		}
	}

	void Engine::callbackWindowResize(GLFWwindow* window, int width, int height)
	{
		if (!Window::onUpdateWindowSize(window, width, height)) return;
		Renderer::changeViewPort(Window::getSize());
		if (activeScene) activeScene->callbackWindowResize(Window::getSize());
	}

	void Engine::callbackWindowPosition(GLFWwindow* window, int posX, int posY)
	{
		// If the window is minimized, do nothing (would otherwise report (-32000, -32000) as window position)
		if (Window::isMinimized()) return;
		if (activeScene) activeScene->callbackWindowPosition(Vec2i(posX, posY));
	}

	void Engine::callbackMouseScroll(GLFWwindow* window, double xoffset, double yoffset)
	{
		if (activeScene)
		{
			activeScene->callbackMouseScroll(Vec2d(xoffset, yoffset));
		}
	}

	void Engine::callbackCharacterInput(GLFWwindow* window, unsigned int codepoint)
	{
		if (activeScene)
		{
			activeScene->callbackCharacterInput(codepoint);
		}
	}

	bool Engine::initialize(const EngineSettings& settings)
	{
		// Initialize resource directory
		if (!ResourceDirectories::initialize(settings.resourceDirectoryPath))
			return false;
		// Initialize Window and Renderer class, which also setup GLFW and glew
		if (!Window::initialize(settings.windowSize, settings.windowName))
			return false;
		if (!Renderer::initialize(settings.vSync)) {
			Window::terminate();
			return false;
		}
		// Set max frames per second
		setMaxFramesPerSecond(settings.maxFramesPerSecond);
		// Initialize AssetManager class
		AssetManager::initialize();
		// Initialize GuiManager
		GuiManager::initialize();

		// Register GLFW callbacks
		glfwSetKeyCallback(Window::activeWindow, &callbackKeyboard);
		glfwSetMouseButtonCallback(Window::activeWindow, &callbackMouseButton);
		glfwSetCursorPosCallback(Window::activeWindow, &callbackMouseMotion);
		glfwSetWindowSizeCallback(Window::activeWindow, &callbackWindowResize);
		glfwSetWindowPosCallback(Window::activeWindow, &callbackWindowPosition);
		glfwSetScrollCallback(Window::activeWindow, &callbackMouseScroll);
		glfwSetCharCallback(Window::activeWindow, &callbackCharacterInput);

		// Initialize draw timer
		drawTimer.setMaxBacklog(0.05);

		running = true;
		return true;
	}

	void Engine::terminate()
	{
		// Scenes own textures, shaders etc. and need to be destroyed while OpenGL is still running
		nextScene = nullptr;
		activeScene = nullptr;
		GuiManager::terminate();
		AssetManager::terminate();
		// Note: Renderer doesn't need to be terminated.
		Window::terminate();
	}

	void Engine::mainLoop()
	{
		while (!Window::shouldClose() && running)
		{
			if (nextScene) startNextScene();
			// Compute time since last update
			auto now = std::chrono::steady_clock::now();
			const double dt = std::chrono::duration<double>(now - lastUpdateTime).count();
			lastUpdateTime = now;
			// Update active scene
			activeScene->update(dt);
			if (Window::isMinimized()) {
				// Window is minimized. We don't need to draw anything, but we should still
				// wait s.t. we don't spin and use 100% of the CPU
				glfwWaitEventsTimeout(1.0 / 120.0); // Also processes events
			}
			else {
				if (drawTimer.tick(dt).first) {
					// Render scene!
					Renderer::clear();
					activeScene->draw();
					Renderer::swapBuffers();
				}
				else {
					// It is too early for the next frame. We can sleep!
					std::this_thread::sleep_for(std::chrono::duration<double>(drawTimer.getTimeUntilNextTick()));
				}
			}
			// Poll for and process events
			glfwPollEvents();
		}
	}
	
	void Engine::startNextScene()
	{
		activeScene = nullptr; // Destroy old scene
		activeScene = std::move(nextScene);
		activeScene->initialize();
		lastUpdateTime = std::chrono::steady_clock::now(); // Loading time is not part of first dt
	}
	
	void Engine::changeScene(std::unique_ptr<Scene> scene)
	{
		nextScene = std::move(scene);
	}
	
	void Engine::setMaxFramesPerSecond(unsigned int framesPerSecond)
	{
		drawTimer.setFramesPerSecond(framesPerSecond);
	}
	
	unsigned int Engine::getMaxFramesPerSecond()
	{
		return static_cast<unsigned int>(std::round(drawTimer.getFramesPerSecond()));
	}
	
	std::optional<std::string> Engine::getClipboardString()
	{
		const char* text = glfwGetClipboardString(Window::activeWindow);
		if (text) return std::string(text);
		return std::nullopt;
	}

	void Engine::setClipboardString(const std::string& string)
	{
		glfwSetClipboardString(Window::activeWindow, string.c_str());
	}

	void Engine::stopEngine()
	{
		running = false;
	}

}

