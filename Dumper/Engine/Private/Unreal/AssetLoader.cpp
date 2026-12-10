#include "Unreal/AssetLoader.h"

#include <Windows.h>
#include <cstring>
#include <format>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Platform.h"
#include "Settings.h"
#include "Utils.h"
#include "OffsetFinder/Offsets.h"
#include "Unreal/ObjectArray.h"
#include "Unreal/UnrealObjects.h"
#include "Unreal/UnrealTypes.h"

namespace
{
	bool SafeInvokeProcessEvent(UEObject TargetObj, UEFunction Func, void* Params)
	{
		__try
		{
			TargetObj.ProcessEvent(Func, Params);
			return true;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return false;
		}
	}

	std::string Trim(const std::string& Str)
	{
		const size_t First = Str.find_first_not_of(" \t\r\n");
		if (First == std::string::npos)
			return "";

		const size_t Last = Str.find_last_not_of(" \t\r\n");
		return Str.substr(First, Last - First + 1);
	}

	std::vector<std::string> SplitCsv(const std::string& Csv, bool bLowercase = false)
	{
		std::vector<std::string> Result;
		std::stringstream Stream(Csv);
		std::string Item;

		while (std::getline(Stream, Item, ','))
		{
			std::string Trimmed = Trim(Item);
			if (!Trimmed.empty())
				Result.push_back(bLowercase ? Utils::StrToLower(std::move(Trimmed)) : std::move(Trimmed));
		}

		return Result;
	}

	bool MatchesClassPattern(const std::string& ClassName, const std::string& Pattern)
	{
		if (Pattern == "*")
			return true;

		const bool bLeadWild = Pattern.starts_with('*');
		const bool bTrailWild = Pattern.ends_with('*');
		const std::string_view Core(Pattern.data() + bLeadWild, Pattern.size() - bLeadWild - bTrailWild);

		if (bLeadWild && bTrailWild)
			return ClassName.find(Core) != std::string::npos;
		if (bLeadWild)
			return ClassName.ends_with(Core);
		if (bTrailWild)
			return ClassName.starts_with(Core);
		return ClassName == Core;
	}

	bool MatchesAnyClassPattern(const std::string& ClassName, const std::vector<std::string>& Patterns)
	{
		for (const std::string& Pattern : Patterns)
		{
			if (MatchesClassPattern(ClassName, Pattern))
				return true;
		}
		return false;
	}

	bool MatchesAnyExcludePattern(const std::string& Value, const std::vector<std::string>& LowerPatterns)
	{
		if (Value.empty())
			return false;

		const std::string LowerValue = Utils::StrToLower(Value);
		for (const std::string& Pattern : LowerPatterns)
		{
			if (Pattern.back() == '/' ? LowerValue.starts_with(Pattern) : LowerValue == Pattern)
				return true;
		}

		return false;
	}

	UEProperty FindParam(const UEFunction& Func, const char* Name, EClassCastFlags FallbackType, bool bSkipReturn = false)
	{
		if (const UEProperty ByName = Func.FindMember(Name))
			return ByName;

		for (UEProperty Prop : Func.GetProperties())
		{
			if (Prop.IsA(FallbackType) && (!bSkipReturn || !Prop.HasPropertyFlags(EPropertyFlags::ReturnParm)))
				return Prop;
		}

		return nullptr;
	}

	int32 ResolveAssetDataClassNameOffset(const UEStruct& AssetDataStruct)
	{
		/* UE 5.1+: FAssetData::AssetClassPath (FTopLevelAssetPath) -> AssetName (FName) */
		if (const UEProperty ClassPathProp = AssetDataStruct.FindMember("AssetClassPath", EClassCastFlags::StructProperty))
		{
			const UEStruct TopLevelAssetPath = ClassPathProp.Cast<UEStructProperty>().GetUnderlayingStruct();
			if (const UEProperty AssetNameProp = TopLevelAssetPath ? TopLevelAssetPath.FindMember("AssetName") : nullptr)
				return ClassPathProp.GetOffset() + AssetNameProp.GetOffset();
		}

		/* UE 4.x - UE 5.0: FAssetData::AssetClass (FName) */
		if (const UEProperty AssetClassProp = AssetDataStruct.FindMember("AssetClass"))
			return AssetClassProp.GetOffset();

		return -1;
	}

