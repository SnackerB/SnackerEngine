#include "Engine.h"
#include "AssetManager/AssetManager.h"
#include "Graphics/Renderer.h"
#include "Core/Log.h"
#include "Utility/Timer.h"
#include "Gui/GuiManager.h"
#include "Graphics/Window.h"

#include <filesystem>
#ifdef _WIN32
#include <Windows.h>
#endif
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
		if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) return;
		if (activeScene)
		{
			activeScene->callbackWindowPosition(Vec2i(posX, posY));
		}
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

	std::optional<std::string> Engine::findInResourceFolders(std::string_view path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path);
			if (std::filesystem::exists(fullPath)) return fullPath;
		}
		return std::nullopt;
	}

	/// Helper function that adds a trailing slash to the end of a path
	static std::string addTrailingSlash(std::string path)
	{
		if (!path.empty() && path.back() != '/' && path.back() != '\\') path += '/';
		return path;
	}

	bool Engine::determineResourcePath(const std::string& resourceFolderPath)
	{
		std::vector<std::string> candidates = {
		"resources/",
		"../resources/",
		"../../resources/",
		"../SnackerEngine/resources/",
		"../../SnackerEngine/resources/",
		"../../../SnackerEngine/resources/",
		"../../../SnackerEngine/SnackerEngine/resources/",
		};
		if (!resourceFolderPath.empty()) candidates.insert(candidates.begin(), resourceFolderPath);
		// First check relative to the working directory, then relative to the executable
		std::filesystem::path basePathWorkingDir = std::filesystem::path{};
		std::filesystem::path basePathExecutable;
#ifdef _WIN32
		wchar_t pathExecutable[MAX_PATH]{};
		GetModuleFileNameW(nullptr, pathExecutable, MAX_PATH);
		basePathExecutable = std::filesystem::path(pathExecutable).parent_path();
#else
		basePathExecutable = std::filesystem::read_symlink("/proc/self/exe").parent_path();
#endif
		for (const std::string& candidate : candidates)
		{
			for (const std::filesystem::path& basePath : { basePathWorkingDir, basePathExecutable }) 
			{
				const std::filesystem::path path = basePath / candidate;
				if (!std::filesystem::is_directory(path)) continue;
				if (!resourceFolderPath.empty() && candidate != resourceFolderPath)
					warningLogger << LOGGER::BEGIN << "Could not find resource folder \"" << resourceFolderPath << "\"." << LOGGER::ENDL;
				// Convert path to string and add trailing slash
				resourcePaths = { addTrailingSlash(path.string())};
				infoLogger << LOGGER::BEGIN << "Resource path: \"" << resourcePaths[0] << "\"" << LOGGER::ENDL;
				return true;
			}
		}
		errorLogger << LOGGER::BEGIN << "Could not find resource folder!" << LOGGER::ENDL;
		return false;
	}

	bool Engine::initialize(const EngineSettings& settings)
	{
		// Search for resource path
		if (!determineResourcePath(settings.resourceFolderPath))
			return false;
		// Initialize Window and Renderer class, which also setup GLFW and glew
		if (!Window::initialize(Vec2i(settings.windowSize.x, settings.windowSize.y), settings.windowName))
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
				// wait s.t. we dont spin and use 100% of the CPU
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

	void Engine::addResourceFolderPath(const std::string& path)
	{
		resourcePaths.push_back(addTrailingSlash(path));
	}

	std::optional<std::string> Engine::getFullPath(std::string_view path)
	{
		std::optional<std::string> fullPath = findInResourceFolders(path);
		if (fullPath.has_value()) return fullPath;
		warningLogger << LOGGER::BEGIN << "Could not resolve full path for \"" << path << "\": No such file." << LOGGER::ENDL;
		return std::nullopt;
	}

	const std::string& Engine::getDefaultResourcePath()
	{
		static std::string emptyString = "";
		return resourcePaths.empty() ? emptyString : resourcePaths[0];
	}

	std::optional<Buffer> Engine::loadFileRelativeToResourcePath(std::string_view path)
	{
		std::optional<std::string> fullPath = findInResourceFolders(path);
		if (fullPath.has_value()) return Buffer::loadFromFile(fullPath.value());
		warningLogger << LOGGER::BEGIN << "Could not find file \"" << path << "\" relative to resource folders." << LOGGER::ENDL;
		return std::nullopt;
	}

	bool Engine::doesFileExistRelativeToResourcePath(std::string_view path)
	{
		return findInResourceFolders(path).has_value();
	}

	std::optional<nlohmann::json> Engine::loadJsonRelativeToResourcePath(std::string_view path)
	{
		std::optional<std::string> fullPath = findInResourceFolders(path);
		if (!fullPath.has_value()) {
			warningLogger << LOGGER::BEGIN << "Could not find file \"" << path << "\" relative to resource folders." << LOGGER::ENDL;
			return std::nullopt;
		}
		try
		{
			return loadJson(fullPath.value());
		}
		catch (const std::exception& e)
		{
			warningLogger << LOGGER::BEGIN << e.what() << LOGGER::ENDL;
			return std::nullopt;
		}
	}

	bool Engine::saveJsonRelativeToResourcePath(const nlohmann::json& json, const std::string& path)
	{
		if (resourcePaths.empty()) return false;
		// Overwrite the file if it exists, otherwise create it in the first resource folder
		std::optional<std::string> fullPath = findInResourceFolders(path);
		if (!fullPath.has_value()) fullPath = resourcePaths[0] + path;
		try {
			saveJson(json, fullPath.value());
			return true;
		}
		catch (const std::exception& e) {
			warningLogger << LOGGER::BEGIN << e.what() << LOGGER::ENDL;
			return false;
		}
	}
}

