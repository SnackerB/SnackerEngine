#include "Math/VecJson.h"

namespace SnackerEngine
{
	template<typename VecT, typename T, unsigned N>
	static bool isOfVecTypeHelper(const nlohmann::json& json)
	{
		if (!json.is_array() || json.size() != N) return false;
		for (unsigned i = 0; i < N; ++i) {
			if (!isOfType(json[i], JsonTag<T>{})) return false;
		}
		return true;
	}
	bool isOfType(const nlohmann::json& json, JsonTag<Vec2i>) { return isOfVecTypeHelper<Vec2i, int, 2>(json); }
	bool isOfType(const nlohmann::json& json, JsonTag<Vec3i>) { return isOfVecTypeHelper<Vec3i, int, 3>(json); }
	bool isOfType(const nlohmann::json& json, JsonTag<Vec4i>) { return isOfVecTypeHelper<Vec4i, int, 4>(json); }
	bool isOfType(const nlohmann::json& json, JsonTag<Vec2f>) { return isOfVecTypeHelper<Vec2f, float, 2>(json); }
	bool isOfType(const nlohmann::json& json, JsonTag<Vec3f>) { return isOfVecTypeHelper<Vec3f, float, 3>(json); }
	bool isOfType(const nlohmann::json& json, JsonTag<Vec4f>) { return isOfVecTypeHelper<Vec4f, float, 4>(json); }
	bool isOfType(const nlohmann::json& json, JsonTag<Vec2d>) { return isOfVecTypeHelper<Vec2d, double, 2>(json); }
	bool isOfType(const nlohmann::json& json, JsonTag<Vec3d>) { return isOfVecTypeHelper<Vec3d, double, 3>(json); }
	bool isOfType(const nlohmann::json& json, JsonTag<Vec4d>) { return isOfVecTypeHelper<Vec4d, double, 4>(json); }
	
	template<typename VecT, typename T, unsigned N>
	static VecT parseJsonHelper(const nlohmann::json& json)
	{
		VecT result{};
		for (unsigned i = 0; i < N; ++i) result[i] = static_cast<T>(json[i]);
		return result;
	}
	Vec2i parseJson(const nlohmann::json& json, JsonTag<Vec2i>) { return parseJsonHelper<Vec2i, int, 2>(json); }
	Vec3i parseJson(const nlohmann::json& json, JsonTag<Vec3i>) { return parseJsonHelper<Vec3i, int, 3>(json); }
	Vec4i parseJson(const nlohmann::json& json, JsonTag<Vec4i>) { return parseJsonHelper<Vec4i, int, 4>(json); }
	Vec2f parseJson(const nlohmann::json& json, JsonTag<Vec2f>) { return parseJsonHelper<Vec2f, float, 2>(json); }
	Vec3f parseJson(const nlohmann::json& json, JsonTag<Vec3f>) { return parseJsonHelper<Vec3f, float, 3>(json); }
	Vec4f parseJson(const nlohmann::json& json, JsonTag<Vec4f>) { return parseJsonHelper<Vec4f, float, 4>(json); }
	Vec2d parseJson(const nlohmann::json& json, JsonTag<Vec2d>) { return parseJsonHelper<Vec2d, double, 2>(json); }
	Vec3d parseJson(const nlohmann::json& json, JsonTag<Vec3d>) { return parseJsonHelper<Vec3d, double, 3>(json); }
	Vec4d parseJson(const nlohmann::json& json, JsonTag<Vec4d>) { return parseJsonHelper<Vec4d, double, 4>(json); }

	template<typename VecT, unsigned N>
	static nlohmann::json toJsonHelper(const VecT& val)
	{
		nlohmann::json result = nlohmann::json::array();
		for (unsigned i = 0; i < N; ++i) result.push_back(val[i]);
		return result;
	}
	nlohmann::json toJson(const Vec2i& value) { return toJsonHelper<Vec2i, 2>(value); }
	nlohmann::json toJson(const Vec3i& value) { return toJsonHelper<Vec3i, 3>(value); }
	nlohmann::json toJson(const Vec4i& value) { return toJsonHelper<Vec4i, 4>(value); }
	nlohmann::json toJson(const Vec2f& value) { return toJsonHelper<Vec2f, 2>(value); }
	nlohmann::json toJson(const Vec3f& value) { return toJsonHelper<Vec3f, 3>(value); }
	nlohmann::json toJson(const Vec4f& value) { return toJsonHelper<Vec4f, 4>(value); }
	nlohmann::json toJson(const Vec2d& value) { return toJsonHelper<Vec2d, 2>(value); }
	nlohmann::json toJson(const Vec3d& value) { return toJsonHelper<Vec3d, 3>(value); }
	nlohmann::json toJson(const Vec4d& value) { return toJsonHelper<Vec4d, 4>(value); }	
}