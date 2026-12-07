#include <iostream>
#include <fstream>
#include <format>
#include <filesystem>
#include <cstring>
#include <unordered_map>
#include <unordered_set>

#include "Unreal/BlueprintLoader.h"
#include "Unreal/ObjectArray.h"
#include "OffsetFinder/Offsets.h"

#include "Platform.h"


namespace fs = std::filesystem;

namespace
{
	/* Packages are no longer loaded once this percentage of GObjects is in use, exceeding the maximum crashes the game. */
	constexpr int32 MaxObjectArrayUsagePercent = 90;

	/* Packages are no longer loaded once this percentage of memory is in use, running out of memory crashes the game. Generating the SDK still needs memory afterwards. */
	constexpr int32 MaxMemoryUsagePercent = 95;

	/* Holds the name of the package currently being loaded. If it still exists on the next run, the game crashed while loading that package. */
	constexpr const char* JournalFileName = "BlueprintLoaderJournal.txt";

	/* Packages listed in this file, one per line, are never loaded. Packages that crashed the game are added automatically. */
	constexpr const char* BlocklistFileName = "BlueprintLoaderBlocklist.txt";

	/* Cooked AssetRegistries either list the generated class (eg. "WidgetBlueprintGeneratedClass") or the source asset (eg. "AnimBlueprint") */
	bool IsBlueprintAssetClass(const std::string& ClassName)
	{
		return ClassName.ends_with("BlueprintGeneratedClass")
			|| ClassName.ends_with("Blueprint")
			|| ClassName == "UserDefinedStruct"
			|| ClassName == "UserDefinedEnum";
	}

	std::unordered_set<std::string> LoadBlocklist(const fs::path& BlocklistPath, const fs::path& JournalPath)
	{
		std::error_code ErrorCode;

		/* The journal is only left behind if the game crashed while loading the package written to it */
		if (fs::exists(JournalPath, ErrorCode))
		{
			std::string CrashedPackage;
			std::getline(std::ifstream(JournalPath), CrashedPackage);

			if (!CrashedPackage.empty())
			{
				std::ofstream(BlocklistPath, std::ios::app) << CrashedPackage << '\n';

				std::cerr << std::format("Dumper-7: The game crashed while loading '{}' during the last run, it was added to '{}'.\n", CrashedPackage, BlocklistPath.string());
			}

			fs::remove(JournalPath, ErrorCode);
		}

		std::unordered_set<std::string> Blocklist;

		std::ifstream BlocklistFile(BlocklistPath);
		for (std::string Line; std::getline(BlocklistFile, Line);)
		{
			if (!Line.empty())
				Blocklist.insert(Line);
		}

		return Blocklist;
	}
}

