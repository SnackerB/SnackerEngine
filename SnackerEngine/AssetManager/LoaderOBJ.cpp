#include "AssetManager/LoaderOBJ.h"
#include "Utility/Buffer.h"
#include "Core/Log.h"

#include <charconv>
#include <cstdint>
#include <optional>
#include <string_view>
#include <unordered_map>

namespace SnackerEngine
{

	/// Returns true if c is a character separating two words
	static bool isWhitespace(char c)
	{
		return c == ' ' || c == '\t' || c == '\r';
	}

	/// Returns true if the character is a digit from 0 to 9
	static bool isDigit(char c)
	{
		return c >= '0' && c <= '9';
	}

	/// Returns the next word and removes it from the line. Returns an empty view if there is no word left.
	static std::string_view nextWord(std::string_view& line)
	{
		std::size_t begin = 0;
		while (begin < line.size() && isWhitespace(line[begin])) ++begin;
		std::size_t end = begin;
		while (end < line.size() && !isWhitespace(line[end])) ++end;
		const std::string_view word = line.substr(begin, end - begin);
		line.remove_prefix(end);
		return word;
	}

	/// Helper function that returns the text without whitespace at the start and end
	static std::string_view trim(std::string_view text)
	{
		while (!text.empty() && isWhitespace(text.front())) text.remove_prefix(1);
		while (!text.empty() && isWhitespace(text.back())) text.remove_suffix(1);
		return text;
	}

