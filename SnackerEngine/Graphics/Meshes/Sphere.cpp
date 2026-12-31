#include "Graphics/Meshes/Sphere.h"
#include "Math/Vec.h"
#include "Math/VectorAlgorithms.h"

#include <numbers>

namespace SnackerEngine
{
	Mesh createMeshUVSphere(unsigned int numLatitudeLines, unsigned int numLongitudeLines)
	{
		// Snacked from https://gamedev.stackexchange.com/questions/150191/opengl-calculate-uv-sphere-vertices
		// Note: We need some changes since in our convention, z points up.

		// One vertex at every latitude-longitude intersection,
		// plus numLongitudeLines for both the north pole and for the south
		// (Texture coordinates differ at the poles, even though the position is the same).
		// One meridian serves as a UV seam, so we double the vertices there.
		const unsigned int numVertices = numLatitudeLines * (numLongitudeLines + 1) + 2 * numLongitudeLines;
		const unsigned int firstRingIndex = numLongitudeLines;
		const unsigned int firstSouthPoleIndex = numVertices - numLongitudeLines;
		float radius = 1.0f;

		std::vector<Vec3f> positions(numVertices);
		std::vector<Vec3f> normals(numVertices);
		std::vector<Vec2f> texCoords(numVertices);

		// +1.0f because there's a gap between the poles and the first parallel.
		float latitudeSpacing = 1.0f / (numLatitudeLines + 1.0f);
		float longitudeSpacing = 1.0f / (numLongitudeLines);

		// North pole vertices
		for (unsigned int longitude = 0; longitude < numLongitudeLines; ++longitude) {
			positions[longitude] = Vec3f(0, 0, radius);
			normals[longitude] = Vec3f(0, 0, 1);
			// Put each pole vertex texCoord x in the middle of the two ring vertices texCoords xs on the triangle
			texCoords[longitude] = Vec2f((longitude + 0.5f) * longitudeSpacing, 1);
		}

		// South pole vertices.
		for (unsigned int longitude = 0; longitude < numLongitudeLines; ++longitude) {
			unsigned int index = firstSouthPoleIndex + longitude;
			positions[index] = Vec3f(0, 0, -radius);
			normals[index] = Vec3f(0, 0, -1);
			// Put each pole vertex texCoord x in the middle of the two ring vertices texCoords xs on the triangle
			texCoords[index] = Vec2f((longitude + 0.5f) * longitudeSpacing, 0);
		}

		unsigned int v = firstRingIndex;
		for (unsigned int latitude = 0; latitude < numLatitudeLines; ++latitude)
		{
			for (unsigned int longitude = 0; longitude <= numLongitudeLines; ++longitude)
			{
				// Scale coordinates into the 0...1 texture coordinate range,
				// with north at the top (y = 1).
				texCoords[v] = Vec2f(
					longitude * longitudeSpacing,
					1.0f - (latitude + 1) * latitudeSpacing
				);

				// Convert to spherical coordinates:
				// theta is a longitude angle (around the equator) in radians.
				// phi is a latitude angle (north or south of the equator).
				float theta = texCoords[v].x * 2.0f * static_cast<float>(std::numbers::pi);
				float phi = (texCoords[v].y - 0.5f) * static_cast<float>(std::numbers::pi);

				// This determines the radius of the ring of this line of latitude.
				// It's widest at the equator, and narrows as phi increases/decreases.
				float c = cos(phi);

				// Usual formula for a vector in spherical coordinates.
				positions[v] = Vec3f(c * cos(theta), c * sin(theta), sin(phi)) * radius;

				normals[v] = positions[v];
				normals[v].normalize();

				// Proceed to the next vertex.
				v++;
			}
		}

		// Construct indices
		std::vector<unsigned int> indices;
		v = firstRingIndex;
		// Fan around the north pole
		for (unsigned int longitude = 0; longitude < numLongitudeLines; ++longitude)
		{
			indices.push_back(v); indices.push_back(v + 1); indices.push_back(longitude);
			v++;
		}
		// Rings
		for (unsigned int latitude = 0; latitude + 1 < numLatitudeLines; ++latitude) {
			for (unsigned int longitude = 0; longitude < numLongitudeLines; ++longitude) {
				v = firstRingIndex + latitude * (numLongitudeLines + 1) + longitude;
				indices.push_back(v); indices.push_back(v + numLongitudeLines + 1); indices.push_back(v + 1);
				indices.push_back(v + 1); indices.push_back(v + numLongitudeLines + 1); indices.push_back(v + numLongitudeLines + 2);
			}
		}
		// Fan around the south pole
		v = firstRingIndex + (numLatitudeLines - 1) * (numLongitudeLines + 1);
		for (unsigned int longitude = 0; longitude < numLongitudeLines; ++longitude)
		{
			indices.push_back(v + 1); indices.push_back(v); indices.push_back(firstSouthPoleIndex + longitude);
			v++;
		}

		// Compute tangents and bitangents
		auto tangentBitangent = computeTangentBitangent(positions, texCoords, indices, false);

		std::vector<float> verticesFinal(numVertices * (3 + 3 + 2 + 3));
		for (unsigned int i = 0; i < numVertices; i++)
		{
			verticesFinal[i * (3 + 3 + 2 + 3) + 0] = positions[i].x; // position
			verticesFinal[i * (3 + 3 + 2 + 3) + 1] = positions[i].y;
			verticesFinal[i * (3 + 3 + 2 + 3) + 2] = positions[i].z;
			verticesFinal[i * (3 + 3 + 2 + 3) + 3] = texCoords[i].x; // texCoords
			verticesFinal[i * (3 + 3 + 2 + 3) + 4] = texCoords[i].y;
			verticesFinal[i * (3 + 3 + 2 + 3) + 5] = normals[i].x; // normals
			verticesFinal[i * (3 + 3 + 2 + 3) + 6] = normals[i].y;
			verticesFinal[i * (3 + 3 + 2 + 3) + 7] = normals[i].z;
			verticesFinal[i * (3 + 3 + 2 + 3) + 8] = tangentBitangent.first[i].x; // tangent
			verticesFinal[i * (3 + 3 + 2 + 3) + 9] = tangentBitangent.first[i].y;
			verticesFinal[i * (3 + 3 + 2 + 3) + 10] =tangentBitangent.first[i].z;
		}

		// Create mesh
		VertexBufferLayout layout;
		layout.push<float>(3); // position
		layout.push<float>(2); // texCoords
		layout.push<float>(3); // normals
		layout.push<float>(3); // tangent
		BoundingBox boundingBox{ Vec3f{ -radius, -radius, -radius }, Vec3f{ radius, radius, radius } };
		return Mesh(layout, VertexBuffer(verticesFinal), IndexBuffer(indices), boundingBox);
	}
}
