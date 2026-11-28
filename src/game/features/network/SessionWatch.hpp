#pragma once

namespace YimMenu::Features
{
	// 联机状态守望：只读检测"被单人化 / 掉人 / 恢复"事件，记录到面包屑与日志。
	// 设计约束：不做任何游戏内行为、不弹新文案（引导内容由群公告承载）。
	class SessionWatch
	{
	public:
		static void RunScript();
	};
}
