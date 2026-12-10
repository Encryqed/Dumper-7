#include "Unreal/GameThreadHook.h"

#include <Windows.h>
#include <atomic>
#include <format>
#include <iostream>

#include "Platform.h"
#include "Settings.h"
#include "Unreal/ObjectArray.h"
#include "Unreal/UnrealObjects.h"

namespace
{
	using GameEngineTickFn = void(*)(void*, float, bool);

	struct HookState
	{
		void** HookedSlot = nullptr;
		GameEngineTickFn OriginalTick = nullptr;
		std::function<void()>* Callback = nullptr;
		HANDLE DoneEvent = nullptr;
		std::atomic<bool> bClaimed{ false };

		void Reset()
		{
			if (DoneEvent)
			{
				CloseHandle(DoneEvent);
				DoneEvent = nullptr;
			}
			HookedSlot = nullptr;
			OriginalTick = nullptr;
			Callback = nullptr;
		}
	};

	HookState GState;

	bool WriteVTableSlot(void** Slot, void* Value)
	{
		DWORD OldProtect = 0;
		if (!VirtualProtect(Slot, sizeof(void*), PAGE_READWRITE, &OldProtect))
			return false;

		*Slot = Value;

		DWORD UnusedProtect = 0;
		VirtualProtect(Slot, sizeof(void*), OldProtect, &UnusedProtect);
		return true;
	}

	void GameEngineTickTrampoline(void* This, float DeltaSeconds, bool bIdleMode)
	{
		GameEngineTickFn Orig = GState.OriginalTick;

		if (!GState.bClaimed.exchange(true, std::memory_order_acq_rel))
		{
			if (GState.HookedSlot && Orig)
				WriteVTableSlot(GState.HookedSlot, reinterpret_cast<void*>(Orig));

			if (GState.Callback && *GState.Callback)
				(*GState.Callback)();

			if (GState.DoneEvent)
				SetEvent(GState.DoneEvent);
		}

		if (Orig)
			Orig(This, DeltaSeconds, bIdleMode);
	}

	UEObject FindLiveGameEngine()
	{
		const UEClass GameEngineClass = ObjectArray::FindClassFast("GameEngine");
		if (!GameEngineClass)
			return nullptr;

		for (UEObject Obj : ObjectArray())
		{
			if (!Obj)
				continue;

			if (Obj.HasAnyFlags(EObjectFlags::ClassDefaultObject) || Obj.HasAnyFlags(EObjectFlags::ArchetypeObject))
				continue;

			if (Obj.IsA(GameEngineClass))
				return Obj;
		}

		return nullptr;
	}

	int32 FindGameEngineTickVTableIndex(void** Vft)
	{
		/* Locate UGameEngine::Tick via its unique "causeevent=" string reference (technique from praydog/UEVR). */
		const void* StringRefAddr = Platform::FindByStringInAllSections<false, wchar_t>(
			L"causeevent=", 0x0, 0x0, Settings::General::bSearchOnlyExecutableSectionsForStrings);

		if (!StringRefAddr)
		{
			StringRefAddr = Platform::FindByStringInAllSections<true, wchar_t>(
				L"causeevent=", 0x0, 0x0, Settings::General::bSearchOnlyExecutableSectionsForStrings);
		}

		if (!StringRefAddr)
		{
			std::cerr << "GameThreadHook: Could not find 'causeevent=' string reference for UGameEngine::Tick.\n";
			return -1;
		}

		const void* TickFuncStart = Platform::ResolveFunctionStart(StringRefAddr);
		if (!TickFuncStart)
		{
			std::cerr << "GameThreadHook: Could not resolve UGameEngine::Tick function start.\n";
			return -1;
		}

		const auto [FuncPtr, FuncIdx] = Platform::IterateVTableFunctions(
			Vft, [TickFuncStart](const uint8_t* Addr, int32_t) { return Addr == TickFuncStart; }, 0x150);
		if (!FuncPtr)
		{
			std::cerr << std::format("GameThreadHook: Resolved function at 0x{:X} not found in UGameEngine VTable.\n",
				Platform::GetOffset(TickFuncStart));
			return -1;
		}

		std::cerr << std::format("GameThreadHook: Found UGameEngine::Tick at VTable index 0x{:X} (offset 0x{:X}).\n",
			FuncIdx, Platform::GetOffset(FuncPtr));

		return FuncIdx;
	}
}

bool GameThreadHook::ExecuteOnGameThread(std::function<void()> Callback, int TimeoutMs)
{
#if !defined(_WIN64)
	(void)Callback;
	(void)TimeoutMs;
	std::cerr << "GameThreadHook: UGameEngine::Tick hook is only supported on x64.\n";
	return false;
#else
	UEObject GameEngine = FindLiveGameEngine();
	if (!GameEngine)
	{
		std::cerr << "GameThreadHook: Could not find a live UGameEngine instance.\n";
		return false;
	}

	void** Vft = static_cast<void**>(GameEngine.GetVft());
	if (!Vft || Platform::IsBadReadPtr(Vft))
		return false;

	const int32 TickIndex = FindGameEngineTickVTableIndex(Vft);
	if (TickIndex < 0 || Platform::IsBadReadPtr(&Vft[TickIndex]) || !Vft[TickIndex])
		return false;

	HANDLE DoneEvent = CreateEventA(nullptr, TRUE, FALSE, nullptr);
	if (!DoneEvent)
		return false;

	GState.HookedSlot = &Vft[TickIndex];
	GState.OriginalTick = reinterpret_cast<GameEngineTickFn>(Vft[TickIndex]);
	GState.Callback = &Callback;
	GState.DoneEvent = DoneEvent;
	GState.bClaimed.store(false, std::memory_order_release);

	struct HookStateGuard
	{
		~HookStateGuard() { GState.Reset(); }
	} StateGuard;

	if (!WriteVTableSlot(GState.HookedSlot, reinterpret_cast<void*>(&GameEngineTickTrampoline)))
		return false;

	const DWORD WaitMs = TimeoutMs > 0 ? static_cast<DWORD>(TimeoutMs) : INFINITE;
	const DWORD WaitResult = WaitForSingleObject(DoneEvent, WaitMs);
	bool bExecuted = (WaitResult == WAIT_OBJECT_0);

	if (!bExecuted)
	{
		if (!GState.bClaimed.exchange(true, std::memory_order_acq_rel))
		{
			WriteVTableSlot(GState.HookedSlot, reinterpret_cast<void*>(GState.OriginalTick));
			std::cerr << std::format("GameThreadHook: UGameEngine::Tick did not fire within {}ms.\n", TimeoutMs);
		}
		else
		{
			WaitForSingleObject(DoneEvent, INFINITE);
			bExecuted = true;
		}
	}

	return bExecuted;
#endif
}
