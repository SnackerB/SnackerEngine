#pragma once
#include "Math/Vec.h"
#include "Utility/Json.h"

namespace SnackerEngine
{
	bool isOfType(const nlohmann::json& json, JsonTag<Vec2i>);
	bool isOfType(const nlohmann::json& json, JsonTag<Vec3i>);
	bool isOfType(const nlohmann::json& json, JsonTag<Vec4i>);
	bool isOfType(const nlohmann::json& json, JsonTag<Vec2f>);
	bool isOfType(const nlohmann::json& json, JsonTag<Vec3f>);
	bool isOfType(const nlohmann::json& json, JsonTag<Vec4f>);
	bool isOfType(const nlohmann::json& json, JsonTag<Vec2d>);
	bool isOfType(const nlohmann::json& json, JsonTag<Vec3d>);
	bool isOfType(const nlohmann::json& json, JsonTag<Vec4d>);
	
	Vec2i parseJson(const nlohmann::json& json, JsonTag<Vec2i>);
	Vec3i parseJson(const nlohmann::json& json, JsonTag<Vec3i>);
	Vec4i parseJson(const nlohmann::json& json, JsonTag<Vec4i>);
	Vec2f parseJson(const nlohmann::json& json, JsonTag<Vec2f>);
	Vec3f parseJson(const nlohmann::json& json, JsonTag<Vec3f>);
	Vec4f parseJson(const nlohmann::json& json, JsonTag<Vec4f>);
	Vec2d parseJson(const nlohmann::json& json, JsonTag<Vec2d>);
	Vec3d parseJson(const nlohmann::json& json, JsonTag<Vec3d>);
	Vec4d parseJson(const nlohmann::json& json, JsonTag<Vec4d>);
	
	nlohmann::json toJson(const Vec2i& value);
	nlohmann::json toJson(const Vec3i& value);
	nlohmann::json toJson(const Vec4i& value);
	nlohmann::json toJson(const Vec2f& value);
	nlohmann::json toJson(const Vec3f& value);
	nlohmann::json toJson(const Vec4f& value);
	nlohmann::json toJson(const Vec2d& value);
	nlohmann::json toJson(const Vec3d& value);
	nlohmann::json toJson(const Vec4d& value);
}