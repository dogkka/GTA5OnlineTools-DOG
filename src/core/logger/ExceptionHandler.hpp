#pragma once

#include <filesystem>

namespace YimMenu
{
	class ExceptionHandler final
	{
	public:
		ExceptionHandler();
		virtual ~ExceptionHandler();

		// [DOG] 崩溃落盘目录（main 在 FileMgr 初始化后调用；未设置则跳过 minidump）
		static void SetCrashDumpFolder(const std::filesystem::path& folder);

	private:
		// [DOG] 只保留最近 10 个 minidump，避免跨会话无限堆积
		static void PruneCrashDumps();

		void* m_Handler;
		void* m_FirstChance = nullptr;
		uint32_t m_OldErrorMode;
	};

	extern LONG VectoredExceptionHandler(EXCEPTION_POINTERS* exception_info);
}
