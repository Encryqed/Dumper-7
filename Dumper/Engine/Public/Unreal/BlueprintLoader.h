#pragma once

/*
* Loads every Blueprint, UserDefinedStruct and UserDefinedEnum listed in the AssetRegistry, so they're in GObjects and end up in the SDK.
*
* Only reflected functions are used (IAssetRegistry::GetAllAssets, UAssetRegistryHelpers::GetAsset), so no signatures or game-specific offsets are needed.
*
* The loaded objects aren't rooted, so the garbage collector will eventually delete them again. Garbage collection only runs on the game thread,
* so we call LoadAll() on the game thread and don't return control to the game until the SDK has been generated.
*/
class BlueprintLoader
{
public:
	static void LoadAll();
};