	/// Helper function that parses a decimal number. Simple numbers like "-1.25" are parsed directly, because this
	/// is a lot faster than std::from_chars. Everything else (e.g. "1e-5") is parsed by std::from_chars.
	/// Returns std::nullopt if it's not a number.
	static std::optional<float> parseFloat(std::string_view word)
	{
		// A double can store whole numbers with up to 15 digits and these powers of ten exactly
		static constexpr std::size_t maxDigits = 15;
		static constexpr double powersOfTen[maxDigits + 1] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15 };
		std::size_t i = 0;
		const bool isNegative = word.starts_with('-');
		if (isNegative) ++i;
		// Read all digits as one whole number and count how many of them are after the point
		std::uint64_t number = 0;
		std::size_t digits = 0;
		std::size_t digitsAfterPoint = 0;
		for (; i < word.size() && isDigit(word[i]); ++i, ++digits) {
			number = number * 10 + (word[i] - '0');
		}
		if (i < word.size() && word[i] == '.') {
			++i;
			for (; i < word.size() && isDigit(word[i]); ++i, ++digits, ++digitsAfterPoint) {
				number = number * 10 + (word[i] - '0');
			}
		}
		if (i == word.size() && digits > 0 && digits <= maxDigits) {
			const double value = static_cast<double>(number) / powersOfTen[digitsAfterPoint];
			// The sign is applied at the end, such that "-0.0" stays negative
			return static_cast<float>(isNegative ? -value : value);
		}
		// Not a simple number
		float result = 0.0f;
		auto [next, error] = std::from_chars(word.data(), word.data() + word.size(), result);
		if (error != std::errc()) return std::nullopt;
		return result;
	}

	template<typename vecT, unsigned N>
	static std::optional<vecT> parseVec(std::string_view& line)
	{
		vecT result{};
		for (unsigned int i = 0; i < N; ++i) {
			const std::optional<float> value = parseFloat(nextWord(line));
			if (!value.has_value()) return std::nullopt;
			result[i] = value.value();
		}
		return result;
	}

	// Struct representing a "corner", i.e. one vertex in a "f ..." line in the ".obj" file.
	// Must be hashable, see below. Indices of 0 mean "missing".
	// Note: This loader also supports the computation of normals that are not specified in the file.
	// This works as follows: We keep track of a separate vector computedNormals for these normals.
	// A positive normalIndex means an entry in the loaded normals (normals[normalIndex-1]), and 
	// a negative normalIndex means an entry in the computed normals (computedNormals[-normalIndex-1]).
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
		if (word.starts_with('/')) {
			word.remove_prefix(1); // Remove "/"
			return 0;
		}
		std::size_t i = 0;
		const bool isNegative = word.starts_with('-');
		if (isNegative) ++i;
		int result = 0;
		std::size_t digits = 0;
		for (; i < word.size() && isDigit(word[i]); ++i, ++digits) {
			if (digits == 9) return std::nullopt; // Too large for an int
			result = result * 10 + (word[i] - '0');
		}
		if (digits == 0) return std::nullopt;
		if (i < word.size()) {
			if (word[i] != '/') return std::nullopt;
			++i; // Also remove "/"
		}
		word.remove_prefix(i);
		return isNegative ? -result : result;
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

	/// Helper function combining two unsigned int keys into one std::uint64_t key.
	static std::uint64_t combineKey(unsigned int key1, unsigned int key2) 
	{
		return (static_cast<std::uint64_t>(key1) << 32) | key2;
	}

	/// Struct for managing the state of the obj parser
	struct OBJParserState
	{
		/// Current smoothing group. 0 means no smoothing, i.e. hard faces.
		int currentSmoothingGroup = 0;
		std::vector<Vec3f> positions{};
		std::vector<Vec2f> texCoords{};
		std::vector<Vec3f> normals{};
		std::vector<Vec3f> computedNormals{};
		std::vector<Corner> cornersInFace{}; // This is used only inside handleFaceLine().
		/// For each mesh, we store a vector of corners, a vector of indices, and a material name. 
		/// Corners are specified by indices into positions, texCoords and normals/computedNormals.
		/// They are transformed into actual vertices at the end of createModelSource(), after
		/// the full file was parsed and missing normals can be computed.
		std::vector<std::vector<Corner>> corners{};
		std::vector<std::vector<unsigned int>> indices{};
		std::vector<std::string> materialNames{};
		/// Corners and indices of the current mesh.
		std::vector<Corner> currentCorners{};
		std::vector<unsigned int> currentIndices{};
		/// Map from corner to index in the corner vector
		std::unordered_map<Corner, unsigned int, CornerHash> cornerToIndex;
		/// Map from (position, smoothingGroup) to index in computedNormals. This is not cleared per mesh, as different meshes
		/// might share normals in ".obj" files.
		std::unordered_map<std::uint64_t, int> positionAndSmoothingGroupToNormalIndex;
		/// Current line, used for printing warnings.
		unsigned int lineNumber = 1;
		/// Current material name
		std::string currentMaterialName = "";
		/// paths to material files
		std::vector<std::string> materialFiles;

		/// Helper function for loadModelSourceFromOBJ(): Finish the corners and indices of a mesh.
		void finishMesh();
		/// Helper function for loadModelSourceFromOBJ(): Handles a "face" line (line starting with "f")
		/// in an ".obj" file.
		bool handleFaceLine(std::string_view line);
		/// Normalizes computed normal vectors, creates the final mesh sources, and wraps them together
		/// with the material file names into the final ModelSource.
		ModelSource createModelSource();
	};

	void OBJParserState::finishMesh()
	{
		if (!currentIndices.empty()) {
			corners.push_back(std::move(currentCorners));
			indices.push_back(std::move(currentIndices));
			materialNames.push_back(currentMaterialName);
		}
		currentCorners.clear();
		currentIndices.clear();
		cornerToIndex.clear();
		// Note: We dont clear the materialName, since it still applies after "o".
	}

	bool OBJParserState::handleFaceLine(std::string_view line)
	{
		// Parse corners until the line is empty or a broken corner is detected
		cornersInFace.clear();
		std::string_view word = nextWord(line);
		while (!word.empty()) {
			std::optional<Corner> corner = parseCorner(word);
			if (!corner.has_value()) {
				cornersInFace.clear();
				break;
			}
			cornersInFace.push_back(corner.value());
			word = nextWord(line);
		}
		if (cornersInFace.size() < 3) return false;
		// Handle out-of-bound and negative indices
		for (auto& corner : cornersInFace) {
			// Handle negative indices
			if (corner.positionIndex < 0) {
				corner.positionIndex = static_cast<int>(positions.size()) + 1 + corner.positionIndex;
				if (corner.positionIndex <= 0) return false;
			}
			if (corner.texCoordsIndex < 0) {
				corner.texCoordsIndex = static_cast<int>(texCoords.size()) + 1 + corner.texCoordsIndex;
				if (corner.texCoordsIndex <= 0) return false;
			}
			if (corner.normalIndex < 0) {
				corner.normalIndex = static_cast<int>(normals.size()) + 1 + corner.normalIndex;
				if (corner.normalIndex <= 0) return false;
			}
			// Check for out-of-bounds
			if (corner.positionIndex > positions.size() || corner.texCoordsIndex > texCoords.size() || corner.normalIndex > normals.size())
				return false;
		}
		// Compute face normal
		Vec3f faceNormal{};
		for (unsigned int i = 1; i < cornersInFace.size() - 1; ++i) {
			const Vec3f& a = positions[cornersInFace[0].positionIndex - 1];
			const Vec3f& b = positions[cornersInFace[i].positionIndex - 1];
			const Vec3f& c = positions[cornersInFace[i + 1].positionIndex - 1];
			faceNormal += (b - a).cross(c - a);
		}
		// Add corners to the cornerToIndex map
		bool addedHardNormal = false;
		for (auto& corner : cornersInFace) {
			if (corner.normalIndex == 0) {
				// normal is missing, we need to set it ourselves!
				if (currentSmoothingGroup == 0) {
					if (!addedHardNormal) computedNormals.push_back(faceNormal);
					addedHardNormal = true;
					corner.normalIndex = -static_cast<int>(computedNormals.size());
				}
				else {
					std::uint64_t key = combineKey(corner.positionIndex, currentSmoothingGroup);
					auto it = positionAndSmoothingGroupToNormalIndex.find(key);
					if (it != positionAndSmoothingGroupToNormalIndex.end()) {
						computedNormals[it->second] += faceNormal;
						corner.normalIndex = -it->second - 1;
					}
					else {
						computedNormals.push_back(faceNormal);
						corner.normalIndex = -static_cast<int>(computedNormals.size());
						positionAndSmoothingGroupToNormalIndex[key] = static_cast<int>(computedNormals.size()) - 1;
					}
				}
			}
			if (!cornerToIndex.contains(corner)) {
				currentCorners.push_back(corner);
				cornerToIndex[corner] = static_cast<unsigned int>(currentCorners.size() - 1);
			}
		}
		// Break up face into triangles via fan
		for (unsigned int i = 1; i < cornersInFace.size() - 1; ++i) {
			currentIndices.push_back(cornerToIndex[cornersInFace[0]]);
			currentIndices.push_back(cornerToIndex[cornersInFace[i]]);
			currentIndices.push_back(cornerToIndex[cornersInFace[i + 1]]);
		}
		return true;
	}

	ModelSource OBJParserState::createModelSource()
	{
		// Normalize computed normals
		for (auto& normal : computedNormals) normal.normalize();
		// Create the actual vertices and the MeshSource objects.
		std::vector<MeshSource> meshes{};
		for (unsigned int i = 0; i < corners.size(); ++i) {
			std::vector<Vertex> actualVertices{};
			BoundingBox boundingBox{};
			for (const Corner& corner : corners[i]) {
				Vertex vertex{
					positions[corner.positionIndex - 1],
					corner.texCoordsIndex > 0 ? texCoords[corner.texCoordsIndex - 1] : Vec2f(0.0f),
					corner.normalIndex > 0 ? normals[corner.normalIndex - 1] : computedNormals[-corner.normalIndex - 1]
				};
				boundingBox.add(vertex.position);
				actualVertices.push_back(vertex);
			}
			meshes.push_back(MeshSource{ std::move(actualVertices), std::move(indices[i]), std::move(materialNames[i]), boundingBox });
		}
		return ModelSource{ std::move(meshes), std::move(materialFiles) };
	}

	/// ".obj" files usually have y pointing up, but we use z pointing up.
	static Vec3f yUpToZUp(const Vec3f& v) { return Vec3f(v.x, -v.z, v.y); }

	ModelSource loadModelSourceFromOBJ(const std::string& fullPath)
	{
		std::optional<Buffer> buffer = Buffer::loadFromFile(fullPath);
		if (!buffer.has_value()) return {};
		std::string_view text = buffer.value().toStringView();
		OBJParserState state;
		// Go through the file line by line
		while (!text.empty()) {
			// Read the next line
			std::size_t end = text.find('\n');
			std::string_view line = text.substr(0, end);
			// Determine the type of this line
			std::string_view word = nextWord(line);
			if (word == "v") {
				std::optional<Vec3f> position = parseVec<Vec3f, 3>(line);
				if (!position.has_value()) warningLogger << LOGGER::BEGIN << "Encountered broken position in \"" << fullPath << "\":" << state.lineNumber << LOGGER::ENDL;
				if (position.has_value()) position = yUpToZUp(position.value());
				state.positions.push_back(position.value_or(Vec3f{}));
			}
			else if (word == "vt") {
				std::optional<Vec2f> texCoord = parseVec<Vec2f, 2>(line);
				if (!texCoord.has_value()) warningLogger << LOGGER::BEGIN << "Encountered broken texCoords in \"" << fullPath << "\":" << state.lineNumber << LOGGER::ENDL;
				state.texCoords.push_back(texCoord.value_or(Vec2f{}));
			}
			else if (word == "vn") {
				std::optional<Vec3f> normal = parseVec<Vec3f, 3>(line);
				if (!normal.has_value()) warningLogger << LOGGER::BEGIN << "Encountered broken normal in \"" << fullPath << "\":" << state.lineNumber << LOGGER::ENDL;
				if (normal.has_value()) normal = yUpToZUp(normal.value());
				state.normals.push_back(normal.value_or(Vec3f{ 0.0f, 0.0f, 1.0f }));
			}
			else if (word == "f") {
				bool success = state.handleFaceLine(line);
				if (!success) warningLogger << LOGGER::BEGIN << "Encountered broken index line at \"" << fullPath << "\":" << state.lineNumber << LOGGER::ENDL;
			}
			else if (word.starts_with('#')) {
				// Comment. Print it if we are in DEBUG mode
#ifndef NDEBUG
				infoLogger << LOGGER::BEGIN << "Comment in \".obj\" file: " << word << line << LOGGER::ENDL;
#endif // !NDEBUG

			}
			else if (word == "o") {
				// Finish the mesh
				state.finishMesh();
			}
			else if (word == "s") {
				word = nextWord(line);
				if (word == "off") state.currentSmoothingGroup = 0;
				else {
					int smoothingGroup = 0;
					auto [next, error] = std::from_chars(word.data(), word.data() + word.size(), smoothingGroup);
					if (error != std::errc()) {
						warningLogger << LOGGER::BEGIN << "Encountered broken smoothing group line at \"" << fullPath << "\":" << state.lineNumber << LOGGER::ENDL;
					}
					else state.currentSmoothingGroup = smoothingGroup;
				}
			}
			else if (word == "g" || word == "l") {
				// Ignored: group names and single lines aren't needed for drawing
			}
			else if (word == "usemtl") {
				// We need one mesh per material
				state.finishMesh();
				state.currentMaterialName = trim(line);
			}
			else if (word == "mtllib") {
				// Add material file
				state.materialFiles.push_back(std::string(trim(line)));
			}
			else if (!word.empty()) {
				warningLogger << LOGGER::BEGIN << "Encountered unknown line at \"" << fullPath << "\":" << state.lineNumber << LOGGER::ENDL;
			}
			// Advance to next line
			if (end == std::string_view::npos) break; // last line
			text.remove_prefix(end + 1);
			state.lineNumber++;
		}
		// Finish the current mesh
		state.finishMesh();
		return state.createModelSource();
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
			meshes.push_back(Mesh(layout, VertexBuffer(meshSource.vertices), IndexBuffer(meshSource.indices), meshSource.boundingBox));
		}
		return meshes;
	}

	std::vector<Mesh> loadMeshesOBJ(const std::string& fullPath)
	{
		ModelSource modelSource = loadModelSourceFromOBJ(fullPath);
		return constructMeshesFromMeshSources(modelSource.meshSources);
	}

}