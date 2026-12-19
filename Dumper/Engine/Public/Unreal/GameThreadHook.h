#pragma once

#include <functional>

namespace GameThreadHook
{
	/*
	 * Executes Callback once on Unreal Engine's Game Thread by locating UGameEngine::Tick
	 * in the live UGameEngine VTable, temporarily swapping that single VTable slot, and
	 * immediately restoring it before invoking Callback.
	 *
	 * Returns true if Callback executed on the Game Thread, false if UGameEngine::Tick
	 * could not be resolved or did not fire within TimeoutMs.
	 */
	bool ExecuteOnGameThread(std::function<void()> Callback, int TimeoutMs);
}