void BlueprintLoader::LoadAll()
{
	if (!Off::InSDK::ProcessEvent::PEIndex)
	{
		std::cerr << "\nDumper-7: ProcessEvent wasn't found, no blueprints were loaded!\n" << std::endl;
		return;
	}

	UEClass AssetRegistryHelpers = ObjectArray::FindClassFast("AssetRegistryHelpers");
	const UEClass AssetRegistryInterface = ObjectArray::FindClassFast("AssetRegistry");

	if (!AssetRegistryHelpers || !AssetRegistryInterface)
	{
		std::cerr << "\nDumper-7: The AssetRegistry wasn't found, no blueprints were loaded!\n" << std::endl;
		return;
	}

	const UEFunction GetAssetRegistry = AssetRegistryHelpers.GetFunction("AssetRegistryHelpers", "GetAssetRegistry");
	const UEFunction GetAsset = AssetRegistryHelpers.GetFunction("AssetRegistryHelpers", "GetAsset");
	const UEFunction GetAllAssets = AssetRegistryInterface.GetFunction("AssetRegistry", "GetAllAssets");

	const UEProperty OutAssetDataProperty = GetAllAssets ? GetAllAssets.FindMember("OutAssetData", EClassCastFlags::ArrayProperty) : nullptr;
	const UEProperty OnlyOnDiskProperty = GetAllAssets ? GetAllAssets.FindMember("bIncludeOnlyOnDiskAssets") : nullptr;
	const UEProperty InAssetDataProperty = GetAsset ? GetAsset.FindMember("InAssetData") : nullptr;

	if (!GetAssetRegistry || !OutAssetDataProperty || !OnlyOnDiskProperty || !InAssetDataProperty)
	{
		std::cerr << "\nDumper-7: A required AssetRegistry function wasn't found, no blueprints were loaded!\n" << std::endl;
		return;
	}

	/* TScriptInterface<IAssetRegistry> UAssetRegistryHelpers::GetAssetRegistry(), the UObject* is the first member of TScriptInterface. This function is 'static', so the object on which we call it doesn't matter. */
	std::vector<uint8> GetAssetRegistryParams(GetAssetRegistry.GetStructSize());
	AssetRegistryHelpers.ProcessEvent(GetAssetRegistry, GetAssetRegistryParams.data());

	UEObject AssetRegistry = *reinterpret_cast<void**>(GetAssetRegistryParams.data() + GetAssetRegistry.GetReturnProperty().GetOffset());

	if (!AssetRegistry)
	{
		std::cerr << "\nDumper-7: UAssetRegistryHelpers::GetAssetRegistry() returned nullptr, no blueprints were loaded!\n" << std::endl;
		return;
	}

	const UEStruct AssetData = OutAssetDataProperty.Cast<UEArrayProperty>().GetInnerProperty().Cast<UEStructProperty>().GetUnderlayingStruct();

	const int32 AssetDataSize = AssetData.GetStructSize();
	const int32 PackageNameOffset = AssetData.FindMember("PackageName").GetOffset();

	/* UE5.1+ stores the asset's class as FTopLevelAssetPath 'AssetClassPath', older versions use FName 'AssetClass' */
	int32 ClassNameOffset = -1;

	if (const UEProperty AssetClassPath = AssetData.FindMember("AssetClassPath", EClassCastFlags::StructProperty))
	{
		const UEStruct TopLevelAssetPath = AssetClassPath.Cast<UEStructProperty>().GetUnderlayingStruct();

		ClassNameOffset = AssetClassPath.GetOffset() + TopLevelAssetPath.FindMember("AssetName").GetOffset();
	}
	else if (const UEProperty AssetClass = AssetData.FindMember("AssetClass"))
	{
		ClassNameOffset = AssetClass.GetOffset();
	}

	if (ClassNameOffset == -1)
	{
		std::cerr << "\nDumper-7: The class-name of FAssetData wasn't found, no blueprints were loaded!\n" << std::endl;
		return;
	}

	/* bool IAssetRegistry::GetAllAssets(TArray<FAssetData>& OutAssetData, bool bIncludeOnlyOnDiskAssets). UFunction::Invoke adjusts 'this' to the IAssetRegistry interface. */
	std::vector<uint8> GetAllAssetsParams(GetAllAssets.GetStructSize());
	*reinterpret_cast<bool*>(GetAllAssetsParams.data() + OnlyOnDiskProperty.GetOffset()) = true;

	AssetRegistry.ProcessEvent(GetAllAssets, GetAllAssetsParams.data());

	/* The array is allocated by the engine and intentionally leaked, freeing it would require FMemory::Free */
	const TArray<uint8>& Assets = *reinterpret_cast<const TArray<uint8>*>(GetAllAssetsParams.data() + OutAssetDataProperty.GetOffset());


	std::error_code ErrorCode;
	fs::create_directories(Settings::Generator::SDKGenerationPath, ErrorCode);

	const fs::path JournalPath = fs::path(Settings::Generator::SDKGenerationPath) / JournalFileName;
	const fs::path BlocklistPath = fs::path(Settings::Generator::SDKGenerationPath) / BlocklistFileName;

	const std::unordered_set<std::string> Blocklist = LoadBlocklist(BlocklistPath, JournalPath);

	/* Many assets share a class, cache whether a class name (by its ComparisonIndex) belongs to a blueprint asset */
	std::unordered_map<int32, bool> BlueprintClassCache;

	/* Maps package names to an FAssetData inside of that package. Packages can contain multiple assets, but only need to be loaded once. */
	std::unordered_map<std::string, const uint8*> PackagesToLoad;

	for (int32 i = 0; i < Assets.Num(); i++)
	{
		const uint8* Asset = Assets.GetDataPtr() + (static_cast<size_t>(i) * AssetDataSize);

		const FName ClassName(Asset + ClassNameOffset);

		const auto [CacheIt, bWasInserted] = BlueprintClassCache.try_emplace(ClassName.GetCompIdx(), false);

		if (bWasInserted)
			CacheIt->second = IsBlueprintAssetClass(ClassName.ToRawString());

		if (!CacheIt->second)
			continue;

		std::string PackageName = FName(Asset + PackageNameOffset).ToRawString();

		if (!Blocklist.contains(PackageName))
			PackagesToLoad.try_emplace(std::move(PackageName), Asset);
	}

	std::cerr << std::format("Dumper-7: Loading {} blueprint packages out of {} assets in the AssetRegistry...\n", PackagesToLoad.size(), Assets.Num());

	const int32 MaxNumObjects = static_cast<int32>(static_cast<int64>(ObjectArray::Max()) * MaxObjectArrayUsagePercent / 100);
	const int32 NumObjectsBefore = ObjectArray::Num();

	std::vector<uint8> GetAssetParams(GetAsset.GetStructSize());

	int32 NumLoadedPackages = 0;

	for (const auto& [PackageName, Asset] : PackagesToLoad)
	{
		if (ObjectArray::Num() >= MaxNumObjects)
		{
			std::cerr << std::format("Dumper-7: GObjects is {}% full, stopping after {} packages to prevent a crash!\n", MaxObjectArrayUsagePercent, NumLoadedPackages);
			break;
		}

		if (Platform::GetMemoryUsagePercent() >= MaxMemoryUsagePercent)
		{
			std::cerr << std::format("Dumper-7: {}% of the available memory is in use, stopping after {} packages to prevent a crash!\n", MaxMemoryUsagePercent, NumLoadedPackages);
			break;
		}

		std::ofstream(JournalPath) << PackageName;

		/* UObject* UAssetRegistryHelpers::GetAsset(const FAssetData& InAssetData) only reads our bitwise copy, it neither copies nor destroys it */
		std::memset(GetAssetParams.data(), 0, GetAssetParams.size());
		std::memcpy(GetAssetParams.data() + InAssetDataProperty.GetOffset(), Asset, AssetDataSize);

		/* Calls LoadPackage(FAssetData::PackageName). This function is 'static', so the object on which we call it doesn't matter. */
		AssetRegistryHelpers.ProcessEvent(GetAsset, GetAssetParams.data());

		if (++NumLoadedPackages % 1000 == 0)
			std::cerr << std::format("Dumper-7: Loaded {}/{} blueprint packages\n", NumLoadedPackages, PackagesToLoad.size());
	}

	fs::remove(JournalPath, ErrorCode);

	std::cerr << std::format("Dumper-7: Loaded {} blueprint packages, GObjects grew from {} to {} objects, {}% of the available memory is in use.\n\n", NumLoadedPackages, NumObjectsBefore, ObjectArray::Num(), Platform::GetMemoryUsagePercent());
}
