#include "AssetManager/LoaderOBJ.h"
#include "Utility/Buffer.h"
#include "Core/Log.h"

#include <charconv>
#include <optional>
#include <string_view>
#include <unordered_map>

namespace SnackerEngine
{

	/// Returns the next word and removes it from the line. Returns an empty view if there is no word left.
	static std::string_view nextWord(std::string_view& line)
	{
		static constexpr std::string_view whitespace = " \t\r";
		const std::size_t begin = line.find_first_not_of(whitespace);
		if (begin == std::string_view::npos) {
			line = {};
			return {};
		}
		line.remove_prefix(begin);
		const std::string_view word = line.substr(0, line.find_first_of(whitespace));
		line.remove_prefix(word.size());
		return word;
	}

	template<typename vecT, unsigned N>
	static std::optional<vecT> parseVec(std::string_view& line)
	{
		vecT result{};
		for (unsigned int i = 0; i < N; ++i) {
			std::string_view word = nextWord(line);
			auto [next, error] = std::from_chars(word.data(), word.data() + word.size(), result[i]);
			if (error != std::errc()) return std::nullopt;
		}
		return result;
	}

	// Struct representing a "corner", i.e. one vertex in a "f ..." line in the ".obj" file.
	// Must be hashable, see below.
	struct Corner
	{
		int positionIndex;
		int texCoordsIndex;
		int normalIndex;
		bool operator==(const Corner& other) const = default;
	};

	struct CornerHash
	{
		std::size_t operator()(const Corner& corner) const
		{
			std::size_t hash = corner.positionIndex;
			hash = hash * 1000003 + corner.texCoordsIndex;
			hash = hash * 1000003 + corner.normalIndex;
			return hash;
		}
	};

	/// Helper function that parses part of a corner. Given "7/.." it returns 7.
	/// Given "/..." it returns 0 (=missing). Returns std::nullopt if it's not a number.
	static std::optional<int> parseCornerIndex(std::string_view& word)
	{
		auto size = word.find("/");
		if (size == 0) {
			word.remove_prefix(1); // Remove "/"
			return 0;
		}
		int result = 0;
		const std::string_view part = word.substr(0, size);
		auto [next, error] = std::from_chars(part.data(), part.data() + part.size(), result);
		if (size == std::string::npos) word = {};
		else word.remove_prefix(size + 1);
		if (error != std::errc() || next != part.data() + part.size()) return std::nullopt;
		return result;
	}

	/// Helper function that parses a corner. Examples:
	/// "7/3/5" -> { 7, 3, 5 }
	/// "7//5" -> { 7, 0, 5 }
	/// "8" -> { 8, 0, 0 }
	/// "1/3" -> { 1, 3, 0 }
	/// "//" -> std::nullopt
	/// "/2/4" -> std::nullopt (positions can't be missing)
	/// "HelloWorld" -> std::nullopt
	/// "1/3/2 test" -> std::nullopt
	static std::optional<Corner> parseCorner(std::string_view& word)
	{
		Corner result{};
		// Parse position index
		std::optional<int> temp = parseCornerIndex(word);
		if (!temp.has_value()) return std::nullopt;
		if (temp.value() == 0) return std::nullopt; // position index must be specified
		result.positionIndex = temp.value();
		if (word.empty()) return result;
		// Parse texCoords index
		temp = parseCornerIndex(word);
		if (!temp.has_value()) return std::nullopt;
		result.texCoordsIndex = temp.value();
		if (word.empty()) return result;
		// Parse normal index
		temp = parseCornerIndex(word);
		if (!temp.has_value()) return std::nullopt;
		result.normalIndex = temp.value();
		if (!word.empty()) return std::nullopt;
		return result;
	}

