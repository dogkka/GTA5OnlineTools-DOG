#pragma once
#include "LuaPathUtility.hpp"
#include "LuaScript.hpp"
#include "LuaLibrary.hpp"
#include "LuaResource.hpp"

namespace YimMenu
{
	// note to future self: Lua is a horrible language and should never be used
	class LuaManager
	{
	public:
		struct UnloadedScript
		{
			std::string m_Name;
			std::string m_Path;
		};

		using ForAllLoadedScriptsCallback = void(*)(std::shared_ptr<LuaScript>& script);
		using ForAllUnloadedScriptsCallback = void(*)(UnloadedScript& script);
		using ForAllResourcesOfTypeCallback = void(*)(LuaResource* resource);

	private:
		struct LoadRequest
		{
			std::string m_Path;
			bool m_Enable;
		};

		std::vector<std::shared_ptr<LuaScript>> m_LoadedScripts;
		std::vector<UnloadedScript> m_UnloadedScripts;
		std::chrono::system_clock::time_point m_LastRefreshedUnloadedScripts;
		std::vector<LuaLibrary*> m_Libraries;
		std::vector<LuaResourceType*> m_ResourceTypes;
		std::queue<LoadRequest> m_ScriptsToLoad;
		std::vector<std::string> m_ScriptsToDisable;
		std::mutex m_LoadMutex;
		std::uint32_t m_MainThreadId;
		lua_State* m_RunningCoroutine = nullptr;

		// m_LoadMutex MUST be locked when calling this function
		void AddUnloadedScript(std::string_view name, std::string_view path);

		void RegisterLibraryImpl(LuaLibrary* library);
		int RegisterResourceTypeImpl(LuaResourceType* res_type); // returns resource index
		int GetNumResourceTypesImpl();
		LuaResourceType* GetResourceTypeImpl(int index);
		void LoadLibrariesImpl(lua_State* state);
		void LoadScriptImpl(std::string path);
		void DisableScriptImpl(std::string path);
		void RunScriptImpl();
		bool IsRunningInMainThreadImpl();
		void SetRunningCoroutineImpl(lua_State* script);
		void ForAllLoadedScriptsImpl(ForAllLoadedScriptsCallback callback);
		void ForAllUnloadedScriptsImpl(ForAllUnloadedScriptsCallback callback);
		bool DispatchEventImpl(MenuEvent event, const LuaScript::DispatchEventCallback& add_arguments_cb, bool handle_result = false);
		void ForAllResourcesOfTypeImpl(ForAllResourcesOfTypeCallback callback, int type);

		static LuaManager& GetInstance()
		{
			static LuaManager instance;
			return instance;
		}

	public:
		static bool IsIncludeScript(const std::filesystem::path& path)
		{
			return path.parent_path().filename().string().contains("include");
		}

		static std::filesystem::path MoveScriptFile(const std::filesystem::path& path, const std::filesystem::path& scripts_folder, bool enable)
		{
			namespace fs = std::filesystem;
			auto root = fs::canonical(scripts_folder);
			auto raw = fs::path(path).lexically_normal();
			std::error_code source_ec;
			auto source = fs::canonical(raw, source_ec);
			if (source_ec)
				source = raw;
			auto relative = source.lexically_relative(root);
			if (relative.empty() || relative.has_root_path() || *relative.begin() == "..")
			{
				// [DOG] 重定向/虚拟化兼容：同一路径在不同命名空间（如 C:/D:）下 canonical 结果
				// 根名可能不一致，lexically_relative 会得到空值。回退顺序：原路径相对
				//（与 scripts 目录同源）→ 等价性兜底；命中后统一用原路径形式完成校验与移动。
				auto raw_relative = raw.lexically_relative(root);
				if (!raw_relative.empty() && !raw_relative.has_root_path() && *raw_relative.begin() != "..")
				{
					relative = raw_relative;
					source = raw;
				}
				else if (auto fallback = LuaPath::RelativeTo(source, root); fallback && !fallback->empty())
				{
					relative = std::move(*fallback);
					source = raw;
				}
			}
			if (relative.empty() || relative.has_root_path() || *relative.begin() == ".." || source.extension() != ".lua" || IsIncludeScript(source) || !fs::is_regular_file(source))
				throw fs::filesystem_error("script is outside the scripts directory or is an include file", source, std::make_error_code(std::errc::invalid_argument));
			if (*relative.begin() == "disabled")
				relative = relative.lexically_relative("disabled");
			if (enable && std::ranges::any_of(relative.parent_path(), [](const fs::path& component) {
				    return component == "disabled"; // [DOG] P3-2: 精确组件匹配（原为子串包含，误伤含该词的目录名）
				}))
				relative = source.filename();
			auto destination = (enable ? root : root / "disabled") / relative;
			if (source == destination)
				return source;
			// [DOG] 用重解析点属性判断链接目录：重定向环境下 weakly_canonical 对比会误报
			if (LuaPath::IsLinkedDirectory(destination.parent_path()))
				throw fs::filesystem_error("script destination must not be a linked directory", destination, std::make_error_code(std::errc::invalid_argument));
			if (fs::exists(fs::symlink_status(destination)))
				throw fs::filesystem_error("another script already has this name", source, destination, std::make_error_code(std::errc::file_exists));
			fs::create_directories(destination.parent_path());
			fs::rename(source, destination);
			return destination;
		}

