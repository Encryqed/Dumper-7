#include "EngineWaiter.h"

#include <Windows.h>
#include <chrono>
#include <format>
#include <iostream>
#include <string>

#include "Platform.h"
#include "Settings.h"
#include "Unreal/ObjectArray.h"
#include "Unreal/UnrealTypes.h"
#include "OffsetFinder/OffsetFinder.h"
#include "OffsetFinder/Offsets.h"

namespace
{
	constexpr DWORD PollIntervalMs = 250;

	bool IsTimedOut(const std::chrono::steady_clock::time_point StartTime, int TimeoutMs)
	{
		if (TimeoutMs <= 0)
			return false;

		const auto ElapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - StartTime
		).count();

		return ElapsedMs >= TimeoutMs;
	}

	template<typename PredicateType>
	bool WaitUntil(const std::string& Description, PredicateType&& Predicate, const std::chrono::steady_clock::time_point StartTime, int TimeoutMs)
	{
		if (Predicate())
			return true;

		std::cerr << std::format("Waiting for {}...\n", Description);

		do
		{
			if (IsTimedOut(StartTime, TimeoutMs))
			{
				std::cerr << std::format("Timed out after {}ms waiting for {}.\n", TimeoutMs, Description);
				return false;
			}

			Sleep(PollIntervalMs);
		}
		while (!Predicate());

		return true;
	}

	bool IsLiveInstance(const UEObject& Obj)
	{
		if (!Obj)
			return false;

		return !Obj.HasAnyFlags(EObjectFlags::ClassDefaultObject)
			&& !Obj.HasAnyFlags(EObjectFlags::ArchetypeObject);
	}

	/*
	 * Requires only FName + Off::UObject::Name (no CastFlags needed).
	 * Checking Default__* CDOs guarantees /Script/Engine classes have finished StaticLink()
	 * and linked their properties before Off::Init() runs.
	 */
	bool CheckEngineClasses()
	{
		return static_cast<bool>(ObjectArray::FindObjectFast("Default__World"))
			&& static_cast<bool>(ObjectArray::FindObjectFast("Default__KismetSystemLibrary"))
			&& static_cast<bool>(ObjectArray::FindObjectFast("Conv_StringToText"));
	}

	/*
	 * Requires only Off::InitUObjectCore() + Off::UStruct::SuperStruct (no full Off::Init() needed).
	 * Verifies that at least one live (non-CDO, non-archetype) instance of TargetClassName exists.
	 */
	bool HasLiveInstanceOfClass(const std::string& TargetClassName)
	{
		const UEClass TargetClass = ObjectArray::FindObjectFast<UEClass>(TargetClassName);
		if (!TargetClass)
			return false;

		for (UEObject Obj : ObjectArray())
		{
			if (IsLiveInstance(Obj) && Obj.IsA(TargetClass))
				return true;
		}

		return false;
	}
}

bool EngineWaiter::WaitForEngineReady()
{
	const auto StartTime = std::chrono::steady_clock::now();
	const int TimeoutMs = Settings::Config::EngineReadyTimeoutMs;

	if (!WaitUntil("Unreal Engine GObjects initialization",
		[] { return ObjectArray::TryInit(false, Settings::General::DefaultModuleName, /*bQuiet=*/true); },
		StartTime, TimeoutMs))
	{
		return false;
	}

	CALL_PLATFORM_SPECIFIC_FUNCTION(FName::Init);
	Off::InitUObjectCore();

	if (!WaitUntil("/Script/Engine core classes", CheckEngineClasses, StartTime, TimeoutMs))
	{
		return false;
	}

	const std::string& TargetClassName = Settings::Config::WaitForClass;
	if (!TargetClassName.empty())
	{
		/* Resolve only UStruct::SuperStruct so Obj.IsA() works without running full Off::Init() mid-startup. */
		const int32 SuperOffset = OffsetFinder::FindSuperOffset();
		if (SuperOffset == OffsetFinder::OffsetNotFound)
		{
			std::cerr << "EngineWaiter: Failed to resolve UStruct::SuperStruct offset.\n";
			return false;
		}
		Off::UStruct::SuperStruct = SuperOffset;

		if (!WaitUntil(std::format("live {} instance", TargetClassName),
			[&TargetClassName] { return HasLiveInstanceOfClass(TargetClassName); },
			StartTime, TimeoutMs))
		{
			return false;
		}
	}

	std::cerr << std::format("Engine ready (GObjects count: {}).\n\n", ObjectArray::Num());
	return true;
}
