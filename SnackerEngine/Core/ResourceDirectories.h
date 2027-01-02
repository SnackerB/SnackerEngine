#pragma once

#include "Utility/Buffer.h"
#include "Utility/Json.h"

#include <vector>
#include <string>
#include <optional>
#include <string_view>

namespace SnackerEngine
{

	class ResourceDirectories
	{
		friend class Engine;
		/// Paths to all known resource directories. The first one is the default
		inline static std::vector<std::string> directories{};
		/// Helper function that searches all resource directories for the given file. 
		/// Returns the full path if the file was found.
		static std::optional<std::string> find(std::string_view path);
		/// Determines the resource directory. Prints info/error about the location of the path.
		/// Called by Engine::initialize().
		static bool initialize(const std::string& resourceDirectoryPath);
	public:
		/// Deleted constructor: this is a purely static class!
		ResourceDirectories() = delete;
		/// Adds a new resource directory path, either absolute or relative to the working directory
		static void addDirectory(const std::string& path);
		/// Searches the given file in all known resource directories. Returns the full path,
		/// or an empty optional if the file was not found. Absolute paths also work.
		static std::optional<std::string> getFullPath(std::string_view path);
		/// Returns the full path for writing a file. If the file already exists in one of the resource directories, this is
		/// its path, otherwise it's a path in the default resource directory. Absolute paths are returned unchanged.
		static std::string getFullPathForWriting(std::string_view path, bool createMissingDirs = true);
		/// Returns the default resource directory (the first of the known resource directories)
		static const std::string& getDefaultDirectory();
		/// Loads a file relative to the resource directory. Returns an empty optional if anything fails
		static std::optional<Buffer> loadFile(std::string_view path);
		/// Checks if the given file exists relative to the resource directory.
		static bool doesFileExist(std::string_view path);
		/// Reads and parses a json file relative to the resource directory. Returns an
		/// empty optional if anything fails
		static std::optional<nlohmann::json> readJson(std::string_view path);
		/// Writes json into a file relative to the resource directory. Returns true on success
		static bool writeJson(const nlohmann::json& json, std::string_view path);
	};

}