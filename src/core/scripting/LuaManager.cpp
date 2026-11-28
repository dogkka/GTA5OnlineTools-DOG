#include "LuaManager.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "core/backend/ScriptMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "types/script/scrThread.hpp"
#include "core/util/Joaat.hpp"
#include "core/logger/Breadcrumbs.hpp"
#include "game/features/system/LowSpecMode.hpp"

#include <cstdio>

namespace YimMenu
{
	void LuaManager::AddUnloadedScript(std::string_view name, std::string_view path)
	{
		if (IsIncludeScript(std::filesystem::path(path)))
			return;
		m_UnloadedScripts.push_back({std::string(name), std::string(path)});
	}

	void LuaManager::RegisterLibraryImpl(LuaLibrary* library)
	{
		m_Libraries.push_back(library);
	}

	int LuaManager::RegisterResourceTypeImpl(LuaResourceType* res_type)
	{
		m_ResourceTypes.push_back(res_type);
		return m_ResourceTypes.size() - 1;
	}

	int LuaManager::GetNumResourceTypesImpl()
	{
		return m_ResourceTypes.size();
	}

	LuaResourceType* LuaManager::GetResourceTypeImpl(int index)
	{
		return m_ResourceTypes[index];
	}

	void LuaManager::LoadLibrariesImpl(lua_State* state)
	{
		for (auto library : m_Libraries)
			library->Register(state);
	}

	void LuaManager::LoadScriptImpl(std::string path)
	{
		if (std::filesystem::path(path).extension() != ".lua" || IsIncludeScript(std::filesystem::path(path)))
			return;
		{
			char detail[Breadcrumbs::kDetailSize];
			std::snprintf(detail, sizeof(detail), "load: %s", std::filesystem::path(path).filename().string().c_str());
			Breadcrumbs::Record("lua", detail);
		}
		std::lock_guard lock(m_LoadMutex);
		m_ScriptsToLoad.push({std::move(path), true});
	}

	void LuaManager::DisableScriptImpl(std::string path)
	{
		std::lock_guard lock(m_LoadMutex);
		if (std::find(m_ScriptsToDisable.begin(), m_ScriptsToDisable.end(), path) == m_ScriptsToDisable.end())
			m_ScriptsToDisable.push_back(std::move(path));
	}