	std::vector<MeshSource> loadMeshSourcesFromOBJ(const std::string& fullPath)
	{
		std::optional<Buffer> buffer = Buffer::loadFromFile(fullPath);
		if (!buffer.has_value()) return {};
		std::string_view text = buffer.value().toStringView();
		// This vector is returned at the end.
		std::vector<MeshSource> meshes{};
		// Declare collections of positions and corners
		std::vector<Vec3f> positions{};
		std::vector<Vec2f> texCoords{};
		std::vector<Vec3f> normals{};
		std::vector<Corner> corners{}; // This is used per line in the "f" part of the if-else-chain.
		// vertices and indices of the current mesh
		std::vector<Vertex> vertices{};
		std::vector<unsigned int> indices{};
		// map from corner to index in the vertices vector
		std::unordered_map<Corner, unsigned int, CornerHash> cornerToIndex;
		// Go through the file line by line
		unsigned int lineNumber = 1;
		while (!text.empty()) {
			// Read the next line
			std::size_t end = text.find('\n');
			std::string_view line = text.substr(0, end);
			// Determine the type of this line
			std::string_view word = nextWord(line);
			if (word == "v") {
				std::optional<Vec3f> position = parseVec<Vec3f, 3>(line);
				if (!position.has_value()) warningLogger << LOGGER::BEGIN << "Encountered broken position in \"" << fullPath << "\":" << lineNumber << LOGGER::ENDL;
				positions.push_back(position.value_or(Vec3f{}));
			}
			else if (word == "vt") {
				std::optional<Vec2f> texCoord = parseVec<Vec2f, 2>(line);
				if (!texCoord.has_value()) warningLogger << LOGGER::BEGIN << "Encountered broken texCoords in \"" << fullPath << "\":" << lineNumber << LOGGER::ENDL;
				texCoords.push_back(texCoord.value_or(Vec2f{}));
			}
			else if (word == "vn") {
				std::optional<Vec3f> normal = parseVec<Vec3f, 3>(line);
				if (!normal.has_value()) warningLogger << LOGGER::BEGIN << "Encountered broken normal in \"" << fullPath << "\":" << lineNumber << LOGGER::ENDL;
				normals.push_back(normal.value_or(Vec3f{ 0.0f, 1.0f, 0.0f }));
			}
			else if (word == "f") {
				// Parse corners until the line is empty or a broken corner is detected
				corners.clear();
				word = nextWord(line);
				while (!word.empty()) {
					std::optional<Corner> corner = parseCorner(word);
					if (!corner.has_value()) {
						corners.clear();
						break;
					}
					corners.push_back(corner.value());
					word = nextWord(line);
				}
				bool success = true;
				if (corners.size() < 3) success = false;
				else {
					// Handle out-of-bound and negative indices
					for (auto& corner : corners) {
						// Handle negative indices
						if (corner.positionIndex < 0) {
							corner.positionIndex = static_cast<int>(positions.size()) + 1 + corner.positionIndex;
							if (corner.positionIndex <= 0) {
								success = false;
								break;
							}
						}
						if (corner.texCoordsIndex < 0) {
							corner.texCoordsIndex = static_cast<int>(texCoords.size()) + 1 + corner.texCoordsIndex;
							if (corner.texCoordsIndex <= 0) {
								success = false;
								break;
							}
						}
						if (corner.normalIndex < 0) {
							corner.normalIndex = static_cast<int>(normals.size()) + 1 + corner.normalIndex;
							if (corner.normalIndex <= 0) {
								success = false;
								break;
							}
						}
						// Check for out-of-bounds
						if (corner.positionIndex > positions.size() || corner.texCoordsIndex > texCoords.size() || corner.normalIndex > normals.size()) 
						{
							success = false;
							break;
						}
					}
					if (success) {
						// Add corners to the cornerToIndex map
						for (const auto& corner : corners) {
							if (!cornerToIndex.contains(corner)) {
								Vertex vertex{
									positions[corner.positionIndex - 1],
									corner.texCoordsIndex > 0 ? texCoords[corner.texCoordsIndex - 1] : Vec2f(0.0f),
									corner.normalIndex > 0 ? normals[corner.normalIndex - 1] : Vec3f(0.0f, 1.0f, 0.0f)
								};
								vertices.push_back(vertex);
								cornerToIndex[corner] = static_cast<unsigned int>(vertices.size() - 1);
							}
						}
						// Break up face into triangles via fan
						for (unsigned int i = 1; i < corners.size() - 1; ++i) {
							indices.push_back(cornerToIndex[corners[0]]);
							indices.push_back(cornerToIndex[corners[i]]);
							indices.push_back(cornerToIndex[corners[i+1]]);
						}
					}

				}
				if (!success) {
					warningLogger << LOGGER::BEGIN << "Encountered broken index line at \"" << fullPath << "\":" << lineNumber << LOGGER::ENDL;
				}
			}
			else if (word.starts_with('#')) {
				// Comment. Print it if we are in DEBUG mode
#ifndef NDEBUG
				infoLogger << LOGGER::BEGIN << "Comment in \".obj\" file: " << word << line << LOGGER::ENDL;
#endif // !NDEBUG

			}
			else if (word == "o") {
				// Finish the mesh
				if (!indices.empty()) {
					meshes.push_back(MeshSource{ std::move(vertices), std::move(indices) });
				}
				vertices.clear();
				indices.clear();
				cornerToIndex.clear();
			}
			// Advance to next line
			if (end == std::string_view::npos) break; // last line
			text.remove_prefix(end + 1);
			lineNumber++;
		}
		// Finish the current mesh
		if (!indices.empty()) {
			meshes.push_back(MeshSource{ std::move(vertices), std::move(indices) });
		}
		return meshes;
	}

	std::vector<Mesh> constructMeshesFromMeshSources(const std::vector<MeshSource>& meshSources)
	{
		// Assert to make sure we don't forget to change The VertexBufferLayout when
		// eventually adding more to Vertex
		static_assert(sizeof(Vertex) == 8 * sizeof(float));
		std::vector<Mesh> meshes;
		meshes.reserve(meshSources.size());
		VertexBufferLayout layout;
		layout.push<float>(3);
		layout.push<float>(2);
		layout.push<float>(3);
		for (const auto& meshSource : meshSources) {
			meshes.push_back(Mesh(layout, VertexBuffer(meshSource.vertices), IndexBuffer(meshSource.indices)));
		}
		return meshes;
	}

	std::vector<Mesh> loadMeshesOBJ(const std::string& fullPath)
	{
		std::vector<MeshSource> meshSources = loadMeshSourcesFromOBJ(fullPath);
		return constructMeshesFromMeshSources(meshSources);
	}

}