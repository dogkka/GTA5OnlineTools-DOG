#include "core/commands/BoolCommand.hpp"

namespace YimMenu::Features
{
	// 掉线自动归队：被隔离/掉出战局后，自动尝试加入好友战局（由 SessionWatch 触发）。
	// 默认关闭；仅在"玩家数从 >=2 骤降到 <=1"且不在任务/过渡中时触发，90 秒冷却。
	class AutoRejoin : public BoolCommand
	{
		using BoolCommand::BoolCommand;
	};

	static AutoRejoin _AutoRejoin{"autorejoin", "掉线自动归队", "被卡单人/掉出战局后，自动尝试加入好友的战局（需有好友在线）。建议仅与固定队友联机时开启。"};
}