	void LuaManager::RunScriptImpl()
	{
		m_MainThreadId = GetCurrentThreadId();

		auto scripts_dir = FileMgr::GetProjectFolder("./scripts");
		auto initial_scripts = DiscoverScripts(scripts_dir.Path(), false);
		for (const auto& script : initial_scripts)
			m_ScriptsToLoad.push({script.string(), false});
		{
			// [DOG] 面包屑：记录初始扫描结果，便于现场定位"脚本不显示"类问题
			char detail[Breadcrumbs::kDetailSize];
			std::snprintf(detail, sizeof(detail), "scan: %zu scripts", initial_scripts.size());
			Breadcrumbs::Record("lua", detail);
		}

		while (g_Running)
		{
			{
				// 1) process new load requests
				std::lock_guard lock(m_LoadMutex);
				while (!m_ScriptsToLoad.empty())
				{
					auto request = std::move(m_ScriptsToLoad.front());
					m_ScriptsToLoad.pop();
					auto path = request.m_Path;
					if (IsIncludeScript(std::filesystem::path(path)))
						continue;
					if (std::ranges::any_of(m_LoadedScripts, [&path](const auto& script) {
						    std::error_code ec;
						    return std::filesystem::equivalent(path, script->GetPath(), ec);
					    }))
						continue;
					if (request.m_Enable)
					{
						try
						{
							path = MoveScriptFile(path, scripts_dir.Path(), true).string();
						}
						catch (const std::filesystem::filesystem_error& error)
						{
							Notifications::Show("Lua Scripts", error.what(), NotificationType::Error);
							continue;
						}
					}
					std::erase_if(m_UnloadedScripts, [&path, &request](auto& script) {
						std::error_code ec;
						return script.m_Path == request.m_Path || std::filesystem::equivalent(path, script.m_Path, ec);
					});
					m_LoadedScripts.push_back(std::make_shared<LuaScript>(path));
				}

				std::erase_if(m_ScriptsToDisable, [this, &scripts_dir](const std::string& path) {
					auto found = std::ranges::find_if(m_LoadedScripts, [&path](const auto& script) {
						return script->GetPath() == path;
					});
					if (found == m_LoadedScripts.end())
						return true;
					auto& script = *found;
					if (!script->IsRunning())
						return true;
					if (!script->SafeToUnload())
						return false;
					try
					{
						auto destination = MoveScriptFile(std::filesystem::path(path), scripts_dir.Path(), false);
						script->SetPath(destination.string());
						script->Unload();
					}
					catch (const std::filesystem::filesystem_error& error)
					{
						Notifications::Show("Lua Scripts", error.what(), NotificationType::Error);
					}
					return true;
				});

				// 2) remove scripts if needed
				std::erase_if(m_LoadedScripts, [this](auto& script) {
					if (!script->SafeToUnload())
						return false;

					bool unload = false;
					const char* unload_reason = "";

					if (script->IsMalfunctioning())
					{
						unload_reason = "malfunction";
						Notifications::Show(
						    "Lua 脚本",
						    std::format("脚本 {} 因发生故障已被卸载。请查看控制台了解更多详情", script->GetName()),
						    NotificationType::Warning);
						unload = true;
					}
					else if (script->GetLoadState() == LuaScript::LoadState::WANT_UNLOAD)
					{
						unload_reason = "user";
						unload = true;
					}
					else if (script->GetLoadState() == LuaScript::LoadState::WANT_RELOAD)
					{
						unload_reason = "reload";
						m_ScriptsToLoad.push({std::string(script->GetPath()), false}); // will be reloaded next tick
						unload = true;
					}

					if (unload)
					{
						char detail[Breadcrumbs::kDetailSize];
						const auto script_name = std::string(script->GetName());
						std::snprintf(detail, sizeof(detail), "%s: %s", unload_reason, script_name.c_str());
						Breadcrumbs::Record("lua", detail);
						script->MarkUnloaded();
						AddUnloadedScript(script->GetName(), script->GetPath());
					}

					return unload;
				});

				// 3) refresh unloaded scripts (10 秒；低配模式 60 秒)
				const auto refresh_interval = Features::IsLowSpecMode() ? std::chrono::seconds(60) : std::chrono::seconds(10);
				if (m_LastRefreshedUnloadedScripts + refresh_interval < std::chrono::system_clock::now())
				{
					m_UnloadedScripts.clear();
					for (const auto& path : DiscoverScripts(scripts_dir.Path()))
					{
						if (std::ranges::any_of(m_LoadedScripts, [&path](const auto& script) {
							    std::error_code ec;
							    return std::filesystem::equivalent(script->GetPath(), path, ec);
						    }))
							continue;
						AddUnloadedScript(path.filename().string(), path.string());
					}
					m_LastRefreshedUnloadedScripts = std::chrono::system_clock::now();
				}
			}

			// don't run stuff while we're starting up
			if (rage::scrThread::GetRunningThread()->m_ScriptHash != "startup"_J)
			{
				// 4) run tick coroutines
				for (auto& script : m_LoadedScripts)
					if (script->IsRunning())
						script->Tick();
			}

			ScriptMgr::Yield();
		}
	}

	bool LuaManager::IsRunningInMainThreadImpl()
	{
		return GetCurrentThreadId() == m_MainThreadId;
	}

	void LuaManager::SetRunningCoroutineImpl(lua_State* script)
	{
		if (!m_RunningCoroutine || !script)
		{
			m_RunningCoroutine = script;
		}
		else
		{
			LOGF(FATAL, "LuaManager::SetRunningCoroutineImpl: {} attempted to enter a coroutine when a coroutine from {} is already running", LuaScript::GetScript(script).GetName(), LuaScript::GetScript(m_RunningCoroutine).GetName());
			LuaScript::GetScript(script).SetMalfunctioning();
		}
	}

	void LuaManager::ForAllLoadedScriptsImpl(ForAllLoadedScriptsCallback callback)
	{
		std::lock_guard lock(m_LoadMutex);
		for (auto& script : m_LoadedScripts)
			callback(script);
	}

	void LuaManager::ForAllUnloadedScriptsImpl(ForAllUnloadedScriptsCallback callback)
	{
		std::lock_guard lock(m_LoadMutex);
		for (auto& script : m_UnloadedScripts)
			callback(script);
	}

	bool LuaManager::DispatchEventImpl(MenuEvent event, const LuaScript::DispatchEventCallback& add_arguments_cb, bool handle_result)
	{
		auto result = true;

		for (auto& script : m_LoadedScripts)
		{
			if (script->IsRunning())
			{
				result = (bool)(((int)result) & ((int)script->DispatchEvent(event, add_arguments_cb, handle_result)));
				if (!result && handle_result)
					return false;
			}
		}

		return result;
	}

	void LuaManager::ForAllResourcesOfTypeImpl(ForAllResourcesOfTypeCallback callback, int type)
	{
		auto _type = GetResourceType(type);
		bool locked = false;
		for (auto& script : m_LoadedScripts)
		{
			if (script->IsRunning())
			{
				auto& resources = script->GetAllResourcesOfType(type);
				if (resources.size() > 0)
				{
					if (!locked)
					{
						_type->Lock();
						locked = true;
					}

					for (auto& resource : resources)
					{
						callback(resource.get());
					}
				}
			}
		}
		if (locked)
			_type->Unlock();
	}
}