		static std::vector<std::filesystem::path> DiscoverScripts(const std::filesystem::path& scripts_folder, bool include_disabled = true)
		{
			namespace fs = std::filesystem;
			std::vector<fs::path> scripts;
			// [DOG] 兼容性回归修复（2.1.42）：自动加载/列表只取「顶层」脚本（与上游 #1155 之前语义一致）。
			// 子文件夹（TinkerScripts/、HumanCanvas/ …）是社区脚本包的“库 / 包含文件”，由入口脚本
			// 自行 load() / require，绝不单独加载 —— #1155 的递归发现把子模块当独立脚本加载，
			// 造成整包连环报错（2026-10-13 实机实测，含 _备份_* 目录被误扫描）。
			std::error_code ec;
			auto root = fs::canonical(scripts_folder, ec);
			if (ec)
				return scripts;

			auto scan_top_level = [&scripts, &root](const fs::path& folder) {
				std::error_code iter_ec;
				for (fs::directory_iterator entry(folder, fs::directory_options::skip_permission_denied, iter_ec), end; entry != end; entry.increment(iter_ec))
				{
					if (!entry->is_regular_file(iter_ec))
						continue;
					if (entry->path().extension() != ".lua")
						continue;

					auto file = fs::canonical(entry->path(), iter_ec);
					if (iter_ec || IsIncludeScript(file))
						continue;

					// [DOG] 逃逸校验：canonical 结果必须仍位于 scripts 目录内（容忍重定向命名空间差异）
					if (!LuaPath::RelativeTo(file, root))
						continue;

					// [DOG] 入队路径使用与 scripts 目录同源的迭代器路径（加载 / 启停移动 / UI 标签按此消费）
					scripts.push_back(entry->path().lexically_normal());
				}
			};

			scan_top_level(root);
			if (include_disabled)
			{
				std::error_code dir_ec;
				if (const auto disabled = root / "disabled"; fs::is_directory(disabled, dir_ec))
					scan_top_level(disabled);
			}

			std::sort(scripts.begin(), scripts.end());
			scripts.erase(std::unique(scripts.begin(), scripts.end()), scripts.end());
			return scripts;
		}

		static void RegisterLibrary(LuaLibrary* library)
		{
			GetInstance().RegisterLibraryImpl(library);
		}

		static int RegisterResourceType(LuaResourceType* res_type)
		{
			return GetInstance().RegisterResourceTypeImpl(res_type);
		}

		static int GetNumResourceTypes()
		{
			return GetInstance().GetNumResourceTypesImpl();
		}

		static LuaResourceType* GetResourceType(int index)
		{
			return GetInstance().GetResourceTypeImpl(index);
		}

		static void LoadLibraries(lua_State* state)
		{
			GetInstance().LoadLibrariesImpl(state);
		}

		static void LoadScript(std::string file_name)
		{
			GetInstance().LoadScriptImpl(file_name);
		}

		static void DisableScript(std::string file_name)
		{
			GetInstance().DisableScriptImpl(std::move(file_name));
		}

		static void RunScript()
		{
			GetInstance().RunScriptImpl();
		}

		static bool IsRunningInMainThread()
		{
			return GetInstance().IsRunningInMainThreadImpl();
		}

		static void SetRunningCoroutine(lua_State* script)
		{
			GetInstance().SetRunningCoroutineImpl(script);
		}

		static lua_State* GetRunningCoroutine()
		{
			return GetInstance().m_RunningCoroutine;
		}

		// these can be safely called from the DX thread
		static void ForAllLoadedScripts(ForAllLoadedScriptsCallback callback)
		{
			GetInstance().ForAllLoadedScriptsImpl(callback);
		}

		static void ForAllUnloadedScripts(ForAllUnloadedScriptsCallback callback)
		{
			GetInstance().ForAllUnloadedScriptsImpl(callback);
		}

		// if handle_result is true, the event will be blocked when a callback returns false
		static bool DispatchEvent(MenuEvent event, const LuaScript::DispatchEventCallback& add_arguments_cb, bool handle_result = false)
		{
			return GetInstance().DispatchEventImpl(event, add_arguments_cb, handle_result);
		}
	};
}
