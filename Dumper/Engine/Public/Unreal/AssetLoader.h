#pragma once

namespace AssetLoader
{
	/*
	 * Queries UAssetRegistry via ProcessEvent and loads matching assets (filtered by
	 * Settings::Config::AssetLoadClasses, or all assets if set to "*")
	 * so unloaded Blueprint classes, UserDefinedStructs, and UserDefinedEnums appear in GObjects.
	 *
	 * MUST be called on Unreal Engine's Game Thread (e.g. via GameThreadHook::ExecuteOnGameThread).
	 */
	void LoadAssets();
}
