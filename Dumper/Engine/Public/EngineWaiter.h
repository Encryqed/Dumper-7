#pragma once

namespace EngineWaiter
{
	/*
	 * Waits until Unreal Engine has initialized GObjects, registered core /Script/Engine
	 * classes, and (if WaitForClass is set) spawned a live instance of WaitForClass.
	 * Safe to call after CREATE_SUSPENDED injection before FEngineLoop::PreInit runs.
	 */
	bool WaitForEngineReady();
}
