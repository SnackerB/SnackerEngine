#pragma once

#include "Core/Scene.h"
#include "Utility\Buffer.h"
#include "Utility/Timer.h"

#include <string>
#include <chrono>
#include <random>
#include <vector>
#include <optional>
#include <string_view>
#include "External\nlohmann_json\json.hpp"

//----------------------------------------------------------------------------------------------------------
/// Forward declaration of GLFWindow class
struct GLFWwindow;
//----------------------------------------------------------------------------------------------------------
namespace SnackerEngine
{
	//------------------------------------------------------------------------------------------------------
	/// This is the main class for controlling the engine!
	/// Note that this is a purely static class
	class Engine
	{
		/// Path to resource folder
		inline static std::vector<std::string> resourcePaths{};
		/// Currently active scene
		inline static Scene* activeScene = nullptr;
		/// The last time the active scene was updated
		inline static std::chrono::steady_clock::time_point lastUpdateTime{};
		/// bool that decides if the engine is currently running
		inline static bool running;
		/// Whether VSync is turned on
		inline static bool isEnabledVSync{ true };
		/// Timer for capping draw fps and computing updates.
		inline static Timer drawTimer{};

		/// Determines the resource path. Prints info/error about the location of the path
		static bool determineResourcePath(const std::string& resourceFolderPath = "");
		/// Callback functions
		static void callbackKeyboard(GLFWwindow* window, int key, int scancode, int action, int mods);
		static void callbackMouseButton(GLFWwindow* window, int button, int action, int mods);
		static void callbackMouseMotion(GLFWwindow* window, double xpos, double ypos);
		static void callbackWindowResize(GLFWwindow* window, int width, int height);
		static void callbackWindowPos(GLFWwindow* window, int posX, int posY);
		static void callbackMouseScroll(GLFWwindow* window, double xoffset, double yoffset);
		static void callbackCharacterInput(GLFWwindow* window, unsigned int codepoint);
		/// Helper function that sets the window size
		static void onUpdateWindowSize(Vec2i windowSize);
		/// Helper function that searches all resource folders for the given file. 
		/// Returns the full path if the file was found.
		static std::optional<std::string> findInResourceFolders(std::string_view path);
	public:
		/// Initializes the engine and creates a window
		static bool initialize(const int& windowWidth, const int& windowHeight, const std::string& windowName, const std::string& resourceFolderPath = "");
		/// Terminates the engine
		static void terminate();
		/// Sets the active scene
		static void setActiveScene(Scene& scene);
		/// Starts the main loop
		static void startup();
		/// Enables or disables VSync. Only call after initialize().
		static void setVSync(bool enable);
		/// Returns whether VSync is enabled
		static bool getVSync() { return isEnabledVSync; }
		/// Limits the frame rate, 0 means no limit. Works together with VSync.
		static void setMaxFramesPerSecond(unsigned int framesPerSecond);
		static unsigned int getMaxFramesPerSecond();
		/// Returns the x and y dpi of the monitor the engine is run on
		static Vec2<unsigned int> getDPI();
		/// Returns the mouse position
		static Vec2d getMousePosition();
		/// Sets the window size
		static void setWindowSize(Vec2i windowSize);
		/// Sets the window position
		static void setWindowPosition(Vec2i windowPosition);
		/// Returns the current string stored in the clipboard
		static std::optional<std::string> getClipboardString();
		/// Sets the given string to be stored in the clipboard
		static void setClipboardString(const std::string& string);
		/// Stops the engine, can be called by scenes, eg. when a "Return to Desktop" button is clicked
		static void stopEngine();
		/// Adds a new resource folder path. Paths are relative to the executable
		static void addResourceFolderPath(const std::string& path);
		/// Checks if the given file exists relative to any of the known resource folder
		/// paths. If it does, the full path is returned (relative to the executable). If it does not, 
		/// an empty optional is returned instead
		static std::optional<std::string> getFullPath(std::string_view path);
		/// Returns the default resource path (the first of the known resource paths)
		static const std::string& getDefaultResourcePath();
		/// Loads a file relative to the resource path. Returns an empty optional if anything fails
		static std::optional<Buffer> loadFileRelativeToResourcePath(std::string_view path);
		/// Checks if the given file exists relative to the resource path.
		static bool doesFileExistsRelativeToResourcePath(std::string_view path);
		/// Loads and parses a JSON file relative to the resource path. Returns an
		/// empty optional if anything fails
		static std::optional<nlohmann::json> loadJSONRelativeToResourcePath(std::string_view path);
		/// Saves JSON into a file relative to the resource path. Returns true on success
		static bool saveJSONRelativeToResourcePath(const nlohmann::json& json, const std::string& path);
		/// Deleted constructor: this is a static class!
		Engine() = delete;
	};
	//------------------------------------------------------------------------------------------------------
}