	UEObject GetAssetRegistryInstance(const UEObject& HelpersCDO, const UEFunction& GetAssetRegistryFunc)
	{
		const UEProperty GetRegRetProp = GetAssetRegistryFunc.GetReturnProperty();
		if (!GetRegRetProp || GetAssetRegistryFunc.GetStructSize() <= 0)
		{
			std::cerr << "AssetLoader: Invalid GetAssetRegistry return property.\n";
			return nullptr;
		}

		std::vector<uint8> GetRegParams(GetAssetRegistryFunc.GetStructSize(), 0);
		if (!SafeInvokeProcessEvent(HelpersCDO, GetAssetRegistryFunc, GetRegParams.data()))
		{
			std::cerr << "AssetLoader: Exception while invoking AssetRegistryHelpers::GetAssetRegistry().\n";
			return nullptr;
		}

		/* TScriptInterface<IAssetRegistry> stores UObject* as its first pointer */
		void* RegistryObjPtr = *reinterpret_cast<void**>(GetRegParams.data() + GetRegRetProp.GetOffset());
		if (!RegistryObjPtr || Platform::IsBadReadPtr(RegistryObjPtr))
		{
			std::cerr << "AssetLoader: GetAssetRegistry() returned null.\n";
			return nullptr;
		}

		return UEObject(RegistryObjPtr);
	}

	bool QueryAllAssets(const UEObject& AssetRegistryObj, TArray<uint8>& OutAssets, UEStruct& OutAssetDataStruct)
	{
		UEFunction GetAllAssetsFunc = nullptr;
		if (const UEClass RegistryInterfaceClass = ObjectArray::FindClassFast("AssetRegistry"))
			GetAllAssetsFunc = RegistryInterfaceClass.GetFunction("AssetRegistry", "GetAllAssets");
		if (!GetAllAssetsFunc)
			GetAllAssetsFunc = ObjectArray::FindObjectFast<UEFunction>("GetAllAssets", EClassCastFlags::Function);

		if (!GetAllAssetsFunc || GetAllAssetsFunc.GetStructSize() <= 0)
		{
			std::cerr << "AssetLoader: Could not find IAssetRegistry::GetAllAssets.\n";
			return false;
		}

		const UEProperty OutAssetDataProp = FindParam(GetAllAssetsFunc, "OutAssetData", EClassCastFlags::ArrayProperty);
		if (!OutAssetDataProp)
		{
			std::cerr << "AssetLoader: Could not find OutAssetData parameter on GetAllAssets.\n";
			return false;
		}

		if (const UEProperty InnerProp = OutAssetDataProp.Cast<UEArrayProperty>().GetInnerProperty())
		{
			if (InnerProp.IsA(EClassCastFlags::StructProperty))
				OutAssetDataStruct = InnerProp.Cast<UEStructProperty>().GetUnderlayingStruct();
		}

		std::vector<uint8> GetAllParams(GetAllAssetsFunc.GetStructSize(), 0);
		if (const UEProperty OnlyOnDiskProp = GetAllAssetsFunc.FindMember("bIncludeOnlyOnDiskAssets"))
			*reinterpret_cast<bool*>(GetAllParams.data() + OnlyOnDiskProp.GetOffset()) = true;

		if (!SafeInvokeProcessEvent(AssetRegistryObj, GetAllAssetsFunc, GetAllParams.data()))
		{
			std::cerr << "AssetLoader: Exception while invoking GetAllAssets().\n";
			return false;
		}

		OutAssets = *reinterpret_cast<const TArray<uint8>*>(GetAllParams.data() + OutAssetDataProp.GetOffset());
		if (!OutAssets.IsValid() || Platform::IsBadReadPtr(OutAssets.GetDataPtr()))
		{
			std::cerr << "AssetLoader: GetAllAssets() returned 0 assets.\n";
			return false;
		}

		return true;
	}
}

