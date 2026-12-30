#pragma once

namespace SnackerEngine
{

	class AssetManager
	{
		friend class Engine;
		static void initialize();
		static void terminate();
	public:
		AssetManager() = delete;
	};

}