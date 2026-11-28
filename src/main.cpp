#include "common.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/backend/FiberPool.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/settings/Settings.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "core/localization/Localization.hpp"
#include "core/hooking/Hooking.hpp"
#include "core/hooking/CallHook.hpp"
#include "core/logger/Breadcrumbs.hpp"
#include "core/logger/ExceptionHandler.hpp"
#include "core/memory/ModuleMgr.hpp"
#include "core/renderer/D3D12Hook.hpp"
#include "core/renderer/Renderer.hpp"
#include "core/util/Wine.hpp"
#include "core/scripting/LuaManager.hpp"
#include "game/backend/AnticheatBypass.hpp"
#include "game/backend/Players.hpp"
#include "game/backend/SavedLocations.hpp"
#include "game/backend/SavedPlayers.hpp"
#include "game/backend/Self.hpp"
#include "game/backend/NativeHooks.hpp"
#include "game/backend/Tunables.hpp"
#include "game/backend/ScriptPointers.hpp"
#include "game/frontend/GUI.hpp"
#include "game/pointers/Pointers.hpp"
#include "game/features/vehicle/SavePersonalVehicle.hpp"
#include "game/features/self/OpenGunLocker.hpp"
#include "game/features/recovery/DailyActivities.hpp"
#include "game/features/network/SessionWatch.hpp"
#include "Version.hpp"

namespace YimMenu
{
	DWORD Main(void*)
	{
		const auto appdata = std::getenv("appdata");
		if (!appdata)
		{
			MessageBoxA(nullptr, "Failed to get APPDATA environment variable", "DOG 免费版", MB_ICONERROR);
			g_Running = false;
			CloseHandle(g_MainThread);
			FreeLibraryAndExitThread(g_DllInstance, EXIT_FAILURE);
			return EXIT_FAILURE;
		}
		const auto documents = std::filesystem::path(appdata) / "YimMenuV2";
		FileMgr::Init(documents);
		ExceptionHandler::SetCrashDumpFolder(FileMgr::GetProjectFolder("./crashdumps").Path());

		LogHelper::Init("DOG 免费版", FileMgr::GetProjectFile("./cout.log"));

		LOGF(INFO, "Welcome to DOG Free {}! Version: {}. Build date: {} at {}", Build::Tag, Build::Version, __DATE__, __TIME__);
		Breadcrumbs::Record("init", "log ready");

		g_HotkeySystem.RegisterCommands();
		SavedLocations::FetchSavedLocations();
		Settings::Initialize(FileMgr::GetProjectFile("./settings.json"));
		Breadcrumbs::Record("init", "settings loaded");

		if (!ModuleMgr.LoadModules())
			goto EARLY_UNLOAD;

		if (ModuleMgr.IsManualMapped())
			LOGF(WARNING, "Manual mapping detected, switch to normal injection if you're having issues");

		if (!Pointers.Init())
			goto EARLY_UNLOAD;
		Breadcrumbs::Record("init", "modules + pointers ok");

		AnticheatBypass::RunOnStartup();
		Breadcrumbs::Record("init", "anticheat bypass done");

		Players::Init();

		if (!Hooking::Init())
		{
			Hooking::Destroy();
			goto EARLY_UNLOAD;
		}
		Breadcrumbs::Record("init", "hooking ok");

		ScriptMgr::Init();
		LOG(INFO) << "ScriptMgr initialized";
		Breadcrumbs::Record("init", "scriptmgr ok");

		ScriptPointers::Init();
		Breadcrumbs::Record("init", "scriptpointers ok");

		if (!D3D12Hook::Init())
			goto EARLY_UNLOAD;
		Renderer::Init();
		{
			const auto rendererDeadline = std::chrono::steady_clock::now() + 30s;
			while (!Renderer::IsInitialized() && g_Running && std::chrono::steady_clock::now() < rendererDeadline)
				std::this_thread::sleep_for(100ms);
			if (!Renderer::IsInitialized())
			{
				LOG(FATAL) << "Renderer initialization timed out.";
				goto EARLY_UNLOAD;
			}
		}
		Breadcrumbs::Record("init", "renderer ready");
		GUI::Init();
		Breadcrumbs::Record("init", "gui ready");

		ScriptMgr::AddScript(std::make_unique<Script>(&NativeHooks::RunScript)); // runs once
		ScriptMgr::AddScript(std::make_unique<Script>(&Tunables::RunScript));    // runs once
		ScriptMgr::AddScript(std::make_unique<Script>(&AnticheatBypass::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&Self::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&GUI::RunScript));
		FiberPool::Init(16);
		ScriptMgr::AddScript(std::make_unique<Script>(&LuaManager::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&HotkeySystem::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&Commands::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&Features::SavePersonalVehicle::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&Features::OpenGunLocker::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&Features::OpenStreetDealerMenu::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&SavedPlayers::RunScript));
		ScriptMgr::AddScript(std::make_unique<Script>(&Features::SessionWatch::RunScript));
		Breadcrumbs::Record("init", "scripts registered");

		if (!Pointers.LateInit())
			LOG(WARNING) << "Socialclub patterns failed to load";

		Notifications::Show("DOG 免费版", Localization::Translate("Loaded successfully."), NotificationType::Success);
		Breadcrumbs::Record("init", "menu ready");

		if (InWine().value_or(false))
		    LOG(INFO) << "Running in Wine!";

		{
			// [DOG] 心跳+主循环放进独立作用域：避免 goto EARLY_UNLOAD 跳过初始化(C2362)
			auto lastHeartbeat = std::chrono::steady_clock::now();
			while (g_Running)
			{
				Settings::Tick();

				const auto now = std::chrono::steady_clock::now();
				if (now - lastHeartbeat >= 60s)
				{
					Breadcrumbs::Record("alive", "");
					lastHeartbeat = now;
				}

				std::this_thread::yield();
			}
		}

		LOG(INFO) << "Unloading";
		Breadcrumbs::Record("init", "unloading");

	EARLY_UNLOAD:
		g_Running = false;
		Breadcrumbs::Record("init", "early unload");
		// [DOG 2026-11-28] 脚本/钩子拆除必须覆盖 EARLY_UNLOAD：早期初始化失败时
		// 若只拆 D3D12，WndProc/Script 等 MinHook 仍指向即将卸载的模块，
		// 游戏下一次回调就会崩。
		ScriptMgr::Destroy();
		NativeHooks::Destroy();
		FiberPool::Destroy();
		Hooking::Destroy();
		CallSiteHook::Destroy();
		// [DOG] 移植自上游 PR #899：EARLY_UNLOAD 不再强拆 D3D12（可能尚未初始化/与渲染线程竞态）
		Renderer::Destroy();
		LogHelper::Destroy();

		CloseHandle(g_MainThread);
		FreeLibraryAndExitThread(g_DllInstance, EXIT_SUCCESS);

		return EXIT_SUCCESS;
	}
}

BOOL WINAPI DllMain(HINSTANCE dllInstance, DWORD reason, void*)
{
	using namespace YimMenu;

	if (dllInstance)
		DisableThreadLibraryCalls(dllInstance);

	if (reason == DLL_PROCESS_ATTACH)
	{
		g_DllInstance = dllInstance;

		g_MainThread = CreateThread(nullptr, 0, Main, nullptr, 0, &g_MainThreadId);
	}
	return true;
}