void AssetLoader::LoadAssets()
{
	if (!Off::InSDK::ProcessEvent::PEIndex)
	{
		std::cerr << "\nAssetLoader: ProcessEvent was not found; skipping asset loading.\n";
		return;
	}

	std::cerr << "\nAssetLoader: Starting asset loading via UAssetRegistry...\n";

	const UEClass HelpersClass = ObjectArray::FindClassFast("AssetRegistryHelpers");
	if (!HelpersClass)
	{
		std::cerr << "AssetLoader: Could not find AssetRegistryHelpers class.\n";
		return;
	}

	const UEObject HelpersCDO = HelpersClass.GetDefaultObject();
	if (!HelpersCDO)
	{
		std::cerr << "AssetLoader: Could not find Default__AssetRegistryHelpers.\n";
		return;
	}

	const UEFunction GetAssetRegistryFunc = HelpersClass.GetFunction("AssetRegistryHelpers", "GetAssetRegistry");
	const UEFunction GetAssetFunc = HelpersClass.GetFunction("AssetRegistryHelpers", "GetAsset");
	if (!GetAssetRegistryFunc || !GetAssetFunc)
	{
		std::cerr << "AssetLoader: Could not find GetAssetRegistry or GetAsset on AssetRegistryHelpers.\n";
		return;
	}

	const UEObject AssetRegistryObj = GetAssetRegistryInstance(HelpersCDO, GetAssetRegistryFunc);
	if (!AssetRegistryObj)
		return;

	TArray<uint8> AssetArray;
	UEStruct AssetDataStruct = nullptr;
	if (!QueryAllAssets(AssetRegistryObj, AssetArray, AssetDataStruct))
		return;

	if (!AssetDataStruct)
		AssetDataStruct = ObjectArray::FindStructFast("AssetData");
	if (!AssetDataStruct || AssetDataStruct.GetStructSize() <= 0)
	{
		std::cerr << "AssetLoader: Could not find FAssetData struct.\n";
		return;
	}

	const int32 AssetDataSize = AssetDataStruct.GetStructSize();
	const int32 ClassNameOffset = ResolveAssetDataClassNameOffset(AssetDataStruct);
	if (ClassNameOffset < 0)
	{
		std::cerr << "AssetLoader: Could not resolve FAssetData class name field; aborting asset load.\n";
		return;
	}

	const UEProperty InAssetDataProp = FindParam(GetAssetFunc, "InAssetData", EClassCastFlags::StructProperty, /*bSkipReturn=*/true);
	if (!InAssetDataProp || GetAssetFunc.GetStructSize() < (InAssetDataProp.GetOffset() + AssetDataSize))
	{
		std::cerr << "AssetLoader: Could not resolve InAssetData parameter on GetAsset.\n";
		return;
	}
	const int32 InAssetDataOffset = InAssetDataProp.GetOffset();

	const std::vector<std::string> AllowedClassPatterns = SplitCsv(Settings::Config::AssetLoadClasses);

	const std::vector<std::string> ExcludePatterns = SplitCsv(Settings::Config::AssetLoadExclude, /*bLowercase=*/true);
	const UEProperty PackageNameProp = AssetDataStruct.FindMember("PackageName");
	const UEProperty AssetNameProp = !ExcludePatterns.empty() ? AssetDataStruct.FindMember("AssetName") : nullptr;
	const int32 PackageNameOffset = PackageNameProp ? PackageNameProp.GetOffset() : -1;
	const int32 AssetNameOffset = AssetNameProp ? AssetNameProp.GetOffset() : -1;

	const int32 ObjectsBefore = ObjectArray::Num();
	const int32 MaxObjects = ObjectArray::Max();
	constexpr int32 MinObjectHeadroom = 8192;
	constexpr int32 ProgressLogInterval = 500;

	std::cerr << std::format("AssetLoader: Found {} assets in registry (FAssetData size: 0x{:X}, GObjects: {} / {}).\n",
		AssetArray.Num(), AssetDataSize, ObjectsBefore, MaxObjects);

	int32 MatchedCount = 0;
	int32 SkippedCount = 0;
	int32 LoadedCount = 0;
	int32 FailedCount = 0;

	std::unordered_map<int32, bool> ClassFilterCache;
	std::unordered_set<int32> LoadedPackages;
	std::vector<uint8> GetAssetParams(GetAssetFunc.GetStructSize(), 0);

	const bool bVerboseLog = Settings::Config::bLogAssetLoading;
	auto GetAssetLabel = [PackageNameOffset, AssetNameOffset](const uint8* ElemPtr) -> std::string
	{
		if (PackageNameOffset >= 0)
			return FName(ElemPtr + PackageNameOffset).ToString();
		if (AssetNameOffset >= 0)
			return FName(ElemPtr + AssetNameOffset).ToString();
		return "<unknown>";
	};

	for (int32 i = 0; i < AssetArray.Num(); ++i)
	{
		const uint8* ElemPtr = AssetArray.GetDataPtr() + (static_cast<size_t>(i) * static_cast<size_t>(AssetDataSize));

		const FName ClassName(ElemPtr + ClassNameOffset);
		const auto [CacheIt, bInserted] = ClassFilterCache.try_emplace(ClassName.GetCompIdx(), false);
		if (bInserted)
			CacheIt->second = MatchesAnyClassPattern(ClassName.ToString(), AllowedClassPatterns);
		if (!CacheIt->second)
			continue;

		if (!ExcludePatterns.empty())
		{
			const bool bExcluded =
				(PackageNameOffset >= 0 && MatchesAnyExcludePattern(FName(ElemPtr + PackageNameOffset).ToString(), ExcludePatterns)) ||
				(AssetNameOffset >= 0 && MatchesAnyExcludePattern(FName(ElemPtr + AssetNameOffset).ToString(), ExcludePatterns));
			if (bExcluded)
			{
				if (bVerboseLog)
					std::cerr << std::format("AssetLoader: Skipping {}\n", GetAssetLabel(ElemPtr));
				++SkippedCount;
				continue;
			}
		}

		if (PackageNameOffset >= 0 && !LoadedPackages.insert(FName(ElemPtr + PackageNameOffset).GetCompIdx()).second)
			continue;

		++MatchedCount;

		const int32 CurrentObjects = ObjectArray::Num();
		if (MaxObjects > 0 && (MaxObjects - CurrentObjects) < MinObjectHeadroom)
		{
			std::cerr << std::format(
				"AssetLoader: ERROR - Approaching GUObjectArray limit ({} / {}) after loading {} matched assets (at registry index {} / {}). "
				"Stopping early to avoid UE Fatal crash; consider narrowing AssetLoadClasses or disabling LoadAssetsBeforeDump.\n",
				CurrentObjects, MaxObjects, LoadedCount, i, AssetArray.Num());
			break;
		}

		if (bVerboseLog)
		{
			std::cerr << std::format("AssetLoader: Loading [{}] {}\n", MatchedCount, GetAssetLabel(ElemPtr));
			std::cerr.flush();
		}

		std::memset(GetAssetParams.data(), 0, GetAssetParams.size());
		std::memcpy(GetAssetParams.data() + InAssetDataOffset, ElemPtr, static_cast<size_t>(AssetDataSize));

		if (SafeInvokeProcessEvent(HelpersCDO, GetAssetFunc, GetAssetParams.data()))
		{
			++LoadedCount;
		}
		else
		{
			std::cerr << std::format("AssetLoader: Failed (exception) {}\n", GetAssetLabel(ElemPtr));
			++FailedCount;
		}

		if (LoadedCount > 0 && (LoadedCount % ProgressLogInterval) == 0)
		{
			std::cerr << std::format("AssetLoader: Loaded {} / {} matched assets (GObjects: {})...\n",
				LoadedCount, MatchedCount, ObjectArray::Num());
		}
	}

	/* Note: AssetArray's buffer was allocated by UE's FMemory::Malloc; do not free() with Dumper-7's CRT. */
	std::cerr << std::format("AssetLoader: Done. Matched: {}, Loaded: {}, Skipped: {}, Failed: {}, GObjects: {} -> {}\n\n",
		MatchedCount, LoadedCount, SkippedCount, FailedCount, ObjectsBefore, ObjectArray::Num());
}
