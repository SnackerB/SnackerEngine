#include "Engine.h"
#include "AssetManager/AssetManager.h"
#include "Graphics/Renderer.h"
#include "Core/Log.h"
#include "Utility\Timer.h"
#include "Core/Assert.h"
#include "Gui/GuiManager.h"
#include "Utility\Random.h"

#include <filesystem>
#include <shellscalingapi.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

namespace SnackerEngine
{
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackKeyboard(GLFWwindow* window, int key, int scancode, int action, int mods)
	{
		if (activeScene)
		{
			activeScene->callbackKeyboard(key, scancode, action, mods);
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackMouseButton(GLFWwindow* window, int button, int action, int mods)
	{
		if (activeScene)
		{
			activeScene->callbackMouseButton(button, action, mods);
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackMouseMotion(GLFWwindow* window, double xpos, double ypos)
	{
		if (activeScene)
		{
			activeScene->callbackMouseMotion(Vec2d(xpos, ypos));
		}
		Vec2i screenDims = Renderer::getScreenDimensions();
		if (constrainMouseToScreenCenter) {
			GLCall(glfwSetCursorPos(window, screenDims.x / 2.0f, screenDims.y / 2.0f));
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackWindowResize(GLFWwindow* window, int width, int height)
	{
		// If the window is minimized, do nothing (would otherwise report (0, 0) as window size)
		if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) return;
		onUpdateWindowSize(Vec2i(width, height));
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackWindowPos(GLFWwindow* window, int posX, int posY)
	{
		// If the window is minimized, do nothing (would otherwise report (-32000, -32000) as window position)
		if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) return;
		if (activeScene)
		{
			activeScene->callbackWindowPosition(Vec2i(posX, posY));
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackMouseScroll(GLFWwindow* window, double xoffset, double yoffset)
	{
		if (activeScene)
		{
			activeScene->callbackMouseScroll(Vec2d(xoffset, yoffset));
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackCharacterInput(GLFWwindow* window, unsigned int codepoint)
	{
		if (activeScene)
		{
			activeScene->callbackCharacterInput(codepoint);
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::onUpdateWindowSize(Vec2i windowSize)
	{
		Renderer::screenDims = windowSize;
		Renderer::changeViewPort(Renderer::screenDims);
		if (activeScene)
		{
			activeScene->callbackWindowResize(windowSize);
		}
	}
	//------------------------------------------------------------------------------------------------------
	bool Engine::determineResourcePath(const std::string& resourceFolderPath)
	{
		if (resourceFolderPath != "" && std::filesystem::exists(resourceFolderPath)) 
		{
			resourcePaths = { resourceFolderPath };
			infoLogger << LOGGER::BEGIN << "Resource path relative to executable: \"" << resourceFolderPath << "\"" << LOGGER::ENDL;
		}
		else if (std::filesystem::exists("resources"))
		{
			resourcePaths = { "resources/" };
			infoLogger << LOGGER::BEGIN << "Resource path relative to executable: \"./resources/\"" << LOGGER::ENDL;
		}
		else if (std::filesystem::exists("../resources"))
		{
			resourcePaths = { "../resources/" };
			infoLogger << LOGGER::BEGIN << "Resource path relative to executable: \"../resources/\"" << LOGGER::ENDL;
		}
		else if (std::filesystem::exists("../../resources"))
		{
			resourcePaths = { "../../resources/" };
			infoLogger << LOGGER::BEGIN << "Resource path relative to executable: \"../../resources/\"" << LOGGER::ENDL;
		}
		else if (std::filesystem::exists("../SnackerEngine/resources"))
		{
			resourcePaths = { "../SnackerEngine/resources/" };
			infoLogger << LOGGER::BEGIN << "Resource path relative to executable: \"../SnackerEngine/resources/\"" << LOGGER::ENDL;
		}
		else if (std::filesystem::exists("../../SnackerEngine/resources"))
		{
			resourcePaths = { "../../SnackerEngine/resources/" };
			infoLogger << LOGGER::BEGIN << "Resource path relative to executable: \"../../SnackerEngine/resources/\"" << LOGGER::ENDL;
		}
		else if (std::filesystem::exists("../../../SnackerEngine/resources"))
		{
			resourcePaths = { "../../../SnackerEngine/resources/" };
			infoLogger << LOGGER::BEGIN << "Resource path relative to executable: \"../../../SnackerEngine/resources/\"" << LOGGER::ENDL;
		}
		else if (std::filesystem::exists("../../../SnackerEngine/SnackerEngine/resources"))
		{
			resourcePaths = { "../../../SnackerEngine/SnackerEngine/resources/" };
			infoLogger << LOGGER::BEGIN << "Resource path relative to executable: \"../../../SnackerEngine/resources/\"" << LOGGER::ENDL;
		}
		else
		{
			errorLogger << LOGGER::BEGIN << "Could not find resource folder!" << LOGGER::ENDL;
			return false;
		}
		return true;
	}
	//------------------------------------------------------------------------------------------------------
	bool Engine::initialize(const int& windowWidth, const int& windowHeight, const std::string& windowName, const std::string& resourceFolderPath)
	{
		// Initialize Renderer class and create window
		if (!Renderer::initialize(windowWidth, windowHeight, windowName))
			return false;
		// Search for resource path
		if (!determineResourcePath(resourceFolderPath))
			return false;
		// Initialize AssetManager class
		AssetManager::initialize();
		/// Initialize GuiManager
		GuiManager::initialize();

		// Register GLFW callbacks
		GLCall(glfwSetKeyCallback(Renderer::activeWindow, &callbackKeyboard));
		GLCall(glfwSetMouseButtonCallback(Renderer::activeWindow, &callbackMouseButton));
		GLCall(glfwSetCursorPosCallback(Renderer::activeWindow, &callbackMouseMotion));
		GLCall(glfwSetWindowSizeCallback(Renderer::activeWindow, &callbackWindowResize));
		GLCall(glfwSetWindowPosCallback(Renderer::activeWindow, &callbackWindowPos));
		GLCall(glfwSetScrollCallback(Renderer::activeWindow, &callbackMouseScroll));
		GLCall(glfwSetCharCallback(Renderer::activeWindow, &callbackCharacterInput));

		// Initialize random engine
		auto rd = std::random_device{};
		Engine::randomEngine = std::default_random_engine{ rd() };

		return true;
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::terminate()
	{
		GuiManager::terminate();
		AssetManager::terminate();
		//NetworkManager::cleanup();
		Renderer::terminate();
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::setActiveScene(Scene& scene)
	{
		activeScene = &scene;
		lastUpdateTime = std::chrono::high_resolution_clock::now();
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::startup()
	{
		// Create timer for capping draw fps TODO: Make this variable
		Timer drawTimer;
		lastUpdateTime = std::chrono::high_resolution_clock::now();
		// Main loop
		running = true;
		while (!glfwWindowShouldClose(Renderer::activeWindow) && running)
		{
			// Compute time since last update
			auto now = std::chrono::high_resolution_clock::now();
			long long microseconds = std::chrono::duration_cast<std::chrono::nanoseconds>(now - lastUpdateTime).count();
			double dt = (double(microseconds) / 1'000'000'000.0f);
			
			// Update active scene
			activeScene->update(dt);
			
			// Render scene!
			auto timerResult = drawTimer.tick(dt);
			if (timerResult.first) {
				Renderer::clear();
				activeScene->draw();
				Renderer::swapBuffers();
			}

			// Poll for and process events
			GLCall(glfwPollEvents());

			// Update the lastUpdateTime
			lastUpdateTime = now;
		}
	}
	//------------------------------------------------------------------------------------------------------
	Vec2i Engine::constrainMouseCenter(const bool& enable)
	{
		constrainMouseToScreenCenter = enable;
		Vec2i mousePos = Renderer::screenDims / 2;
		glfwSetCursorPos(Renderer::activeWindow, mousePos.x, mousePos.y);
		return mousePos;
	}
	//------------------------------------------------------------------------------------------------------
	Vec2<unsigned int> Engine::getDPI()
	{
		Vec2<unsigned int> result{};
		HRESULT temp = GetDpiForMonitor(
			MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY),
			MDT_EFFECTIVE_DPI,
			&result.x,
			&result.y
		);
		if (temp != S_OK) {
			warningLogger << LOGGER::BEGIN << "Was unable to determine monitor DPI. Using default DPI." << LOGGER::ENDL;
			return Vec2<unsigned int>(10, 10);
		}
		return result;
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::setWindowSize(Vec2i windowSize)
	{
		// Clip window to native screen dimensions if it is too large
		Vec2i nativeScreenDims = Renderer::getNativeScreenDimensions();
		if (nativeScreenDims.x < windowSize.x)
			windowSize.x = nativeScreenDims.x;
		if (nativeScreenDims.y < windowSize.y)
			windowSize.y = nativeScreenDims.y;
		GLCall(glfwSetWindowSize(Renderer::activeWindow, windowSize.x, windowSize.y));
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::setWindowPosition(Vec2i windowPosition)
	{
		GLCall(glfwSetWindowPos(Renderer::activeWindow, windowPosition.x, windowPosition.y));
	}
	//------------------------------------------------------------------------------------------------------
	std::optional<std::string> Engine::getClipboardString()
	{
		const char* text = glfwGetClipboardString(Renderer::activeWindow);
		if (text) return std::string(text);
		return std::nullopt;
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::setClipboardString(const std::string& string)
	{
		glfwSetClipboardString(Renderer::activeWindow, string.c_str());
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::stopEngine()
	{
		running = false;
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::addResourceFolderPath(const std::string& path)
	{
		resourcePaths.push_back(path);
	}
	//------------------------------------------------------------------------------------------------------
	std::optional<std::string> Engine::getFullPath(std::string_view path)
	{
		for (const auto& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path.data());
			if (std::filesystem::exists(fullPath))
				return fullPath;
		}
		if (std::filesystem::exists(path))
			return path.data();
		warningLogger << LOGGER::BEGIN << "Could not resolve full path for \"" << path << "\": No such file." << LOGGER::ENDL;
		return {};
	}
	//------------------------------------------------------------------------------------------------------
	const std::string& Engine::getDefaultResourcePath()
	{
		static std::string emptyString = "";
		return Engine::resourcePaths.empty() ? emptyString : Engine::resourcePaths[0];
	}
	//------------------------------------------------------------------------------------------------------
	std::optional<Buffer> Engine::loadFileRelativeToResourcePath(std::string_view path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path.data());
			if (std::filesystem::exists(fullPath)) {
				return Buffer::loadFromFile(fullPath);
			}
		}
		warningLogger << LOGGER::BEGIN << "Could not find file \"" << path << "\" relative to resource folders." << LOGGER::ENDL;
		return std::nullopt;
	}
	//------------------------------------------------------------------------------------------------------
	bool Engine::doesFileExistsRelativeToResourcePath(std::string_view path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path.data());
			if (std::filesystem::exists(fullPath)) {
				return true;
			}
		}
		return false;
	}
	//------------------------------------------------------------------------------------------------------
	std::optional<nlohmann::json> Engine::loadJSONRelativeToResourcePath(std::string_view path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path.data());
			if (std::filesystem::exists(fullPath)) {
				try
				{
					return loadJson(fullPath);
				}
				catch (const std::exception& e)
				{
					warningLogger << LOGGER::BEGIN << e.what() << LOGGER::ENDL;
					return std::nullopt;
				}
			}
		}
		warningLogger << LOGGER::BEGIN << "Could not find file \"" << path << "\" relative to resource folders." << LOGGER::ENDL;
		return std::nullopt;
	}
	//------------------------------------------------------------------------------------------------------
	bool Engine::saveJSONRelativeToResourcePath(const nlohmann::json& json, const std::string& path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + path;
			if (std::filesystem::exists(fullPath)) {
				try
				{
					saveJson(json, fullPath);
					return true;
				}
				catch (const std::exception&) 
				{
					return false;
				}
			}
		}
		if (!resourcePaths.empty()) {
			std::string fullPath = resourcePaths.front() + path;
			try
			{
				saveJson(json, fullPath);
				return true;
			}
			catch (const std::exception&) 
			{
				return false;
			}
		}
		return false;
	}
	//------------------------------------------------------------------------------------------------------
}

