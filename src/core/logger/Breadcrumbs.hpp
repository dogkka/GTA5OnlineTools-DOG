#pragma once

#include "common.hpp"

#include <cstdint>

namespace YimMenu
{
	// 轻量级"面包屑"：环形缓冲记录最近的关键动作（初始化阶段 / 命令调用 / 开关切换 / 心跳），
	// 崩溃时由 ExceptionHandler 转储到 cout.log —— 把"游戏崩了"定位到"哪个功能在哪一步崩了"。
	// 写入约束：无堆分配、单 SRW 锁、定长拷贝；可从任意线程调用（命令=脚本线程，UI=渲染线程）。
	class Breadcrumbs
	{
	public:
		static constexpr std::size_t kCapacity   = 64;  // 保留最近 64 条
		static constexpr std::size_t kTagSize    = 32;  // 标签（含结尾 0）
		static constexpr std::size_t kDetailSize = 128; // 细节（含结尾 0）

		struct Entry
		{
			std::int64_t timeMs; // epoch 毫秒
			char tag[kTagSize];
			char detail[kDetailSize];
		};

		static void Record(const char* tag, const char* detail = "");

		// 崩溃处理器专用：把最近的动作按时间顺序写进日志（FATAL 级）
		static void DumpToLog();
	};
}
