#pragma once

#include "core/commands/BoolCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/util/Joaat.hpp"

namespace YimMenu::Features
{
	// 「低配模式（性能）」开关定义在 LowSpecMode.cpp。
	// 各处（玩家面板 / 叠加层限帧 / 脚本目录刷新 / 玩家数据库）统一用它判定是否走降频路径。
	inline bool IsLowSpecMode()
	{
		auto cmd = Commands::GetCommand<BoolCommand>("lowspecmode"_J);
		return cmd && cmd->GetState();
	}
}
